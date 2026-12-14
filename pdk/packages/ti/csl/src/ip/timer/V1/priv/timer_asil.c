/*
 *  Copyright (C) 2026 Texas Instruments Incorporated - http://www.ti.com/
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
 *
 */

/**
 *  \file  timer_asil.c
 *
 *  \brief Timer APIs.
 *
 *   This file contains the API used directly by TimerP OSAL Module.
 */

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */
#include <stdint.h>
#include <ti/csl/csl.h>
#include <ti/csl/cslr_timer.h>
#include <ti/csl/src/ip/timer/V1/timer.h>
#include <ti/csl/hw_types.h>

/* ========================================================================== */
/*                      Internal Function Declarations                        */
/* ========================================================================== */

/**
 * \brief   This function will check for write POSTED status
 *
 * \param   reg          Register whose status has to be checked
 *
 *    'reg' can take the following values \n
 *    TIMER_WRITE_POST_TCLR - Timer Control register \n
 *    TIMER_WRITE_POST_TCRR - Timer Counter register \n
 *    TIMER_WRITE_POST_TLDR - Timer Load register \n
 *    TIMER_WRITE_POST_TTGR - Timer Trigger register \n
 *    TIMER_WRITE_POST_TMAR - Timer Match register \n
 *
 * \param   baseAddr       Base Address of the Timer Module Register.
 *
 * \return  None.
 *
 **/
static inline int32_t TimerWaitForWrite(uint32_t reg, uintptr_t baseAddr);

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

/**
 * Requirement: REQ_TAG(PDK-6041)
 * Design: did_csl_dmtimer
 */

int32_t TIMERIntDisable(uintptr_t baseAddr, uint32_t intFlags)
{
    int32_t retVal = CSL_EBADARGS;
    uint32_t flags = intFlags & (TIMER_INT_TCAR_EN_FLAG |
                                 TIMER_INT_OVF_EN_FLAG |
                                 TIMER_INT_MAT_EN_FLAG);

    if (((uintptr_t)(0U) != baseAddr) &&
        ((uint32_t)(0U)  != flags))
    {
        /* Disable the Timer interrupts represented by intFlags */
        HW_WR_REG32((uintptr_t)(baseAddr + TIMER_IRQENABLE_CLR), flags);
        retVal = CSL_PASS;
    }
    return (retVal);
}

/**
 * Requirement: REQ_TAG(PDK-6041)
 * Design: did_csl_dmtimer
 */

int32_t TIMERIntStatusClear(uintptr_t baseAddr, uint32_t intFlags)
{
    int32_t retVal = CSL_EBADARGS;
    uint32_t flags = intFlags & (TIMER_IRQSTATUS_TCAR_IT_FLAG_MASK |
                                 TIMER_IRQSTATUS_OVF_IT_FLAG_MASK |
                                 TIMER_IRQSTATUS_MAT_IT_FLAG_MASK);

    if (((uintptr_t)(0U) != baseAddr) &&
        ((uint32_t)(0U)  != flags))
    {
        /* Clear the interrupt status from IRQSTATUS register */
        HW_WR_REG32((uintptr_t)(baseAddr + TIMER_IRQSTATUS), flags);
        retVal = CSL_PASS;
    }
    return (retVal);
}

/**
 * Requirement: REQ_TAG(PDK-6041)
 * Design: did_csl_dmtimer
 */

int32_t TIMERIntEnable(uintptr_t baseAddr, uint32_t intFlags)
{
    int32_t retVal = CSL_EBADARGS;
    uint32_t flags = intFlags & (TIMER_INT_TCAR_EN_FLAG |
                                 TIMER_INT_OVF_EN_FLAG |
                                 TIMER_INT_MAT_EN_FLAG);

    if (((uintptr_t)(0U) != baseAddr) &&
        ((uint32_t)(0U)  != flags))
    {
        /* Enable the Timer interrupts represented by intFlags */
        HW_WR_REG32((uintptr_t)(baseAddr + TIMER_IRQENABLE_SET), flags);
        retVal = CSL_PASS;
    }
    return(retVal);
}

