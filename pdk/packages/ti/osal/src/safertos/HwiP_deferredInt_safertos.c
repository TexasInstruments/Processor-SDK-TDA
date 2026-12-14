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
/*
 *  ======== HwiP_deferredInt_safertos.c ========
 */

#include <ti/osal/TaskP.h>
#include <ti/osal/src/nonos/Nonos_config.h>
#include <ti/csl/arch/r5/interrupt.h>
#include <ti/csl/arch/r5/src/interrupt_priv.h>

#include "SafeRTOS_priv.h"
#include "SafeRTOS_config.h"

/* ========================================================================== */
/*                           Macros & Typedefs                                */
/* ========================================================================== */

/* At most one queued message per VIM interrupt source. */
#define HWIP_DEFERRED_INT_QUEUE_LENGTH  (R5_VIM_INTR_NUM)
#define HWIP_DEFERRED_INT_QUEUE_BYTES   ((HWIP_DEFERRED_INT_QUEUE_LENGTH * sizeof(HwiP_DeferredIntMessage)) + \
                                         safertosapiQUEUE_OVERHEAD_BYTES)

/* Message sent from the IRQ dispatcher to the deferred interrupt task. */
typedef struct HwiP_DeferredIntMessage_s
{
    IntrFuncPtr callback;
    void *arg;
    uint32_t interruptNum;
    uint32_t triggerType;
} HwiP_DeferredIntMessage;

/* Deferred registration state of a VIM interrupt. */
typedef struct HwiP_DeferredIntState_s
{
    HwiP_Handle handle;             /* NULL_PTR if no deferred registration */
    bool        applicationEnabled; /* Enable state requested by the driver */
    bool        outstanding;        /* Callback is queued or executing */
} HwiP_DeferredIntState;

/* ========================================================================== */
/*                          Function Declarations                             */
/* ========================================================================== */

static void HwiP_deferredIntTask(void *arg0, void *arg1);

/* ========================================================================== */
/*                            Global Variables                                */
/* ========================================================================== */

static portInt8Type gHwiPDeferredIntQueueMem[HWIP_DEFERRED_INT_QUEUE_BYTES] __attribute__( ( aligned( safertosapiWORD_ALIGNMENT ) ) ) = { 0 };
static xQueueHandle gHwiPDeferredIntQueue = NULL_PTR;

/* For SafeRTOS on R5F with FFI Support, task stack should be aligned to the stack size */
static portInt8Type gHwiPDeferredIntTaskStack[configHWIP_DEFERRED_INT_TASK_STACK_SIZE] __attribute__( ( aligned( configHWIP_DEFERRED_INT_TASK_STACK_SIZE ) ) ) = { 0 };

static HwiP_DeferredIntState gHwiPDeferredIntState[R5_VIM_INTR_NUM] = { 0 };

/* ========================================================================== */
/*                          Function Defintions                               */
/* ========================================================================== */

portBaseType HwiP_deferredIntInit( void )
{
    TaskP_Params params;
    portBaseType xResult;

    xResult = xQueueCreate(gHwiPDeferredIntQueueMem,
                           (portUnsignedBaseType)sizeof(gHwiPDeferredIntQueueMem),
                           (portUnsignedBaseType)HWIP_DEFERRED_INT_QUEUE_LENGTH,
                           (portUnsignedBaseType)sizeof(HwiP_DeferredIntMessage),
                           &gHwiPDeferredIntQueue);

    if(pdPASS == xResult)
    {
        TaskP_Params_init(&params);
        params.name      = (const char *)"HwiP_deferredInt";
        params.priority  = (int8_t)configMAX_PRIORITIES - 1;
        params.stack     = gHwiPDeferredIntTaskStack;
        params.stacksize = (uint32_t)sizeof(gHwiPDeferredIntTaskStack);
        params.taskPrivilege = mpuUNPRIVILEGED_TASK;

        if(NULL_PTR == TaskP_create(&HwiP_deferredIntTask, &params))
        {
            xResult = pdFAIL;
        }
    }

    return xResult;
}

void HwiP_deferredIntRegister(uint32_t interruptNum, HwiP_Handle handle,
                              bool enableIntr)
{
    uintptr_t key;

    if(interruptNum < R5_VIM_INTR_NUM)
    {
        key = HwiP_disable();
        gHwiPDeferredIntState[interruptNum].handle             = handle;
        gHwiPDeferredIntState[interruptNum].applicationEnabled = enableIntr;
        HwiP_restore(key);
    }
}

