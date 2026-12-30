/*
 *  Copyright (C) 2026 Texas Instruments Incorporated
 *
 *  Redistribution and use in source and binary forms, with or without
 *  modification, are permitted provided that the following conditions
 *  are met:
 *
 *    Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 *    Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the
 *    distribution.
 *
 *    Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 *  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 *  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 *  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 *  A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 *  OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 *  SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 *  LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 *  DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 *  THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 *  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 *  OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/**
 *  \file main_baremetal.c
 *
 *  \brief Software test of CBA (CBASS) error codes for invalid transactions.
 *
 *         If a transaction's address does not match any target in the memory
 *         map, the interconnect terminates it in the null slave and returns an
 *         addressing error in the read/write status signal. The R5F then takes
 *         a synchronous external data abort. This application deliberately
 *         issues a read to an unallocated address, catches the resulting data
 *         abort, decodes the fault status (DFSR/DFAR), and checks the CBASS0
 *         ERR exception log which identifies the offending transaction.
 *
 *         The 0x6E000000-0x70000000 range is unallocated on j722s and the
 *         default MPU maps 0x0-0x7FFFFFFF as Device memory, so a read there
 *         reaches the interconnect and null-slaves. Change CBA_INVALID_TXN_ADDR
 *         if a different reserved hole is preferred.
 */

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#include <stdint.h>
#include <stdbool.h>
#include <kernel/dpl/DebugP.h>
#include <kernel/dpl/SystemP.h>
#include <kernel/dpl/HwiP.h>
#include <drivers/hw_include/cslr_soc.h>

#include "ti_drivers_config.h"
#include "ti_board_config.h"
#include "ti_drivers_open_close.h"
#include "ti_board_open_close.h"

/* ========================================================================== */
/*                           Macros & Typedefs                                */
/* ========================================================================== */

/**< Unallocated address used to provoke an invalid (addressing-error)
 *   transaction. Within the MPU "Device" region (0x0-0x7FFFFFFF) but with no
 *   interconnect target, so the read terminates in the null slave. */
#define CBA_INVALID_TXN_ADDR            (0x6F000000U)
#define CBA_INVALID_TXN_PRIV_ID         (212U)

/**< DFSR STATUS encoding (FSR[10,3:0]) for a Synchronous External Abort. */
#define DFSR_STATUS_SYNC_EXT_ABORT      (0x08U)

/**< CBASS ERR block register offsets and fields (j722s TRM, from the ERR block base). */
#define CBASS_ERR_EXCEPTION_LOGGING_HEADER1     (0x28U)
#define CBASS_ERR_EXCEPTION_LOGGING_DATA0       (0x2CU)
#define CBASS_ERR_EXCEPTION_LOGGING_DATA1       (0x30U)
#define CBASS_ERR_EXCEPTION_LOGGING_DATA2       (0x34U)
#define CBASS_ERR_ERR_INTR_RAW_STAT             (0x50U)

#define CBASS_ERR_HEADER1_CODE_MASK             (0x00FF0000U)
#define CBASS_ERR_HEADER1_CODE_SHIFT            (16U)
#define CBASS_ERR_CODE_DECODE                   (0x00U)
#define CBASS_ERR_DATA1_ADDR_H_MASK             (0x0000FFFFU)
#define CBASS_ERR_DATA2_WRITE_MASK              (0x00002000U)
#define CBASS_ERR_DATA2_READ_MASK               (0x00001000U)
#define CBASS_ERR_DATA2_PRIV_ID_MASK            (0x000000FFU)
#define CBASS_ERR_ERR_INTR_RAW_STAT_INTR_MASK   (0x00000001U)

/* ========================================================================== */
/*                                  Structures                                */
/* ========================================================================== */

typedef struct
{
    uint32_t exception_logging_header1;
    uint32_t exception_logging_data0;
    uint32_t exception_logging_data1;
    uint32_t exception_logging_data2;
    uint32_t err_intr_raw_stat;
} CbassErr_Regs;

/**
 *  \brief Captured fault state for the deliberate invalid transaction.
 */
