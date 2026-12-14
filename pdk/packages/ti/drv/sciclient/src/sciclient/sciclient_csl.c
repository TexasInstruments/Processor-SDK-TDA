/*
 * Copyright (c) 2026, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
/**
 * \file sciclient_csl.c
 *
 * \brief Hardware-access function implementations for the sciclient module.
 *
 * Each function operates directly on hardware registers using the
 * CSL_REG32_* and CSL_FMK/FEXT/FINS macros.
 */

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#include <stdbool.h>
#include <stdint.h>
#include <ti/csl/soc.h>
#include <ti/csl/csl_intr_router.h>
#include <ti/csl/csl_psilcfg.h>
#include <ti/csl/csl_rat.h>
#include <ti/csl/arch/csl_arch.h>
#include <ti/drv/sciclient/src/sec_proxy/csl_sec_proxy.h>
#include <ti/drv/sciclient/src/sciclient/sciclient_csl.h>

/* ========================================================================== */
/*                           Macros & Typedefs                                */
/* ========================================================================== */

/* Interrupt router: bit 16 in MUXCNTL enables external interrupt output */
#define SCICLIENT_CSL_INTR_ROUTER_MUXCNTL_INT_ENABLE   ((uint32_t)1U << 16U)

/* PSI-L: bit 15 set in a thread ID identifies it as a destination thread */
#define SCICLIENT_CSL_PSILCFG_DST_THREAD               (0x8000U)

/* Secure proxy: per-thread channel size and reserved header bytes */
#define SCICLIENT_CSL_SEC_PROXY_TARGET_CHAN_SIZE       (0x1000U)
#define SCICLIENT_CSL_SEC_PROXY_RSVD_MSG_BYTES         ((uint32_t)4U)

/* ARM R5 MPIDR register field masks and shifts */
#define SCICLIENT_CSL_R5_MPIDR_AFF0_MASK               (0x000000FFU)
#define SCICLIENT_CSL_R5_MPIDR_AFF0_SHIFT              (0U)
#define SCICLIENT_CSL_R5_MPIDR_AFF1_MASK               (0x0000FF00U)
#define SCICLIENT_CSL_R5_MPIDR_AFF1_SHIFT              (8U)
#define SCICLIENT_CSL_R5_MPIDR_MULEXT_MASK             (0xC0000000U)
#define SCICLIENT_CSL_R5_MPIDR_MULEXT_SHIFT            (30U)

/* ========================================================================== */
/*                      Static Function Declarations                          */
/* ========================================================================== */

/**
 * \brief Return true when v is a non-zero power of two.
 *
 * \param[in] v Value to test.
 *
 * \return true if v is a non-zero power of two, false otherwise.
 */
static bool Sciclient_cslRatIsPowerOf2(uint64_t v);

/**
 * \brief Return the position of the leftmost set bit (floor(log2(v))).
 *
 * Used to derive the SIZE field value from a region size in bytes.
 *
 * \param[in] v Value whose leftmost set bit position is required.
 *
 * \return Zero-based bit position of the most significant set bit.
 */
static uint32_t Sciclient_cslRatLmo(uint64_t v);

/**
 * \brief Read the translation configuration registers for a RAT region.
 *
 * \param[in]  pRatRegs     Pointer to the RAT registers.
 * \param[in]  regionIndex  Zero-based index of the region to read.
 * \param[out] pCfg         Pointer to the structure that receives the config.
 *
 * \return true on success, false when regionIndex is out of range or
 *         pRatRegs/pCfg is NULL.
 */
static bool Sciclient_cslRatGetRegionCfg(const CSL_ratRegs *pRatRegs,
                                         uint32_t regionIndex,
                                         CSL_RatTranslationCfgInfo *pCfg);

/**
 * \brief Return true when a RAT region has its translation enable bit set.
 *
 * \param[in] pRatRegs    Pointer to the RAT registers.
 * \param[in] regionIndex Zero-based index of the region to query.
 *
 * \return true if the region enable bit is set, false otherwise.
 */
static bool Sciclient_cslRatIsRegionEnabled(const CSL_ratRegs *pRatRegs,
                                            uint32_t regionIndex);

/**
 * \brief Return the number of translation regions supported by this RAT instance.
 *
 * For RTL revisions > 1 the count is read from the CONFIG register; earlier
 * revisions have a fixed count of 16.
 *
 * \param[in] pRatRegs Pointer to the RAT registers.
 *
 * \return Number of supported translation regions.
 */
static uint32_t Sciclient_cslRatGetMaxReg(const CSL_ratRegs *pRatRegs);

/**
 * \brief Check whether a candidate region overlaps any already-enabled region.
 *
 * Compares pCfg against every enabled region except thisRegionIndex.
 *
 * \param[in] pRatRegs         Pointer to the RAT registers.
 * \param[in] thisRegionIndex  Index of the region being validated (excluded
 *                             from the overlap check).
 * \param[in] pCfg             Translation configuration to check.
 *
 * \return true if an overlap is found, false otherwise.
 */