void HwiP_deferredIntSetEnabled(uint32_t interruptNum, bool enable)
{
    uintptr_t key;

    if(interruptNum < R5_VIM_INTR_NUM)
    {
        key = HwiP_disable();
        gHwiPDeferredIntState[interruptNum].applicationEnabled = enable;
        HwiP_restore(key);
    }
}

bool HwiP_deferredIntIsRegistered(uint32_t interruptNum)
{
    bool ret = BFALSE;

    if(interruptNum < R5_VIM_INTR_NUM)
    {
        if(NULL_PTR != gHwiPDeferredIntState[interruptNum].handle)
        {
            ret = BTRUE;
        }
    }
    return ret;
}

bool HwiP_deferredIntIsOutstanding(uint32_t interruptNum)
{
    bool ret = BFALSE;

    if(interruptNum < R5_VIM_INTR_NUM)
    {
        if((NULL_PTR != gHwiPDeferredIntState[interruptNum].handle) &&
           (BTRUE == gHwiPDeferredIntState[interruptNum].outstanding))
        {
            ret = BTRUE;
        }
    }
    return ret;
}

void HwiP_deferredIntEnable(uint32_t interruptNum)
{
    uintptr_t key;

    if(interruptNum < R5_VIM_INTR_NUM)
    {
        key = HwiP_disable();
        gHwiPDeferredIntState[interruptNum].applicationEnabled = BTRUE;
        /* The deferred interrupt task enables it once the callback completes */
        if(BFALSE == gHwiPDeferredIntState[interruptNum].outstanding)
        {
            OsalArch_enableInterrupt(interruptNum);
        }
        HwiP_restore(key);
    }
}

void HwiP_deferredIntQueue(uint32_t interruptNum)
{
    HwiP_DeferredIntMessage message;
    portBaseType            xResult;

    /* Keep the source masked until the deferred interrupt task services it */
    OsalArch_disableInterrupt(interruptNum);

    /* Pulse is cleared here, level is cleared after the callback */
    if(CSL_VIM_INTR_TYPE_PULSE == intrSrcType[interruptNum])
    {
        (void)CSL_vimClrIntrPending((CSL_vimRegs *)gVimBaseAddr, interruptNum);
    }

    message.callback     = fxnArray[interruptNum];
    message.arg          = argArray[interruptNum];
    message.interruptNum = interruptNum;
    message.triggerType  = intrSrcType[interruptNum];

    gHwiPDeferredIntState[interruptNum].outstanding = BTRUE;

    xResult = xQueueSendFromISR(gHwiPDeferredIntQueue, &message);
    DebugP_assert(pdPASS == xResult);

    safertosapiYIELD_FROM_ISR();
}

/* ========================================================================== */
/*                       Static Function Definitions                          */
/* ========================================================================== */

static void HwiP_deferredIntTask(void *arg0, void *arg1)
{
    HwiP_DeferredIntMessage message;
    portBaseType            xResult;

    (void)arg0;
    (void)arg1;

    /* Interrupts stay disabled for the lifetime of this task */
    safertosapiENTER_CRITICAL();

    while (BTRUE)
    {
        xResult = xQueueReceive(gHwiPDeferredIntQueue, &message, safertosapiMAX_DELAY);
        if(pdPASS == xResult)
        {
            message.callback(message.arg);

            /* Level is cleared after the callback deasserts the source */
            if(CSL_VIM_INTR_TYPE_LEVEL == message.triggerType)
            {
                (void)CSL_vimClrIntrPending((CSL_vimRegs *)gVimBaseAddr, message.interruptNum);
            }

            gHwiPDeferredIntState[message.interruptNum].outstanding = BFALSE;

            /* Do not re-enable if the callback disabled the interrupt */
            if(BTRUE == gHwiPDeferredIntState[message.interruptNum].applicationEnabled)
            {
                OsalArch_enableInterrupt(message.interruptNum);
            }
        }
        else
        {
            /* Only a receive timeout is expected; retry without using the message */
            DebugP_assert(errQUEUE_EMPTY == xResult);
        }
    }
}
