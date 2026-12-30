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
 *  \defgroup IP_FMA_SMS SMS module Register Check Wrappers
 */

/**
 *  \ingroup  IP_FMA_SMS
 *  \defgroup IP_FMA_SMS_INTERFACE SMS module Register Check Interface
 *
 *  @{
 */

/**
 *  \file     ip_fma_sms.h
 *
 *  \brief    SMS-specific wrappers over IP_FMA Register Check.
 *
 *            SMS (Security Management Subsystem) hosts the TIFS private
 *            DMTIMER, Windowed Watchdog RTI and Power/RTI MMR registers whose
 *            configuration is set at boot time. These wrappers read back and
 *            compare that configuration against a captured Golden Reference.
 */

#ifndef IP_FMA_SMS_H_
#define IP_FMA_SMS_H_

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

/**
 * \name TIFS DMTIMER register offsets
 * @{
 */
#define DMTIMER_TIDR            ((uint32_t)0x00U)
#define DMTIMER_TIOCP_CFG       ((uint32_t)0x10U)
#define DMTIMER_IRQ_EOI         ((uint32_t)0x20U)
#define DMTIMER_IRQSTATUS_RAW   ((uint32_t)0x24U)
#define DMTIMER_IRQSTATUS       ((uint32_t)0x28U)
#define DMTIMER_IRQSTATUS_SET   ((uint32_t)0x2CU)
#define DMTIMER_IRQSTATUS_CLR   ((uint32_t)0x30U)
#define DMTIMER_IRQWAKEEN       ((uint32_t)0x34U)
#define DMTIMER_TCLR            ((uint32_t)0x38U)
#define DMTIMER_TCRR            ((uint32_t)0x3CU)
#define DMTIMER_TLDR            ((uint32_t)0x40U)
#define DMTIMER_TTGR            ((uint32_t)0x44U)
#define DMTIMER_TWPS            ((uint32_t)0x48U)
#define DMTIMER_TMAR            ((uint32_t)0x4CU)
#define DMTIMER_TCAR1           ((uint32_t)0x50U)
#define DMTIMER_TSICR           ((uint32_t)0x54U)
#define DMTIMER_TCAR2           ((uint32_t)0x58U)
#define DMTIMER_TPIR            ((uint32_t)0x5CU)
#define DMTIMER_TNIR            ((uint32_t)0x60U)
#define DMTIMER_TCVR            ((uint32_t)0x64U)
#define DMTIMER_TOCR            ((uint32_t)0x68U)
#define DMTIMER_TOWR            ((uint32_t)0x6CU)
/** @} */

/**
 * \name TIFS WDT RTI register offsets
 * @{
 */
#define RTI_GCTRL               ((uint32_t)0x00U)
#define RTI_TBCTRL              ((uint32_t)0x04U)
#define RTI_CAPCTRL             ((uint32_t)0x08U)
#define RTI_COMPCTRL            ((uint32_t)0x0CU)
#define RTI_FRC0                ((uint32_t)0x10U)
#define RTI_UC0                 ((uint32_t)0x14U)
#define RTI_CPUC0               ((uint32_t)0x18U)
#define RTI_CAFRC0              ((uint32_t)0x20U)
#define RTI_CAUC0               ((uint32_t)0x24U)
#define RTI_FRC1                ((uint32_t)0x30U)
#define RTI_UC1                 ((uint32_t)0x34U)
#define RTI_CPUC1               ((uint32_t)0x38U)
#define RTI_CAFRC1              ((uint32_t)0x40U)
#define RTI_CAUC1               ((uint32_t)0x44U)
#define RTI_COMP0               ((uint32_t)0x50U)
#define RTI_UDCP0               ((uint32_t)0x54U)
#define RTI_COMP1               ((uint32_t)0x58U)
#define RTI_UDCP1               ((uint32_t)0x5CU)
#define RTI_COMP2               ((uint32_t)0x60U)
#define RTI_UDCP2               ((uint32_t)0x64U)
#define RTI_COMP3               ((uint32_t)0x68U)
#define RTI_UDCP3               ((uint32_t)0x6CU)
#define RTI_TBLCOMP             ((uint32_t)0x70U)
#define RTI_TBHCOMP             ((uint32_t)0x74U)
#define RTI_SETINT              ((uint32_t)0x80U)
#define RTI_CLEARINT            ((uint32_t)0x84U)
#define RTI_INTFLAG             ((uint32_t)0x88U)
#define RTI_DWDCTRL             ((uint32_t)0x90U)
#define RTI_DWDPRLD             ((uint32_t)0x94U)
#define RTI_WDSTATUS            ((uint32_t)0x98U)
#define RTI_WDKEY               ((uint32_t)0x9CU)
#define RTI_DWWDRXNCTRL         ((uint32_t)0xA4U)
#define RTI_DWWDSIZECTRL        ((uint32_t)0xA8U)
#define RTI_INTCLRENABLE        ((uint32_t)0xACU)
#define RTI_COMP0CLR            ((uint32_t)0xB0U)
#define RTI_COMP1CLR            ((uint32_t)0xB4U)
#define RTI_COMP2CLR            ((uint32_t)0xB8U)
#define RTI_COMP3CLR            ((uint32_t)0xBCU)
/** @} */

