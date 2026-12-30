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
 *  \brief Software test of the CBA (CBASS) endpoint firewall configuration.
 *         The firewall test of the endpoint reflects the safety-application
 *         firewall configuration of that endpoint: each used region is read
 *         back in full (control, permissions and start/end addresses) and
 *         verified against the declared expected values, while each region that
 *         is not used is read back only through its region enable register. The
 *         configuration is periodically read back and verified.
 */

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#include <stdint.h>
#include <kernel/dpl/DebugP.h>
#include <kernel/dpl/SystemP.h>
#include <kernel/dpl/ClockP.h>
#include <drivers/hw_include/cslr_soc.h>
#include <drivers/sciclient.h>

#include "ti_drivers_config.h"
#include "ti_board_config.h"
#include "ti_drivers_open_close.h"
#include "ti_board_open_close.h"

#include "ip_fma_cba.h"

/* ========================================================================== */
/*                           Macros & Typedefs                                */
/* ========================================================================== */

/* Number of readback/compare cycles to perform. */
#define CBA_PERIODIC_REGCHECK_NUM       (3U)

/* Delay between periodic readback/compare cycles, in milliseconds. Spacing the
 * checks apart lets the periodic monitor observe transient faults over time
 * (mirrors the clk_ip_fma_app monitoring cadence). */
#define CBA_PERIODIC_REGCHECK_DELAY_MS  (1000U)

/*
 * Endpoint firewall (FW) block under test and the number of firewall regions
 * checked for that endpoint. The firewall MMR aperture base CSL_CBASS0_FW_BASE
 * (0x45000000) selects firewall id 0, which on j722s is the DDR32SS0 SDRAM
 * firewall (CSL_STD_FW_DDR32SS0_SDRAM_FW0, 16 regions). Retarget by changing the
 * base address / firewall id and the declared configuration below.
 */
#define CBA_APP_CBASS_FW_BASE           (CSL_CBASS0_FW_BASE)
#define CBA_APP_CBASS_FW_NUM_REGIONS    (IPFMA_CBA_FW_NUM_REGIONS)

/* ========================================================================== */
/*                            Global Variables                                */
/* ========================================================================== */

/*
 * Declared safety-application firewall configuration for the endpoint under test.
 *
 * The firewall test reflects the safety-application firewall configuration of the
 * endpoint: each region the safety application uses is verified in full against
 * the expected values below, while every other region is checked through its
 * region enable (CONTROL) register only. This covers the case where the endpoint
 * carries other (QM) firewall configuration that is not part of the safety
 * application, pending the analysis that the QM endpoint cannot cause
 * interference.
 *
 * The values below are the real power-on configuration of j722s firewall id 0
 * (DDR32SS0 SDRAM firewall) as programmed by TIFS: region 0 is an enabled
 * background region (control 0x0000010a = enable[0xA] + background[bit 8]) that
 * grants full access (permissions 0x00c3ffff) over the whole 40-bit address
 * space (start 0x00_00000000, end 0xff_ffffffff); regions 1..15 are unused
 * (disabled). A safety integrator MUST replace this table with the firewall
 * configuration their safety application actually programs for this endpoint.
 */
static const IpFma_CbaFwEpRegs gCbaExpectedFwCfg =
{
    .numRegions = CBA_APP_CBASS_FW_NUM_REGIONS,
    .region =
    {
        /* Region 0: used by the safety application -> full configuration verified. */
        {
            .used = 1U,
            .regs =
            {
                .control         = 0x0000010AU,
                .permission      = { 0x00C3FFFFU, 0x00C3FFFFU, 0x00C3FFFFU },
                .start_address_l = 0x00000000U,
                .start_address_h = 0x00000000U,
                .end_address_l   = 0xFFFFFFFFU,
                .end_address_h   = 0x000000FFU,
            },
        },
        /* Region 1: not used by the safety application -> enable register only. */
        { .used = 0U, .regs = { .control = 0x00000000U } },
        /* Region 2: not used by the safety application -> enable register only. */
        { .used = 0U, .regs = { .control = 0x00000000U } },
        /* Region 3: not used by the safety application -> enable register only. */
        { .used = 0U, .regs = { .control = 0x00000000U } },
        /* Regions 4..15: not used -> implicitly { .used = 0, .regs.control = 0 }
         * (enable register only) via zero-initialization. */
    },
};

/* ========================================================================== */
/*                          Function Declarations                             */
/* ========================================================================== */

static IpFma_Status CbaFwApp_fwEndpointCheck(void);
static int32_t      CbaFwApp_setFwlCtrlRead(uint16_t msgType);

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

/*
 * Ask TIFS to allow/forbid reading the firewall control region. FW control
 * registers read-abort until ALLOW_FWL_CTRL_READ is issued from the configured
 * safety host (.safety_host in the board config; j722s: WKUP_0_R5_0).
 */