/**
 * Requirement: REQ_TAG(PDK-6041)
 * Design: did_csl_dmtimer
 */

int32_t TIMERDisable(uintptr_t baseAddr)
{
    int32_t retVal = CSL_EBADARGS;

    if ((uintptr_t)(0U) != baseAddr)
    {
        /* Wait for previous write to complete */
        retVal = TimerWaitForWrite(TIMER_WRITE_POST_TCLR, baseAddr);
        if (CSL_PASS == retVal)
        {
            /* Stop the timer */
            HW_WR_FIELD32(
                (uintptr_t)(baseAddr + TIMER_TCLR),
                TIMER_TCLR_ST,
                TIMER_TCLR_ST_ST_VALUE_0);
        }
    }
    return(retVal);
}

/**
 * Requirement: REQ_TAG(PDK-6041)
 * Design: did_csl_dmtimer
 */

int32_t TIMERCounterSet(uintptr_t baseAddr, uint32_t counter)
{
    int32_t retVal = CSL_EBADARGS;

    if ((uintptr_t)(0U) != baseAddr)
    {
        /* Wait for previous write to complete */
        retVal = TimerWaitForWrite(TIMER_WRITE_POST_TCRR, baseAddr);

        if (CSL_PASS == retVal)
        {
            /* Set the counter value */
            HW_WR_REG32((uintptr_t)(baseAddr + TIMER_TCRR), counter);
        }
    }
    return (retVal);
}

/**
 * Requirement: REQ_TAG(PDK-6041)
 * Design: did_csl_dmtimer
 */

int32_t TIMERReloadSet(uintptr_t baseAddr, uint32_t reload)
{
    int32_t retVal = CSL_EBADARGS;

    if ((uintptr_t)(0U) != baseAddr)
    {
        /* Wait for previous write to complete */
        retVal = TimerWaitForWrite(TIMER_WRITE_POST_TLDR, baseAddr);

        if (CSL_PASS == retVal)
        {
            /* Load the register with the re-load value */
            HW_WR_REG32((uintptr_t)(baseAddr + TIMER_TLDR), reload);
        }
    }
    return (retVal);
}

/**
 * Requirement: REQ_TAG(PDK-6041)
 * Design: did_csl_dmtimer
 */

int32_t TIMERReset(uintptr_t baseAddr)
{
    int32_t     retVal = CSL_EBADARGS;
    volatile    uint32_t  delay;

    if ((uintptr_t)(0U) != baseAddr)
    {
        /* Reset the Timer module */
        HW_WR_FIELD32((uintptr_t)(baseAddr + TIMER_TIOCP_CFG),
                      TIMER_TIOCP_CFG_SOFTRESET,
                      TIMER_TIOCP_CFG_SOFTRESET_SOFTRESET_VALUE_1);

        for (delay = ((uint32_t)1U); delay < ((uint32_t)101U); )
        {
           /* delay loop */
           delay += ((uint32_t)1U);
        }

        while (TIMER_TIOCP_CFG_SOFTRESET_SOFTRESET_VALUE_1 ==
               HW_RD_FIELD32((uintptr_t)(baseAddr + TIMER_TIOCP_CFG),
                             TIMER_TIOCP_CFG_SOFTRESET))
        {
            /* Do nothing - Busy wait until Reset complete */
        }

        retVal = CSL_PASS;
    }
    return (retVal);
}

/**
 * Requirement: REQ_TAG(PDK-6041)
 * Design: did_csl_dmtimer
 */

