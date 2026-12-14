/*
 * Copyright (C) 2026 Texas Instruments Incorporated - http://www.ti.com/
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the
 * distribution.
 *
 * Neither the name of Texas Instruments Incorporated nor the names of
 * its contributors may be used to endorse or promote products derived
 * from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

/**
 *  \file   osal_extended_testapp_deferredInt.c
 *
 *  \brief  OSAL SafeRTOS R5F deferred interrupt testcases file.
 *
 */

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#include <ti/osal/TaskP.h>
#include "osal_extended_test.h"

/* ========================================================================== */
/*                           Macros & Typedefs                                */
/* ========================================================================== */

#define OSAL_APP_DEFERRED_LEVEL_INT_NUM    (28U)
#define OSAL_APP_DEFERRED_PULSE_INT_NUM    (29U)

/* Maximum ticks to wait for the expected callback count */
#define OSAL_APP_DEFERRED_WAIT_TICKS       (100U)
/* Ticks to wait after the expected count, to catch extra callbacks */
#define OSAL_APP_DEFERRED_SETTLE_TICKS     (10U)

/* Action done by the callback on its first execution */
#define OSAL_APP_DEFERRED_ACTION_NONE      (0U)
#define OSAL_APP_DEFERRED_ACTION_DISABLE   (1U)
#define OSAL_APP_DEFERRED_ACTION_REPOST    (2U)
#define OSAL_APP_DEFERRED_ACTION_DELETE    (3U)

/* ========================================================================== */
/*                            Global Variables                                */
/* ========================================================================== */

static CSL_vimRegs *gOsalAppDeferredVimRegs = NULL_PTR;

/* Updated by the callback */
static volatile uint32_t     gOsalAppDeferredCount;
static volatile uint32_t     gOsalAppDeferredInIsr;
static volatile uint32_t     gOsalAppDeferredPrivileged;
static volatile TaskP_Handle gOsalAppDeferredTask;
static volatile uintptr_t    gOsalAppDeferredArg;
static volatile uint32_t     gOsalAppDeferredDepth;
static volatile uint32_t     gOsalAppDeferredMaxDepth;
static volatile uint32_t     gOsalAppDeferredVimEnInCb;
static volatile HwiP_Status  gOsalAppDeferredDeleteStatus;

/* Set by the test before posting */
static volatile uint32_t     gOsalAppDeferredAction;
static volatile HwiP_Handle  gOsalAppDeferredHandle;

/* Updated by the ISR hooks */
static volatile uint32_t     gOsalAppDeferredHookIntNum;
static volatile uint32_t     gOsalAppDeferredHookActive;
static volatile uint32_t     gOsalAppDeferredPreHookCount;
static volatile uint32_t     gOsalAppDeferredPostHookCount;
static volatile uint32_t     gOsalAppDeferredCountAtPostHook;

/* ========================================================================== */
/*                           Function Declarations                            */
/* ========================================================================== */

/* Defined in the OSAL SafeRTOS library */
extern int32_t Osal_isInISRContext(void);

/*
 * Description : Callback runs in the deferred interrupt task, in user mode
 */
static int32_t OsalApp_deferredIntContextTest(void);

/*
 * Description : Level interrupt is cleared after the callback, so it runs once
 */
static int32_t OsalApp_deferredIntLevelTest(void);

/*
 * Description : Interrupt disabled by the callback is not re-enabled by the worker
 */
static int32_t OsalApp_deferredIntDisableInCbTest(void);

/*
 * Description : Enable and post from the callback run again only after it returns
 */
static int32_t OsalApp_deferredIntRepostInCbTest(void);

/*
 * Description : Delete fails while the callback is outstanding
 */
static int32_t OsalApp_deferredIntDeleteInCbTest(void);

/*
 * Description : Delete clears the deferred registration
 */
static int32_t OsalApp_deferredIntReregisterTest(void);

/*
 * Description : Interrupt created disabled is not serviced until enabled
 */
static int32_t OsalApp_deferredIntCreateDisabledTest(void);

/*
 * Description : Posts while disabled are coalesced into one callback
 */
static int32_t OsalApp_deferredIntCoalesceTest(void);

/*
 * Description : ISR hooks run in IRQ context, before the callback
 */
static int32_t OsalApp_deferredIntIsrHookTest(void);

/* ========================================================================== */
/*                       Internal Function Definitions                        */
/* ========================================================================== */

static uint32_t OsalApp_deferredIntVimEnabled(uint32_t intNum)
{
    return ((gOsalAppDeferredVimRegs->GRP[intNum >> 5U].INTR_EN_SET >> (intNum & 0x1FU)) & 1U);
}

