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
 *  \brief SA3UL dynamic configuration registers readback example code.
 *
 *         Reads the SA3UL dynamic configuration registers into a golden
 *         reference snapshot and then reads them back and compares, confirming
 *         proper operation of the memory-mapped control registers. The target
 *         register space is mapped as a strongly-ordered / non-bufferable
 *         (Device) region via the MPU so each write completes before the
 *         read-back is initiated (see example.syscfg, CONFIG_MPU_REGISTER).
 *
 *         Runs on main-r5fss0-0: SA3UL (SA_UL) is a main-domain peripheral the
 *         main R5F can read. The PKA (EIP_29T2) sub-region is TIFS-only on
 *         j722s and is excluded from the readback in the SA3UL library.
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

#include "ip_fma_common.h"
#include "ip_fma_sa3ul.h"

/* ========================================================================== */
/*                          Function Declarations                             */
/* ========================================================================== */

static void Sa3ulApp_DynamicRegReadback(void);

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

static void Sa3ulApp_DynamicRegReadback(void)
{
    IpFma_Status status = IPFMA_OK;

    uintptr_t goldenRefRegData[IP_FMA_SA3UL_DYNAMIC_REGDUMP_BUFFER_SIZE];
    status = IpFma_Sa3ul_GetDynamicRegsCfg(goldenRefRegData);

    if (IPFMA_OK == status)
    {
        status = IpFma_Sa3ul_VerifyDynamicRegsCfg(goldenRefRegData);

        if (IPFMA_OK == status)
        {
            DebugP_log("\r\nSA3UL registers read successfully.");
            DebugP_log("\r\nSUCCESS: All tests have passed!");
        }
        else
        {
            DebugP_log("\r\n ERROR: Mismatch detected!");
            DebugP_log("\r\n Some tests have failed!");
        }
    }
    else
    {
        DebugP_log("\r\n ERROR: SA3UL registers were NOT read successfully!");
        DebugP_log("\r\n Some tests have failed!");
    }
}

/**
 *  \brief Main function.
 *
 *  This is an example of how to read SA3UL dynamic configuration registers.
 *
 *  \return  0 on success.
 */
int main(void)
{
    int32_t status;

    System_init();
    Board_init();

    Drivers_open();
    status = Board_driversOpen();
    DebugP_assert(status == SystemP_SUCCESS);

    Sa3ulApp_DynamicRegReadback();

    Board_driversClose();
    Drivers_close();

    Board_deinit();
    System_deinit();

    return 0;
}
