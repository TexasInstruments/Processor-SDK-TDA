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
 *  \ingroup  IP_FMA_CBA_H
 *
 *  \file     ip_fma_cba.c
 *
 *  \brief    CBA (CBASS) static configuration register readback and compare
 *            helpers for the FW, ISC and ERR register groups, and for the
 *            endpoint firewall configuration check.
 */

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#include <drivers/hw_include/cslr.h>
#include "ip_fma_cba.h"

/* ========================================================================== */
/*                           Macros & Typedefs                                */
/* ========================================================================== */

/*
 * Offset helpers for the CBASS register groups (j722s TRM):
 *   FW  : EP stride 0x400, region stride 0x20. Endpoint 0 (DDR_HPT, at the FW
 *         block base) has 16 regions (0..15).
 *   ISC : the monitored endpoint is at the block base + 0x400, with a single
 *         region (region 0) and the region default-control register at +0x20.
 */
#define CSL_CBASS_FW_EP_REGION_CONTROL(EP, REGION)                          (0x00000000U+((EP)*0x400U)+((REGION)*0x20U))
#define CSL_CBASS_FW_EP_REGION_PERMISSION(EP, REGION, PERMISSION)           (0x00000004U+((EP)*0x400U)+((REGION)*0x20U)+((PERMISSION)*0x4U))
#define CSL_CBASS_FW_EP_REGION_START_ADDR_L(EP, REGION)                     (0x00000010U+((EP)*0x400U)+((REGION)*0x20U))
#define CSL_CBASS_FW_EP_REGION_START_ADDR_H(EP, REGION)                     (0x00000014U+((EP)*0x400U)+((REGION)*0x20U))
#define CSL_CBASS_FW_EP_REGION_END_ADDR_L(EP, REGION)                       (0x00000018U+((EP)*0x400U)+((REGION)*0x20U))
#define CSL_CBASS_FW_EP_REGION_END_ADDR_H(EP, REGION)                       (0x0000001CU+((EP)*0x400U)+((REGION)*0x20U))

#define CSL_CBASS_ISC_EP_OFFSET                                             (0x00000400U)
#define CSL_CBASS_ISC_REGION_CONTROL                                        (CSL_CBASS_ISC_EP_OFFSET + 0x00000000U)
#define CSL_CBASS_ISC_REGION_START_ADDR_L                                   (CSL_CBASS_ISC_EP_OFFSET + 0x00000010U)
#define CSL_CBASS_ISC_REGION_START_ADDR_H                                   (CSL_CBASS_ISC_EP_OFFSET + 0x00000014U)
#define CSL_CBASS_ISC_REGION_END_ADDR_L                                     (CSL_CBASS_ISC_EP_OFFSET + 0x00000018U)
#define CSL_CBASS_ISC_REGION_END_ADDR_H                                     (CSL_CBASS_ISC_EP_OFFSET + 0x0000001CU)
#define CSL_CBASS_ISC_REGION_DEF_CONTROL                                    (CSL_CBASS_ISC_EP_OFFSET + 0x00000020U)

/*
 * CBASS ERR aggregator interrupt/exception status (j722s TRM, block base
 * CSL_CBASS0_ERR_BASE = 0x3A000000): ERR_INTR_RAW_STAT @ 0x50, bit 0 (INTR)
 * latches when the CBASS logs an access/firewall exception. A set bit after a
 * readback pass means an access was blocked and the read values cannot be
 * trusted.
 */
#define CSL_CBASS_ERR_INTR_RAW_STAT                                         (0x00000050U)
#define CSL_CBASS_ERR_INTR_RAW_STAT_INTR_MASK                               (0x00000001U)