static bool Sciclient_cslRatIsRegionOverlap(const CSL_ratRegs *pRatRegs,
                                            uint32_t thisRegionIndex,
                                            const CSL_RatTranslationCfgInfo *pCfg);

/**
 * \brief Validate alignment and overlap constraints for a translation config.
 *
 * Rounds up sizeInBytes to the next power-of-2 when necessary, then checks
 * that both baseAddress and translatedAddress are naturally aligned and that
 * the region does not overlap an existing enabled region.
 *
 * \param[in]     pRatRegs    Pointer to the RAT registers.
 * \param[in]     regionIndex Zero-based index of the region being configured.
 * \param[in,out] pCfg        Translation configuration; sizeInBytes may be
 *                            rounded up on return.
 *
 * \return true when constraints are satisfied, false otherwise.
 */
static bool Sciclient_cslRatValidateCfg(const CSL_ratRegs *pRatRegs,
                                        uint32_t regionIndex,
                                        CSL_RatTranslationCfgInfo *pCfg);

/**
 * \brief Set or clear the enable bit for a single RAT region.
 *
 * \param[in,out] pRatRegs    Pointer to the RAT registers.
 * \param[in]     regionIndex Zero-based index of the region to modify.
 * \param[in]     bEnable     true to enable the region, false to disable.
 *
 * \return true on success, false when regionIndex is out of range.
 */
static bool Sciclient_cslRatSetRegionEnable(CSL_ratRegs *pRatRegs,
                                            uint32_t regionIndex,
                                            bool bEnable);

/**
 * \brief Return true when the PSIL command engine is still processing a command.
 *
 * \param[in] pRegs Pointer to the PSIL configuration registers.
 *
 * \return true if the BUSY bit is set, false otherwise.
 */
static bool Sciclient_cslPsilIsCmdBusy(const CSL_psilcfgRegs *pRegs);

/**
 * \brief Return true when the previous PSIL command timed out.
 *
 * \param[in] pRegs Pointer to the PSIL configuration registers.
 *
 * \return true if the timeout bit is set, false otherwise.
 */
static bool Sciclient_cslPsilIsCmdTimedOut(const CSL_psilcfgRegs *pRegs);

/**
 * \brief Return the data value latched after a completed PSIL read command.
 *
 * \param[in] pRegs Pointer to the PSIL configuration registers.
 *
 * \return Value read from the RDATA register.
 */
static uint32_t Sciclient_cslPsilReadData(const CSL_psilcfgRegs *pRegs);

/**
 * \brief Issue a PSIL read command and wait for completion.
 *
 * Clears the timeout flag on timeout.
 *
 * \param[in]  pRegs    Pointer to the PSIL configuration registers.
 * \param[in]  threadId Thread identifier.
 * \param[in]  regId    Register identifier (CSL_PSILCFG_REG_*).
 * \param[out] pData    Pointer to store the read value.
 *
 * \return true on success, false on timeout or if the command engine is busy.
 */
static bool Sciclient_cslPsilRead(const CSL_psilcfgRegs *pRegs,
                                  uint32_t threadId,
                                  uint32_t regId,
                                  uint32_t *pData);

/**
 * \brief Issue a PSIL write command and wait for completion.
 *
 * Clears the timeout flag on timeout.
 *
 * \param[in] pRegs    Pointer to the PSIL configuration registers.
 * \param[in] threadId Thread identifier.
 * \param[in] regId    Register identifier (CSL_PSILCFG_REG_*).
 * \param[in] data     Value to write.
 *
 * \return true on success, false on timeout or if the command engine is busy.
 */
static bool Sciclient_cslPsilWrite(const CSL_psilcfgRegs *pRegs,
                                   uint32_t threadId,
                                   uint32_t regId,
                                   uint32_t data);

/**
 * \brief Set or clear the enable bit in the ENABLE register for a PSIL thread.
 *
 * Reads the ENABLE register, modifies the enable bit, and writes it back.
 *
 * \param[in] pRegs    Pointer to the PSIL configuration registers.
 * \param[in] threadId Thread identifier.
 * \param[in] bEnable  true to enable the thread, false to disable.
 *
 * \return true on success, false otherwise.
 */
static bool Sciclient_cslPsilSetThreadEnable(const CSL_psilcfgRegs *pRegs,
                                             uint32_t threadId,
                                             bool bEnable);

/**
 * \brief Set or clear the enable bit in the RT_ENABLE register for a PSIL thread.
 *
 * Reads the RT_ENABLE register, modifies the enable bit, and writes it back.
 *
 * \param[in] pRegs    Pointer to the PSIL configuration registers.
 * \param[in] threadId Thread identifier.
 * \param[in] bEnable  true to enable realtime mode, false to disable.
 *
 * \return true on success, false otherwise.
 */