typedef struct
{
    uint32_t cause;         /**< 0 = read abort, 1 = write abort (DFSR.RW). */
    uint32_t type;          /**< DFSR STATUS (fault type). */
    uint32_t slaveError;    /**< DFSR.SD: 1 = SLVERR, 0 = DECERR (ext aborts). */
    uint32_t address;       /**< Faulting address (DFAR). */
    CbassErr_Regs err_main;
} CbaInvTxnApp_FaultInfo;

/* ========================================================================== */
/*                            Global Variables                                */
/* ========================================================================== */

/* Captured fault state, filled in by the data abort handler. */
static volatile CbaInvTxnApp_FaultInfo gFaultInfo;

/* Flag set when the data abort exception fires. */
static volatile bool gDataAbortInvoked = false;

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

static void CbaInvTxn_readErr(uint32_t base, CbassErr_Regs *err)
{
    err->exception_logging_header1 = CSL_REG32_RD(base + CBASS_ERR_EXCEPTION_LOGGING_HEADER1);
    err->exception_logging_data0   = CSL_REG32_RD(base + CBASS_ERR_EXCEPTION_LOGGING_DATA0);
    err->exception_logging_data1   = CSL_REG32_RD(base + CBASS_ERR_EXCEPTION_LOGGING_DATA1);
    err->exception_logging_data2   = CSL_REG32_RD(base + CBASS_ERR_EXCEPTION_LOGGING_DATA2);
    err->err_intr_raw_stat         = CSL_REG32_RD(base + CBASS_ERR_ERR_INTR_RAW_STAT);
}

static bool CbaInvTxn_checkErrLog(const CbassErr_Regs *err)
{
    bool     logPass  = true;
    uint32_t code     = (err->exception_logging_header1 & CBASS_ERR_HEADER1_CODE_MASK) >>
                        CBASS_ERR_HEADER1_CODE_SHIFT;
    uint32_t addrHigh = err->exception_logging_data1 & CBASS_ERR_DATA1_ADDR_H_MASK;
    uint32_t readBit  = err->exception_logging_data2 & CBASS_ERR_DATA2_READ_MASK;
    uint32_t writeBit = err->exception_logging_data2 & CBASS_ERR_DATA2_WRITE_MASK;
    uint32_t privId   = err->exception_logging_data2 & CBASS_ERR_DATA2_PRIV_ID_MASK;

    DebugP_log("\r\nCBASS0 exception log:\r\n");

    if (0U == (err->err_intr_raw_stat & CBASS_ERR_ERR_INTR_RAW_STAT_INTR_MASK))
    {
        DebugP_log("  No transaction was logged\r\n");
        logPass = false;
    }
    else
    {
        if (CBASS_ERR_CODE_DECODE == code)
        {
            DebugP_log("  Code: 0x%02x (CBASS decode)\r\n", code);
        }
        else
        {
            DebugP_log("  Code: 0x%02x, expected 0x%02x (CBASS decode)\r\n",
                       code, CBASS_ERR_CODE_DECODE);
            logPass = false;
        }

        if ((CBA_INVALID_TXN_ADDR == err->exception_logging_data0) && (0U == addrHigh))
        {
            DebugP_log("  Address: 0x%08x\r\n", err->exception_logging_data0);
        }
        else
        {
            DebugP_log("  Address: 0x%04x%08x, expected 0x%08x\r\n",
                       addrHigh, err->exception_logging_data0, CBA_INVALID_TXN_ADDR);
            logPass = false;
        }

        if ((0U != readBit) && (0U == writeBit))
        {
            DebugP_log("  Access: read\r\n");
        }
        else
        {
            DebugP_log("  Access: not a read (DATA2 0x%08x)\r\n", err->exception_logging_data2);
            logPass = false;
        }

        if (CBA_INVALID_TXN_PRIV_ID == privId)
        {
            DebugP_log("  Priv ID: %u (wkup-r5fss0-0)\r\n", privId);
        }
        else
        {
            DebugP_log("  Priv ID: %u, expected %u (wkup-r5fss0-0)\r\n",
                       privId, CBA_INVALID_TXN_PRIV_ID);
            logPass = false;
        }
    }

    return logPass;
}

/**
 *  \brief Strong override of the weak DPL data abort hook
 *         (source/kernel/nortos/dpl/r5/HwiP_armv7r_exception_handlers_nortos.c).
 *         DFSR is already decoded into status/sd/rw by the DPL layer; the asm
 *         wrapper pre-adjusts the return address, so returning from here
 *         resumes execution at the instruction after the faulting read.
 */