/*
 * QoS/MAP register offsets. The SDK ships no CSL_CBASS_QOS_* symbols for this
 * block, so these offsets are hand-coded and cross-checked directly against the
 * j722s TRM register map (QoS block base CSL_CBASS0_QOS_BASE = 0x45D20000).
 * The monitored endpoint is endpoint 0, A53_QUAD_WRAP_CBA_AXI_R, at the QoS
 * block base + 0x400:
 *   SLV_GRP_0_GRP_MAP1 @ 0x45D20400 (EP + 0x000)
 *   SLV_GRP_0_GRP_MAP2 @ 0x45D20404 (EP + 0x004)
 *   MAP0               @ 0x45D20500 (EP + 0x100)
 */
#define CSL_CBASS_QOS_EP_OFFSET                                              (0x00000400U)
#define CSL_CBASS_QOS_GRP_MAP1                                               (CSL_CBASS_QOS_EP_OFFSET + 0x00000000U)
#define CSL_CBASS_QOS_GRP_MAP2                                               (CSL_CBASS_QOS_EP_OFFSET + 0x00000004U)
#define CSL_CBASS_QOS_MAP0                                                   (CSL_CBASS_QOS_EP_OFFSET + 0x00000100U)

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

IpFma_Status IpFma_Cba_GetFwRegs(uintptr_t baseAddr, IpFma_CbaFwRegs* out)
{
    IpFma_Status status = IPFMA_OK;
    uint32_t baseIdx;

    /* 8 registers per region: control, permission[0..2], start L/H, end L/H.
     * Endpoint 0 (DDR_HPT) has IPFMA_CBA_FW_NUM_REGIONS regions on j722s. */
    IpFma_RegDesc registerDescriptorsArr[IPFMA_CBA_FW_NUM_REGIONS * 8U];

    if ((NULL_PTR == out))
    {
        status = IPFMA_E_PARAM;
    }
    else
    {
        for (uint8_t i = 0U; i < IPFMA_CBA_FW_NUM_REGIONS; i++)
        {
            baseIdx = (uint32_t)i * 8U;
            registerDescriptorsArr[baseIdx + 0U].offset = CSL_CBASS_FW_EP_REGION_CONTROL(0U, i);
            registerDescriptorsArr[baseIdx + 1U].offset = CSL_CBASS_FW_EP_REGION_PERMISSION(0U, i, 0U);
            registerDescriptorsArr[baseIdx + 2U].offset = CSL_CBASS_FW_EP_REGION_PERMISSION(0U, i, 1U);
            registerDescriptorsArr[baseIdx + 3U].offset = CSL_CBASS_FW_EP_REGION_PERMISSION(0U, i, 2U);
            registerDescriptorsArr[baseIdx + 4U].offset = CSL_CBASS_FW_EP_REGION_START_ADDR_L(0U, i);
            registerDescriptorsArr[baseIdx + 5U].offset = CSL_CBASS_FW_EP_REGION_START_ADDR_H(0U, i);
            registerDescriptorsArr[baseIdx + 6U].offset = CSL_CBASS_FW_EP_REGION_END_ADDR_L(0U, i);
            registerDescriptorsArr[baseIdx + 7U].offset = CSL_CBASS_FW_EP_REGION_END_ADDR_H(0U, i);
            for (uint32_t k = 0U; k < 8U; k++)
            {
                registerDescriptorsArr[baseIdx + k].value = 0U;
                registerDescriptorsArr[baseIdx + k].width = IPFMA_WIDTH_32;
            }
        }

        status = IpFma_GetRegsValues(baseAddr, registerDescriptorsArr,
                                    (uint32_t)(sizeof(registerDescriptorsArr) / sizeof(registerDescriptorsArr[0])));

        if (IPFMA_OK == status)
        {
            for (uint8_t i = 0U; i < IPFMA_CBA_FW_NUM_REGIONS; i++)
            {
                out->region[i].control           = registerDescriptorsArr[(i*8U)+0U].value;
                for (uint8_t j = 0U; j < 3U; j++)
                {
                    out->region[i].permission[j] = registerDescriptorsArr[(i*8U)+(j+1U)].value;
                }
                out->region[i].start_address_l    = registerDescriptorsArr[(i*8U)+4U].value;
                out->region[i].start_address_h    = registerDescriptorsArr[(i*8U)+5U].value;
                out->region[i].end_address_l      = registerDescriptorsArr[(i*8U)+6U].value;
                out->region[i].end_address_h      = registerDescriptorsArr[(i*8U)+7U].value;
            }
        }
    }

    return status;
}