static bool Sciclient_cslPsilSetThreadRtEnable(const CSL_psilcfgRegs *pRegs,
                                               uint32_t threadId,
                                               bool bEnable);

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

bool Sciclient_cslRatIsRegionTranslationEnabled(const CSL_ratRegs *pRatRegs,
                                                uint32_t regionIndex)
{
    bool retVal = (bool)false;

    if (pRatRegs != NULL_PTR)
    {
        if ((regionIndex < Sciclient_cslRatGetMaxReg(pRatRegs)) &&
            (CSL_REG32_FEXT(&pRatRegs->REGION[regionIndex].CTRL,
                             RAT_REGION_CTRL_EN) != 0U))
        {
            retVal = (bool)true;
        }
    }

    return retVal;
}

int32_t Sciclient_cslIntrRouterCfgMux(CSL_IntrRouterCfg *pCfg,
                                      uint32_t inputIntrNum,
                                      uint32_t outputIntrNum)
{
    int32_t retVal = 0;

    if ((outputIntrNum < pCfg->numOutputIntrs) &&
        (inputIntrNum < pCfg->numInputIntrs))
    {
        uint32_t regVal;

        /* Read current MUXCNTL value */
        regVal = CSL_REG32_RD(&pCfg->pIntrRouterRegs->MUXCNTL[outputIntrNum]);

        /* Disable interrupt output to prevent glitches */
        regVal &= ~SCICLIENT_CSL_INTR_ROUTER_MUXCNTL_INT_ENABLE;
        CSL_REG32_WR(&pCfg->pIntrRouterRegs->MUXCNTL[outputIntrNum], regVal);

        /* Programme the input mux select */
        CSL_FINS(regVal, INTR_ROUTER_CFG_MUXCNTL_ENABLE, inputIntrNum);
        CSL_REG32_WR(&pCfg->pIntrRouterRegs->MUXCNTL[outputIntrNum], regVal);

        /* Re-enable interrupt output */
        regVal |= SCICLIENT_CSL_INTR_ROUTER_MUXCNTL_INT_ENABLE;
        CSL_REG32_WR(&pCfg->pIntrRouterRegs->MUXCNTL[outputIntrNum], regVal);
    }
    else
    {
        retVal = CSL_EFAIL;
    }

    return retVal;
}

bool Sciclient_cslPsilCfgCreateRoute(const CSL_psilcfgRegs *pRegs,
                                     uint32_t srcThreadId,
                                     uint32_t dstThreadId)
{
    bool bTransOk;

    /* Bit 15 of a source thread ID must be clear */
    if ((srcThreadId & SCICLIENT_CSL_PSILCFG_DST_THREAD) != 0U)
    {
        bTransOk = (bool)false;
    }
    else
    {
        uint32_t localDstThreadId = dstThreadId;
        uint32_t regVal;
        uint32_t threadWidth;
        uint32_t creditCnt;

        /* Force bit 15 of dstThreadId to identify it as a destination thread */
        localDstThreadId |= SCICLIENT_CSL_PSILCFG_DST_THREAD;

        /* Read destination thread capabilities */
        bTransOk = Sciclient_cslPsilRead(pRegs, localDstThreadId,
                                      CSL_PSILCFG_REG_CAPABILITIES, &regVal);

        if (bTransOk == (bool)true)
        {
            threadWidth = CSL_FEXT(regVal, PSILCFG_REG_CAPABILITIES_THREAD_WIDTH);
            creditCnt   = CSL_FEXT(regVal, PSILCFG_REG_CAPABILITIES_CREDIT_CNT);

            /* Write peer thread ID register on the source thread */
            regVal = CSL_FMK(PSILCFG_REG_PEER_THREAD_ID_THREAD_WIDTH, threadWidth) |
                     CSL_FMK(PSILCFG_REG_PEER_THREAD_ID_THREAD_ID, localDstThreadId);
            bTransOk = Sciclient_cslPsilWrite(pRegs, srcThreadId,
                                           CSL_PSILCFG_REG_PEER_THREAD_ID, regVal);
        }

        if (bTransOk == (bool)true)
        {
            /* Write peer credit register on the source thread */
            regVal = CSL_FMK(PSILCFG_REG_PEER_CREDIT_CNT, creditCnt);
            bTransOk = Sciclient_cslPsilWrite(pRegs, srcThreadId,
                                           CSL_PSILCFG_REG_PEER_CREDIT, regVal);
        }

        /* Enable destination thread */
        if (bTransOk == (bool)true)
        {
            bTransOk = Sciclient_cslPsilSetThreadEnable(pRegs,
                                                     localDstThreadId,
                                                     (bool)true);
        }

        /* Enable source thread */
        if (bTransOk == (bool)true)
        {
            bTransOk = Sciclient_cslPsilSetThreadEnable(pRegs,
                                                     srcThreadId,
                                                     (bool)true);
        }

        /* Enable destination realtime thread */
        if (bTransOk == (bool)true)
        {
            bTransOk = Sciclient_cslPsilSetThreadRtEnable(pRegs,
                                                       localDstThreadId,
                                                       (bool)true);
        }

        /* Enable source realtime thread */
        if (bTransOk == (bool)true)
        {
            bTransOk = Sciclient_cslPsilSetThreadRtEnable(pRegs,
                                                       srcThreadId,
                                                       (bool)true);
        }
    }

    return bTransOk;
}

