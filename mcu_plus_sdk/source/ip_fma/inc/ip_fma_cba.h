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
 *  \defgroup IP_FMA_CBA_H CBA Register Check Interface
 *
 *  \brief    CBA (CBASS) wrappers over the IP_FMA common register check for
 *            readback of selected static configuration registers.
 *
 *  @{
 */

/**
 *  \file     ip_fma_cba.h
 *
 *  \brief    CBA (CBASS) register readback and compare interface.
 */

#ifndef IP_FMA_CBA_H_
#define IP_FMA_CBA_H_

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "ip_fma_common.h"

/* ========================================================================== */
/*                           Macros & Typedefs                                */
/* ========================================================================== */

/** \brief Number of firewall regions in the monitored endpoint (endpoint 0,
 *         DDR_HPT, on the j722s CBASS0 FW block). */
#define IPFMA_CBA_FW_NUM_REGIONS        (16U)

/**
 * \brief CBASS ERR block register offsets (j722s TRM, from the ERR block base,
 *        e.g. CSL_CBASS0_ERR_BASE = 0x3A000000): PID @ 0x00,
 *        DESTINATION_ID @ 0x04, EOI @ 0x60.
 *
 * These are exposed in the header (unlike the FW/ISC/QoS offsets, which are
 * private to ip_fma_cba.c) because they are shared across translation units:
 * the library reads them and the example fault injector disturbs
 * DESTINATION_ID. Keeping a single definition prevents the two from diverging
 * and silently targeting different registers.
 */
#define IPFMA_CBA_ERR_PID               (0x00000000U)
#define IPFMA_CBA_ERR_DESTINATION_ID    (0x00000004U)
#define IPFMA_CBA_ERR_EOI               (0x00000060U)

/* ========================================================================== */
/*                         Structure Declarations                             */
/* ========================================================================== */

/**
 * \brief Structure representing a single configurable region for the CBA
 *        Firewall register set.
 */
typedef struct
{
    uint32_t control;
    uint32_t permission[3];
    uint32_t start_address_l;
    uint32_t start_address_h;
    uint32_t end_address_l;
    uint32_t end_address_h;
} IpFma_CbaFwRegsRegion;

/**
 * \brief Structure representing the full set of the CBA Firewall regions.
 */
typedef struct
{
    IpFma_CbaFwRegsRegion region[IPFMA_CBA_FW_NUM_REGIONS];
} IpFma_CbaFwRegs;

/**
 * \brief Structure representing the monitored CBA ISC endpoint. On j722s each
 *        ISC endpoint has a single region plus its default-control register.
 */
typedef struct
{
    uint32_t control;
    uint32_t start_address_l;
    uint32_t start_address_h;
    uint32_t end_address_l;
    uint32_t end_address_h;
    uint32_t region_def_control;
} IpFma_CbaIscRegs;

/**
 * \brief Structure representing the CBA Error static registers, sourced from
 *        the CBASS ERR block.
 */
typedef struct
{
    uint32_t pid;
    uint32_t destination_id;
    uint32_t eoi;
} IpFma_CbaErrRegs;

/**
 * \brief Structure representing the CBA QoS/MAP static registers.
 */
typedef struct
{
    uint32_t grp_map1;
    uint32_t grp_map2;
    uint32_t map0;
} IpFma_CbaMapRegs;

/**
 * \brief Structure representing a single firewall region of an endpoint for the
 *        endpoint firewall configuration check.
 *
 * The \c used flag reflects whether the region belongs to the safety-application
 * firewall configuration of that endpoint. For a used region the full
 * configuration (control, permissions and start/end addresses) is captured and
 * compared. For an unused region only the region enable register (\c control) is
 * meaningful; the remaining fields are left zeroed.
 */
typedef struct
{
    uint32_t              used;  /**< 1 if the region is used, else 0              */
    IpFma_CbaFwRegsRegion regs;  /**< CONTROL always, the rest used regions only */
} IpFma_CbaFwEpRegion;

/**
 * \brief Structure representing the firewall configuration of a single CBA
 *        endpoint for the firewall configuration check.
 */
typedef struct
{
    uint32_t numRegions;                                     /**< regions checked */
    IpFma_CbaFwEpRegion region[IPFMA_CBA_FW_NUM_REGIONS];
} IpFma_CbaFwEpRegs;

/* ========================================================================== */
/*                          Function Declarations                             */
/* ========================================================================== */

/**
 * \brief Read CBA Firewall registers into \c out.
 *
 * \param baseAddr Pointer to the base address of the group of registers.
 * \param out      Output structure to be filled with actual values.
 *
 * \return \ref IPFMA_OK on success, error code otherwise.
 */
IpFma_Status IpFma_Cba_GetFwRegs(uintptr_t baseAddr, IpFma_CbaFwRegs* out);

/**
 * \brief Compare CBA Firewall registers: \c expected vs \c actual (no HW).
 *
 * \param expected  Input structure with expected values.
 * \param actual    Input structure with actual values (from Get).
 *
 * \return \ref IPFMA_OK if all match.
 *         \ref IPFMA_E_MISMATCH on first mismatch
 *              or another error code.
 */
IpFma_Status IpFma_Cba_CompareFwRegs(const IpFma_CbaFwRegs* expected,
                                     const IpFma_CbaFwRegs* actual);

/**
 * \brief Read CBA ISC registers into \c out.
 *
 * \param baseAddr Pointer to the base address of the group of registers.
 * \param out      Output structure to be filled with actual values.
 *
 * \return \ref IPFMA_OK on success, error code otherwise.
 */
IpFma_Status IpFma_Cba_GetIscRegs(uintptr_t baseAddr, IpFma_CbaIscRegs* out);

/**
 * \brief Compare CBA ISC registers: \c expected vs \c actual (no HW).
 *
 * \param expected  Input structure with expected values.
 * \param actual    Input structure with actual values (from Get).
 *
 * \return \ref IPFMA_OK if all match.
 *         \ref IPFMA_E_MISMATCH on first mismatch
 *              or another error code.
 */
IpFma_Status IpFma_Cba_CompareIscRegs(const IpFma_CbaIscRegs* expected,
                                      const IpFma_CbaIscRegs* actual);

/**
 * \brief Read CBA Error registers into \c out.
 *
 * \param baseAddr Pointer to the base address of the group of registers.
 * \param out      Output structure to be filled with actual values.
 *
 * \return \ref IPFMA_OK on success, error code otherwise.
 */
IpFma_Status IpFma_Cba_GetErrRegs(uintptr_t baseAddr, IpFma_CbaErrRegs* out);

/**
 * \brief Compare CBA Error registers: \c expected vs \c actual (no HW).
 *
 * \param expected  Input structure with expected values.
 * \param actual    Input structure with actual values (from Get).
 *
 * \return \ref IPFMA_OK if all match.
 *         \ref IPFMA_E_MISMATCH on first mismatch
 *              or another error code.
 */
IpFma_Status IpFma_Cba_CompareErrRegs(const IpFma_CbaErrRegs* expected,
                                      const IpFma_CbaErrRegs* actual);

/**
 * \brief Check the CBASS ERR aggregator for a logged access/firewall exception.
 *
 * Reads ERR_INTR_RAW_STAT in the CBASS ERR block (j722s TRM). A set raw
 * interrupt bit means the CBASS logged an access or firewall exception -- e.g.
 * a readback that was blocked by the firewall -- so any register values read in
 * the same pass must not be trusted. This complements the value compare: the
 * compare detects a corrupted configuration, this detects a failed read.
 *
 * The check is read-only and has no side effects. For precise attribution the
 * caller should ensure the status is clear before a readback pass; clearing or
 * acknowledging the exception (EOI) is part of the system reaction and is the
 * caller's responsibility. Note it detects CBASS-logged access faults; a hard
 * read-abort that traps the CPU is a separate path handled at exception level.
 *
 * \param baseAddr Base address of the CBASS ERR block.
 *
 * \return \ref IPFMA_OK if no exception is pending,
 *         \ref IPFMA_E_IO if an access/firewall exception is logged,
 *         \ref IPFMA_E_PARAM on invalid args.
 */
IpFma_Status IpFma_Cba_CheckAccessError(uintptr_t baseAddr);

/**
 * \brief Read CBA QoS/MAP registers into \c out.
 *
 * \param baseAddr Pointer to the base address of the group of registers.
 * \param out      Output structure to be filled with actual values.
 *
 * \return \ref IPFMA_OK on success, error code otherwise.
 */
IpFma_Status IpFma_Cba_GetMapRegs(uintptr_t baseAddr, IpFma_CbaMapRegs* out);

/**
 * \brief Compare CBA QoS/MAP registers: \c expected vs \c actual (no HW).
 *
 * \param expected  Input structure with expected values.
 * \param actual    Input structure with actual values (from Get).
 *
 * \return \ref IPFMA_OK if all match.
 *         \ref IPFMA_E_MISMATCH on first mismatch
 *              or another error code.
 */
IpFma_Status IpFma_Cba_CompareMapRegs(const IpFma_CbaMapRegs* expected,
                                      const IpFma_CbaMapRegs* actual);

/**
 * \brief Read the firewall configuration of a CBA endpoint into \c out.
 *
 * The readback is driven by the declared safety-application configuration
 * \c declared: it selects how many regions are read (\c declared->numRegions)
 * and which are used (\c declared->region[i].used). Every region's CONTROL
 * (enable) register is read back; a used region is additionally read back in
 * full. The \c used flag in \c out is copied from \c declared.
 *
 * \param baseAddr    Base address of the endpoint firewall (FW) register block.
 * \param declared    Declared configuration (region count + used/unused).
 * \param out         Output structure to be filled with actual values.
 *
 * \return \ref IPFMA_OK on success, error code otherwise.
 */
IpFma_Status IpFma_Cba_GetFwEpRegs(uintptr_t baseAddr,
                                   const IpFma_CbaFwEpRegs* declared,
                                   IpFma_CbaFwEpRegs* out);

/**
 * \brief Compare CBA endpoint firewall registers: \c expected vs \c actual.
 *
 * The region enable register is compared for every region; a used region is
 * additionally compared in full.
 *
 * \param expected  Input structure with expected values.
 * \param actual    Input structure with actual values (from Get).
 *
 * \return \ref IPFMA_OK if all match, \ref IPFMA_E_MISMATCH otherwise.
 */
IpFma_Status IpFma_Cba_CompareFwEpRegs(const IpFma_CbaFwEpRegs* expected,
                                       const IpFma_CbaFwEpRegs* actual);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IP_FMA_CBA_H_ */

/** @} */
