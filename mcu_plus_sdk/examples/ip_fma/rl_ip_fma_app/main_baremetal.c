/*
 * Copyright (c) 2026 Texas Instruments Incorporated
 *  All rights reserved.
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
 *  \brief RATE LIMIT static registers readback example code
 *
 */

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#include <stdint.h>
#include <kernel/dpl/DebugP.h>
#include <kernel/dpl/SystemP.h>
#include "ti_drivers_config.h"
#include "ti_board_config.h"
#include "ti_drivers_open_close.h"
#include "ti_board_open_close.h"
#include <ip_fma_rl.h>

/* ========================================================================== */
/*                           Macros & Typedefs                                */
/* ========================================================================== */

/**< Number of periodic readback iterations */
#define PERIODIC_CHECK_NUM      ((uint8_t)10U)
/**< Spin-loop count used between readback iterations */
#define DELAY_LOOPS             ((uint32_t)1000U)

/* ========================================================================== */
/*                            Global Variables                                */
/* ========================================================================== */

/* ========================================================================== */
/*                          Function Declarations                             */
/* ========================================================================== */

static void RlApp_PrintRegStatus(IpFma_Status status, char* registerName);
static void RlApp_PrintRegCompareStatus(IpFma_Status status, char* registerName);
static void RlApp_Delay(uint32_t loops);

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

/**
 *  \brief Main function.
 *
 *  This is an example of how to read rate limit static configuration registers.
 *
 *  \return  Status of the program, 0 - OK.
 */
int main(void)
{
    IpFma_RlRegs rlReadRegsExpected, rlReadRegsActual;
    IpFma_RlRegs rlWriteRegsExpected, rlWriteRegsActual;
    IpFma_Status rlReadRegsStatus, rlReadRegsCompareStatus;
    IpFma_Status rlWriteRegsStatus, rlWriteRegsCompareStatus;
    IpFma_Status rlTestStatus = IPFMA_OK;
    int32_t status = SystemP_SUCCESS;
    uint8_t i;

    System_init();
    Board_init();

    Drivers_open();
    status = Board_driversOpen();
    DebugP_assert(status == SystemP_SUCCESS);

    DebugP_log("Start periodic readback of Rate Limit static configuration registers");

    /**
     *  Rate limit registers are contained/grouped in \c IpFma_RlRegs structure.
     *  There are two identical register sets: one handles reads, the other handles writes.
     *  Each has a corresponding read API.
     */

    DebugP_log("\r\nLoading expected register values...");

    rlReadRegsStatus = IpFma_Rl_GetReadRegs(&rlReadRegsExpected);
    RlApp_PrintRegStatus(rlReadRegsStatus, "Read registers");

    rlWriteRegsStatus = IpFma_Rl_GetWriteRegs(&rlWriteRegsExpected);
    RlApp_PrintRegStatus(rlWriteRegsStatus, "Write registers");

    DebugP_log("\r\nRegister check starts...");

    for (i = 0U; i < PERIODIC_CHECK_NUM; i++)
    {
        RlApp_Delay(DELAY_LOOPS);

        rlReadRegsStatus = IpFma_Rl_GetReadRegs(&rlReadRegsActual);
        RlApp_PrintRegStatus(rlReadRegsStatus, "Read registers");
        rlReadRegsCompareStatus = IpFma_Rl_CompareRegs(&rlReadRegsExpected, &rlReadRegsActual);
        RlApp_PrintRegCompareStatus(rlReadRegsCompareStatus, "READ REGISTERS");

        rlWriteRegsStatus = IpFma_Rl_GetWriteRegs(&rlWriteRegsActual);
        RlApp_PrintRegStatus(rlWriteRegsStatus, "Write registers");
        rlWriteRegsCompareStatus = IpFma_Rl_CompareRegs(&rlWriteRegsExpected, &rlWriteRegsActual);
        RlApp_PrintRegCompareStatus(rlWriteRegsCompareStatus, "WRITE REGISTERS");

        if((IPFMA_OK != rlReadRegsCompareStatus) || (IPFMA_OK != rlWriteRegsCompareStatus))
        {
            rlTestStatus = IPFMA_E_MISMATCH;
        }
    }

    DebugP_log("\r\nCompletes!!!");

    if(IPFMA_OK == rlTestStatus)
    {
        DebugP_log("\r\nAll tests have passed.");
    }
    else
    {
        DebugP_log("\r\nTest failed.");
    }
    

    Board_driversClose();
    Drivers_close();

    Board_deinit();
    System_deinit();

    return 0;
}


/**
 *  \brief Simple utility function that prints whether the register read operation was successful or not.
 *
 *  This utility is intended for configuration/readback diagnostics. It emits a
 *  human-readable pass/fail message using \c DebugP_log.
 *
 *  \param registerName  [IN] Name of the register.
 *  \param regReadStatus [IN] Value that the register is expected contain.
 *
 *  \return None.
 */
static void RlApp_PrintRegStatus(IpFma_Status regReadStatus, char* registerName)
{
    if (IPFMA_OK == regReadStatus)
    {
        DebugP_log("\r\nSuccess! The registers %s have been read successfully.", registerName);
    }
    else
    {
        DebugP_log("\r\nError! The registers %s have not been read successfully.", registerName);
    }
}

/**
 *  \brief Simple utility function that prints whether the registers were equal or not based
 *         on the comparison results.
 *
 *  This utility is intended for configuration/readback diagnostics. It emits a
 *  human-readable pass/fail message using \c DebugP_log.
 *
 *  \param registerName     [IN] Name of the register.
 *  \param regCompareStatus [IN] Value that the register is expected contain.
 *
 *  \return None.
 */
static void RlApp_PrintRegCompareStatus(IpFma_Status regCompareStatus, char* registerName)
{
    if (IPFMA_OK == regCompareStatus)
    {
        DebugP_log("\r\nSuccess! The registers *%s* have not been modified. Values MATCH!", registerName);
    }
    else
    {
        DebugP_log("\r\nError! The registers *%s* have been modified. Values MISMATCH!", registerName);
    }
}

/**
 *  \brief Simple utility function that implements a software delay.
 *
 *  \param loops     [IN] Number of delay loops.
 *
 *  \return None.
 */
static void RlApp_Delay(uint32_t loops)
{
    while (loops--)
    {
        asm("   NOP");
    }
}