int32_t TIMERPostedModeConfig(uintptr_t baseAddr, uint32_t postMode)
{
    int32_t     retVal = CSL_EBADARGS;

    if ((uintptr_t)(0U) != baseAddr)
    {
        if ( (TIMER_POSTED    == postMode) ||
             (TIMER_NONPOSTED == postMode) )
        {
        /* Write to the POSTED field of TSICR */
        HW_WR_FIELD32((uintptr_t)(baseAddr + TIMER_TSICR),
                      TIMER_TSICR_POSTED,
                      postMode >> TIMER_TSICR_POSTED_SHIFT);
        retVal = CSL_PASS;
        }
    }
    return (retVal);
}

/**
 * Requirement: REQ_TAG(PDK-6041)
 * Design: did_csl_dmtimer
 */

int32_t TIMERReadModeConfig(uintptr_t baseAddr, uint32_t readMode)
{
    int32_t     retVal = CSL_EBADARGS;

    if ((uintptr_t)(0U) != baseAddr)
    {
        if ( (TIMER_READ_MODE_POSTED    == readMode) ||
             (TIMER_READ_MODE_NONPOSTED == readMode) )
        {
            /* Write to the READ_MODE field of TSICR */
            HW_WR_FIELD32((uintptr_t)(baseAddr + TIMER_TSICR),
                          TIMER_TSICR_READ_MODE,
                          readMode >> TIMER_TSICR_READ_MODE_SHIFT);
            retVal = CSL_PASS;
        }
    }
    return (retVal);
}

/**
 * Requirement: REQ_TAG(PDK-6041)
 * Design: did_csl_dmtimer
 */

int32_t TIMERCompareSet(uintptr_t baseAddr, uint32_t compareVal)
{
    int32_t retVal = CSL_EBADARGS;

    if ((uintptr_t)(0U) != baseAddr)
    {
        /* Wait for previous write to complete */
        retVal = TimerWaitForWrite(TIMER_WRITE_POST_TMAR, baseAddr);

        if (CSL_PASS == retVal)
        {
            /* Write the compare value to TMAR */
            HW_WR_REG32((uintptr_t)(baseAddr + TIMER_TMAR), compareVal);
        }
    }
    return (retVal);
}

/**
 * Requirement: REQ_TAG(PDK-6041)
 * Design: did_csl_dmtimer
 */

int32_t TIMERModeConfigure(uintptr_t baseAddr, uint32_t timerMode)
{
    uint32_t regVal;
    int32_t  retVal = CSL_EBADARGS;

    if ((uintptr_t)(0U) != baseAddr)
    {
        if ( (TIMER_ONESHOT_CMP_ENABLE   == timerMode)    ||
             (TIMER_ONESHOT_NOCMP_ENABLE == timerMode)    ||
             (TIMER_AUTORLD_CMP_ENABLE   == timerMode)    ||
             (TIMER_AUTORLD_NOCMP_ENABLE == timerMode) )
        {
            /* Wait for previous write to complete */
            retVal = TimerWaitForWrite(TIMER_WRITE_POST_TCLR, baseAddr);

            if (CSL_PASS == retVal)
            {
                /* Clear the AR and CE field of TCLR */
                HW_WR_FIELD32((uintptr_t)(baseAddr + TIMER_TCLR),
                              TIMER_TCLR_AR,
                              TIMER_TCLR_AR_AR_VALUE_0);

                HW_WR_FIELD32((uintptr_t)(baseAddr + TIMER_TCLR),
                              TIMER_TCLR_CE,
                              TIMER_TCLR_CE_CE_VALUE_0);

                /* Wait for previous write to complete */
                retVal = TimerWaitForWrite(TIMER_WRITE_POST_TCLR, baseAddr);

                if (CSL_PASS == retVal)
                {
                    /* Set the timer mode in TCLR register */
                    regVal = HW_RD_REG32((uintptr_t)(baseAddr + TIMER_TCLR));

                    regVal |= (timerMode & (TIMER_TCLR_AR_MASK | TIMER_TCLR_CE_MASK));

                    HW_WR_REG32((uintptr_t)(baseAddr + TIMER_TCLR), regVal);
                }
            }
        }
    }
    return (retVal);
}

