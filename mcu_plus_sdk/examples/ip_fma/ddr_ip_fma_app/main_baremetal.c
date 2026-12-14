/*
 *  Copyright (c) Texas Instruments Incorporated 2026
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
 *  \file  main_baremetal.c
 *
 *  \brief DDR Periodic Register Readback safety mechanism for j722s.
 *
 *         Periodically reads the critical DDR static configuration registers
 *         (DDR32SS0 EMIF_SSCFG) and validates them against a golden snapshot
 *         captured at startup, reporting a match or mismatch each cycle. This
 *         is a read-only diagnostic: it does not modify any DDR configuration.
 *
 *         Bare-metal (nortos) application on wkup-r5fss0-0. j722s has a single
 *         DDR subsystem (DDR32SS0); SSCFG is at CSL_DDR32SS0_REGS_SS_CFG_SSCFG_BASE.
 */

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#include <stdio.h>
#include <drivers/hw_include/cslr_soc.h>
#include <kernel/dpl/DebugP.h>
#include <kernel/dpl/ClockP.h>
#include <kernel/dpl/SystemP.h>
#include "ti_drivers_config.h"
#include "ti_board_config.h"
#include "ti_drivers_open_close.h"
#include "ti_board_open_close.h"
#include <ip_fma_common.h>
#include <ip_fma_ddr.h>

/* ========================================================================== */
/*                           Macros & Typedefs                                */
/* ========================================================================== */

/* Base address of the DDR32SS0 SSCFG static-config register group */
#define DDR_SS_CFG_READ_BASE                (CSL_DDR32SS0_REGS_SS_CFG_SSCFG_BASE)

/* Number of periodic readback/compare cycles */
#define PERIODIC_CHECK_NUM                  (3U)

/* Delay between periodic readbacks, in milliseconds */
#define DELAY_MS                            (1000U)

/* ========================================================================== */
/*                            Global Variables                                */
/* ========================================================================== */

/* Golden snapshot of DDR static-config registers captured at the start of each test */
static IpFma_DdrSubsystemRegs gDdrGoldenRegs;

/* ========================================================================== */
/*                   DDR Periodic Register Readback                           */
/* ========================================================================== */

static IpFma_Status DdrApp_registerCheck(uint32_t checkNum, uint32_t injectFault)
{
    IpFma_DdrSubsystemRegs actual;
    IpFma_Status status;

    status = IpFma_Ddr_GetSubsystemRegs(DDR_SS_CFG_READ_BASE, &actual);

    if ((status == IPFMA_OK) && (injectFault == 1U))
    {
        /* Fault injection: corrupt the ECC_CTRL value in the readback copy only
         * (HW is not modified), so the comparison must report a MISMATCH. */
        actual.ecc_ctrl_reg = ~gDdrGoldenRegs.ecc_ctrl_reg;
    }

    if (status == IPFMA_OK)
    {
        status = IpFma_Ddr_CompareSubsystemRegs(&gDdrGoldenRegs, &actual);
    }

    if (status == IPFMA_OK)
    {
        DebugP_log("  Readback #%u: DDR static config registers MATCH\r\n", checkNum);
    }
    else if (status == IPFMA_E_MISMATCH)
    {
        DebugP_log("  Readback #%u: DDR static config registers MISMATCH detected\r\n", checkNum);
    }
    else
    {
        DebugP_log("  Readback #%u: readback error (status = %d)\r\n", checkNum, (int32_t)status);
    }

    return status;
}

/* ========================================================================== */
/*                   DDR Periodic Register Readback test                      */
/* ========================================================================== */

static int32_t DdrApp_TestPeriodicReadbackApp(uint32_t injectFault)
{
    IpFma_Status status;
    uint32_t mismatchCount = 0U;
    int32_t retVal = SystemP_FAILURE;

    if (1U == injectFault)
    {
        DebugP_log("\r\nDDR Periodic Register Readback with fault injection (expect MISMATCH)\r\n");
    }
    else
    {
        DebugP_log("\r\nDDR Periodic Register Readback without fault injection (expect MATCH)\r\n");
    }

    /* Capture the golden snapshot of the DDR static-config registers */
    status = IpFma_Ddr_GetSubsystemRegs(DDR_SS_CFG_READ_BASE, &gDdrGoldenRegs);
    if (status != IPFMA_OK)
    {
        DebugP_log("  Failed to capture golden snapshot (status = %d)\r\n", (int32_t)status);
    }
    else
    {
        DebugP_log("  Golden DDR static-config snapshot captured\r\n");

        /* Periodically re-read the static-config registers and compare vs golden */
        for (uint32_t i = 0U; i < PERIODIC_CHECK_NUM; i++)
        {
            status = DdrApp_registerCheck(i, injectFault);
            if (status != IPFMA_OK)
            {
                mismatchCount++;
            }
            ClockP_usleep(DELAY_MS * 1000U);
        }

        DebugP_log("  Test summary: %u checks, %u mismatches\r\n", PERIODIC_CHECK_NUM, mismatchCount);

        if ( ((1U == injectFault) && (mismatchCount > 0U)) || ((0U == injectFault) && (0U == mismatchCount)) )
        {
            retVal = SystemP_SUCCESS;
        }
    }

    return retVal;
}

/* ========================================================================== */
/*                                  main                                      */
/* ========================================================================== */

int main(void)
{
    int32_t status = SystemP_SUCCESS;

    System_init();
    Board_init();

    Drivers_open();
    status = Board_driversOpen();
    DebugP_assert(status == SystemP_SUCCESS);

    if ( (SystemP_SUCCESS == DdrApp_TestPeriodicReadbackApp(1U)) &&
         (SystemP_SUCCESS == DdrApp_TestPeriodicReadbackApp(0U)) )
    {
        DebugP_log("All tests have passed!\r\n");
    }
    else
    {
        DebugP_log("Some tests have failed\r\n");
    }

    Board_driversClose();
    Drivers_close();

    Board_deinit();
    System_deinit();

    return(0);
}
