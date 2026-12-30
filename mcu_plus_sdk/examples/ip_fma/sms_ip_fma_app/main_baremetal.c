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
 *  \file     main_baremetal.c
 *
 *  \brief    SMS (Security Management Subsystem) safety-mechanism example.
 *            SmsApp_safetyChecks() runs, in this order:
 *              - SmsApp_firewallReadback(): capture the firewall configuration
 *                as a Golden Reference and compare the live configuration
 *                against it once per FTTI.
 *              - SmsApp_tifsVersionCheck(): request the TIFS firmware version
 *                once per FTTI and check the result, to confirm the TIFS core
 *                is intact.
 *              - SmsApp_writtenConfigReadback(): capture the SMS DMTIMER0..3,
 *                WDT RTI, RTI MMR and PWR MMR configuration as a Golden
 *                Reference and read it back once.
 *              - SmsApp_mmrListReadback(): read back the SMS registers once
 *                per FTTI and compare them against that Golden Reference.
 *
 *            None of the checks modify any hardware state; they only read the
 *            configuration back and compare it.
 */

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#include <stdint.h>
#include <drivers/hw_include/j722s/cslr_soc_baseaddress.h>
#include <kernel/dpl/DebugP.h>
#include <kernel/dpl/SystemP.h>
#include <kernel/dpl/ClockP.h>
#include <drivers/device_manager/sciclient.h>
#include "ti_drivers_config.h"
#include "ti_board_config.h"
#include "ti_drivers_open_close.h"
#include "ti_board_open_close.h"
#include <ip_fma_sms.h>
#include <safety_checkers_common.h>
#include <safety_checkers_tifs.h>
/* Defines the firewall Golden Reference array gSafetyCheckers_TifsFwlConfig[]
 * and (via safety_checkers_soc.h) TIFS_CHECKER_FWL_MAX_NUM for j722s. Included
 * in exactly this one translation unit as it defines the array. */
#include <tifs_checkers_fwl_config.h>

/* ========================================================================== */
/*                                Macros                                      */
/* ========================================================================== */

#define APP_SMS_STR             "SMS IP FMA Example" /**< Prefix of the overall result log line */
#define SMS_CHECK_ITERATIONS    ((uint32_t)5U)       /**< Number of periodic (per-FTTI) check iterations */
#define SMS_DELAY_MS            ((uint32_t)1000U)    /**< Delay in milliseconds between periodic iterations */
#define SMS_DMTIMER_CNT         ((uint8_t)4U)        /**< Number of SMS DMTIMER instances */

#ifndef SMS_REG_READBACK_ENABLE
#define SMS_REG_READBACK_ENABLE (0U)                 /**< SMS register readback require read access for the firewalls to be enabled by TIFS */
#endif

/* ========================================================================== */
/*                            Global Variables                                */
/* ========================================================================== */

/** Firewall Golden Reference. gSafetyCheckers_TifsFwlConfig[] and
 *  TIFS_CHECKER_FWL_MAX_NUM come from the TIFS safety checker library. */
static SafetyCheckers_TifsFwlConfig *gpSmsFwlConfig    = gSafetyCheckers_TifsFwlConfig;
static const uint32_t                gSmsFwlConfigSize = TIFS_CHECKER_FWL_MAX_NUM;

#if (SMS_REG_READBACK_ENABLE == 1U)
/** Base addresses of the SMS DMTIMER instances */
static const uintptr_t SMS_DMTIMER_BASE[SMS_DMTIMER_CNT] = {
    CSL_SMS0_DMTIMER0_BASE,
    CSL_SMS0_DMTIMER1_BASE,
    CSL_SMS0_DMTIMER2_BASE,
    CSL_SMS0_DMTIMER3_BASE
};
/** Names of the SMS DMTIMER instances, as printed in the log */
static const char *SMS_DMTIMER_NAME[SMS_DMTIMER_CNT] = {
    "DMTIMER0", "DMTIMER1", "DMTIMER2", "DMTIMER3"
};

static IpFma_SmsDmtimerRegs gSmsDmtimerGolden[SMS_DMTIMER_CNT]; /**< DMTIMER0..3 Golden Reference */
static IpFma_SmsRtiRegs     gSmsRtiGolden;                      /**< WDT RTI Golden Reference */
static IpFma_SmsRtiMmrRegs  gSmsRtiMmrGolden;                   /**< RTI MMR Golden Reference */
static IpFma_SmsPwrMmrRegs  gSmsPwrMmrGolden;                   /**< PWR MMR Golden Reference */
static uint32_t             gSmsGoldenCaptured = 0U;            /**< 1U once the SMS register Golden Reference is captured */
#endif