/**
 * Requirement: REQ_TAG(PDK-6041)
 * Design: did_csl_dmtimer
 */
int32_t TIMEREnable(uintptr_t baseAddr)
{
    int32_t retVal = CSL_EBADARGS;

    if ((uintptr_t)(0U) != baseAddr)
    {
        /* Wait for previous write to complete */
        retVal = TimerWaitForWrite(TIMER_WRITE_POST_TCLR, baseAddr);
        if (CSL_PASS == retVal)
        {
            /* Start the timer */
            HW_WR_FIELD32(
                (uintptr_t)(baseAddr + TIMER_TCLR),
                TIMER_TCLR_ST,
                TIMER_TCLR_ST_ST_VALUE_1);
        }
    }

    return (retVal);
}

/* This is kept for backwards compatibility
 * is replaced by new TIMERIntStatusGet2 API. 
 * Refer to this function in timer.c sourcefile */

uint32_t TIMERIntStatusGet(uintptr_t baseAddr)
{
    /* Return the status of IRQSTATUS register */
    return (HW_RD_REG32((uintptr_t)(baseAddr + TIMER_IRQSTATUS)));
}

/**
 * Requirement: REQ_TAG(PDK-6052)
 * Design: did_csl_dmtimer
 */

int32_t TIMERReloadGet2(uintptr_t baseAddr, uint32_t *pReloadVal)
{
    int32_t     retVal = CSL_EBADARGS;

    if (((uintptr_t)(0U) != baseAddr) ||
        (NULL_PTR        != pReloadVal))
    {
        retVal = TimerWaitForWrite(TIMER_WRITE_POST_TLDR, baseAddr);
        if (CSL_PASS == retVal)
        {
            *pReloadVal = HW_RD_REG32((uintptr_t)(baseAddr + TIMER_TLDR));
        }
    }
    return (retVal);
}

/**
 * Requirement: REQ_TAG(PDK-6052)
 * Design: did_csl_dmtimer
 */

int32_t TIMERCounterGet2(uintptr_t baseAddr, uint32_t *pCntrVal)
{
    int32_t     retVal = CSL_EBADARGS;

    if (((uintptr_t)(0U) != baseAddr) ||
        (NULL_PTR        != pCntrVal))
    {
        retVal = TimerWaitForWrite(TIMER_WRITE_POST_TCRR, baseAddr);
        if (CSL_PASS == retVal)
        {
            *pCntrVal = HW_RD_REG32((uintptr_t)(baseAddr + TIMER_TCRR));
        }
    }
    return (retVal);

}

/* This is kept for backwards compatibility
 * is replaced by new TIMERWritePostedStatusGet2 API */

uint32_t TIMERWritePostedStatusGet(uintptr_t baseAddr)
{
    /* Return the status of TWPS register */
    return (HW_RD_REG32((uintptr_t)(baseAddr + TIMER_TWPS)));
}

/* ========================================================================== */
/*                      Internal Function Definitions                         */
/* ========================================================================== */
static inline int32_t TimerWaitForWrite(uint32_t reg, uintptr_t baseAddr)
{
    int32_t          retVal = CSL_PASS;
    volatile uint32_t exit_count = (uint32_t) 0U;
    uint32_t step_size           = (uint32_t) 1U;

    if (0U != HW_RD_FIELD32((uintptr_t)(baseAddr + TIMER_TSICR), TIMER_TSICR_POSTED))
    {
        while ((uint32_t) 0U != (reg & TIMERWritePostedStatusGet(baseAddr)))
        {
             exit_count += step_size;
            /* Do nothing - Busy wait,
             * quit the loop if posted transations are not complete 
             * by one full cycle of counting
             * This check and break prevents getting stuck in the loop
             */
             if (0U == exit_count)
             {
                retVal = CSL_ETIMEOUT;
                break;
             }
        }
    }
    return (retVal);
}
/********************************* End of file ******************************/