/**
 * \name TIFS RTI MMR register offsets
 * @{
 */
#define RTI_MMR_LOCK0_KICK0         ((uint32_t)0x020U)
#define RTI_MMR_LOCK0_KICK1         ((uint32_t)0x024U)
#define RTI_MMR_WWRTI_CTRL          ((uint32_t)0x040U)
#define RTI_MMR_WWRTI_CLOCK_CTRL    ((uint32_t)0x050U)
/** @} */

/**
 * \name TIFS PWR MMR register offsets
 * @{
 */
#define PWR_MMR_LOCK0_KICK0     ((uint32_t)0x020U)
#define PWR_MMR_LOCK0_KICK1     ((uint32_t)0x024U)
#define PWR_MMR_PMCTRL_SYS      ((uint32_t)0x080U)
#define PWR_MMR_PMCTRL_MOSC     ((uint32_t)0x090U)
#define PWR_MMR_PMCTRL_DMSC     ((uint32_t)0x094U)
#define PWR_MMR_CPU_STCALIB     ((uint32_t)0x140U)
#define PWR_MMR_PM_DMTIMER_CTRL ((uint32_t)0x200U)
#define PWR_MMR_PM_PERMISSION   ((uint32_t)0x300U)
/** @} */

/* ========================================================================== */
/*                         Structure Declarations                             */
/* ========================================================================== */

/**
 * \brief TIFS DMTIMER register snapshot/expected set.
 */
typedef struct
{
    uint32_t tidr;
    uint32_t tiocp_cfg;
    uint32_t irq_eoi;
    uint32_t irqstatus_raw;
    uint32_t irqstatus;
    uint32_t irqstatus_set;
    uint32_t irqstatus_clr;
    uint32_t irqwakeen;
    uint32_t tclr;
    uint32_t tcrr;
    uint32_t tldr;
    uint32_t ttgr;
    uint32_t twps;
    uint32_t tmar;
    uint32_t tcar1;
    uint32_t tsicr;
    uint32_t tcar2;
    uint32_t tpir;
    uint32_t tnir;
    uint32_t tcvr;
    uint32_t tocr;
    uint32_t towr;
} IpFma_SmsDmtimerRegs;

/**
 * \brief TIFS Windowed Watchdog RTI register snapshot/expected set.
 */
typedef struct
{
    uint32_t gctrl;
    uint32_t tbctrl;
    uint32_t capctrl;
    uint32_t compctrl;
    uint32_t frc0;
    uint32_t uc0;
    uint32_t cpuc0;
    uint32_t cafrc0;
    uint32_t cauc0;
    uint32_t frc1;
    uint32_t uc1;
    uint32_t cpuc1;
    uint32_t cafrc1;
    uint32_t cauc1;
    uint32_t comp0;
    uint32_t udcp0;
    uint32_t comp1;
    uint32_t udcp1;
    uint32_t comp2;
    uint32_t udcp2;
    uint32_t comp3;
    uint32_t udcp3;
    uint32_t tblcomp;
    uint32_t tbhcomp;
    uint32_t setint;
    uint32_t clearint;
    uint32_t intflag;
    uint32_t dwdctrl;
    uint32_t dwdprld;
    uint32_t wdstatus;
    uint32_t wdkey;
    uint32_t dwwdrxnctrl;
    uint32_t dwwdsizectrl;
    uint32_t intclrenable;
    uint32_t comp0clr;
    uint32_t comp1clr;
    uint32_t comp2clr;
    uint32_t comp3clr;
} IpFma_SmsRtiRegs;

/**
 * \brief TIFS RTI MMR register snapshot/expected set.
 */
typedef struct
{
    uint32_t lock0_kick0;
    uint32_t lock0_kick1;
    uint32_t wwrti_ctrl;
    uint32_t wwrti_clock_ctrl;
} IpFma_SmsRtiMmrRegs;