bool Sciclient_cslPsilCfgSetThreadRealtimeEnable(const CSL_psilcfgRegs *pRegs,
                                                 uint32_t threadId,
                                                 bool bEnable)
{
    uint32_t regVal;
    uint32_t fieldVal;
    bool bTransOk;

    bTransOk = Sciclient_cslPsilRead(pRegs, threadId,
                                  CSL_PSILCFG_REG_RT_ENABLE, &regVal);

    if (bTransOk == (bool)true)
    {
        fieldVal = (bEnable == (bool)true) ? 1U : 0U;
        CSL_FINS(regVal, PSILCFG_REG_RT_ENABLE_ENABLE, fieldVal);
        bTransOk = Sciclient_cslPsilWrite(pRegs, threadId,
                                       CSL_PSILCFG_REG_RT_ENABLE, regVal);
    }

    return bTransOk;
}

bool Sciclient_cslPsilCfgRead(const CSL_psilcfgRegs *pRegs,
                              uint32_t threadId,
                              uint32_t regId,
                              uint32_t *pData)
{
    bool bRetVal = (bool)true;

    if (!Sciclient_cslPsilIsCmdBusy(pRegs))
    {
        CSL_REG32_WR(&pRegs->CMDA,
            CSL_FMK(PSILCFG_CMDA_DIR,
                    (uint32_t)CSL_PSILCFG_CMDA_DIR_VAL_READ) |
            CSL_FMK(PSILCFG_CMDA_THREAD_ID, threadId));
        CSL_REG32_WR(&pRegs->CMDB,
            CSL_FMK(PSILCFG_CMDB_BYTEN,   (uint32_t)0xFU) |
            CSL_FMK(PSILCFG_CMDB_ADDRESS, (uint32_t)regId));

        while (Sciclient_cslPsilIsCmdBusy(pRegs) == (bool)true)
        {
        }

        if (Sciclient_cslPsilIsCmdTimedOut(pRegs) == (bool)true)
        {
            CSL_REG32_FINS(&pRegs->PSIL_TO, PSILCFG_PSIL_TO_TOUT,
                           (uint32_t)0U);

            bRetVal = (bool)false;
        }
        else
        {
            *pData = CSL_REG32_RD(&pRegs->RDATA);
        }
    }
    else
    {
        bRetVal = (bool)false;
    }

    return bRetVal;
}

bool Sciclient_cslPsilCfgWrite(const CSL_psilcfgRegs *pRegs,
                               uint32_t threadId,
                               uint32_t regId,
                               uint32_t data)
{
    bool bRetVal = (bool)true;

    if (!Sciclient_cslPsilIsCmdBusy(pRegs))
    {
        CSL_REG32_WR(&pRegs->CMDA,
            CSL_FMK(PSILCFG_CMDA_DIR,
                    (uint32_t)CSL_PSILCFG_CMDA_DIR_VAL_WRITE) |
            CSL_FMK(PSILCFG_CMDA_THREAD_ID, threadId));
        CSL_REG32_WR(&pRegs->CMDB,
            CSL_FMK(PSILCFG_CMDB_BYTEN,   (uint32_t)0xFU) |
            CSL_FMK(PSILCFG_CMDB_ADDRESS, (uint32_t)regId));
        CSL_REG32_WR(&pRegs->WDATA, data);

        while (Sciclient_cslPsilIsCmdBusy(pRegs) == (bool)true)
        {
        }

        if (Sciclient_cslPsilIsCmdTimedOut(pRegs) == (bool)true)
        {
            CSL_REG32_FINS(&pRegs->PSIL_TO, PSILCFG_PSIL_TO_TOUT,
                           (uint32_t)0U);

            bRetVal = (bool)false;
        }
    }
    else
    {
        bRetVal = (bool)false;
    }

    return bRetVal;
}

uintptr_t Sciclient_cslSecProxyGetDataAddr(const CSL_SecProxyCfg *pSecProxyCfg,
                                           uint32_t threadNum,
                                           uint32_t numBytes)
{
    /* numBytes is not used in the address calculation */
    (void)numBytes;

    return (uintptr_t)pSecProxyCfg->proxyTargetAddr +
           ((uintptr_t)threadNum * SCICLIENT_CSL_SEC_PROXY_TARGET_CHAN_SIZE) +
           (uintptr_t)SCICLIENT_CSL_SEC_PROXY_RSVD_MSG_BYTES;
}