static int32_t CbaFwApp_setFwlCtrlRead(uint16_t msgType)
{
    int32_t status = SystemP_SUCCESS;
    struct tisci_header req  = {0};
    struct tisci_header resp = {0};

    const Sciclient_ReqPrm_t reqPrm =
    {
        msgType,
        TISCI_MSG_FLAG_AOP,
        (const uint8_t *) &req,
        (uint32_t) sizeof(req),
        SystemP_WAIT_FOREVER
    };
    Sciclient_RespPrm_t respPrm =
    {
        0U,
        (uint8_t *) &resp,
        (uint32_t) sizeof(resp)
    };

    status = Sciclient_service(&reqPrm, &respPrm);
    if ((SystemP_SUCCESS == status) &&
        (TISCI_MSG_FLAG_ACK == (respPrm.flags & TISCI_MSG_FLAG_ACK)))
    {
        status = SystemP_SUCCESS;
    }
    else
    {
        status = SystemP_FAILURE;
    }

    return status;
}

int main(void)
{
    int32_t status = SystemP_SUCCESS;
    IpFma_Status testStatus = IPFMA_OK;

    System_init();
    Board_init();

    Drivers_open();
    status = Board_driversOpen();
    DebugP_assert(status == SystemP_SUCCESS);

    DebugP_log("Application Init Done\r\n");

    testStatus = CbaFwApp_fwEndpointCheck();

    Board_driversClose();
    Drivers_close();

    Board_deinit();
    System_deinit();

    return (IPFMA_OK == testStatus) ? 0 : 1;
}

static IpFma_Status CbaFwApp_fwEndpointCheck(void)
{
    IpFma_Status status = IPFMA_OK;
    /* Aggregate result across all cycles. */
    IpFma_Status overallStatus = IPFMA_OK;

    uint32_t i = 0U;

    IpFma_CbaFwEpRegs cbaFwEpRegsActual;

    if (SystemP_SUCCESS != CbaFwApp_setFwlCtrlRead(TISCI_MSG_ALLOW_FWL_CTRL_READ))
    {
        DebugP_log("[ERROR] ALLOW_FWL_CTRL_READ was not granted by TIFS.\r\n"
                   "        This core is likely not the configured safety host\r\n"
                   "        (j722s default: WKUP_0_R5_0). The firewall control\r\n"
                   "        registers cannot be read; aborting.\r\n");

        overallStatus = IPFMA_E_IO;
    }
    else
    {
        DebugP_log("Firewall open successful\r\n");

        while (i < CBA_PERIODIC_REGCHECK_NUM)
        {
            DebugP_log("\r\n\r\n***************************************************\r\n");
            DebugP_log("Periodic Register Readback\r\n");
            DebugP_log("\r\n\r\nComparing expected-actual FW register values...\r\n");

            /*
             * Read the actual configuration (used regions in full, unused regions
             * through the enable register only) and verify it against the declared
             * safety configuration.
             */
            status = IpFma_Cba_GetFwEpRegs(CBA_APP_CBASS_FW_BASE,
                                        &gCbaExpectedFwCfg,
                                        &cbaFwEpRegsActual);
            if (IPFMA_OK == status)
            {
                status = IpFma_Cba_CompareFwEpRegs(&gCbaExpectedFwCfg, &cbaFwEpRegsActual);
            }

            DebugP_log((IPFMA_OK == status) ? ".. values MATCH!\r\n"
                                            : ".. values MISMATCH!\r\n");

            if (IPFMA_OK != status)
            {
                overallStatus = status;
            }

            i++;

            /* Space the checks apart so transient faults occurring over time can be
             * detected; skip the delay after the final cycle. */
            if (i < CBA_PERIODIC_REGCHECK_NUM)
            {
                ClockP_usleep(CBA_PERIODIC_REGCHECK_DELAY_MS * 1000U);
            }
        }

        if (IPFMA_OK == overallStatus)
        {
            DebugP_log("\r\n All tests have passed! \r\n");
        }
        else
        {
            DebugP_log("\r\n Some tests have failed. \r\n");
        }

        /*
         * Best-effort cleanup: re-close firewall control-read access that was
         * opened above. On j722s TIFS NAKs FORBID_FWL_CTRL_READ (only ALLOW is
         * honoured), so a failure here is expected and must NOT affect the test
         * result.
         */
        if (SystemP_SUCCESS == CbaFwApp_setFwlCtrlRead(TISCI_MSG_FORBID_FWL_CTRL_READ))
        {
            DebugP_log("Firewall close successful\r\n");
        }

        DebugP_log("\r\n Application DONE! \r\n");
    }

    return overallStatus;
}