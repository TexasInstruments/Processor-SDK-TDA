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
 *  \brief Periodic software readback of static CBA (CBASS) configuration
 *         registers. Captures a baseline at start-up, then re-reads and
 *         compares the FW, ISC and ERR register groups each cycle.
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

#include "ip_fma_common.h"
#include "ip_fma_cba.h"
#include "cba_fault_inject.h"

/* ========================================================================== */
/*                           Macros & Typedefs                                */
/* ========================================================================== */

/* Number of readback/compare cycles to perform. */
#define CBA_PERIODIC_REGCHECK_NUM       (3U)

/* Delay between periodic readback/compare cycles, in milliseconds. Spacing the
 * checks apart lets the periodic monitor observe faults over time. */
#define CBA_PERIODIC_REGCHECK_DELAY_MS  (1000U)

/* CBASS0 register-block base addresses (from cslr_soc_baseaddress.h). */
#define CBA_APP_CBASS_FW_BASE           (CSL_CBASS0_FW_BASE)
#define CBA_APP_CBASS_ISC_BASE          (CSL_CBASS0_ISC_BASE)
#define CBA_APP_CBASS_ERR_BASE          (CSL_CBASS0_ERR_BASE)
#define CBA_APP_CBASS_MAP_BASE          (CSL_CBASS0_QOS_BASE)

#define CBA_APP_SCICLIENT_TIMEOUT       (0xFFFFFFU)

/* ========================================================================== */
/*                          Function Declarations                             */
/* ========================================================================== */

static IpFma_Status CbaApp_periodicReadback(void);
static int32_t      CbaApp_setFwlCtrlRead(uint16_t msgType);

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

/*
 * Ask TIFS to allow/forbid reading the firewall control region. FW/ISC control
 * registers read-abort until ALLOW_FWL_CTRL_READ is issued from the configured
 * safety host (.safety_host in the board config; j722s: WKUP_0_R5_0).
 */
static int32_t CbaApp_setFwlCtrlRead(uint16_t msgType)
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
        CBA_APP_SCICLIENT_TIMEOUT
    };
    Sciclient_RespPrm_t respPrm =
    {
        0U,
        (uint8_t *) &resp,
        (uint32_t) sizeof(resp)
    };

    /* Header-only message: request/response are a bare tisci_header, so the
     * sole success indicator is the ACK flag in the response header (TISCI has
     * no in-payload status word). Reject form mirrors sciclient_rm.c. */
    status = Sciclient_service(&reqPrm, &respPrm);
    if ((SystemP_SUCCESS != status) ||
        ((respPrm.flags & TISCI_MSG_FLAG_ACK) != TISCI_MSG_FLAG_ACK))
    {
        status = SystemP_FAILURE;
    }
    else
    {
        status = SystemP_SUCCESS;
    }

    return status;
}

int main(void)
{
    int32_t status = SystemP_SUCCESS;

    System_init();
    Board_init();

    Drivers_open();
    status = Board_driversOpen();
    DebugP_assert(status == SystemP_SUCCESS);

    DebugP_log("Application Init Done\r\n");

    (void) CbaApp_periodicReadback();

    Board_driversClose();
    Drivers_close();

    Board_deinit();
    System_deinit();

    return 0;
}