/**
 * \brief TIFS PWR MMR register snapshot/expected set.
 */
typedef struct
{
    uint32_t lock0_kick0;
    uint32_t lock0_kick1;
    uint32_t pmctrl_sys;
    uint32_t pmctrl_mosc;
    uint32_t pmctrl_dmsc;
    uint32_t cpu_stcalib;
    uint32_t pm_dmtimer_ctrl;
    uint32_t pm_permission;
} IpFma_SmsPwrMmrRegs;

/* ========================================================================== */
/*                          Function Declarations                             */
/* ========================================================================== */

/**
 * \brief Read a TIFS DMTIMER instance register set into \c out.
 *
 * \param baseAddr Base address of the DMTIMER instance.
 * \param out      Output structure to be filled with actual values.
 *
 * \return \ref IPFMA_OK on success, error code otherwise.
 */
IpFma_Status IpFma_Sms_GetDmtimerRegs(uintptr_t baseAddr, IpFma_SmsDmtimerRegs* out);

/**
 * \brief Compare TIFS DMTIMER registers: \c expected vs \c actual (no HW).
 *
 * \param expected  Input structure with expected values.
 * \param actual    Input structure with actual values (from Get).
 *
 * \return \ref IPFMA_OK if all match, \ref IPFMA_E_MISMATCH on first mismatch
 *         or another error code.
 */
IpFma_Status IpFma_Sms_CompareDmtimerRegs(const IpFma_SmsDmtimerRegs* expected,
                                          const IpFma_SmsDmtimerRegs* actual);

/**
 * \brief Read the TIFS Windowed Watchdog RTI register set into \c out.
 *
 * \param baseAddr Base address of the WDT RTI instance.
 * \param out      Output structure to be filled with actual values.
 *
 * \return \ref IPFMA_OK on success, error code otherwise.
 */
IpFma_Status IpFma_Sms_GetRtiRegs(uintptr_t baseAddr, IpFma_SmsRtiRegs* out);

/**
 * \brief Compare TIFS WDT RTI registers: \c expected vs \c actual (no HW).
 *
 * \param expected  Input structure with expected values.
 * \param actual    Input structure with actual values (from Get).
 *
 * \return \ref IPFMA_OK if all match, \ref IPFMA_E_MISMATCH on first mismatch
 *         or another error code.
 */
IpFma_Status IpFma_Sms_CompareRtiRegs(const IpFma_SmsRtiRegs* expected,
                                      const IpFma_SmsRtiRegs* actual);

/**
 * \brief Read the TIFS RTI MMR register set into \c out.
 *
 * \param baseAddr Base address of the RTI MMR region.
 * \param out      Output structure to be filled with actual values.
 *
 * \return \ref IPFMA_OK on success, error code otherwise.
 */
IpFma_Status IpFma_Sms_GetRtiMmrRegs(uintptr_t baseAddr, IpFma_SmsRtiMmrRegs* out);

/**
 * \brief Compare TIFS RTI MMR registers: \c expected vs \c actual (no HW).
 *
 * \param expected  Input structure with expected values.
 * \param actual    Input structure with actual values (from Get).
 *
 * \return \ref IPFMA_OK if all match, \ref IPFMA_E_MISMATCH on first mismatch
 *         or another error code.
 */
IpFma_Status IpFma_Sms_CompareRtiMmrRegs(const IpFma_SmsRtiMmrRegs* expected,
                                         const IpFma_SmsRtiMmrRegs* actual);

/**
 * \brief Read the TIFS PWR MMR register set into \c out.
 *
 * \param baseAddr Base address of the PWR MMR region.
 * \param out      Output structure to be filled with actual values.
 *
 * \return \ref IPFMA_OK on success, error code otherwise.
 */
IpFma_Status IpFma_Sms_GetPwrMmrRegs(uintptr_t baseAddr, IpFma_SmsPwrMmrRegs* out);

/**
 * \brief Compare TIFS PWR MMR registers: \c expected vs \c actual (no HW).
 *
 * \param expected  Input structure with expected values.
 * \param actual    Input structure with actual values (from Get).
 *
 * \return \ref IPFMA_OK if all match, \ref IPFMA_E_MISMATCH on first mismatch
 *         or another error code.
 */
IpFma_Status IpFma_Sms_ComparePwrMmrRegs(const IpFma_SmsPwrMmrRegs* expected,
                                         const IpFma_SmsPwrMmrRegs* actual);

/* ========================================================================== */
/*                       Static Function Definitions                          */
/* ========================================================================== */

/* None */

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IP_FMA_SMS_H_ */

/** @} */