/* ========================================================================== */
/*                          Function Declarations                             */
/* ========================================================================== */

static int32_t SmsApp_safetyChecks(void);
static int32_t SmsApp_firewallReadback(void);
static int32_t SmsApp_tifsVersionCheck(void);
#if (SMS_REG_READBACK_ENABLE == 1U)
static int32_t SmsApp_writtenConfigReadback(void);
static int32_t SmsApp_mmrListReadback(void);
static IpFma_Status SmsApp_mmrCapture(IpFma_SmsDmtimerRegs dmtimer[SMS_DMTIMER_CNT],
                                      IpFma_SmsRtiRegs *rti,
                                      IpFma_SmsRtiMmrRegs *rtiMmr,
                                      IpFma_SmsPwrMmrRegs *pwrMmr);
static IpFma_Status SmsApp_mmrVerifyReport(const IpFma_SmsDmtimerRegs dmtimer[SMS_DMTIMER_CNT],
                                           const IpFma_SmsRtiRegs *rti,
                                           const IpFma_SmsRtiMmrRegs *rtiMmr,
                                           const IpFma_SmsPwrMmrRegs *pwrMmr,
                                           uint32_t printGetLine);
#endif
static void    SmsApp_delay(uint32_t wait_in_ms);

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

int main(void)
{
    int32_t status = SystemP_SUCCESS;

    System_init();
    Board_init();

    Drivers_open();
    status = Board_driversOpen();
    DebugP_assert(status == SystemP_SUCCESS);

    status = SmsApp_safetyChecks();

    Board_driversClose();
    Drivers_close();

    Board_deinit();
    System_deinit();

    return status;
}

/* -------------------------------------------------------------------------- */
/* Top-level SMS safety-mechanism test                                        */
/* -------------------------------------------------------------------------- */
static int32_t SmsApp_safetyChecks(void)
{
    int32_t result = SystemP_SUCCESS;

    if (SystemP_SUCCESS != SmsApp_firewallReadback())
    {
        result = SystemP_FAILURE;
    }
    if (SystemP_SUCCESS != SmsApp_tifsVersionCheck())
    {
        result = SystemP_FAILURE;
    }
#if (SMS_REG_READBACK_ENABLE == 1U)
    if (SystemP_SUCCESS != SmsApp_writtenConfigReadback())
    {
        result = SystemP_FAILURE;
    }
    if (SystemP_SUCCESS != SmsApp_mmrListReadback())
    {
        result = SystemP_FAILURE;
    }
#else
    DebugP_log("\r\n\r\n\r\n ------------READBACK TESTS------------");
    DebugP_log("\r\n Readback tests are ignored: SMS_REG_READBACK_ENABLE is 0.");
    DebugP_log("\r\n\r\n\r\n ------------PERIODIC READBACK TESTS------------");
    DebugP_log("\r\n Periodic readback tests are ignored: SMS_REG_READBACK_ENABLE is 0.");
#endif

    if (SystemP_SUCCESS == result)
    {
        DebugP_log("\r\n" APP_SMS_STR ": All tests have passed!\r\n");
    }
    else
    {
        DebugP_log("\r\n" APP_SMS_STR ": Tests failed !!\r\n");
    }

    return result;
}