static uint32_t OsalApp_deferredIntVimPending(uint32_t intNum)
{
    return ((gOsalAppDeferredVimRegs->GRP[intNum >> 5U].RAW >> (intNum & 0x1FU)) & 1U);
}

static void OsalApp_deferredIntCallback(uintptr_t arg)
{
    gOsalAppDeferredDepth++;
    if(gOsalAppDeferredDepth > gOsalAppDeferredMaxDepth)
    {
        gOsalAppDeferredMaxDepth = gOsalAppDeferredDepth;
    }

    gOsalAppDeferredArg        = arg;
    gOsalAppDeferredInIsr      = (uint32_t)Osal_isInISRContext();
    gOsalAppDeferredPrivileged = (uint32_t)Osal_isInPrivilegeMode();
    /* TaskP_self raises privilege with an SVC, which is not allowed in IRQ mode */
    if(0U == gOsalAppDeferredInIsr)
    {
        gOsalAppDeferredTask = TaskP_self();
    }
    gOsalAppDeferredCount++;

    if(1U == gOsalAppDeferredCount)
    {
        switch(gOsalAppDeferredAction)
        {
            case OSAL_APP_DEFERRED_ACTION_DISABLE:
                HwiP_disableInterrupt((uint32_t)arg);
                break;
            case OSAL_APP_DEFERRED_ACTION_REPOST:
                HwiP_enableInterrupt((uint32_t)arg);
                (void)HwiP_post((uint32_t)arg);
                gOsalAppDeferredVimEnInCb = OsalApp_deferredIntVimEnabled((uint32_t)arg);
                break;
            case OSAL_APP_DEFERRED_ACTION_DELETE:
                gOsalAppDeferredDeleteStatus = HwiP_delete(gOsalAppDeferredHandle);
                break;
            default:
                break;
        }
    }

    gOsalAppDeferredDepth--;
}

static void OsalApp_deferredIntPreISRHook(void *arg)
{
    uint32_t intNum = 0U;

    (void)arg;
    /* Count only the interrupt under test, the tick interrupt also runs the hooks */
    if((CSL_PASS == CSL_vimGetActivePendingIntr(gOsalAppDeferredVimRegs, CSL_VIM_INTR_MAP_IRQ, &intNum, NULL)) &&
       (gOsalAppDeferredHookIntNum == intNum))
    {
        gOsalAppDeferredHookActive = UTRUE;
        gOsalAppDeferredPreHookCount++;
    }
}

static void OsalApp_deferredIntPostISRHook(void *arg)
{
    (void)arg;
    if(UTRUE == gOsalAppDeferredHookActive)
    {
        gOsalAppDeferredHookActive = UFALSE;
        gOsalAppDeferredCountAtPostHook = gOsalAppDeferredCount;
        gOsalAppDeferredPostHookCount++;
    }
}

static void OsalApp_deferredIntReset(uint32_t action)
{
    gOsalAppDeferredCount        = 0U;
    gOsalAppDeferredInIsr        = 0xFFU;
    gOsalAppDeferredPrivileged   = 0xFFU;
    gOsalAppDeferredTask         = NULL_PTR;
    gOsalAppDeferredArg          = 0U;
    gOsalAppDeferredDepth        = 0U;
    gOsalAppDeferredMaxDepth     = 0U;
    gOsalAppDeferredVimEnInCb    = 0xFFU;
    gOsalAppDeferredDeleteStatus = HwiP_OK;
    gOsalAppDeferredAction       = action;
    gOsalAppDeferredHandle       = NULL_PTR;
}

static HwiP_Handle OsalApp_deferredIntCreate(uint32_t intNum, uint32_t trigger,
                                             uint32_t enableIntr, bool isDeferred)
{
    HwiP_Params hwiParams;

    HwiP_Params_init(&hwiParams);
    hwiParams.arg                = (uintptr_t)intNum;
    hwiParams.triggerSensitivity = trigger;
    hwiParams.enableIntr         = enableIntr;
    hwiParams.isDeferred         = isDeferred;

    gOsalAppDeferredHandle = HwiP_create(intNum, (HwiP_Fxn)OsalApp_deferredIntCallback, &hwiParams);

    return gOsalAppDeferredHandle;
}

/* Waits until the expected count is reached, then checks no extra callbacks follow */
static int32_t OsalApp_deferredIntExpectCount(uint32_t expected)
{
    int32_t  result = osal_OK;
    uint32_t ticks = 0U;

    while((gOsalAppDeferredCount < expected) && (ticks < OSAL_APP_DEFERRED_WAIT_TICKS))
    {
        TaskP_sleep(1U);
        ticks++;
    }
    TaskP_sleep(OSAL_APP_DEFERRED_SETTLE_TICKS);

    if(expected != gOsalAppDeferredCount)
    {
        result = osal_FAILURE;
    }

    return result;
}