uint32_t Sciclient_cslSecProxyGetMaxMsgSize(const CSL_SecProxyCfg *pSecProxyCfg)
{
    /* pSecProxyCfg is declared const but maxMsgSize is a mutable cache field */
    CSL_SecProxyCfg *pCfg = (CSL_SecProxyCfg *)(uintptr_t)pSecProxyCfg;

    if (pCfg->maxMsgSize == 0U)
    {
        pCfg->maxMsgSize = (uint32_t)CSL_REG32_FEXT(
            &pCfg->pSecProxyRegs->CONFIG, SEC_PROXY_CONFIG_MSG_SIZE);
    }

    return pCfg->maxMsgSize;
}

uint32_t Sciclient_cslRatGetMaxRegions(const CSL_ratRegs *pRatRegs)
{
    uint32_t rtlRev;
    uint32_t maxRegions = 0U;

    if (pRatRegs != NULL_PTR)
    {
        rtlRev = CSL_REG32_FEXT(&pRatRegs->PID, RAT_PID_RTL);

        if (rtlRev > 1U)
        {
            maxRegions = CSL_REG32_FEXT(&pRatRegs->CONFIG, RAT_CONFIG_REGIONS);
        }
        else
        {
            maxRegions = 16U;
        }
    }

    return maxRegions;
}

bool Sciclient_cslRatEnableRegionTranslation(CSL_ratRegs *pRatRegs,
                                             uint32_t regionIndex)
{
    bool retVal = (bool)false;

    if ((pRatRegs != NULL_PTR) &&
        (regionIndex < Sciclient_cslRatGetMaxReg(pRatRegs)))
    {
        CSL_RatTranslationCfgInfo xlatCfg;

        retVal = Sciclient_cslRatGetRegionCfg(pRatRegs, regionIndex, &xlatCfg);

        if (retVal == (bool)true)
        {
            retVal = Sciclient_cslRatValidateCfg(pRatRegs, regionIndex, &xlatCfg);

            if (retVal == (bool)true)
            {
                retVal = Sciclient_cslRatSetRegionEnable(pRatRegs, regionIndex,
                                                      (bool)true);
            }
        }
    }

    return retVal;
}

bool Sciclient_cslRatDisableRegionTranslation(CSL_ratRegs *pRatRegs,
                                              uint32_t regionIndex)
{
    bool retVal = (bool)false;

    if ((pRatRegs != NULL_PTR) &&
        (regionIndex < Sciclient_cslRatGetMaxReg(pRatRegs)))
    {
        retVal = Sciclient_cslRatSetRegionEnable(pRatRegs, regionIndex,
                                              (bool)false);
    }

    return retVal;
}

bool Sciclient_cslRatConfigRegionTranslation(CSL_ratRegs *pRatRegs,
                                             uint32_t regionIndex,
                                             CSL_RatTranslationCfgInfo *pTranslationCfg)
{
    bool retVal = (bool)false;

    if ((pRatRegs != NULL_PTR) &&
        (regionIndex < Sciclient_cslRatGetMaxReg(pRatRegs)) &&
        (pTranslationCfg != NULL_PTR))
    {
        if (Sciclient_cslRatValidateCfg(pRatRegs, regionIndex,
                                     pTranslationCfg) == (bool)true)
        {
            /* Disable before reprogramming to prevent stale translations */
            retVal = Sciclient_cslRatSetRegionEnable(pRatRegs, regionIndex,
                                                  (bool)false);

            if (retVal == (bool)true)
            {
                /* Write SIZE into CTRL (without the enable bit) */
                CSL_REG32_WR(&pRatRegs->REGION[regionIndex].CTRL,
                              Sciclient_cslRatLmo(pTranslationCfg->sizeInBytes));

                CSL_REG32_WR(&pRatRegs->REGION[regionIndex].BASE,
                              pTranslationCfg->baseAddress);

                CSL_REG32_WR(&pRatRegs->REGION[regionIndex].TRANS_L,
                              pTranslationCfg->translatedAddress & 0xFFFFFFFFU);

                CSL_REG32_WR(&pRatRegs->REGION[regionIndex].TRANS_U,
                              (pTranslationCfg->translatedAddress >> 32UL) &
                              0xFFFFFFFFU);

                /* Re-enable with the newly programmed configuration */
                retVal = Sciclient_cslRatSetRegionEnable(pRatRegs, regionIndex,
                                                      (bool)true);
            }
        }
    }

    return retVal;
}

#if defined (BUILD_C7X)

