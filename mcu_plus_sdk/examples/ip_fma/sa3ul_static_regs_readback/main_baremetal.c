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
 *  \brief SA3UL static configuration registers periodic readback example code.
 *
 *         Captures a golden reference snapshot of the SA3UL static configuration
 *         registers, then re-reads and compares them against that snapshot on a
 *         periodic timer. This provides a diagnostic for inadvertent writes to,
 *         or disturbance of, these registers. The target register space is
 *         mapped as a strongly-ordered / non-bufferable (Device) region via the
 *         MPU so each access completes in order (see example.syscfg,
 *         CONFIG_MPU_REGISTER).
 *
 *         Runs on main-r5fss0-0: SA3UL (SA_UL) is a main-domain peripheral the
 *         main R5F can read. The PKA (EIP_29T2) sub-region is TIFS-only on
 *         j722s and is excluded from the readback in the SA3UL library.
 */

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#include <stdint.h>
#include <stdbool.h>
#include <kernel/dpl/DebugP.h>
#include <kernel/dpl/SystemP.h>
#include <kernel/dpl/ClockP.h>

#include "ti_drivers_config.h"
#include "ti_board_config.h"
#include "ti_drivers_open_close.h"
#include "ti_board_open_close.h"

#include "ip_fma_common.h"
#include "ip_fma_sa3ul.h"

/* ========================================================================== */
/*                           Macros & Typedefs                                */
/* ========================================================================== */

/* Periodic readback interval, in microseconds (3 s). */
#define SA3UL_PERIODIC_CHECK_PERIOD_US          (3U * 1000U * 1000U)

/* Number of periodic readback iterations to run before reporting a result. */
#define SA3UL_PERIODIC_CHECK_NUMBER_OF_RUNS     (5U)

/* ========================================================================== */
/*                            Global Variables                                */
/* ========================================================================== */

/* Number of successful periodic readback passes. */
static uint32_t gSa3ulRegsPeriodicCheckSuccessfulCount = 0U;

/* ========================================================================== */
/*                          Function Declarations                             */
/* ========================================================================== */

static void Sa3ulApp_StaticRegPeriodicReadback(const uintptr_t *goldenRefRegData);

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

/**
 * \brief Re-reads the SA3UL static registers and compares them against the
 *        golden reference snapshot captured at startup.
 *
 * \param goldenRefRegData  Register configuration snapshot to compare against.
 */
static void Sa3ulApp_StaticRegPeriodicReadback(const uintptr_t *goldenRefRegData)
{
    IpFma_Status status;

    status = IpFma_Sa3ul_VerifyStaticRegsCfg(goldenRefRegData);

    if (IPFMA_OK == status)
    {
        DebugP_log("\r\nSUCCESS: SA3UL static registers MATCH golden reference.");
        gSa3ulRegsPeriodicCheckSuccessfulCount++;
    }
    else if (IPFMA_E_MISMATCH == status)
    {
        DebugP_log("\r\nERROR: SA3UL static registers MISMATCH against golden reference!");
    }
    else
    {
        DebugP_log("\r\nERROR: Failed to read SA3UL static registers - invalid parameters!");
    }
}

/**
 *  \brief Main function.
 *
 *  This is an example of how to periodically read and compare SA3UL static
 *  configuration registers against a golden reference.
 *
 *  \return  0 on success.
 */
int main(void)
{
    IpFma_Status  status;
    uintptr_t     goldenRefRegData[IP_FMA_SA3UL_STATIC_REGDUMP_BUFFER_SIZE];

    System_init();
    Board_init();

    Drivers_open();
    DebugP_assert(Board_driversOpen() == SystemP_SUCCESS);

    DebugP_log("\r\nSA3UL static register periodic readback starts...");

    /* Capture the golden reference snapshot of the static config registers. */
    status = IpFma_Sa3ul_GetStaticRegsCfg(goldenRefRegData);
    DebugP_log("\r\nGolden snapshot captured (%u registers), status=%d.",
               (unsigned)IP_FMA_SA3UL_STATIC_REGDUMP_BUFFER_SIZE, (int)status);

    if (IPFMA_OK == status)
    {
        /* Re-read and compare the static registers against the golden snapshot,
         * pausing between passes. No hardware timer is needed: the diagnostic is
         * simply a repeated readback/compare over time. */
        for (uint32_t runCount = 0U; runCount < SA3UL_PERIODIC_CHECK_NUMBER_OF_RUNS; runCount++)
        {
            ClockP_usleep(SA3UL_PERIODIC_CHECK_PERIOD_US);
            Sa3ulApp_StaticRegPeriodicReadback(goldenRefRegData);
        }

        if (SA3UL_PERIODIC_CHECK_NUMBER_OF_RUNS == gSa3ulRegsPeriodicCheckSuccessfulCount)
        {
            DebugP_log("\r\nSUCCESS: All tests have passed!");
        }
        else
        {
            DebugP_log("\r\nSA3UL periodic readback pass rate: %u/%u",
                       gSa3ulRegsPeriodicCheckSuccessfulCount,
                       SA3UL_PERIODIC_CHECK_NUMBER_OF_RUNS);
            DebugP_log("\r\nSome tests have failed!");
        }
    }
    else
    {
        DebugP_log("\r\nERROR: SA3UL static registers were NOT read successfully!");
        DebugP_log("\r\nSome tests have failed!");
    }

    Board_driversClose();
    Drivers_close();

    Board_deinit();
    System_deinit();

    return 0;
}