IpFma_Status IpFma_Cba_CompareFwRegs(const IpFma_CbaFwRegs* expected,
                                     const IpFma_CbaFwRegs* actual)
{
    IpFma_Status status = IPFMA_OK;

    if ((NULL_PTR == expected) || (NULL_PTR == actual))
    {
        status = IPFMA_E_PARAM;
    }
    else
    {
        for (uint8_t i = 0U; i < IPFMA_CBA_FW_NUM_REGIONS; i++)
        {
            if ((IPFMA_OK == status) && (expected->region[i].control != actual->region[i].control))
            {
                status = IPFMA_E_MISMATCH;
            }
            for (uint8_t j = 0U; j < 3U; j++)
            {
                if((IPFMA_OK == status) && (expected->region[i].permission[j] != actual->region[i].permission[j]))
                {
                    status = IPFMA_E_MISMATCH;
                }
            }
            if ((IPFMA_OK == status) && (expected->region[i].start_address_l != actual->region[i].start_address_l))
            {
                status = IPFMA_E_MISMATCH;
            }
            if ((IPFMA_OK == status) && (expected->region[i].start_address_h != actual->region[i].start_address_h))
            {
                status = IPFMA_E_MISMATCH;
            }
            if ((IPFMA_OK == status) && (expected->region[i].end_address_l != actual->region[i].end_address_l))
            {
                status = IPFMA_E_MISMATCH;
            }
            if ((IPFMA_OK == status) && (expected->region[i].end_address_h != actual->region[i].end_address_h))
            {
                status = IPFMA_E_MISMATCH;
            }
        }
    }

    return status;
}

IpFma_Status IpFma_Cba_GetIscRegs(uintptr_t baseAddr, IpFma_CbaIscRegs* out)
{
    IpFma_Status status = IPFMA_OK;

    IpFma_RegDesc registerDescriptorsArr[] =
    {
        { CSL_CBASS_ISC_REGION_CONTROL,      0U, IPFMA_WIDTH_32 },
        { CSL_CBASS_ISC_REGION_START_ADDR_L, 0U, IPFMA_WIDTH_32 },
        { CSL_CBASS_ISC_REGION_START_ADDR_H, 0U, IPFMA_WIDTH_32 },
        { CSL_CBASS_ISC_REGION_END_ADDR_L,   0U, IPFMA_WIDTH_32 },
        { CSL_CBASS_ISC_REGION_END_ADDR_H,   0U, IPFMA_WIDTH_32 },
        { CSL_CBASS_ISC_REGION_DEF_CONTROL,  0U, IPFMA_WIDTH_32 }
    };

    if ((NULL_PTR == out))
    {
        status = IPFMA_E_PARAM;
    }
    else
    {
        status = IpFma_GetRegsValues(baseAddr, registerDescriptorsArr,
                                    (uint32_t)(sizeof(registerDescriptorsArr) / sizeof(registerDescriptorsArr[0])));

        if (IPFMA_OK == status)
        {
            out->control            = registerDescriptorsArr[0U].value;
            out->start_address_l    = registerDescriptorsArr[1U].value;
            out->start_address_h    = registerDescriptorsArr[2U].value;
            out->end_address_l      = registerDescriptorsArr[3U].value;
            out->end_address_h      = registerDescriptorsArr[4U].value;
            out->region_def_control = registerDescriptorsArr[5U].value;
        }
    }

    return status;
}