int32_t Sciclient_cslClecConfigEvent(CSL_CLEC_EVTRegs *pRegs,
                                     uint32_t evtNum,
                                     const CSL_ClecEventConfig *evtCfg)
{
    int32_t retVal = CSL_PASS;
    uint32_t regVal;

    if ((NULL == pRegs) ||
        (NULL == evtCfg) ||
        (evtNum >= CSL_CLEC_MAX_EVT_IN) ||
        (evtCfg->extEvtNum >= CSL_CLEC_MAX_EXT_EVT_OUT) ||
        (evtCfg->c7xEvtNum >= CSL_CLEC_MAX_C7X_EVT_OUT))
    {
        retVal = CSL_EFAIL;
    }
    else
    {
        /*
         * Read-modify-write so that bit 24 (default interrupt mode) is
         * left at its power-on-reset value and is not overwritten here.
         */
        regVal = CSL_REG32_RD(&pRegs->CFG[evtNum].MRR);
        CSL_REG32_FINS(&regVal, CLEC_EVT_CFG_MRR_S,          evtCfg->secureClaimEnable);
        CSL_REG32_FINS(&regVal, CLEC_EVT_CFG_MRR_ESE,        evtCfg->evtSendEnable);
        CSL_REG32_FINS(&regVal, CLEC_EVT_CFG_MRR_RTMAP,      evtCfg->rtMap);
        CSL_REG32_FINS(&regVal, CLEC_EVT_CFG_MRR_EXT_EVTNUM, evtCfg->extEvtNum);
        CSL_REG32_FINS(&regVal, CLEC_EVT_CFG_MRR_C7X_EVTNUM, evtCfg->c7xEvtNum);
#if (defined (SOC_J784S4) || defined (SOC_J742S2))
        CSL_REG32_FINS(&regVal, CLEC_EVT_CFG_MRR_AC_DRU,     evtCfg->acDru);
#endif
        CSL_REG32_WR(&pRegs->CFG[evtNum].MRR, regVal);
    }

    return retVal;
}

#endif /* BUILD_C7X */

#if defined (SCICLIENT_MERGED)

void Sciclient_cslArmR5GetCpuID(CSL_ArmR5CPUInfo *cpuInfo)
{
    uint32_t regVal;

    /* Read MPIDR register (Multiprocessor Affinity Register, CP15 c0) */
#if !defined(__aarch64__) && !defined(__ARM_ARCH_ISA_A64)
    __asm__ volatile("MRC p15, #0, %0, c0, c0, #5" : "=r"(regVal));
#else
    regVal = 0U;
#endif

    cpuInfo->cpuID = (uint32_t)((regVal & SCICLIENT_CSL_R5_MPIDR_AFF0_MASK) >>
                                 SCICLIENT_CSL_R5_MPIDR_AFF0_SHIFT);
    cpuInfo->grpId = (uint32_t)((regVal & SCICLIENT_CSL_R5_MPIDR_AFF1_MASK) >>
                                 SCICLIENT_CSL_R5_MPIDR_AFF1_SHIFT);
    cpuInfo->multiprocessingExt = (uint32_t)(
                                (regVal & SCICLIENT_CSL_R5_MPIDR_MULEXT_MASK) >>
                                  SCICLIENT_CSL_R5_MPIDR_MULEXT_SHIFT);
}

#endif /* SCICLIENT_MERGED */

/* ========================================================================== */
/*                      Static Function Definitions                           */
/* ========================================================================== */

static bool Sciclient_cslRatIsPowerOf2(uint64_t v)
{
    return ((v != 0UL) && ((v & (v - 1UL)) == 0UL)) ?
           ((bool)true) : ((bool)false);
}

static uint32_t Sciclient_cslRatLmo(uint64_t v)
{
    uint32_t r = 0U;
    uint64_t localV = v;

    localV = localV >> 1UL;

    while (localV != 0UL)
    {
        r++;
        localV = localV >> 1UL;
    }

    return r;
}

static bool Sciclient_cslRatGetRegionCfg(const CSL_ratRegs *pRatRegs,
                                         uint32_t regionIndex,
                                         CSL_RatTranslationCfgInfo *pCfg)
{
    bool retVal = (bool)false;
    uint32_t regVal;
    uint32_t regVal1;

    if ((pRatRegs != NULL_PTR) &&
        (pCfg != NULL_PTR) &&
        (regionIndex < Sciclient_cslRatGetMaxReg(pRatRegs)))
    {
        pCfg->sizeInBytes = (uint64_t)1 <<
            CSL_REG32_FEXT(&pRatRegs->REGION[regionIndex].CTRL, RAT_REGION_CTRL_SIZE);
        pCfg->baseAddress = CSL_REG32_RD(&pRatRegs->REGION[regionIndex].BASE);
        regVal  = CSL_REG32_RD(&pRatRegs->REGION[regionIndex].TRANS_L);
        regVal1 = CSL_REG32_RD(&pRatRegs->REGION[regionIndex].TRANS_U);
        pCfg->translatedAddress = (((uint64_t)regVal1 & 0x0000FFFFU) << 32U) |
                                   (uint64_t)regVal;

        retVal = (bool)true;
    }

    return retVal;
}