/* -------------------------------------------------------------------------- */
/* Periodic readback of the firewall configuration                            */
/* -------------------------------------------------------------------------- */
static int32_t SmsApp_firewallReadback(void)
{
    int32_t  sc;
    uint32_t i, firewallSuccess = 0U;

    DebugP_log("\r\n\r\n\r\n ------------FIREWALL READBACK TESTS------------");

    /* Ask TIFS to allow reading the firewall control registers. */
    sc = SafetyCheckers_tifsReqFwlOpen();
    if (SAFETY_CHECKERS_SOK != sc)
    {
        DebugP_log("\r\n ERROR: Firewall open was not successful.");
        return SystemP_FAILURE;
    }

    /* Capture the firewall configuration as the Golden Reference. This is a
     * runtime snapshot of the live firewall registers, read back by TIFS into
     * the predefined gSafetyCheckers_TifsFwlConfig[] firewall-ID list. The
     * per-FTTI SafetyCheckers_tifsVerifyFwlCfg() calls below detect any change
     * against this snapshot (the diagnostic's purpose); a SAFETY_CHECKERS_SOK
     * return means TIFS reported the live values, so no extra content check of
     * the snapshot is needed. Validating that the initial configuration is
     * itself correct is the responsibility of secure boot / TIFS, not this
     * readback. */
    sc = SafetyCheckers_tifsGetFwlCfg(gpSmsFwlConfig, gSmsFwlConfigSize);
    if (SAFETY_CHECKERS_SOK != sc)
    {
        DebugP_log("\r\n ERROR: Get firewall configuration was not successful.");
        (void)SafetyCheckers_tifsReqFwlClose();
        return SystemP_FAILURE;
    }

    /* Periodically verify the firewall configuration vs the Golden Reference. */
    for (i = 0U; i < SMS_CHECK_ITERATIONS; i++)
    {
        sc = SafetyCheckers_tifsVerifyFwlCfg(gpSmsFwlConfig, gSmsFwlConfigSize);
        if (SAFETY_CHECKERS_SOK == sc)
        {
            DebugP_log("\r\nSuccess! The registers *FIREWALL* have not been modified(they match the golden reference).");
            firewallSuccess++;
        }
        else
        {
            DebugP_log("\r\nError! The registers *FIREWALL* have been modified(they do not match the golden reference).");
        }
        SmsApp_delay(SMS_DELAY_MS);
    }

    /* Close firewall access. On j722s TIFS NAKs the firewall close request, so
     * a failure here is expected and not treated as fatal. */
    (void)SafetyCheckers_tifsReqFwlClose();

    if (SMS_CHECK_ITERATIONS == firewallSuccess)
    {
        DebugP_log("\r\n Firewall readback tests have passed.");
        return SystemP_SUCCESS;
    }

    DebugP_log("\r\n Some firewall readback tests have failed.");
    return SystemP_FAILURE;
}

/* -------------------------------------------------------------------------- */
/* TIFS firmware version check                                                */
/* -------------------------------------------------------------------------- */
static int32_t SmsApp_tifsVersionCheck(void)
{
    int32_t                       status = SystemP_SUCCESS;
    uint32_t                      i;
    struct tisci_msg_version_req  request = {0};
    struct tisci_msg_version_resp response;
    const Sciclient_ReqPrm_t      reqPrm =
    {
        TISCI_MSG_VERSION,
        TISCI_MSG_FLAG_AOP,
        (const uint8_t *)&request,
        (uint32_t)sizeof(request),
        SystemP_WAIT_FOREVER
    };
    Sciclient_RespPrm_t           respPrm =
    {
        0U,
        (uint8_t *)&response,
        (uint32_t)sizeof(response)
    };

    DebugP_log("\r\n\r\n\r\n ------------TIFS FIRMWARE VERSION PERIODIC CHECK------------\r\n");
    DebugP_log("\r\n\r\n--------- Test TIFS firmware version ---------\r\n\r\n");

    for (i = 0U; i < SMS_CHECK_ITERATIONS; i++)
    {
        respPrm.flags = 0U;

        if ((SystemP_SUCCESS == Sciclient_service(&reqPrm, &respPrm)) &&
            (TISCI_MSG_FLAG_ACK == respPrm.flags))
        {
            DebugP_log("DMSC Firmware Version %s\r\n", (char *)response.str);
            DebugP_log("Firmware revision 0x%x\r\n", response.version);
        }
        else
        {
            DebugP_log("DMSC Firmware Get Version failed!\r\n");
            status = SystemP_FAILURE;
        }
    }

    if (SystemP_SUCCESS == status)
    {
        DebugP_log("\r\nTIFS firmware version check PASSED!\r\n");
    }
    else
    {
        DebugP_log("\r\nTIFS firmware version check FAILED!\r\n");
    }

    return status;
}