static int32_t OsalApp_deferredIntContextTest(void)
{
    uint32_t     intNum = OSAL_APP_DEFERRED_PULSE_INT_NUM;
    TaskP_Handle selfTask = TaskP_self();
    HwiP_Handle  handle;
    int32_t      result = osal_OK;

    OsalApp_deferredIntReset(OSAL_APP_DEFERRED_ACTION_NONE);
    handle = OsalApp_deferredIntCreate(intNum, OSAL_ARM_GIC_TRIG_TYPE_EDGE, UTRUE, BTRUE);
    if(NULL_PTR == handle)
    {
        result = osal_FAILURE;
    }

    if(osal_OK == result)
    {
        (void)HwiP_post(intNum);
        result += OsalApp_deferredIntExpectCount(1U);
        if((0U != gOsalAppDeferredInIsr) ||
           (0U != gOsalAppDeferredPrivileged) ||
           (NULL_PTR == gOsalAppDeferredTask) ||
           (selfTask == gOsalAppDeferredTask) ||
           ((uintptr_t)intNum != gOsalAppDeferredArg) ||
           (1U != OsalApp_deferredIntVimEnabled(intNum)))
        {
            result = osal_FAILURE;
        }
        if(HwiP_OK != HwiP_delete(handle))
        {
            result = osal_FAILURE;
        }
    }

    if(osal_OK != result)
    {
        OSAL_log("\n Deferred interrupt context test failed!\n");
    }

    return result;
}

static int32_t OsalApp_deferredIntLevelTest(void)
{
    uint32_t    intNum = OSAL_APP_DEFERRED_LEVEL_INT_NUM;
    HwiP_Handle handle;
    int32_t     result = osal_OK;

    OsalApp_deferredIntReset(OSAL_APP_DEFERRED_ACTION_NONE);
    handle = OsalApp_deferredIntCreate(intNum, OSAL_ARM_GIC_TRIG_TYPE_LEVEL, UTRUE, BTRUE);
    if(NULL_PTR == handle)
    {
        result = osal_FAILURE;
    }

    if(osal_OK == result)
    {
        (void)HwiP_post(intNum);
        result += OsalApp_deferredIntExpectCount(1U);
        if((0U != OsalApp_deferredIntVimPending(intNum)) ||
           (1U != OsalApp_deferredIntVimEnabled(intNum)))
        {
            result = osal_FAILURE;
        }
        if(HwiP_OK != HwiP_delete(handle))
        {
            result = osal_FAILURE;
        }
    }

    if(osal_OK != result)
    {
        OSAL_log("\n Deferred interrupt level test failed!\n");
    }

    return result;
}

static int32_t OsalApp_deferredIntDisableInCbTest(void)
{
    uint32_t    intNum = OSAL_APP_DEFERRED_PULSE_INT_NUM;
    HwiP_Handle handle;
    int32_t     result = osal_OK;

    OsalApp_deferredIntReset(OSAL_APP_DEFERRED_ACTION_DISABLE);
    handle = OsalApp_deferredIntCreate(intNum, OSAL_ARM_GIC_TRIG_TYPE_EDGE, UTRUE, BTRUE);
    if(NULL_PTR == handle)
    {
        result = osal_FAILURE;
    }

    if(osal_OK == result)
    {
        (void)HwiP_post(intNum);
        result += OsalApp_deferredIntExpectCount(1U);
        if(0U != OsalApp_deferredIntVimEnabled(intNum))
        {
            result = osal_FAILURE;
        }

        (void)HwiP_post(intNum);
        result += OsalApp_deferredIntExpectCount(1U);

        HwiP_enableInterrupt(intNum);
        result += OsalApp_deferredIntExpectCount(2U);
        if(HwiP_OK != HwiP_delete(handle))
        {
            result = osal_FAILURE;
        }
    }

    if(osal_OK != result)
    {
        OSAL_log("\n Deferred interrupt disable in callback test failed!\n");
    }

    return result;
}