static bool Sciclient_cslRatIsRegionEnabled(const CSL_ratRegs *pRatRegs,
                                            uint32_t regionIndex)
{
    bool retVal = (bool)false;

    if (pRatRegs != NULL_PTR)
    {
        if ((regionIndex < Sciclient_cslRatGetMaxReg(pRatRegs)) &&
            (CSL_REG32_FEXT(&pRatRegs->REGION[regionIndex].CTRL,
                             RAT_REGION_CTRL_EN) != 0U))
        {
            retVal = (bool)true;
        }
    }

    return retVal;
}

static uint32_t Sciclient_cslRatGetMaxReg(const CSL_ratRegs *pRatRegs)
{
    uint32_t rtlRev;
    uint32_t maxRegions = 0U;

    if (pRatRegs != NULL_PTR)
    {
        rtlRev = CSL_REG32_FEXT(&pRatRegs->PID, RAT_PID_RTL);

        if (rtlRev > 1U)
        {
            maxRegions = CSL_REG32_FEXT(&pRatRegs->CONFIG, RAT_CONFIG_REGIONS);
        }
        else
        {
            maxRegions = 16U;
        }
    }

    return maxRegions;
}

static bool Sciclient_cslRatIsRegionOverlap(const CSL_ratRegs *pRatRegs,
                                            uint32_t thisRegionIndex,
                                            const CSL_RatTranslationCfgInfo *pCfg)
{
    uint32_t regionIndex;
    CSL_RatTranslationCfgInfo xlatCfg;
    bool bGetOk;
    bool retVal = (bool)false;

    for (regionIndex = 0U;
         regionIndex < Sciclient_cslRatGetMaxReg(pRatRegs);
         regionIndex++)
    {
        if ((regionIndex != thisRegionIndex) &&
            (Sciclient_cslRatIsRegionEnabled(pRatRegs, regionIndex) == (bool)true))
        {
            bGetOk = Sciclient_cslRatGetRegionCfg(pRatRegs, regionIndex, &xlatCfg);

            if (bGetOk == (bool)true)
            {
                uint64_t r0l = pCfg->baseAddress;
                uint64_t r0h = r0l + pCfg->sizeInBytes;
                uint64_t r1l = xlatCfg.baseAddress;
                uint64_t r1h = r1l + xlatCfg.sizeInBytes;

                if (!((r0l >= r1h) || (r1l >= r0h)))
                {
                    retVal = (bool)true;
                }
            }
        }
    }

    return retVal;
}

static bool Sciclient_cslRatValidateCfg(const CSL_ratRegs *pRatRegs,
                                        uint32_t regionIndex,
                                        CSL_RatTranslationCfgInfo *pCfg)
{
    uint64_t regionSize = pCfg->sizeInBytes;
    bool retVal = (bool)true;

    /* Round up to the next power-of-2 when the caller did not supply one */
    if (Sciclient_cslRatIsPowerOf2(regionSize) == (bool)false)
    {
        regionSize = (uint64_t)1 << (Sciclient_cslRatLmo(regionSize) + 1U);
        pCfg->sizeInBytes = regionSize;
    }

    if (((((uint64_t)pCfg->baseAddress) & (regionSize - 1UL)) != 0UL) ||
        ((pCfg->translatedAddress & (regionSize - 1UL)) != 0UL) ||
        (Sciclient_cslRatIsRegionOverlap(pRatRegs, regionIndex, pCfg)))
    {
        retVal = (bool)false;
    }

    return retVal;
}

static bool Sciclient_cslRatSetRegionEnable(CSL_ratRegs *pRatRegs,
                                            uint32_t regionIndex,
                                            bool bEnable)
{
    bool retVal = (bool)false;
    uint32_t regVal;

    if (regionIndex < Sciclient_cslRatGetMaxReg(pRatRegs))
    {
        regVal = (bEnable == (bool)true) ? 1U : 0U;
        CSL_REG32_FINS(&pRatRegs->REGION[regionIndex].CTRL,
                        RAT_REGION_CTRL_EN, regVal);

        retVal = (bool)true;
    }

    return retVal;
}

static bool Sciclient_cslPsilIsCmdBusy(const CSL_psilcfgRegs *pRegs)
{
    return (CSL_REG32_FEXT(&pRegs->CMDA, PSILCFG_CMDA_BUSY) == 0U) ?
           (bool)false : (bool)true;
}

static bool Sciclient_cslPsilIsCmdTimedOut(const CSL_psilcfgRegs *pRegs)
{
    return (CSL_REG32_FEXT(&pRegs->CMDA, PSILCFG_CMDA_TO) == 0U) ?
           (bool)false : (bool)true;
}

