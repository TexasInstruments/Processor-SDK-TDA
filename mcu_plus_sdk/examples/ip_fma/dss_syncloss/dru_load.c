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

/*
 * DRU load generator for the "DSS Hardware Underflow leading to SYNCLOST"
 * IP FMA test on J722S_evm. Runs on both C7x cores (c75ss0-0 / c75ss1-0),
 * each using its local C7x DRU (C7X_DRU_0 / C7X_DRU_1).
 *
 * Purpose: generate heavy DDR traffic while dss_app (running on ARM MAIN
 * R5F) is displaying, so that DSS read requests wait behind DRU traffic,
 * leading to DSS FIFOs underflow and the Video Port reporting SYNCLOST.
 *
 * Flow:
 *  1. Open DRU_NUM_CH channels in Direct TR mode and register one HwiP per
 *     channel.DRU completion events are routed through the C7x-local CLEC.
 *  2. Do one 1MB copy on channel0 and verify the data (sanity check of the
 *     TR and the channel setup).
 *  3. Start continuous load: every channel gets the same 1MB TR and the
 *     completion callback immediately resubmits it, so each channel always
 *     has one TR in flight. All channels share the same source/destination
 *     buffers - data content does not matter, only DDR traffic does.
 *  4. After DRU_LOAD_RUN_TIME_SEC seconds,load is stopped and the channels
 *     are closed.
 */

#include <string.h>
#include <kernel/dpl/CacheP.h>
#include <kernel/dpl/DebugP.h>
#include <kernel/dpl/ClockP.h>
#include <kernel/dpl/HwiP.h>
#include <kernel/dpl/SemaphoreP.h>
#include <drivers/udma.h>
#include <drivers/hw_include/dru/v2/csl_dru.h>
#include "ti_drivers_config.h"
#include "ti_drivers_open_close.h"

/* Number of bytes per DRU transfer (one TR) */
#define DRU_LOAD_NUM_BYTES             (1024U * 1024U)
/* icnt0 is 16-bit: 1MB = 32768 B x 32 */
#define DRU_LOAD_ICNT0                 (32768U)
/* Load duration in seconds. Must be longer than the DSS test (~200 s)
 * so that the load is present during the whole display test */
#define DRU_LOAD_RUN_TIME_SEC          (300U)
/* Number of DRU channels used as load generators (MAX 28 per C7x) */
#define DRU_NUM_CH                      (2U)
/* DRU local event start for J722S (DRU_LOCAL_EVENT_START_DEFAULT) */
#define DRU_LOCAL_EVENT_START           (128U)

/* Application Buffers */
uint8_t gDruTestSrcBuf[UDMA_ALIGN_SIZE(DRU_LOAD_NUM_BYTES)]__attribute__((aligned(UDMA_CACHELINE_ALIGNMENT)));
uint8_t gDruTestDestBuf[UDMA_ALIGN_SIZE(DRU_LOAD_NUM_BYTES)]__attribute__((aligned(UDMA_CACHELINE_ALIGNMENT)));

/* Semaphore to indicate transfer completion */
static SemaphoreP_Object gDruTestDoneSem;

/* HwiP object for DRU completion, one per channel */
static HwiP_Object gDruTestHwiObj[DRU_NUM_CH];

/* Channel objects */
static Udma_ChObject gDruDruChObj[DRU_NUM_CH];

/* TR (shared by all channels) and handles used by the callback to resubmit */
static CSL_UdmapTR15            gDruTr;
static Udma_ChHandle            gDruChHandle[DRU_NUM_CH];
static volatile uint32_t        gDruLoadRun = 0U;
static volatile uint32_t        gDruDoneCnt[DRU_NUM_CH];

static void App_druEventCb(void *args);
static void App_druInitBuf(uint8_t *srcBuf, uint8_t *destBuf, uint32_t length);
static void App_druCompareBuf(uint8_t *srcBuf, uint8_t *destBuf, uint32_t length);
static void App_druBuildTr(CSL_UdmapTR15 *tr, const void *srcBuf, const void *destBuf, uint32_t length);

