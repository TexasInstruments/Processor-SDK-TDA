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
 *  \ingroup  IP_FMA_SMS
 *  \defgroup IP_FMA_SMS_IMPLEMENTATION SMS module Register Check Implementation
 *
 *  @{
 */

/**
 *  \file     ip_fma_sms.c
 *
 *  \brief    SMS-specific wrappers over IP_FMA Register Check.
 *
 */

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#include "ip_fma_sms.h"

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

IpFma_Status IpFma_Sms_GetDmtimerRegs(uintptr_t baseAddr, IpFma_SmsDmtimerRegs* out)
{
    IpFma_Status status = IPFMA_OK;
    IpFma_RegDesc registerDescriptorsArr[] =
    {
        { DMTIMER_TIDR,           0u, IPFMA_WIDTH_32 },
        { DMTIMER_TIOCP_CFG,      0u, IPFMA_WIDTH_32 },
        { DMTIMER_IRQ_EOI,        0u, IPFMA_WIDTH_32 },
        { DMTIMER_IRQSTATUS_RAW,  0u, IPFMA_WIDTH_32 },
        { DMTIMER_IRQSTATUS,      0u, IPFMA_WIDTH_32 },
        { DMTIMER_IRQSTATUS_SET,  0u, IPFMA_WIDTH_32 },
        { DMTIMER_IRQSTATUS_CLR,  0u, IPFMA_WIDTH_32 },
        { DMTIMER_IRQWAKEEN,      0u, IPFMA_WIDTH_32 },
        { DMTIMER_TCLR,           0u, IPFMA_WIDTH_32 },
        { DMTIMER_TCRR,           0u, IPFMA_WIDTH_32 },
        { DMTIMER_TLDR,           0u, IPFMA_WIDTH_32 },
        { DMTIMER_TTGR,           0u, IPFMA_WIDTH_32 },
        { DMTIMER_TWPS,           0u, IPFMA_WIDTH_32 },
        { DMTIMER_TMAR,           0u, IPFMA_WIDTH_32 },
        { DMTIMER_TCAR1,          0u, IPFMA_WIDTH_32 },
        { DMTIMER_TSICR,          0u, IPFMA_WIDTH_32 },
        { DMTIMER_TCAR2,          0u, IPFMA_WIDTH_32 },
        { DMTIMER_TPIR,           0u, IPFMA_WIDTH_32 },
        { DMTIMER_TNIR,           0u, IPFMA_WIDTH_32 },
        { DMTIMER_TCVR,           0u, IPFMA_WIDTH_32 },
        { DMTIMER_TOCR,           0u, IPFMA_WIDTH_32 },
        { DMTIMER_TOWR,           0u, IPFMA_WIDTH_32 }
    };

    if (NULL_PTR == out)
    {
        status = IPFMA_E_PARAM;
    }
    else
    {
        status = IpFma_GetRegsValues(baseAddr, registerDescriptorsArr, (uint32_t)(sizeof(registerDescriptorsArr) / sizeof(registerDescriptorsArr[0])));

        if (IPFMA_OK == status)
        {
            out->tidr          = registerDescriptorsArr[0].value;
            out->tiocp_cfg     = registerDescriptorsArr[1].value;
            out->irq_eoi       = registerDescriptorsArr[2].value;
            out->irqstatus_raw = registerDescriptorsArr[3].value;
            out->irqstatus     = registerDescriptorsArr[4].value;
            out->irqstatus_set = registerDescriptorsArr[5].value;
            out->irqstatus_clr = registerDescriptorsArr[6].value;
            out->irqwakeen     = registerDescriptorsArr[7].value;
            out->tclr          = registerDescriptorsArr[8].value;
            out->tcrr          = registerDescriptorsArr[9].value;
            out->tldr          = registerDescriptorsArr[10].value;
            out->ttgr          = registerDescriptorsArr[11].value;
            out->twps          = registerDescriptorsArr[12].value;
            out->tmar          = registerDescriptorsArr[13].value;
            out->tcar1         = registerDescriptorsArr[14].value;
            out->tsicr         = registerDescriptorsArr[15].value;
            out->tcar2         = registerDescriptorsArr[16].value;
            out->tpir          = registerDescriptorsArr[17].value;
            out->tnir          = registerDescriptorsArr[18].value;
            out->tcvr          = registerDescriptorsArr[19].value;
            out->tocr          = registerDescriptorsArr[20].value;
            out->towr          = registerDescriptorsArr[21].value;
        }
    }

    return status;
}

IpFma_Status IpFma_Sms_CompareDmtimerRegs(const IpFma_SmsDmtimerRegs* expected,
                                          const IpFma_SmsDmtimerRegs* actual)
{
    IpFma_Status status = IPFMA_OK;

    if ((NULL_PTR == expected) || (NULL_PTR == actual))
    {
        status = IPFMA_E_PARAM;
    }
    else if ((expected->tidr          != actual->tidr)          ||
             (expected->tiocp_cfg     != actual->tiocp_cfg)     ||
             (expected->irq_eoi       != actual->irq_eoi)       ||
             (expected->irqstatus_raw != actual->irqstatus_raw) ||
             (expected->irqstatus     != actual->irqstatus)     ||
             (expected->irqstatus_set != actual->irqstatus_set) ||
             (expected->irqstatus_clr != actual->irqstatus_clr) ||
             (expected->irqwakeen     != actual->irqwakeen)     ||
             (expected->tclr          != actual->tclr)          ||
             (expected->tcrr          != actual->tcrr)          ||
             (expected->tldr          != actual->tldr)          ||
             (expected->ttgr          != actual->ttgr)          ||
             (expected->twps          != actual->twps)          ||
             (expected->tmar          != actual->tmar)          ||
             (expected->tcar1         != actual->tcar1)         ||
             (expected->tsicr         != actual->tsicr)         ||
             (expected->tcar2         != actual->tcar2)         ||
             (expected->tpir          != actual->tpir)          ||
             (expected->tnir          != actual->tnir)          ||
             (expected->tcvr          != actual->tcvr)          ||
             (expected->tocr          != actual->tocr)          ||
             (expected->towr          != actual->towr))
    {
        status = IPFMA_E_MISMATCH;
    }
    else
    {
        status = IPFMA_OK;
    }

    return status;
}

IpFma_Status IpFma_Sms_GetRtiRegs(uintptr_t baseAddr, IpFma_SmsRtiRegs* out)
{
    IpFma_Status status = IPFMA_OK;
    IpFma_RegDesc registerDescriptorsArr[] =
    {
        { RTI_GCTRL,         0u, IPFMA_WIDTH_32 },
        { RTI_TBCTRL,        0u, IPFMA_WIDTH_32 },
        { RTI_CAPCTRL,       0u, IPFMA_WIDTH_32 },
        { RTI_COMPCTRL,      0u, IPFMA_WIDTH_32 },
        { RTI_FRC0,          0u, IPFMA_WIDTH_32 },
        { RTI_UC0,           0u, IPFMA_WIDTH_32 },
        { RTI_CPUC0,         0u, IPFMA_WIDTH_32 },
        { RTI_CAFRC0,        0u, IPFMA_WIDTH_32 },
        { RTI_CAUC0,         0u, IPFMA_WIDTH_32 },
        { RTI_FRC1,          0u, IPFMA_WIDTH_32 },
        { RTI_UC1,           0u, IPFMA_WIDTH_32 },
        { RTI_CPUC1,         0u, IPFMA_WIDTH_32 },
        { RTI_CAFRC1,        0u, IPFMA_WIDTH_32 },
        { RTI_CAUC1,         0u, IPFMA_WIDTH_32 },
        { RTI_COMP0,         0u, IPFMA_WIDTH_32 },
        { RTI_UDCP0,         0u, IPFMA_WIDTH_32 },
        { RTI_COMP1,         0u, IPFMA_WIDTH_32 },
        { RTI_UDCP1,         0u, IPFMA_WIDTH_32 },
        { RTI_COMP2,         0u, IPFMA_WIDTH_32 },
        { RTI_UDCP2,         0u, IPFMA_WIDTH_32 },
        { RTI_COMP3,         0u, IPFMA_WIDTH_32 },
        { RTI_UDCP3,         0u, IPFMA_WIDTH_32 },
        { RTI_TBLCOMP,       0u, IPFMA_WIDTH_32 },
        { RTI_TBHCOMP,       0u, IPFMA_WIDTH_32 },
        { RTI_SETINT,        0u, IPFMA_WIDTH_32 },
        { RTI_CLEARINT,      0u, IPFMA_WIDTH_32 },
        { RTI_INTFLAG,       0u, IPFMA_WIDTH_32 },
        { RTI_DWDCTRL,       0u, IPFMA_WIDTH_32 },
        { RTI_DWDPRLD,       0u, IPFMA_WIDTH_32 },
        { RTI_WDSTATUS,      0u, IPFMA_WIDTH_32 },
        { RTI_WDKEY,         0u, IPFMA_WIDTH_32 },
        { RTI_DWWDRXNCTRL,   0u, IPFMA_WIDTH_32 },
        { RTI_DWWDSIZECTRL,  0u, IPFMA_WIDTH_32 },
        { RTI_INTCLRENABLE,  0u, IPFMA_WIDTH_32 },
        { RTI_COMP0CLR,      0u, IPFMA_WIDTH_32 },
        { RTI_COMP1CLR,      0u, IPFMA_WIDTH_32 },
        { RTI_COMP2CLR,      0u, IPFMA_WIDTH_32 },
        { RTI_COMP3CLR,      0u, IPFMA_WIDTH_32 }
    };

    if (NULL_PTR == out)
    {
        status = IPFMA_E_PARAM;
    }
    else
    {
        status = IpFma_GetRegsValues(baseAddr, registerDescriptorsArr, (uint32_t)(sizeof(registerDescriptorsArr) / sizeof(registerDescriptorsArr[0])));

        if (IPFMA_OK == status)
        {
            out->gctrl        = registerDescriptorsArr[0].value;
            out->tbctrl       = registerDescriptorsArr[1].value;
            out->capctrl      = registerDescriptorsArr[2].value;
            out->compctrl     = registerDescriptorsArr[3].value;
            out->frc0         = registerDescriptorsArr[4].value;
            out->uc0          = registerDescriptorsArr[5].value;
            out->cpuc0        = registerDescriptorsArr[6].value;
            out->cafrc0       = registerDescriptorsArr[7].value;
            out->cauc0        = registerDescriptorsArr[8].value;
            out->frc1         = registerDescriptorsArr[9].value;
            out->uc1          = registerDescriptorsArr[10].value;
            out->cpuc1        = registerDescriptorsArr[11].value;
            out->cafrc1       = registerDescriptorsArr[12].value;
            out->cauc1        = registerDescriptorsArr[13].value;
            out->comp0        = registerDescriptorsArr[14].value;
            out->udcp0        = registerDescriptorsArr[15].value;
            out->comp1        = registerDescriptorsArr[16].value;
            out->udcp1        = registerDescriptorsArr[17].value;
            out->comp2        = registerDescriptorsArr[18].value;
            out->udcp2        = registerDescriptorsArr[19].value;
            out->comp3        = registerDescriptorsArr[20].value;
            out->udcp3        = registerDescriptorsArr[21].value;
            out->tblcomp      = registerDescriptorsArr[22].value;
            out->tbhcomp      = registerDescriptorsArr[23].value;
            out->setint       = registerDescriptorsArr[24].value;
            out->clearint     = registerDescriptorsArr[25].value;
            out->intflag      = registerDescriptorsArr[26].value;
            out->dwdctrl      = registerDescriptorsArr[27].value;
            out->dwdprld      = registerDescriptorsArr[28].value;
            out->wdstatus     = registerDescriptorsArr[29].value;
            out->wdkey        = registerDescriptorsArr[30].value;
            out->dwwdrxnctrl  = registerDescriptorsArr[31].value;
            out->dwwdsizectrl = registerDescriptorsArr[32].value;
            out->intclrenable = registerDescriptorsArr[33].value;
            out->comp0clr     = registerDescriptorsArr[34].value;
            out->comp1clr     = registerDescriptorsArr[35].value;
            out->comp2clr     = registerDescriptorsArr[36].value;
            out->comp3clr     = registerDescriptorsArr[37].value;
        }
    }

    return status;
}

IpFma_Status IpFma_Sms_CompareRtiRegs(const IpFma_SmsRtiRegs* expected,
                                      const IpFma_SmsRtiRegs* actual)
{
    IpFma_Status status = IPFMA_OK;

    if ((NULL_PTR == expected) || (NULL_PTR == actual))
    {
        status = IPFMA_E_PARAM;
    }
    else if ((expected->gctrl        != actual->gctrl)        ||
             (expected->tbctrl       != actual->tbctrl)       ||
             (expected->capctrl      != actual->capctrl)      ||
             (expected->compctrl     != actual->compctrl)     ||
             (expected->frc0         != actual->frc0)         ||
             (expected->uc0          != actual->uc0)          ||
             (expected->cpuc0        != actual->cpuc0)        ||
             (expected->cafrc0       != actual->cafrc0)       ||
             (expected->cauc0        != actual->cauc0)        ||
             (expected->frc1         != actual->frc1)         ||
             (expected->uc1          != actual->uc1)          ||
             (expected->cpuc1        != actual->cpuc1)        ||
             (expected->cafrc1       != actual->cafrc1)       ||
             (expected->cauc1        != actual->cauc1)        ||
             (expected->comp0        != actual->comp0)        ||
             (expected->udcp0        != actual->udcp0)        ||
             (expected->comp1        != actual->comp1)        ||
             (expected->udcp1        != actual->udcp1)        ||
             (expected->comp2        != actual->comp2)        ||
             (expected->udcp2        != actual->udcp2)        ||
             (expected->comp3        != actual->comp3)        ||
             (expected->udcp3        != actual->udcp3)        ||
             (expected->tblcomp      != actual->tblcomp)      ||
             (expected->tbhcomp      != actual->tbhcomp)      ||
             (expected->setint       != actual->setint)       ||
             (expected->clearint     != actual->clearint)     ||
             (expected->intflag      != actual->intflag)      ||
             (expected->dwdctrl      != actual->dwdctrl)      ||
             (expected->dwdprld      != actual->dwdprld)      ||
             (expected->wdstatus     != actual->wdstatus)     ||
             (expected->wdkey        != actual->wdkey)        ||
             (expected->dwwdrxnctrl  != actual->dwwdrxnctrl)  ||
             (expected->dwwdsizectrl != actual->dwwdsizectrl) ||
             (expected->intclrenable != actual->intclrenable) ||
             (expected->comp0clr     != actual->comp0clr)     ||
             (expected->comp1clr     != actual->comp1clr)     ||
             (expected->comp2clr     != actual->comp2clr)     ||
             (expected->comp3clr     != actual->comp3clr))
    {
        status = IPFMA_E_MISMATCH;
    }
    else
    {
        status = IPFMA_OK;
    }

    return status;
}

IpFma_Status IpFma_Sms_GetRtiMmrRegs(uintptr_t baseAddr, IpFma_SmsRtiMmrRegs* out)
{
    IpFma_Status status = IPFMA_OK;
    IpFma_RegDesc registerDescriptorsArr[] =
    {
        { RTI_MMR_LOCK0_KICK0,       0u, IPFMA_WIDTH_32 },
        { RTI_MMR_LOCK0_KICK1,       0u, IPFMA_WIDTH_32 },
        { RTI_MMR_WWRTI_CTRL,        0u, IPFMA_WIDTH_32 },
        { RTI_MMR_WWRTI_CLOCK_CTRL,  0u, IPFMA_WIDTH_32 }
    };

    if (NULL_PTR == out)
    {
        status = IPFMA_E_PARAM;
    }
    else
    {
        status = IpFma_GetRegsValues(baseAddr, registerDescriptorsArr, (uint32_t)(sizeof(registerDescriptorsArr) / sizeof(registerDescriptorsArr[0])));

        if (IPFMA_OK == status)
        {
            out->lock0_kick0      = registerDescriptorsArr[0].value;
            out->lock0_kick1      = registerDescriptorsArr[1].value;
            out->wwrti_ctrl       = registerDescriptorsArr[2].value;
            out->wwrti_clock_ctrl = registerDescriptorsArr[3].value;
        }
    }

    return status;
}

IpFma_Status IpFma_Sms_CompareRtiMmrRegs(const IpFma_SmsRtiMmrRegs* expected,
                                         const IpFma_SmsRtiMmrRegs* actual)
{
    IpFma_Status status = IPFMA_OK;

    if ((NULL_PTR == expected) || (NULL_PTR == actual))
    {
        status = IPFMA_E_PARAM;
    }
    else if ((expected->lock0_kick0      != actual->lock0_kick0)      ||
             (expected->lock0_kick1      != actual->lock0_kick1)      ||
             (expected->wwrti_ctrl       != actual->wwrti_ctrl)       ||
             (expected->wwrti_clock_ctrl != actual->wwrti_clock_ctrl))
    {
        status = IPFMA_E_MISMATCH;
    }
    else
    {
        status = IPFMA_OK;
    }

    return status;
}

IpFma_Status IpFma_Sms_GetPwrMmrRegs(uintptr_t baseAddr, IpFma_SmsPwrMmrRegs* out)
{
    IpFma_Status status = IPFMA_OK;
    IpFma_RegDesc registerDescriptorsArr[] =
    {
        { PWR_MMR_LOCK0_KICK0,      0u, IPFMA_WIDTH_32 },
        { PWR_MMR_LOCK0_KICK1,      0u, IPFMA_WIDTH_32 },
        { PWR_MMR_PMCTRL_SYS,       0u, IPFMA_WIDTH_32 },
        { PWR_MMR_PMCTRL_MOSC,      0u, IPFMA_WIDTH_32 },
        { PWR_MMR_PMCTRL_DMSC,      0u, IPFMA_WIDTH_32 },
        { PWR_MMR_CPU_STCALIB,      0u, IPFMA_WIDTH_32 },
        { PWR_MMR_PM_DMTIMER_CTRL,  0u, IPFMA_WIDTH_32 },
        { PWR_MMR_PM_PERMISSION,    0u, IPFMA_WIDTH_32 }
    };

    if (NULL_PTR == out)
    {
        status = IPFMA_E_PARAM;
    }
    else
    {
        status = IpFma_GetRegsValues(baseAddr, registerDescriptorsArr, (uint32_t)(sizeof(registerDescriptorsArr) / sizeof(registerDescriptorsArr[0])));

        if (IPFMA_OK == status)
        {
            out->lock0_kick0     = registerDescriptorsArr[0].value;
            out->lock0_kick1     = registerDescriptorsArr[1].value;
            out->pmctrl_sys      = registerDescriptorsArr[2].value;
            out->pmctrl_mosc     = registerDescriptorsArr[3].value;
            out->pmctrl_dmsc     = registerDescriptorsArr[4].value;
            out->cpu_stcalib     = registerDescriptorsArr[5].value;
            out->pm_dmtimer_ctrl = registerDescriptorsArr[6].value;
            out->pm_permission   = registerDescriptorsArr[7].value;
        }
    }

    return status;
}

IpFma_Status IpFma_Sms_ComparePwrMmrRegs(const IpFma_SmsPwrMmrRegs* expected,
                                         const IpFma_SmsPwrMmrRegs* actual)
{
    IpFma_Status status = IPFMA_OK;

    if ((NULL_PTR == expected) || (NULL_PTR == actual))
    {
        status = IPFMA_E_PARAM;
    }
    else if ((expected->lock0_kick0     != actual->lock0_kick0)     ||
             (expected->lock0_kick1     != actual->lock0_kick1)     ||
             (expected->pmctrl_sys      != actual->pmctrl_sys)      ||
             (expected->pmctrl_mosc     != actual->pmctrl_mosc)     ||
             (expected->pmctrl_dmsc     != actual->pmctrl_dmsc)     ||
             (expected->cpu_stcalib     != actual->cpu_stcalib)     ||
             (expected->pm_dmtimer_ctrl != actual->pm_dmtimer_ctrl) ||
             (expected->pm_permission   != actual->pm_permission))
    {
        status = IPFMA_E_MISMATCH;
    }
    else
    {
        status = IPFMA_OK;
    }

    return status;
}

/** @} */