static IpFma_Status CbaApp_periodicReadback(void)
{
    /* Counter of performed readback/compare cycles. */
    uint32_t i = 0U;

    /* Status for comparing expected-actual register values. */
    IpFma_Status grpStatus;
    IpFma_Status restoreStatus;
    IpFma_Status status = IPFMA_OK;
    /* Aggregate result across all groups/cycles; each group is checked
     * independently so one group's mismatch never suppresses the others. */
    IpFma_Status overallStatus = IPFMA_OK;
    /* Set once the injected fault is correctly detected by the ERR readback. */
    uint32_t     faultDetected = 0U;

    /* Baseline (expected) values, captured once at start-up. */
    IpFma_CbaErrRegs cbaErrRegs;
    IpFma_CbaFwRegs  cbaFwRegs;
    IpFma_CbaIscRegs cbaIscRegs;
    IpFma_CbaMapRegs cbaMapRegs;

    IpFma_CbaErrRegs cbaErrRegsActual;
    IpFma_CbaFwRegs  cbaFwRegsActual;
    IpFma_CbaIscRegs cbaIscRegsActual;
    IpFma_CbaMapRegs cbaMapRegsActual;

    if (SystemP_SUCCESS != CbaApp_setFwlCtrlRead(TISCI_MSG_ALLOW_FWL_CTRL_READ))
    {
        DebugP_log("[ERROR] ALLOW_FWL_CTRL_READ was not granted by TIFS.\r\n"
                   "        This core is likely not the configured safety host\r\n"
                   "        (j722s default: WKUP_0_R5_0). The firewall control\r\n"
                   "        registers (FW/ISC) cannot be read; aborting.\r\n");

        overallStatus = IPFMA_E_IO;
    }
    else
    {
        DebugP_log("Firewall open successful\r\n");

        /* Capture the baseline values used for later comparison. */
        status = IpFma_Cba_GetErrRegs(CBA_APP_CBASS_ERR_BASE, &cbaErrRegs);

        if (IPFMA_OK == status)
        {
            status = IpFma_Cba_GetFwRegs(CBA_APP_CBASS_FW_BASE, &cbaFwRegs);
        }
        if (IPFMA_OK == status)
        {
            status = IpFma_Cba_GetIscRegs(CBA_APP_CBASS_ISC_BASE, &cbaIscRegs);
        }
        if (IPFMA_OK == status)
        {
            status = IpFma_Cba_GetMapRegs(CBA_APP_CBASS_MAP_BASE, &cbaMapRegs);
        }

        /* The baseline becomes the trusted reference for every later comparison, so
        * verify these reads were not blocked by a firewall exception -- a blocked
        * read can return bogus data without faulting, which would otherwise be
        * latched as the golden values. Mirrors the per-cycle probe in the loop. */
        if (IPFMA_OK == status)
        {
            status = IpFma_Cba_CheckAccessError(CBA_APP_CBASS_ERR_BASE);
            if (IPFMA_OK != status)
            {
                DebugP_log("\r\n[ERROR] CBASS logged an access/firewall exception "
                        "during baseline capture; reference values are "
                        "untrustworthy, aborting.\r\n");
            }
        }

        if (IPFMA_OK == status)
        {
            while (i < CBA_PERIODIC_REGCHECK_NUM)
            {
                DebugP_log("\r\n\r\n***************************************************\r\n");
                DebugP_log("Periodic Register Readback\r\n");

                /* On the last cycle, inject a fault into a real R/W static register
                * (ERR DESTINATION_ID) so the ERR readback below flags a mismatch.
                * This exercises the diagnostic (CBA diagnostic testability). */
                if (i == (CBA_PERIODIC_REGCHECK_NUM - 1U))
                {
                    DebugP_log("\r\n---------------------------------------------------\r\n");
                    DebugP_log("CBASS Tests:\r\n");
                    if (IPFMA_OK != CbaApp_FaultInject())
                    {
                        /* The disturb did not take effect (target read-only or
                        * write-protected); the mismatch detection below cannot be
                        * exercised, so the test must not be reported as passing. */
                        DebugP_log("[ERROR] CBASS ERR DEST_ID fault injection had no "
                                "effect; diagnostic not exercised.\r\n");
                        overallStatus = IPFMA_E_IO;
                    }
                    else
                    {
                        DebugP_log("CBASS ERR DEST_ID fault injection ... Done.\r\n");
                    }
                    DebugP_log("---------------------------------------------------\r\n");
                }

                /* ERR register group */
                {
                    DebugP_log("\r\n\r\nComparing expected-actual ERROR register values...\r\n");
                    grpStatus = IpFma_Cba_GetErrRegs(CBA_APP_CBASS_ERR_BASE, &cbaErrRegsActual);
                    if (IPFMA_OK == grpStatus)
                    {
                        grpStatus = IpFma_Cba_CompareErrRegs(&cbaErrRegs, &cbaErrRegsActual);
                        DebugP_log((IPFMA_OK == grpStatus) ? ".. values MATCH!\r\n"
                                                        : ".. values MISMATCH!\r\n");
                    }
                    if (i == (CBA_PERIODIC_REGCHECK_NUM - 1U))
                    {
                        /* Last cycle: the injected fault must be detected here. A
                        * mismatch means the diagnostic works; a match (or read
                        * error) means it failed to catch the disturb. */
                        if (IPFMA_E_MISMATCH == grpStatus)
                        {
                            faultDetected = 1U;
                        }
                        else
                        {
                            overallStatus = (IPFMA_OK == grpStatus) ? IPFMA_E_MISMATCH
                                                                    : grpStatus;
                        }
                    }
                    else if (IPFMA_OK != grpStatus)
                    {
                        overallStatus = grpStatus;
                    }
                }

                /* FW register group */
                {
                    DebugP_log("\r\n\r\nComparing expected-actual FW register values...\r\n");
                    grpStatus = IpFma_Cba_GetFwRegs(CBA_APP_CBASS_FW_BASE, &cbaFwRegsActual);
                    if (IPFMA_OK == grpStatus)
                    {
                        grpStatus = IpFma_Cba_CompareFwRegs(&cbaFwRegs, &cbaFwRegsActual);
                        DebugP_log((IPFMA_OK == grpStatus) ? ".. values MATCH!\r\n"
                                                        : ".. values MISMATCH!\r\n");
                    }
                    if (IPFMA_OK != grpStatus)
                    {
                        overallStatus = grpStatus;
                    }
                }

                /* ISC register group */
                {
                    DebugP_log("\r\n\r\nComparing expected-actual ISC register values...\r\n");
                    grpStatus = IpFma_Cba_GetIscRegs(CBA_APP_CBASS_ISC_BASE, &cbaIscRegsActual);
                    if (IPFMA_OK == grpStatus)
                    {
                        grpStatus = IpFma_Cba_CompareIscRegs(&cbaIscRegs, &cbaIscRegsActual);
                        DebugP_log((IPFMA_OK == grpStatus) ? ".. values MATCH!\r\n"
                                                        : ".. values MISMATCH!\r\n");
                    }
                    if (IPFMA_OK != grpStatus)
                    {
                        overallStatus = grpStatus;
                    }
                }

                /* QoS/MAP register group */
                {
                    DebugP_log("\r\n\r\nComparing expected-actual QoS/MAP register values...\r\n");
                    grpStatus = IpFma_Cba_GetMapRegs(CBA_APP_CBASS_MAP_BASE, &cbaMapRegsActual);
                    if (IPFMA_OK == grpStatus)
                    {
                        grpStatus = IpFma_Cba_CompareMapRegs(&cbaMapRegs, &cbaMapRegsActual);
                        DebugP_log((IPFMA_OK == grpStatus) ? ".. values MATCH!\r\n"
                                                        : ".. values MISMATCH!\r\n");
                    }
                    if (IPFMA_OK != grpStatus)
                    {
                        overallStatus = grpStatus;
                    }
                }

                /* CBASS access-error probe: if any readback above was blocked by
                * the firewall, the CBASS ERR aggregator latches an exception. This
                * is an independent diagnostic from the value compares above, so it
                * is reported and failed on its own and must not overwrite the
                * value-mismatch verdict (faultDetected): whether the injected fault
                * was seen is a separate fact, already logged per-group. The run is
                * failed via overallStatus; the final pass gate requires overallStatus
                * == OK, so an access error alone is sufficient to report failure. */
                grpStatus = IpFma_Cba_CheckAccessError(CBA_APP_CBASS_ERR_BASE);
                if (IPFMA_OK != grpStatus)
                {
                    DebugP_log("\r\n[ERROR] CBASS logged an access/firewall "
                            "exception during readback.\r\n");
                    /* Last cycle: if a value mismatch was also recorded, a blocked
                    * read can return bogus data, so the mismatch cannot be reliably
                    * attributed to the injected fault. Surface that ambiguity in the
                    * log rather than silently collapsing the two diagnostics. */
                    if ((i == (CBA_PERIODIC_REGCHECK_NUM - 1U)) && (0U != faultDetected))
                    {
                        DebugP_log("[WARN] An ERR value mismatch was also recorded this "
                                "cycle; with an access exception present it cannot be "
                                "reliably attributed to the injected fault.\r\n");
                    }
                    overallStatus = grpStatus;
                }

                i++;

                /* Space the periodic checks apart. The real inter-cycle interval
                * must be chosen by the safety integrator to satisfy their FDTI;
                * this delay is illustrative only. Skip it after the final cycle. */
                if (i < CBA_PERIODIC_REGCHECK_NUM)
                {
                    ClockP_usleep(CBA_PERIODIC_REGCHECK_DELAY_MS * 1000U);
                }
            }

            /* Undo the fault injection, leaving the register as it was captured. */
            restoreStatus = CbaApp_FaultRestore();
            if (IPFMA_OK != restoreStatus)
            {
                DebugP_log("[ERROR] CBASS ERR DEST_ID restore failed; register "
                        "left disturbed.\r\n");
                overallStatus = restoreStatus;
            }
        }
        else
        {
            /* Baseline capture failed; nothing could be compared. */
            overallStatus = status;
        }

        /*
        * Detection vs reaction: the scope of this safety mechanism is detecting a
        * static-configuration mismatch (readback + compare), tracked here in
        * overallStatus. The reaction to a detected mismatch -- reset, safe-state
        * transition, or reporting to the system safety manager -- is system
        * specific and is the safety integrator's responsibility; a production
        * integration would trigger it here based on overallStatus. This example
        * only surfaces the aggregated result below.
        */

        /* Pass requires no unexpected failures AND that the injected fault was
        * actually caught by the ERR readback on the last cycle. */
        if ((IPFMA_OK == overallStatus) && (0U != faultDetected))
        {
            DebugP_log("\r\n All tests have passed! \r\n");
        }
        else
        {
            DebugP_log("\r\n Some tests have failed. \r\n");
        }

        /* Restore the default: forbid non-safety hosts from reading fwl control. */
        if (SystemP_SUCCESS == CbaApp_setFwlCtrlRead(TISCI_MSG_FORBID_FWL_CTRL_READ))
        {
            DebugP_log("Firewall close successful\r\n");
        }

        DebugP_log("\r\n Application DONE! \r\n");
    }

    return overallStatus;
}