void HwiP_user_data_abort_handler_c(DFSR dfsr, ADFSR adfsr, volatile uint32_t DFAR,
                                    volatile uint32_t LR, volatile uint32_t SPSR)
{
    (void) adfsr;
    (void) LR;
    (void) SPSR;

    gFaultInfo.address    = (uint32_t) DFAR;
    gFaultInfo.type       = dfsr.status;   /* DFSR STATUS (fault type) */
    gFaultInfo.cause      = dfsr.rw;       /* 0 = read, 1 = write      */
    gFaultInfo.slaveError = dfsr.sd;       /* 1 = SLVERR, 0 = DECERR   */

    CbaInvTxn_readErr(CSL_CBASS0_ERR_BASE, (CbassErr_Regs *) &gFaultInfo.err_main);

    gDataAbortInvoked = true;
}

/*
 * Application main
 */
/*
 * Run the CBA invalid-transaction test: trigger a deliberate invalid read,
 * then validate the captured fault info (address, fault type, access type, the
 * CBASS0 exception log, and that the abort fired at all). Emits the standard
 * pass/fail log markers and returns the aggregate result. Kept separate from
 * main() so main() stays the boilerplate init/deinit pattern shared by the
 * other examples.
 */
static int32_t CbaInvTxn_runTest(void)
{
    bool testPass = true;

    DebugP_log("\r\nCBA: invalid-transaction addressing-error test\r\n");
    DebugP_log("Triggering invalid read at 0x%08x ...\r\n", (uint32_t) CBA_INVALID_TXN_ADDR);

    /* Deliberate invalid transaction: no target in the memory map, so the
     * interconnect terminates it in the null slave and the R5F takes a
     * synchronous external data abort. */
    (void) CSL_REG32_RD(CBA_INVALID_TXN_ADDR);

    if (true == gDataAbortInvoked)
    {
        if (CBA_INVALID_TXN_ADDR == gFaultInfo.address)
        {
            DebugP_log("\r\nData abort exception was invoked on address 0x%08x\r\n",
                       gFaultInfo.address);
        }
        else
        {
            DebugP_log("\r\n[ERROR] Data abort on unexpected address 0x%08x\r\n",
                       gFaultInfo.address);
            testPass = false;
        }

        if (DFSR_STATUS_SYNC_EXT_ABORT == gFaultInfo.type)
        {
            DebugP_log("Fault type: Synchronous External Abort\r\n");
        }
        else
        {
            DebugP_log("[ERROR] Unexpected fault type 0x%02x (expected 0x08)\r\n",
                       gFaultInfo.type);
            testPass = false;
        }

        if (0U == gFaultInfo.cause)
        {
            DebugP_log("Access: read operation\r\n");
        }
        else
        {
            DebugP_log("[ERROR] Abort was not caused by a read operation\r\n");
            testPass = false;
        }

        if (0U != gFaultInfo.slaveError)
        {
            DebugP_log("Error type: AXI Slave error (SLVERR)\r\n");
        }
        else
        {
            DebugP_log("Error type: AXI Decode error (DECERR)\r\n");
        }

        if (false == CbaInvTxn_checkErrLog((const CbassErr_Regs *) &gFaultInfo.err_main))
        {
            testPass = false;
        }
    }
    else
    {
        DebugP_log("\r\n[ERROR] Data abort exception was not invoked\r\n");
        testPass = false;
    }

    if (true == testPass)
    {
        DebugP_log("\r\nAll tests have passed!\r\n");
    }
    else
    {
        DebugP_log("\r\nSome tests have failed!\r\n");
    }

    return (testPass) ? SystemP_SUCCESS : SystemP_FAILURE;
}

int main(void)
{
    int32_t status = SystemP_SUCCESS;

    System_init();
    Board_init();

    Drivers_open();
    status = Board_driversOpen();
    DebugP_assert(status == SystemP_SUCCESS);

    (void) CbaInvTxn_runTest();

    Board_driversClose();
    Drivers_close();

    Board_deinit();
    System_deinit();

    return 0;
}