IpFma_Status IpFma_Cba_CompareIscRegs(const IpFma_CbaIscRegs* expected,
                                      const IpFma_CbaIscRegs* actual)
{
    IpFma_Status status = IPFMA_OK;

    if ((NULL_PTR == expected) || (NULL_PTR == actual))
    {
        status = IPFMA_E_PARAM;
    }
    else
    {
        if ((IPFMA_OK == status) && (expected->control != actual->control))
        {
            status = IPFMA_E_MISMATCH;
        }
        if ((IPFMA_OK == status) && (expected->start_address_l != actual->start_address_l))
        {
            status = IPFMA_E_MISMATCH;
        }
        if ((IPFMA_OK == status) && (expected->start_address_h != actual->start_address_h))
        {
            status = IPFMA_E_MISMATCH;
        }
        if ((IPFMA_OK == status) && (expected->end_address_l != actual->end_address_l))
        {
            status = IPFMA_E_MISMATCH;
        }
        if ((IPFMA_OK == status) && (expected->end_address_h != actual->end_address_h))
        {
            status = IPFMA_E_MISMATCH;
        }
        if ((IPFMA_OK == status) && (expected->region_def_control != actual->region_def_control))
        {
            status = IPFMA_E_MISMATCH;
        }
    }

    return status;
}

IpFma_Status IpFma_Cba_GetErrRegs(uintptr_t baseAddr, IpFma_CbaErrRegs* out)
{
    IpFma_Status status = IPFMA_OK;

    IpFma_RegDesc registerDescriptorsArr[] =
    {
        { IPFMA_CBA_ERR_PID,            0U, IPFMA_WIDTH_32 },
        { IPFMA_CBA_ERR_DESTINATION_ID, 0U, IPFMA_WIDTH_32 },
        { IPFMA_CBA_ERR_EOI,            0U, IPFMA_WIDTH_32 }
    };

    if ((NULL_PTR == out))
    {
        status = IPFMA_E_PARAM;
    }
    else
    {
        status = IpFma_GetRegsValues(baseAddr, registerDescriptorsArr,
                                    (uint32_t)(sizeof(registerDescriptorsArr) / sizeof(registerDescriptorsArr[0])));

        if (IPFMA_OK == status)
        {
            out->pid            = registerDescriptorsArr[0U].value;
            out->destination_id = registerDescriptorsArr[1U].value;
            out->eoi            = registerDescriptorsArr[2U].value;
        }
    }

    return status;
}

IpFma_Status IpFma_Cba_CompareErrRegs(const IpFma_CbaErrRegs* expected,
                                      const IpFma_CbaErrRegs* actual)
{
    IpFma_Status status = IPFMA_OK;

    if ((NULL_PTR == expected) || (NULL_PTR == actual))
    {
        status = IPFMA_E_PARAM;
    }
    else
    {
        if ((expected->pid != actual->pid) ||
            (expected->destination_id != actual->destination_id) ||
            (expected->eoi != actual->eoi))
        {
            status = IPFMA_E_MISMATCH;
        }
    }

    return status;
}

IpFma_Status IpFma_Cba_CheckAccessError(uintptr_t baseAddr)
{
    IpFma_Status status = IPFMA_OK;

    IpFma_RegDesc statReg =
    {
        CSL_CBASS_ERR_INTR_RAW_STAT, 0U, IPFMA_WIDTH_32
    };

    if ((uintptr_t)0U == baseAddr)
    {
        status = IPFMA_E_PARAM;
    }
    else
    {
        status = IpFma_GetRegsValues(baseAddr, &statReg, 1U);

        if (IPFMA_OK == status)
        {
            /* A latched raw interrupt means the CBASS logged an access/firewall
             * exception during the preceding readback; the values read in that
             * pass cannot be trusted. Report it as a hardware read error. */
            if (0U != (statReg.value & CSL_CBASS_ERR_INTR_RAW_STAT_INTR_MASK))
            {
                status = IPFMA_E_IO;
            }
        }
    }

    return status;
}