static int32_t OsalApp_deferredIntRepostInCbTest(void)
{
    uint32_t    intNum = OSAL_APP_DEFERRED_PULSE_INT_NUM;
    HwiP_Handle handle;
    int32_t     result = osal_OK;

    OsalApp_deferredIntReset(OSAL_APP_DEFERRED_ACTION_REPOST);
    handle = OsalApp_deferredIntCreate(intNum, OSAL_ARM_GIC_TRIG_TYPE_EDGE, UTRUE, BTRUE);
    if(NULL_PTR == handle)
    {
        result = osal_FAILURE;
    }

    if(osal_OK == result)
    {
        (void)HwiP_post(intNum);
        result += OsalApp_deferredIntExpectCount(2U);
        if((0U != gOsalAppDeferredVimEnInCb) ||
           (1U != gOsalAppDeferredMaxDepth))
        {
            result = osal_FAILURE;
        }
        if(HwiP_OK != HwiP_delete(handle))
        {
            result = osal_FAILURE;
        }
    }

    if(osal_OK != result)
    {
        OSAL_log("\n Deferred interrupt repost in callback test failed!\n");
    }

    return result;
}

static int32_t OsalApp_deferredIntDeleteInCbTest(void)
{
    uint32_t    intNum = OSAL_APP_DEFERRED_PULSE_INT_NUM;
    HwiP_Handle handle;
    int32_t     result = osal_OK;

    OsalApp_deferredIntReset(OSAL_APP_DEFERRED_ACTION_DELETE);
    handle = OsalApp_deferredIntCreate(intNum, OSAL_ARM_GIC_TRIG_TYPE_EDGE, UTRUE, BTRUE);
    if(NULL_PTR == handle)
    {
        result = osal_FAILURE;
    }

    if(osal_OK == result)
    {
        (void)HwiP_post(intNum);
        result += OsalApp_deferredIntExpectCount(1U);
        if(HwiP_FAILURE != gOsalAppDeferredDeleteStatus)
        {
            result = osal_FAILURE;
        }
        if(HwiP_OK != HwiP_delete(handle))
        {
            result = osal_FAILURE;
        }
    }

    if(osal_OK != result)
    {
        OSAL_log("\n Deferred interrupt delete in callback test failed!\n");
    }

    return result;
}

static int32_t OsalApp_deferredIntReregisterTest(void)
{
    uint32_t    intNum = OSAL_APP_DEFERRED_PULSE_INT_NUM;
    HwiP_Handle handle;
    int32_t     result = osal_OK;

    OsalApp_deferredIntReset(OSAL_APP_DEFERRED_ACTION_NONE);
    handle = OsalApp_deferredIntCreate(intNum, OSAL_ARM_GIC_TRIG_TYPE_EDGE, UTRUE, BTRUE);
    if((NULL_PTR == handle) || (HwiP_OK != HwiP_delete(handle)))
    {
        result = osal_FAILURE;
    }

    if(osal_OK == result)
    {
        handle = OsalApp_deferredIntCreate(intNum, OSAL_ARM_GIC_TRIG_TYPE_EDGE, UTRUE, BFALSE);
        if(NULL_PTR == handle)
        {
            result = osal_FAILURE;
        }
    }

    if(osal_OK == result)
    {
        (void)HwiP_post(intNum);
        result += OsalApp_deferredIntExpectCount(1U);
        if(1U != gOsalAppDeferredInIsr)
        {
            result = osal_FAILURE;
        }
        if(HwiP_OK != HwiP_delete(handle))
        {
            result = osal_FAILURE;
        }
    }

    if(osal_OK != result)
    {
        OSAL_log("\n Deferred interrupt re-register test failed!\n");
    }

    return result;
}

static int32_t OsalApp_deferredIntCreateDisabledTest(void)
{
    uint32_t    intNum = OSAL_APP_DEFERRED_PULSE_INT_NUM;
    HwiP_Handle handle;
    int32_t     result = osal_OK;

    OsalApp_deferredIntReset(OSAL_APP_DEFERRED_ACTION_NONE);
    handle = OsalApp_deferredIntCreate(intNum, OSAL_ARM_GIC_TRIG_TYPE_EDGE, UFALSE, BTRUE);
    if(NULL_PTR == handle)
    {
        result = osal_FAILURE;
    }

    if(osal_OK == result)
    {
        (void)HwiP_post(intNum);
        result += OsalApp_deferredIntExpectCount(0U);

        HwiP_enableInterrupt(intNum);
        result += OsalApp_deferredIntExpectCount(1U);
        if(HwiP_OK != HwiP_delete(handle))
        {
            result = osal_FAILURE;
        }
    }

    if(osal_OK != result)
    {
        OSAL_log("\n Deferred interrupt create disabled test failed!\n");
    }

    return result;
}