#if (SMS_REG_READBACK_ENABLE == 1U)
/* -------------------------------------------------------------------------- */
/* Software readback of the written configuration                             */
/* -------------------------------------------------------------------------- */
static int32_t SmsApp_writtenConfigReadback(void)
{
    IpFma_Status status;

    DebugP_log("\r\n\r\n\r\n ------------READBACK TESTS------------");

    gSmsGoldenCaptured = 0U;
    status = SmsApp_mmrCapture(gSmsDmtimerGolden, &gSmsRtiGolden, &gSmsRtiMmrGolden,
                               &gSmsPwrMmrGolden);
    if (IPFMA_OK != status)
    {
        DebugP_log("\r\n ERROR: Reading the initial register values failed.");
        return SystemP_FAILURE;
    }
    gSmsGoldenCaptured = 1U;

    status = SmsApp_mmrVerifyReport(gSmsDmtimerGolden, &gSmsRtiGolden, &gSmsRtiMmrGolden,
                                    &gSmsPwrMmrGolden, 1U);
    if (IPFMA_OK == status)
    {
        DebugP_log("\r\n Register readback is successful.");
        return SystemP_SUCCESS;
    }

    DebugP_log("\r\n ERROR: Register readback is not successful.");
    return SystemP_FAILURE;
}

/* -------------------------------------------------------------------------- */
/* Periodic readback of the SMS registers                                     */
/* -------------------------------------------------------------------------- */
static int32_t SmsApp_mmrListReadback(void)
{
    IpFma_Status status;
    IpFma_Status overallStatus = IPFMA_OK;
    uint32_t     i;

    DebugP_log("\r\n\r\n\r\n ------------PERIODIC READBACK TESTS------------");

    if (0U == gSmsGoldenCaptured)
    {
        DebugP_log("\r\n ERROR: No golden reference captured, periodic readback skipped.");
        return SystemP_FAILURE;
    }

    for (i = 0U; i < SMS_CHECK_ITERATIONS; i++)
    {
        status = SmsApp_mmrVerifyReport(gSmsDmtimerGolden, &gSmsRtiGolden, &gSmsRtiMmrGolden,
                                        &gSmsPwrMmrGolden, 0U);
        if (IPFMA_OK == status)
        {
            DebugP_log("\r\n Periodic readback successful.");
        }
        else
        {
            overallStatus = status;
        }
        SmsApp_delay(SMS_DELAY_MS);
    }

    if (IPFMA_OK == overallStatus)
    {
        DebugP_log("\r\n Periodic readback tests have passed.");
        return SystemP_SUCCESS;
    }

    DebugP_log("\r\n Some periodic readback tests have failed.");
    return SystemP_FAILURE;
}

/* -------------------------------------------------------------------------- */
/* SMS register Golden Reference capture                                      */
/* -------------------------------------------------------------------------- */
static IpFma_Status SmsApp_mmrCapture(IpFma_SmsDmtimerRegs dmtimer[SMS_DMTIMER_CNT],
                                      IpFma_SmsRtiRegs *rti,
                                      IpFma_SmsRtiMmrRegs *rtiMmr,
                                      IpFma_SmsPwrMmrRegs *pwrMmr)
{
    IpFma_Status status = IPFMA_OK;
    uint8_t i;

    for (i = 0U; i < SMS_DMTIMER_CNT; i++)
    {
        status = IpFma_Sms_GetDmtimerRegs(SMS_DMTIMER_BASE[i], &dmtimer[i]);
        if (IPFMA_OK != status)
        {
            DebugP_log("\r\n ERROR: reading initial %s registers.", SMS_DMTIMER_NAME[i]);
            return status;
        }
    }

    status = IpFma_Sms_GetRtiRegs(CSL_SMS0_WDT_RTI_BASE, rti);
    if (IPFMA_OK != status)
    {
        DebugP_log("\r\n ERROR: reading initial TIFS WDT RTI registers.");
        return status;
    }

    status = IpFma_Sms_GetRtiMmrRegs(CSL_SMS0_RTI_BASE, rtiMmr);
    if (IPFMA_OK != status)
    {
        DebugP_log("\r\n ERROR: reading initial TIFS RTI MMR registers.");
        return status;
    }

    status = IpFma_Sms_GetPwrMmrRegs(CSL_SMS0_PWR_BASE, pwrMmr);
    if (IPFMA_OK != status)
    {
        DebugP_log("\r\n ERROR: reading initial TIFS PWR MMR registers.");
        return status;
    }

    return status;
}

