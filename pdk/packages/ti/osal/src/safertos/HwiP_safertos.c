/*
 * Copyright (c) 2022, Texas Instruments Incorporated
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
/*
 *  ======== HwiP_safertos.c ========
 */

#include <ti/osal/src/nonos/Nonos_config.h>

#include "SafeRTOS_priv.h"

extern uint32_t  gOsalHwiAllocCnt, gOsalHwiPeak;

/*
 *  ======== HwiP_Params_init ========
 */
void HwiP_Params_init(HwiP_Params *params)
{
    params->name     = (char *) NULL_PTR;
    params->arg      = 0;
    params->priority = HWIP_USE_DEFAULT_PRIORITY;
    params->evtId    = EventP_ID_NONE;
    params->enableIntr = UTRUE;
    params->isDeferred = BFALSE;
#if defined (__ARM_ARCH_7A__) || defined(__aarch64__) || ((__ARM_ARCH == 7) && (__ARM_ARCH_PROFILE == 'R'))
    params->triggerSensitivity = OSAL_ARM_GIC_TRIG_TYPE_LEVEL;
#if !((__ARM_ARCH == 7) && (__ARM_ARCH_PROFILE == 'R'))
    {
        Osal_HwAttrs hwAttrs;
        (void)Osal_getHwAttrs(&hwAttrs);
        if(OSAL_HWACCESS_UNRESTRICTED == hwAttrs.hwAccessType)
        {
            /* Do GIC init only in the case of unrestricted hw access */
            OsalArch_gicInit();
        }
    }
#endif
#endif
}

/*
 *  ======== HwiP_create ========
 */
HwiP_Handle HwiP_create(uint32_t interruptNum, HwiP_Fxn hwiFxn, const HwiP_Params *params)
{
    HwiP_Handle handle;
    handle = OsalArch_HwiPCreate(interruptNum,hwiFxn,params);

    /* Update statistics for successful allocation */
    if(NULL_PTR != handle)
    {
        gOsalHwiAllocCnt++;
        if(gOsalHwiAllocCnt > gOsalHwiPeak)
        {
            gOsalHwiPeak = gOsalHwiAllocCnt;
        }
#if defined (BUILD_MCU)
        if(BTRUE == params->isDeferred)
        {
            HwiP_deferredIntRegister(interruptNum, handle, (CSL_TRUE == params->enableIntr));
        }
#endif
    }
    return (handle);
}

/*
 *  ======== HwiP_createDirect ========
 */
HwiP_Handle HwiP_createDirect(uint32_t interruptNum, HwiP_DirectFxn hwiFxn,
                              const HwiP_Params *params)
{
    HwiP_Handle handle;
#if defined (BUILD_MCU)
    /* Deferred execution is not allowed for direct interrupts. */
    DebugP_assert(BTRUE != params->isDeferred);
    handle = OsalArch_HwiPCreateDirect(interruptNum, hwiFxn, params);
#else
    handle = NULL_PTR;
#endif

    /* Update statistics for successful allocation */
    if(NULL_PTR != handle)
    {
        gOsalHwiAllocCnt++;
        if(gOsalHwiAllocCnt > gOsalHwiPeak)
        {
            gOsalHwiPeak = gOsalHwiAllocCnt;
        }
    }
    return (handle);
}

/*
 *  ======== HwiP_delete ========
 */
HwiP_Status HwiP_delete(HwiP_Handle handle)
{
    HwiP_Status status;
#if defined (BUILD_MCU)
    uint32_t    interruptNum;
    uintptr_t   key;
#endif

    if(NULL_PTR != handle)
    {
#if defined (BUILD_MCU)
        /* Read before delete, the handle may be reused afterwards */
        interruptNum = OsalArch_getHwiIntNum(handle);

        key = HwiP_disable();
        if(BTRUE == HwiP_deferredIntIsOutstanding(interruptNum))
        {
            /* Callback is queued or executing, registration must stay valid */
            status = HwiP_FAILURE;
        }
        else
#endif
        {
            status = OsalArch_HwiPDelete(handle);

            if(HwiP_OK == status)
            {
                if(0U < gOsalHwiAllocCnt)
                {
                    gOsalHwiAllocCnt--;
                }
#if defined (BUILD_MCU)
                HwiP_deferredIntRegister(interruptNum, NULL_PTR, BFALSE);
#endif
            }
        }
#if defined (BUILD_MCU)
        HwiP_restore(key);
#endif
   }
   else
   {
        status = HwiP_FAILURE;
   }

    return (status);
}


int32_t HwiP_post(uint32_t interruptNum)
{
    return(OsalArch_postInterrupt(interruptNum));
}

/*
 *  ======== HwiP_clearInterrupt ========
 */
void HwiP_clearInterrupt(uint32_t interruptNum)
{
    OsalArch_clearInterrupt(interruptNum);
}

/*
 *  ======== HwiP_disableInterrupt ========
 */
void HwiP_disableInterrupt(uint32_t interruptNum)
{
    OsalArch_disableInterrupt(interruptNum);
#if defined (BUILD_MCU)
    HwiP_deferredIntSetEnabled(interruptNum, BFALSE);
#endif
    return;
}

/*
 *  ======== HwiP_enableInterrupt ========
 */
void HwiP_enableInterrupt(uint32_t interruptNum)
{
#if defined (BUILD_MCU)
    if(BTRUE == HwiP_deferredIntIsRegistered(interruptNum))
    {
        HwiP_deferredIntEnable(interruptNum);
    }
    else
#endif
    {
        OsalArch_enableInterrupt(interruptNum);
    }
    return;
}

/*
 *  ======== HwiP_disable ========
 */
uintptr_t HwiP_disable(void)
{
    uintptr_t key = (uintptr_t)NULL_PTR;

    if(( 1 == Osal_isInISRContext() ) ||
       ( pdFALSE    == xTaskIsSchedulerStarted() ))
    {
        key = OsalArch_globalDisableInterrupt();
    }
    else
    {
        safertosapiENTER_CRITICAL();
    }

    return (key);
}

/*
 *  ======== HwiP_restore ========
 */
void HwiP_restore(uintptr_t key)
{
    if(( 1 == Osal_isInISRContext() ) ||
       ( pdFALSE    == xTaskIsSchedulerStarted() ))
    {
        OsalArch_globalRestoreInterrupt(key);
    }
    else
    {
        safertosapiEXIT_CRITICAL();
    }

    return;
}

#ifdef _TMS320C6X
/*
 *  ======== HwiP_getHandle ========
 *  Returns the HwiP handle associated with an interrupt number
  */
HwiP_Handle HwiP_getHandle(uint32_t interruptNum)
{
    return(OsalArch_getHandle(interruptNum));
}

/*
 *  ======== HwiP_getEventId ========
 *  Returns the Event ID associated with an interrupt
  */
uint32_t HwiP_getEventId(uint32_t interruptNum)
{
    return(OsalArch_getEventId(interruptNum));
}
#endif