void *dru_load_main(void *args)
{
    int32_t         retVal    = UDMA_SOK, status;
    Udma_DrvHandle  drvHandle = &gUdmaDrvObj[CONFIG_UDMA0];
    Udma_ChHandle   chHandle;
    uint8_t        *srcBuf    = &gDruTestSrcBuf[0U];
    uint8_t        *destBuf   = &gDruTestDestBuf[0U];
    uint32_t        length    = DRU_LOAD_NUM_BYTES;
    Udma_ChPrms     chPrms;
    Udma_ChUtcPrms  utcPrms;
    uint32_t        druChNum;
    HwiP_Params     hwiPrms;
    uint64_t        startUs, nowUs;
    uint32_t        sec, mbPerSec, totalMb, ch;

    DebugP_log("[DRU] DRU load generator started ...\r\n");

    /* Counting: at stop every channel posts once */
    status = SemaphoreP_constructCounting(&gDruTestDoneSem, 0U, DRU_NUM_CH);
    DebugP_assert(SystemP_SUCCESS == status);

    for(ch = 0U; ch < DRU_NUM_CH; ch++)
    {
        chHandle         = (Udma_ChHandle)&gDruDruChObj[ch];
        gDruChHandle[ch] = chHandle;
        gDruDoneCnt[ch]  = 0U;

        /* Open UTC channel */
        UdmaChPrms_init(&chPrms, UDMA_CH_TYPE_UTC);
        chPrms.utcId = UDMA_UTC_ID_MSMC_DRU0;
        retVal = Udma_chOpen(drvHandle, chHandle, UDMA_CH_TYPE_UTC, &chPrms);
        DebugP_assert(UDMA_SOK == retVal);

        /* Configure DRU channel for Direct TR mode
         * 
         * Direct TR mode: the C7x writes the TR directly into the submit
         * registers of the DRU channel (Udma_chDruSubmitTr), instead of
         * passing TR descriptors through UDMA rings.
         */
        UdmaChUtcPrms_init(&utcPrms);
        utcPrms.druOwner   = CSL_DRU_OWNER_DIRECT_TR;
        utcPrms.druQueueId = UDMA_DEFAULT_UTC_DRU_QUEUE_ID;
        retVal = Udma_chConfigUtc(chHandle, &utcPrms);
        DebugP_assert(UDMA_SOK == retVal);

        /* Enable the channel so that it accepts submitted TRs */
        retVal = Udma_chEnable(chHandle);
        DebugP_assert(UDMA_SOK == retVal);

        /* Register completion event via HwiP.
         * HwiP_construct calls HwiP_configClec internally to route
         * DRU local event (128 + druChNum) to C7x event (druChNum + 32). */
        druChNum = Udma_chGetNum(chHandle);
        HwiP_Params_init(&hwiPrms);
        hwiPrms.eventId  = DRU_LOCAL_EVENT_START + druChNum;
        hwiPrms.intNum   = druChNum + 32U;
        hwiPrms.callback = App_druEventCb;
        hwiPrms.args     = (void *)(uintptr_t)ch;
        status = HwiP_construct(&gDruTestHwiObj[ch], &hwiPrms);
        DebugP_assert(SystemP_SUCCESS == status);

        DebugP_log("[DRU] ch %u opened (DRU ch %u)\r\n", ch, druChNum);
    }

    /* Init buffers and TR (same src/dest for all channels) */
    App_druInitBuf(srcBuf, destBuf, length);
    App_druBuildTr(&gDruTr, srcBuf, destBuf, length);

    /* One verified 1MB copy on channel 0 */
    Udma_chDruSubmitTr(gDruChHandle[0U], (const CSL_UdmapTR *)&gDruTr);
    SemaphoreP_pend(&gDruTestDoneSem, SystemP_WAIT_FOREVER);
    App_druCompareBuf(srcBuf, destBuf, length);

    /* Continuous load: each callback resubmits the TR on its channel */
    DebugP_log("[DRU] Load started, %u channels\r\n", DRU_NUM_CH);
    gDruLoadRun = 1U;
    startUs = ClockP_getTimeUsec();
    for(ch = 0U; ch < DRU_NUM_CH; ch++)
    {
        Udma_chDruSubmitTr(gDruChHandle[ch], (const CSL_UdmapTR *)&gDruTr);
    }

    for(sec = 0U; sec < DRU_LOAD_RUN_TIME_SEC; sec++)
    {
        ClockP_sleep(1U);
        nowUs   = ClockP_getTimeUsec();
        totalMb = 0U;
        for(ch = 0U; ch < DRU_NUM_CH; ch++)
        {
            totalMb += gDruDoneCnt[ch];
        }
        mbPerSec = (uint32_t)(((uint64_t)totalMb * 1000000ULL) / (nowUs - startUs));
        DebugP_log("[DRU] %u MB copied, %u MB/s copy, %u MB/s DDR traffic\r\n",
                   totalMb, mbPerSec, 2U * mbPerSec);
    }

    /* Stop: each channel posts once after its last TR completes */
    gDruLoadRun = 0U;
    for(ch = 0U; ch < DRU_NUM_CH; ch++)
    {
        SemaphoreP_pend(&gDruTestDoneSem, SystemP_WAIT_FOREVER);
    }

    /* Channel disable and close */
    for(ch = 0U; ch < DRU_NUM_CH; ch++)
    {
        retVal = Udma_chDisable(gDruChHandle[ch], UDMA_DEFAULT_CH_DISABLE_TIMEOUT);
        DebugP_assert(UDMA_SOK == retVal);
        retVal = Udma_chClose(gDruChHandle[ch]);
        DebugP_assert(UDMA_SOK == retVal);
        HwiP_destruct(&gDruTestHwiObj[ch]);
    }

    SemaphoreP_destruct(&gDruTestDoneSem);

    DebugP_log("All tests have passed!!\r\n");

    return NULL;
}

