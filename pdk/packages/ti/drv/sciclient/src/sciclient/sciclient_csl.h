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
 *  \ingroup DRV_SCICLIENT_MODULE
 *  \defgroup SCICLIENT_CSL_APIS Sciclient CSL APIs
 *
 *  Hardware-access functions for the sciclient module.  Each function
 *  operates directly on hardware registers via the CSL_REG32_* and
 *  CSL_FMK/FEXT/FINS macros.
 *
 *  @{
 */

/**
 *  \file sciclient_csl.h
 *
 *  \brief Declarations for hardware-access functions used by the sciclient
 *         module.
 */

#ifndef SCICLIENT_CSL_H_
#define SCICLIENT_CSL_H_

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#include <ti/csl/csl_intr_router.h>
#include <ti/csl/csl_psilcfg.h>
#include <ti/csl/csl_rat.h>
#include <ti/csl/arch/csl_arch.h>
#include <ti/drv/sciclient/src/sec_proxy/csl_sec_proxy.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================== */
/*                          Function Declarations                             */
/* ========================================================================== */

/**
 * \brief Configure an interrupt router multiplexer output.
 *
 * Applies the disable-configure-enable sequence on MUXCNTL bit 16 to prevent
 * interrupt glitches during reconfiguration.
 *
 * \param[in,out] pCfg          Pointer to the interrupt router configuration.
 * \param[in]     inputIntrNum  Input interrupt number to route.
 * \param[in]     outputIntrNum Output interrupt number to configure.
 *
 * \return 0 on success, -1 when either interrupt number is out of range.
 */
int32_t Sciclient_cslIntrRouterCfgMux(CSL_IntrRouterCfg *pCfg,
                                      uint32_t inputIntrNum,
                                      uint32_t outputIntrNum);

/**
 * \brief Create a PSIL source-to-destination thread route.
 *
 * Reads destination thread capabilities, writes the peer thread ID and credit
 * registers, then enables both threads and their realtime modes.
 *
 * \param[in] pRegs       Pointer to the PSIL configuration registers.
 * \param[in] srcThreadId Source thread identifier.
 * \param[in] dstThreadId Destination thread identifier.
 *
 * \return true on success, false otherwise.
 */
bool Sciclient_cslPsilCfgCreateRoute(const CSL_psilcfgRegs *pRegs,
                                     uint32_t srcThreadId,
                                     uint32_t dstThreadId);

/**
 * \brief Enable or disable realtime mode for a PSIL thread.
 *
 * Reads the RT_ENABLE register, modifies the enable bit, and writes
 * the result back.
 *
 * \param[in] pRegs    Pointer to the PSIL configuration registers.
 * \param[in] threadId Thread identifier.
 * \param[in] bEnable  true to enable realtime mode, false to disable.
 *
 * \return true on success, false otherwise.
 */
bool Sciclient_cslPsilCfgSetThreadRealtimeEnable(const CSL_psilcfgRegs *pRegs,
                                                 uint32_t threadId,
                                                 bool bEnable);

/**
 * \brief Read a PSIL thread register.
 *
 * Issues a PSIL read command via the CMDA/CMDB/RDATA registers and polls
 * for completion.
 *
 * \param[in]  pRegs    Pointer to the PSIL configuration registers.
 * \param[in]  threadId Thread identifier.
 * \param[in]  regId    Register identifier (CSL_PSILCFG_REG_*).
 * \param[out] pData    Pointer to store the read value.
 *
 * \return true on success, false otherwise.
 */
bool Sciclient_cslPsilCfgRead(const CSL_psilcfgRegs *pRegs,
                              uint32_t threadId,
                              uint32_t regId,
                              uint32_t *pData);

/**
 * \brief Write a PSIL thread register.
 *
 * Issues a PSIL write command via the CMDA/CMDB/WDATA registers and polls
 * for completion.
 *
 * \param[in] pRegs    Pointer to the PSIL configuration registers.
 * \param[in] threadId Thread identifier.
 * \param[in] regId    Register identifier (CSL_PSILCFG_REG_*).
 * \param[in] data     Value to write.
 *
 * \return true on success, false otherwise.
 */
bool Sciclient_cslPsilCfgWrite(const CSL_psilcfgRegs *pRegs,
                               uint32_t threadId,
                               uint32_t regId,
                               uint32_t data);

/**
 * \brief Get the data address for a secure proxy thread.
 *
 * The data region for a thread starts 4 bytes past the beginning of its
 * per-thread channel window; the first word is reserved by the proxy hardware
 * for internal tracking.
 *
 * \param[in] pSecProxyCfg Pointer to the secure proxy configuration.
 * \param[in] threadNum    Thread number.
 * \param[in] numBytes     Unused; retained for API signature compatibility.
 *
 * \return Base address of the proxy thread data region.
 */
uintptr_t Sciclient_cslSecProxyGetDataAddr(const CSL_SecProxyCfg *pSecProxyCfg,
                                           uint32_t threadNum,
                                           uint32_t numBytes);

/**
 * \brief Get the maximum message size for a secure proxy.
 *
 * On the first call the message size is read from the CONFIG register and
 * cached in the configuration structure.
 *
 * \param[in] pSecProxyCfg Pointer to the secure proxy configuration.
 *
 * \return Maximum message size in bytes.
 */
uint32_t Sciclient_cslSecProxyGetMaxMsgSize(const CSL_SecProxyCfg *pSecProxyCfg);

/**
 * \brief Get the maximum number of RAT regions.
 *
 * Reads the RTL revision from the PID register; if revision > 1 the count is
 * read from CONFIG.REGIONS, otherwise a fixed count of 16 is returned.
 *
 * \param[in] pRatRegs Pointer to the RAT registers.
 *
 * \return Maximum number of translation regions supported.
 */
uint32_t Sciclient_cslRatGetMaxRegions(const CSL_ratRegs *pRatRegs);

/**
 * \brief Check whether address translation is enabled for a RAT region.
 *
 * Reads the EN bit from the CTRL register of the specified region.
 *
 * \param[in] pRatRegs    Pointer to the RAT registers.
 * \param[in] regionIndex Zero-based index of the region to query.
 *
 * \return true if the region translation is enabled, false otherwise.
 */
bool Sciclient_cslRatIsRegionTranslationEnabled(const CSL_ratRegs *pRatRegs,
                                                uint32_t regionIndex);

/**
 * \brief Enable address translation for a RAT region.
 *
 * Reads back the currently programmed translation configuration, validates
 * alignment and overlap constraints, then sets the enable bit.
 *
 * \param[in,out] pRatRegs    Pointer to the RAT registers.
 * \param[in]     regionIndex Zero-based index of the region to enable.
 *
 * \return true on success, false otherwise.
 */
bool Sciclient_cslRatEnableRegionTranslation(CSL_ratRegs *pRatRegs,
                                             uint32_t regionIndex);

/**
 * \brief Disable address translation for a RAT region.
 *
 * Clears the enable bit for the specified region.
 *
 * \param[in,out] pRatRegs    Pointer to the RAT registers.
 * \param[in]     regionIndex Zero-based index of the region to disable.
 *
 * \return true on success, false otherwise.
 */
bool Sciclient_cslRatDisableRegionTranslation(CSL_ratRegs *pRatRegs,
                                              uint32_t regionIndex);

/**
 * \brief Configure the address translation parameters for a RAT region.
 *
 * Disables the region, programs CTRL/BASE/TRANS_L/TRANS_U registers, then
 * re-enables the region.
 *
 * \param[in,out] pRatRegs        Pointer to the RAT registers.
 * \param[in]     regionIndex     Zero-based index of the region to configure.
 * \param[in]     pTranslationCfg Pointer to the translation configuration.
 *
 * \return true on success, false otherwise.
 */
bool Sciclient_cslRatConfigRegionTranslation(CSL_ratRegs *pRatRegs,
                                             uint32_t regionIndex,
                                             CSL_RatTranslationCfgInfo *pTranslationCfg);

#if defined(BUILD_C7X)
/**
 * \brief Configure a CLEC event for C7x cluster routing.
 *
 * Performs a read/modify/write on the MRR register for the specified event
 * number, preserving the default interrupt mode bit (bit 24) at its
 * power-on-reset value.
 *
 * \param[in,out] pRegs  Pointer to the CLEC event registers.
 * \param[in]     evtNum Event number to configure.
 * \param[in]     evtCfg Pointer to the event configuration.
 *
 * \return CSL_PASS on success, CSL_EFAIL on invalid arguments.
 */
int32_t Sciclient_cslClecConfigEvent(CSL_CLEC_EVTRegs *pRegs,
                                     uint32_t evtNum,
                                     const CSL_ClecEventConfig *evtCfg);
#endif /* BUILD_C7X */

#if defined(SCICLIENT_MERGED)
/**
 * \brief Get the ARM R5 CPU identifier information.
 *
 * Reads the MPIDR register via inline assembly and extracts the CPU ID,
 * cluster group ID, and multiprocessing extension fields.
 *
 * \param[out] cpuInfo Pointer to the structure that receives CPU ID info.
 */
void Sciclient_cslArmR5GetCpuID(CSL_ArmR5CPUInfo *cpuInfo);
#endif /* SCICLIENT_MERGED */

#ifdef __cplusplus
}
#endif

#endif /* #ifndef SCICLIENT_CSL_H_ */

/** @} */