IpFma_Status IpFma_Cba_GetMapRegs(uintptr_t baseAddr, IpFma_CbaMapRegs* out)
{
    IpFma_Status status = IPFMA_OK;

    IpFma_RegDesc registerDescriptorsArr[] =
    {
        { CSL_CBASS_QOS_GRP_MAP1, 0U, IPFMA_WIDTH_32 },
        { CSL_CBASS_QOS_GRP_MAP2, 0U, IPFMA_WIDTH_32 },
        { CSL_CBASS_QOS_MAP0,     0U, IPFMA_WIDTH_32 }
    };

    if ((NULL_PTR == out))
    {
        status = IPFMA_E_PARAM;
    }
    else
    {
        status = IpFma_GetRegsValues(baseAddr, registerDescriptorsArr,
                                    (uint32_t)(sizeof(registerDescriptorsArr) / sizeof(registerDescriptorsArr[0])));

        if (IPFMA_OK == status)
        {
            out->grp_map1 = registerDescriptorsArr[0U].value;
            out->grp_map2 = registerDescriptorsArr[1U].value;
            out->map0     = registerDescriptorsArr[2U].value;
        }
    }

    return status;
}

IpFma_Status IpFma_Cba_CompareMapRegs(const IpFma_CbaMapRegs* expected,
                                      const IpFma_CbaMapRegs* actual)
{
    IpFma_Status status = IPFMA_OK;

    if ((NULL_PTR == expected) || (NULL_PTR == actual))
    {
        status = IPFMA_E_PARAM;
    }
    else
    {
        if ((expected->grp_map1 != actual->grp_map1) ||
            (expected->grp_map2 != actual->grp_map2) ||
            (expected->map0 != actual->map0))
        {
            status = IPFMA_E_MISMATCH;
        }
    }

    return status;
}

IpFma_Status IpFma_Cba_GetFwEpRegs(uintptr_t baseAddr,
                                   const IpFma_CbaFwEpRegs* declared,
                                   IpFma_CbaFwEpRegs* out)
{
    IpFma_Status status = IPFMA_OK;

    IpFma_CbaFwEpRegion* region;

    IpFma_RegDesc controlDesc;
    IpFma_RegDesc regDescArr[7];

    if ((NULL_PTR == out) || (NULL_PTR == declared) ||
        ((uintptr_t)0U == baseAddr) ||
        (0U == declared->numRegions) ||
        (declared->numRegions > IPFMA_CBA_FW_NUM_REGIONS))
    {
        status = IPFMA_E_PARAM;
    }
    else
    {
        out->numRegions = declared->numRegions;

        for (uint32_t i = 0U; (IPFMA_OK == status) && (i < declared->numRegions); i++)
        {
            region = &out->region[i];

            /* Always read back the region enable (CONTROL) register. */
            controlDesc.offset = CSL_CBASS_FW_EP_REGION_CONTROL(0U, i);
            controlDesc.value  = 0U;
            controlDesc.width  = IPFMA_WIDTH_32;

            status = IpFma_GetRegsValues(baseAddr, &controlDesc, 1U);

            if (IPFMA_OK == status)
            {
                region->regs.control = (uint32_t)controlDesc.value;
                /*
                 * The used/unused classification comes from the declared
                 * safety-application configuration, not from the live enable
                 * bit: an endpoint may carry other (QM) firewall config that is
                 * not part of the safety application.
                 */
                region->used = declared->region[i].used;

                region->regs.permission[0]   = 0U;
                region->regs.permission[1]   = 0U;
                region->regs.permission[2]   = 0U;
                region->regs.start_address_l = 0U;
                region->regs.start_address_h = 0U;
                region->regs.end_address_l   = 0U;
                region->regs.end_address_h   = 0U;

                /*
                 * The firewall test of the endpoint reflects the safety
                 * application firewall configuration: a used region is read
                 * back in full, an unused region only through its enable
                 * register (already captured above).
                 */
                if (1U == region->used)
                {
                    regDescArr[0].offset = CSL_CBASS_FW_EP_REGION_PERMISSION(0U, i, 0U);
                    regDescArr[1].offset = CSL_CBASS_FW_EP_REGION_PERMISSION(0U, i, 1U);
                    regDescArr[2].offset = CSL_CBASS_FW_EP_REGION_PERMISSION(0U, i, 2U);
                    regDescArr[3].offset = CSL_CBASS_FW_EP_REGION_START_ADDR_L(0U, i);
                    regDescArr[4].offset = CSL_CBASS_FW_EP_REGION_START_ADDR_H(0U, i);
                    regDescArr[5].offset = CSL_CBASS_FW_EP_REGION_END_ADDR_L(0U, i);
                    regDescArr[6].offset = CSL_CBASS_FW_EP_REGION_END_ADDR_H(0U, i);

                    for (uint32_t k = 0U; k < (uint32_t)(sizeof(regDescArr) / sizeof(regDescArr[0])); k++)
                    {
                        regDescArr[k].value = 0U;
                        regDescArr[k].width = IPFMA_WIDTH_32;
                    }

                    status = IpFma_GetRegsValues(baseAddr, regDescArr,
                                (uint32_t)(sizeof(regDescArr) / sizeof(regDescArr[0])));

                    if (IPFMA_OK == status)
                    {
                        region->regs.permission[0]   = (uint32_t)regDescArr[0].value;
                        region->regs.permission[1]   = (uint32_t)regDescArr[1].value;
                        region->regs.permission[2]   = (uint32_t)regDescArr[2].value;
                        region->regs.start_address_l = (uint32_t)regDescArr[3].value;
                        region->regs.start_address_h = (uint32_t)regDescArr[4].value;
                        region->regs.end_address_l   = (uint32_t)regDescArr[5].value;
                        region->regs.end_address_h   = (uint32_t)regDescArr[6].value;
                    }
                }
            }
        }
    }

    return status;
}