void App_druEventCb(void *args)
{
    uint32_t ch = (uint32_t)(uintptr_t)args;

    if(gDruLoadRun != 0U)
    {
        gDruDoneCnt[ch]++;
        Udma_chDruSubmitTr(gDruChHandle[ch], (const CSL_UdmapTR *)&gDruTr);
    }
    else
    {
        SemaphoreP_post(&gDruTestDoneSem);
    }
}

static void App_druInitBuf(uint8_t *srcBuf, uint8_t *destBuf, uint32_t length)
{
    uint32_t i;

    for(i = 0U; i < length; i++)
    {
        srcBuf[i]  = (uint8_t)(i & 0xFFU);
        destBuf[i] = 0xA5U;
    }
    CacheP_wb(srcBuf,  length, CacheP_TYPE_ALLD);
    CacheP_wb(destBuf, length, CacheP_TYPE_ALLD);
}

static void App_druCompareBuf(uint8_t *srcBuf, uint8_t *destBuf, uint32_t length)
{
    uint32_t i;

    CacheP_inv(destBuf, length, CacheP_TYPE_ALLD);
    for(i = 0U; i < length; i++)
    {
        if(srcBuf[i] != destBuf[i])
        {
            DebugP_logError("Data mismatch !!!\r\n");
            DebugP_assert(FALSE);
        }
    }
}

static void App_druBuildTr(CSL_UdmapTR15 *tr, const void *srcBuf, const void *destBuf, uint32_t length)
{
    (void)memset(tr, 0, sizeof(*tr));

    tr->flags  = CSL_FMK(UDMAP_TR_FLAGS_TYPE, CSL_UDMAP_TR_FLAGS_TYPE_4D_BLOCK_MOVE_REPACKING);
    tr->flags |= CSL_FMK(UDMAP_TR_FLAGS_STATIC,        0U);
    tr->flags |= CSL_FMK(UDMAP_TR_FLAGS_EOL,           0U);
    tr->flags |= CSL_FMK(UDMAP_TR_FLAGS_EVENT_SIZE, CSL_UDMAP_TR_FLAGS_EVENT_SIZE_COMPLETION);
    tr->flags |= CSL_FMK(UDMAP_TR_FLAGS_TRIGGER0, CSL_UDMAP_TR_FLAGS_TRIGGER_NONE);
    tr->flags |= CSL_FMK(UDMAP_TR_FLAGS_TRIGGER0_TYPE, CSL_UDMAP_TR_FLAGS_TRIGGER_TYPE_ALL);
    tr->flags |= CSL_FMK(UDMAP_TR_FLAGS_TRIGGER1, CSL_UDMAP_TR_FLAGS_TRIGGER_NONE);
    tr->flags |= CSL_FMK(UDMAP_TR_FLAGS_TRIGGER1_TYPE, CSL_UDMAP_TR_FLAGS_TRIGGER_TYPE_ALL);
    tr->flags |= CSL_FMK(UDMAP_TR_FLAGS_CMD_ID,        0x25U);
    tr->flags |= CSL_FMK(UDMAP_TR_FLAGS_SA_INDIRECT,   0U);
    tr->flags |= CSL_FMK(UDMAP_TR_FLAGS_DA_INDIRECT,   0U);
    tr->flags |= CSL_FMK(UDMAP_TR_FLAGS_EOP,           1U);

    tr->icnt0    = DRU_LOAD_ICNT0;  tr->icnt1 = length / DRU_LOAD_ICNT0;  tr->icnt2 = 1U;  tr->icnt3 = 1U;
    tr->dim1     = (int32_t)tr->icnt0;
    tr->dim2     = (int32_t)(tr->icnt0 * tr->icnt1);
    tr->dim3     = (int32_t)(tr->icnt0 * tr->icnt1 * tr->icnt2);
    tr->addr     = (uint64_t) Udma_defaultVirtToPhyFxn(srcBuf, 0U, NULL);
    tr->fmtflags = 0x00000000U;

    tr->dicnt0   = DRU_LOAD_ICNT0; tr->dicnt1 = length / DRU_LOAD_ICNT0; tr->dicnt2 = 1U; tr->dicnt3 = 1U;
    tr->ddim1    = (int32_t)tr->dicnt0;
    tr->ddim2    = (int32_t)(tr->dicnt0 * tr->dicnt1);
    tr->ddim3    = (int32_t)(tr->dicnt0 * tr->dicnt1 * tr->dicnt2);
    tr->daddr    = (uint64_t) Udma_defaultVirtToPhyFxn(destBuf, 0U, NULL);
}