/* -------------------------------------------------------------------------- */
/* SMS register readback and compare                                          */
/* -------------------------------------------------------------------------- */
static IpFma_Status SmsApp_mmrVerifyReport(const IpFma_SmsDmtimerRegs dmtimer[SMS_DMTIMER_CNT],
                                           const IpFma_SmsRtiRegs *rti,
                                           const IpFma_SmsRtiMmrRegs *rtiMmr,
                                           const IpFma_SmsPwrMmrRegs *pwrMmr,
                                           uint32_t printGetLine)
{
    IpFma_SmsDmtimerRegs dmtimerActual;
    IpFma_SmsRtiRegs     rtiActual;
    IpFma_SmsRtiMmrRegs  rtiMmrActual;
    IpFma_SmsPwrMmrRegs  pwrMmrActual;
    IpFma_Status         status;
    IpFma_Status         overallStatus = IPFMA_OK;
    uint8_t              i;

    for (i = 0U; i < SMS_DMTIMER_CNT; i++)
    {
        if (0U != printGetLine)
        {
            DebugP_log("\r\n\r\n Get TIFS %s configuration.", SMS_DMTIMER_NAME[i]);
        }
        status = IpFma_Sms_GetDmtimerRegs(SMS_DMTIMER_BASE[i], &dmtimerActual);
        if (IPFMA_OK == status)
        {
            status = IpFma_Sms_CompareDmtimerRegs(&dmtimer[i], &dmtimerActual);
            DebugP_log("\r\n The registers *%s* %s", SMS_DMTIMER_NAME[i],
                    (IPFMA_OK == status)
                        ? "have not been modified(they match the golden reference)."
                        : "have been modified(they do not match the golden reference).");
        }
        else
        {
            DebugP_log("\r\n ERROR: reading %s registers.", SMS_DMTIMER_NAME[i]);
        }
        if (IPFMA_OK != status)
        {
            overallStatus = status;
        }
    }

    if (0U != printGetLine)
    {
        DebugP_log("\r\n\r\n Get TIFS WDT RTI configuration.");
    }
    status = IpFma_Sms_GetRtiRegs(CSL_SMS0_WDT_RTI_BASE, &rtiActual);
    if (IPFMA_OK == status)
    {
        status = IpFma_Sms_CompareRtiRegs(rti, &rtiActual);
        DebugP_log("\r\n The registers *TIFS WDT RTI* %s",
                (IPFMA_OK == status)
                    ? "have not been modified(they match the golden reference)."
                    : "have been modified(they do not match the golden reference).");
    }
    else
    {
        DebugP_log("\r\n ERROR: reading TIFS WDT RTI registers.");
    }
    if (IPFMA_OK != status)
    {
        overallStatus = status;
    }

    if (0U != printGetLine)
    {
        DebugP_log("\r\n\r\n Get TIFS RTI MMR configuration.");
    }
    status = IpFma_Sms_GetRtiMmrRegs(CSL_SMS0_RTI_BASE, &rtiMmrActual);
    if (IPFMA_OK == status)
    {
        status = IpFma_Sms_CompareRtiMmrRegs(rtiMmr, &rtiMmrActual);
        DebugP_log("\r\n The registers *TIFS RTI MMR* %s",
                (IPFMA_OK == status)
                    ? "have not been modified(they match the golden reference)."
                    : "have been modified(they do not match the golden reference).");
    }
    else
    {
        DebugP_log("\r\n ERROR: reading TIFS RTI MMR registers.");
    }
    if (IPFMA_OK != status)
    {
        overallStatus = status;
    }

    if (0U != printGetLine)
    {
        DebugP_log("\r\n\r\n Get TIFS PWR MMR configuration.");
    }
    status = IpFma_Sms_GetPwrMmrRegs(CSL_SMS0_PWR_BASE, &pwrMmrActual);
    if (IPFMA_OK == status)
    {
        status = IpFma_Sms_ComparePwrMmrRegs(pwrMmr, &pwrMmrActual);
        DebugP_log("\r\n The registers *TIFS PWR MMR* %s",
                (IPFMA_OK == status)
                    ? "have not been modified(they match the golden reference)."
                    : "have been modified(they do not match the golden reference).");
    }
    else
    {
        DebugP_log("\r\n ERROR: reading TIFS PWR MMR registers.");
    }
    if (IPFMA_OK != status)
    {
        overallStatus = status;
    }

    return overallStatus;
}
#endif

/* -------------------------------------------------------------------------- */
/* Helper                                                                      */
/* -------------------------------------------------------------------------- */
static void SmsApp_delay(uint32_t wait_in_ms)
{
    ClockP_usleep(wait_in_ms * 1000U);
}

/********************************* End of file ******************************/