IpFma_Status IpFma_Cba_CompareFwEpRegs(const IpFma_CbaFwEpRegs* expected,
                                       const IpFma_CbaFwEpRegs* actual)
{
    IpFma_Status status = IPFMA_OK;

    const IpFma_CbaFwEpRegion* exp;
    const IpFma_CbaFwEpRegion* act;

    if ((NULL_PTR == expected) || (NULL_PTR == actual))
    {
        status = IPFMA_E_PARAM;
    }
    else if (expected->numRegions != actual->numRegions)
    {
        status = IPFMA_E_MISMATCH;
    }
    else
    {
        for (uint32_t i = 0U; i < expected->numRegions; i++)
        {
            exp = &expected->region[i];
            act = &actual->region[i];

            /* The region enable register is compared for every region. */
            if ((IPFMA_OK == status) && (exp->regs.control != act->regs.control))
            {
                status = IPFMA_E_MISMATCH;
            }

            /* Used regions are additionally compared in full. */
            if (1U == exp->used)
            {
                for (uint8_t j = 0U; j < 3U; j++)
                {
                    if ((IPFMA_OK == status) && (exp->regs.permission[j] != act->regs.permission[j]))
                    {
                        status = IPFMA_E_MISMATCH;
                    }
                }
                if ((IPFMA_OK == status) && (exp->regs.start_address_l != act->regs.start_address_l))
                {
                    status = IPFMA_E_MISMATCH;
                }
                if ((IPFMA_OK == status) && (exp->regs.start_address_h != act->regs.start_address_h))
                {
                    status = IPFMA_E_MISMATCH;
                }
                if ((IPFMA_OK == status) && (exp->regs.end_address_l != act->regs.end_address_l))
                {
                    status = IPFMA_E_MISMATCH;
                }
                if ((IPFMA_OK == status) && (exp->regs.end_address_h != act->regs.end_address_h))
                {
                    status = IPFMA_E_MISMATCH;
                }
            }
        }
    }

    return status;
}