static int32_t OsalApp_deferredIntCoalesceTest(void)
{
    uint32_t    intNum = OSAL_APP_DEFERRED_PULSE_INT_NUM;
    HwiP_Handle handle;
    int32_t     result = osal_OK;

    OsalApp_deferredIntReset(OSAL_APP_DEFERRED_ACTION_NONE);
    handle = OsalApp_deferredIntCreate(intNum, OSAL_ARM_GIC_TRIG_TYPE_EDGE, UTRUE, BTRUE);
    if(NULL_PTR == handle)
    {
        result = osal_FAILURE;
    }

    if(osal_OK == result)
    {
        HwiP_disableInterrupt(intNum);
        (void)HwiP_post(intNum);
        (void)HwiP_post(intNum);
        (void)HwiP_post(intNum);
        result += OsalApp_deferredIntExpectCount(0U);

        HwiP_enableInterrupt(intNum);
        result += OsalApp_deferredIntExpectCount(1U);
        if(HwiP_OK != HwiP_delete(handle))
        {
            result = osal_FAILURE;
        }
    }

    if(osal_OK != result)
    {
        OSAL_log("\n Deferred interrupt coalesce test failed!\n");
    }

    return result;
}

static int32_t OsalApp_deferredIntIsrHookTest(void)
{
    uint32_t      intNum = OSAL_APP_DEFERRED_PULSE_INT_NUM;
    Osal_ISRHooks isrHooks;
    HwiP_Handle   handle;
    int32_t       result = osal_OK;

    gOsalAppDeferredHookIntNum      = intNum;
    gOsalAppDeferredHookActive      = UFALSE;
    gOsalAppDeferredPreHookCount    = 0U;
    gOsalAppDeferredPostHookCount   = 0U;
    gOsalAppDeferredCountAtPostHook = 0xFFU;

    Osal_initISRHooks(&isrHooks);
    isrHooks.preISRHook  = (IsrHookPtr)OsalApp_deferredIntPreISRHook;
    isrHooks.postISRHook = (IsrHookPtr)OsalApp_deferredIntPostISRHook;
    Osal_registerISRHooks(&isrHooks);

    OsalApp_deferredIntReset(OSAL_APP_DEFERRED_ACTION_NONE);
    handle = OsalApp_deferredIntCreate(intNum, OSAL_ARM_GIC_TRIG_TYPE_EDGE, UTRUE, BTRUE);
    if(NULL_PTR == handle)
    {
        result = osal_FAILURE;
    }

    if(osal_OK == result)
    {
        (void)HwiP_post(intNum);
        result += OsalApp_deferredIntExpectCount(1U);
        if((1U != gOsalAppDeferredPreHookCount) ||
           (1U != gOsalAppDeferredPostHookCount) ||
           (0U != gOsalAppDeferredCountAtPostHook))
        {
            result = osal_FAILURE;
        }
        if(HwiP_OK != HwiP_delete(handle))
        {
            result = osal_FAILURE;
        }
    }

    Osal_initISRHooks(&isrHooks);
    Osal_registerISRHooks(&isrHooks);

    if(osal_OK != result)
    {
        OSAL_log("\n Deferred interrupt ISR hook test failed!\n");
    }

    return result;
}

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

int32_t OsalApp_deferredIntTests(void)
{
    CSL_ArmR5CPUInfo info;
    int32_t          result = osal_OK;

    CSL_armR5GetCpuID(&info);
    if (CSL_ARM_R5_CLUSTER_GROUP_ID_0 == info.grpId)
    {
        /* MCU SS Pulsar R5 SS */
        gOsalAppDeferredVimRegs = (CSL_vimRegs *)CSL_MCU_DOMAIN_VIM_BASE_ADDR;
    }
    else
    {
        /* MAIN SS Pulsar R5 SS */
        gOsalAppDeferredVimRegs = (CSL_vimRegs *)CSL_MAIN_DOMAIN_VIM_BASE_ADDR;
    }

    result += OsalApp_deferredIntContextTest();
    result += OsalApp_deferredIntLevelTest();
    result += OsalApp_deferredIntDisableInCbTest();
    result += OsalApp_deferredIntRepostInCbTest();
    result += OsalApp_deferredIntDeleteInCbTest();
    result += OsalApp_deferredIntReregisterTest();
    result += OsalApp_deferredIntCreateDisabledTest();
    result += OsalApp_deferredIntCoalesceTest();
    result += OsalApp_deferredIntIsrHookTest();

    if(osal_OK == result)
    {
        OSAL_log("\n All Deferred interrupt tests have Passed!!\n");
    }
    else
    {
        OSAL_log("\n Some or all Deferred interrupt tests have Failed!!\n");
    }

    return result;
}