static uint32_t Sciclient_cslPsilReadData(const CSL_psilcfgRegs *pRegs)
{
    return CSL_REG32_RD(&pRegs->RDATA);
}

static bool Sciclient_cslPsilRead(const CSL_psilcfgRegs *pRegs,
                                  uint32_t threadId,
                                  uint32_t regId,
                                  uint32_t *pData)
{
    bool bRetVal = (bool)true;

    if (!Sciclient_cslPsilIsCmdBusy(pRegs))
    {
        CSL_REG32_WR(&pRegs->CMDA,
            CSL_FMK(PSILCFG_CMDA_DIR,
                    (uint32_t)CSL_PSILCFG_CMDA_DIR_VAL_READ) |
            CSL_FMK(PSILCFG_CMDA_THREAD_ID, threadId));
        CSL_REG32_WR(&pRegs->CMDB,
            CSL_FMK(PSILCFG_CMDB_BYTEN,   (uint32_t)0xFU) |
            CSL_FMK(PSILCFG_CMDB_ADDRESS, (uint32_t)regId));

        while (Sciclient_cslPsilIsCmdBusy(pRegs) == (bool)true)
        {
        }

        if (Sciclient_cslPsilIsCmdTimedOut(pRegs) == (bool)true)
        {
            CSL_REG32_FINS(&pRegs->PSIL_TO, PSILCFG_PSIL_TO_TOUT, (uint32_t)0U);

            bRetVal = (bool)false;
        }
        else
        {
            *pData = Sciclient_cslPsilReadData(pRegs);
        }
    }
    else
    {
        bRetVal = (bool)false;
    }

    return bRetVal;
}

static bool Sciclient_cslPsilWrite(const CSL_psilcfgRegs *pRegs,
                                   uint32_t threadId,
                                   uint32_t regId,
                                   uint32_t data)
{
    bool bRetVal = (bool)true;

    if (!Sciclient_cslPsilIsCmdBusy(pRegs))
    {
        CSL_REG32_WR(&pRegs->CMDA,
            CSL_FMK(PSILCFG_CMDA_DIR,
                    (uint32_t)CSL_PSILCFG_CMDA_DIR_VAL_WRITE) |
            CSL_FMK(PSILCFG_CMDA_THREAD_ID, threadId));
        CSL_REG32_WR(&pRegs->CMDB,
            CSL_FMK(PSILCFG_CMDB_BYTEN,   (uint32_t)0xFU) |
            CSL_FMK(PSILCFG_CMDB_ADDRESS, (uint32_t)regId));
        CSL_REG32_WR(&pRegs->WDATA, data);

        while (Sciclient_cslPsilIsCmdBusy(pRegs) == (bool)true)
        {
        }

        if (Sciclient_cslPsilIsCmdTimedOut(pRegs) == (bool)true)
        {
            CSL_REG32_FINS(&pRegs->PSIL_TO, PSILCFG_PSIL_TO_TOUT, (uint32_t)0U);

            bRetVal = (bool)false;
        }
    }
    else
    {
        bRetVal = (bool)false;
    }

    return bRetVal;
}

static bool Sciclient_cslPsilSetThreadEnable(const CSL_psilcfgRegs *pRegs,
                                             uint32_t threadId,
                                             bool bEnable)
{
    uint32_t regVal;
    uint32_t fieldVal;
    bool bTransOk;

    bTransOk = Sciclient_cslPsilRead(pRegs, threadId,
                                  CSL_PSILCFG_REG_ENABLE, &regVal);

    if (bTransOk == (bool)true)
    {
        fieldVal = (bEnable == (bool)true) ? 1U : 0U;
        CSL_FINS(regVal, PSILCFG_REG_ENABLE_ENABLE, fieldVal);
        bTransOk = Sciclient_cslPsilWrite(pRegs, threadId,
                                       CSL_PSILCFG_REG_ENABLE, regVal);
    }

    return bTransOk;
}

static bool Sciclient_cslPsilSetThreadRtEnable(const CSL_psilcfgRegs *pRegs,
                                               uint32_t threadId,
                                               bool bEnable)
{
    uint32_t regVal;
    uint32_t fieldVal;
    bool bTransOk;

    bTransOk = Sciclient_cslPsilRead(pRegs, threadId,
                                  CSL_PSILCFG_REG_RT_ENABLE, &regVal);

    if (bTransOk == (bool)true)
    {
        fieldVal = (bEnable == (bool)true) ? 1U : 0U;
        CSL_FINS(regVal, PSILCFG_REG_RT_ENABLE_ENABLE, fieldVal);
        bTransOk = Sciclient_cslPsilWrite(pRegs, threadId,
                                       CSL_PSILCFG_REG_RT_ENABLE, regVal);
    }

    return bTransOk;
}
