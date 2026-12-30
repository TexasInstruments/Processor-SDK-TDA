/*
 *  Copyright (C) 2026 Texas Instruments Incorporated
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

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#include <drivers/device_manager/sciserver/sciserver_init.h>
#include "ti_board_config.h"
#include "ti_board_open_close.h"
#include "ti_drivers_config.h"
#include "ti_drivers_open_close.h"
#include "FreeRTOS.h"
#include "task.h"

/* ========================================================================== */
/*                           Macros & Typedefs                                */
/* ========================================================================== */

/*
 * This start address and length depends upon the linker memory for second stage SBL.
 * It is necessary to change the below start address and length if in case the linker
 * memory region for second stage SBL is changed.
 * Must cover gAppImage (DDR_image, 0x800000) AND boot_app_ospi code/data (DDR, 0xA00000),
 * otherwise an application section can overwrite the running boot_app_ospi.
 */
#define BOOTLOADER_SECOND_STAGE_RESERVED_MEMORY_START       0xC2000000
#define BOOTLOADER_SECOND_STAGE_RESERVED_MEMORY_LENGTH      0x1200000

#define BOOTLOADER_APP_IMAGE_LOADED     (0x1U)

/*
 * FreeRTOS Task Size and Priorities
 */
#define TASK_SIZE (16384U/sizeof(configSTACK_DEPTH_TYPE))
#define TASK_PRI_BOOT_THREAD  (configMAX_PRIORITIES-1)

#define TASK_SIZE_DM (16384U/sizeof(configSTACK_DEPTH_TYPE))
#define TASK_PRI_DM_THREAD    (configMAX_PRIORITIES-2)

/* Stack size allocated for each sciserver user task */
#define SCISERVER_TASK_STACK_SIZE                   (2U*1024U)
#define SCISERVER_TASK_STACK_ALIGNMENT              (32U)

#define BootApp_TIMEOUT_MS   (30000U)

/* ========================================================================== */
/*                         Structures and Enums                               */
/* ========================================================================== */

/* None */

/* ========================================================================== */
/*                 Internal Function Declarations                             */
/* ========================================================================== */

/* None */

/* ========================================================================== */
/*                            Global Variables                                */
/* ========================================================================== */

/*
 * This buffer needs to be defined for OSPI boot in case of HS device for
 * image authentication.
 * The size of the buffer should be large enough to accommodate the application image.
 */
uint8_t gAppImage[0x800000U] __attribute__ ((section (".app"), aligned (128U)));
uint8_t socCpuCores[CSL_CORE_ID_MAX]    = {0U};

Bootloader_CpuInfo bootCpuInfo[CSL_CORE_ID_MAX];

/* FreeRTOS Task-based objects */
StackType_t gBootTaskStack[TASK_SIZE] __attribute__((aligned(32U)));
StaticTask_t gBootTaskObj;
TaskHandle_t gBootTask;

StackType_t gDmTaskStack[TASK_SIZE_DM] __attribute__((aligned(32U)));
StaticTask_t gDmTaskObj;
TaskHandle_t gDmTask;

uint8_t __attribute__((aligned(SCISERVER_TASK_STACK_ALIGNMENT))) gUserHiTaskStack[SCISERVER_TASK_STACK_SIZE];
uint8_t __attribute__((aligned(SCISERVER_TASK_STACK_ALIGNMENT))) gUserLoTaskStack[SCISERVER_TASK_STACK_SIZE];

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

/*
 * Call this API to stop the booting process and spin, so that you can connect a
 * debugger, load symbols and then make the 'loop' variable as 0 to continue execution
 * with debugger connected.
 */
void loop_forever()
{
    volatile uint32_t loop = 1U;
    while(loop)
        ;
}

int32_t App_loadImages(Bootloader_Handle bootHandle, Bootloader_BootImageInfo *bootImageInfo)
{
    int32_t status = SystemP_FAILURE;

    if(bootHandle != NULL)
    {
        status = Bootloader_parseMultiCoreAppImage(bootHandle, bootImageInfo);

        if((SystemP_SUCCESS == status) && (TRUE == Bootloader_isCorePresent(bootHandle, CSL_CORE_ID_MCU_R5FSS0_0)))
        {
            bootImageInfo->cpuInfo[CSL_CORE_ID_MCU_R5FSS0_0].clkHz = Bootloader_socCpuGetClkDefault(CSL_CORE_ID_MCU_R5FSS0_0);
            status = Bootloader_loadCpu(bootHandle, &(bootImageInfo->cpuInfo[CSL_CORE_ID_MCU_R5FSS0_0]));
            Bootloader_profileAddCore(CSL_CORE_ID_MCU_R5FSS0_0);
            socCpuCores[CSL_CORE_ID_MCU_R5FSS0_0] = BOOTLOADER_APP_IMAGE_LOADED;
            bootCpuInfo[CSL_CORE_ID_MCU_R5FSS0_0] = bootImageInfo->cpuInfo[CSL_CORE_ID_MCU_R5FSS0_0];
        }
        /* WKUP R5F is running boot_app_ospi, skip its entry instead of overwriting the running core */
        if((SystemP_SUCCESS == status) && (TRUE == Bootloader_isCorePresent(bootHandle, CSL_CORE_ID_WKUP_R5FSS0_0)))
        {
            DebugP_log("\r\n Skipping WKUP R5F entry in application image, boot_app_ospi is running on it\r\n");
        }
        if((SystemP_SUCCESS == status) && (TRUE == Bootloader_isCorePresent(bootHandle, CSL_CORE_ID_MAIN_R5FSS0_0)))
        {
            bootImageInfo->cpuInfo[CSL_CORE_ID_MAIN_R5FSS0_0].clkHz = Bootloader_socCpuGetClkDefault(CSL_CORE_ID_MAIN_R5FSS0_0);
            status = Bootloader_loadCpu(bootHandle, &(bootImageInfo->cpuInfo[CSL_CORE_ID_MAIN_R5FSS0_0]));
            Bootloader_profileAddCore(CSL_CORE_ID_MAIN_R5FSS0_0);
            socCpuCores[CSL_CORE_ID_MAIN_R5FSS0_0] = BOOTLOADER_APP_IMAGE_LOADED;
            bootCpuInfo[CSL_CORE_ID_MAIN_R5FSS0_0] = bootImageInfo->cpuInfo[CSL_CORE_ID_MAIN_R5FSS0_0];
        }
        if((SystemP_SUCCESS == status) && (TRUE == Bootloader_isCorePresent(bootHandle, CSL_CORE_ID_C75SS0_0)))
        {
            bootImageInfo->cpuInfo[CSL_CORE_ID_C75SS0_0].clkHz = Bootloader_socCpuGetClkDefault(CSL_CORE_ID_C75SS0_0);
            status = Bootloader_loadCpu(bootHandle, &(bootImageInfo->cpuInfo[CSL_CORE_ID_C75SS0_0]));
            Bootloader_profileAddCore(CSL_CORE_ID_C75SS0_0);
            socCpuCores[CSL_CORE_ID_C75SS0_0] = BOOTLOADER_APP_IMAGE_LOADED;
            bootCpuInfo[CSL_CORE_ID_C75SS0_0] = bootImageInfo->cpuInfo[CSL_CORE_ID_C75SS0_0];
        }
        if((SystemP_SUCCESS == status) && (TRUE == Bootloader_isCorePresent(bootHandle, CSL_CORE_ID_C75SS1_0)))
        {
            bootImageInfo->cpuInfo[CSL_CORE_ID_C75SS1_0].clkHz = Bootloader_socCpuGetClkDefault(CSL_CORE_ID_C75SS1_0);
            status = Bootloader_loadCpu(bootHandle, &(bootImageInfo->cpuInfo[CSL_CORE_ID_C75SS1_0]));
            Bootloader_profileAddCore(CSL_CORE_ID_C75SS1_0);
            socCpuCores[CSL_CORE_ID_C75SS1_0] = BOOTLOADER_APP_IMAGE_LOADED;
            bootCpuInfo[CSL_CORE_ID_C75SS1_0] = bootImageInfo->cpuInfo[CSL_CORE_ID_C75SS1_0];
        }
        if((SystemP_SUCCESS == status) && (TRUE == Bootloader_isCorePresent(bootHandle, CSL_CORE_ID_A53SS0_0)))
        {
            bootImageInfo->cpuInfo[CSL_CORE_ID_A53SS0_0].clkHz = Bootloader_socCpuGetClkDefault(CSL_CORE_ID_A53SS0_0);
            status = Bootloader_loadCpu(bootHandle, &(bootImageInfo->cpuInfo[CSL_CORE_ID_A53SS0_0]));
            Bootloader_profileAddCore(CSL_CORE_ID_A53SS0_0);
            socCpuCores[CSL_CORE_ID_A53SS0_0] = BOOTLOADER_APP_IMAGE_LOADED;
            bootCpuInfo[CSL_CORE_ID_A53SS0_0] = bootImageInfo->cpuInfo[CSL_CORE_ID_A53SS0_0];
        }
        if((SystemP_SUCCESS == status) && (TRUE == Bootloader_isCorePresent(bootHandle, CSL_CORE_ID_A53SS1_0)))
        {
            bootImageInfo->cpuInfo[CSL_CORE_ID_A53SS1_0].clkHz = Bootloader_socCpuGetClkDefault(CSL_CORE_ID_A53SS1_0);
            status = Bootloader_loadCpu(bootHandle, &(bootImageInfo->cpuInfo[CSL_CORE_ID_A53SS1_0]));
            Bootloader_profileAddCore(CSL_CORE_ID_A53SS1_0);
            socCpuCores[CSL_CORE_ID_A53SS1_0] = BOOTLOADER_APP_IMAGE_LOADED;
            bootCpuInfo[CSL_CORE_ID_A53SS1_0] = bootImageInfo->cpuInfo[CSL_CORE_ID_A53SS1_0];
        }
    }

    return status;
}

int32_t App_runCpus(Bootloader_Handle bootHandle, Bootloader_BootImageInfo *bootImageInfo)
{
    int32_t status = SystemP_SUCCESS;
    uint8_t cpuId;

    for(cpuId = 0; (cpuId < CSL_CORE_ID_MAX) && (SystemP_SUCCESS == status); cpuId++)
    {
        if(socCpuCores[cpuId] == BOOTLOADER_APP_IMAGE_LOADED)
        {
            status = Bootloader_runCpu(bootHandle, &(bootImageInfo->cpuInfo[cpuId]));
        }
    }
    return status;
}

int32_t App_boardDriversOpen()
{
    int32_t status = SystemP_SUCCESS;

    gFlashHandle[CONFIG_FLASH_SBL] = NULL;

    gFlashConfig[CONFIG_FLASH_SBL].attrs->driverInstance = CONFIG_OSPI_SBL;

    gFlashHandle[CONFIG_FLASH_SBL] = Flash_open(CONFIG_FLASH_SBL, &gFlashParams[CONFIG_FLASH_SBL]);
    if(NULL == gFlashHandle[CONFIG_FLASH_SBL])
    {
        DebugP_logError("FLASH open failed for instance %d !!!\r\n", CONFIG_FLASH_SBL);
        status = SystemP_FAILURE;
    }

    return status;
}

void App_boardDriversClose()
{
    Flash_close(gFlashHandle[CONFIG_FLASH_SBL]);
    gFlashHandle[CONFIG_FLASH_SBL] = NULL;
}

static void dm_thread(void *args)
{
    Sciserver_TirtosCfgPrms_t sciserverCfg = {0};

    sciserverCfg.hiTaskStack   = gUserHiTaskStack;
    sciserverCfg.loTaskStack   = gUserLoTaskStack;
    sciserverCfg.taskStackSize = SCISERVER_TASK_STACK_SIZE;

    DebugP_log("DM thread started, initializing sciserver\r\n");

    sciServer_init(&sciserverCfg);

    DebugP_log("Sciserver initialized\r\n");

    vTaskDelete(NULL);
}

void boot_app_ospi_main_thread(void *args)
{
    int32_t status;

    /* Open drivers */
    Drivers_open();
    Bootloader_profileAddProfilePoint("SBL Drivers_open");

    /* Open flash and board drivers */
    status = App_boardDriversOpen();
    DebugP_assertNoLog(status == SystemP_SUCCESS);
    Bootloader_profileAddProfilePoint("SBL Board_driversOpen");

    if(SystemP_SUCCESS == status)
    {
        Bootloader_BootImageInfo bootImageInfo;
        Bootloader_Params bootParams;
        Bootloader_Handle bootHandle;

        Bootloader_Params_init(&bootParams);
        Bootloader_BootImageInfo_init(&bootImageInfo);

        bootHandle = Bootloader_open(CONFIG_BOOTLOADER_FLASH_APPIMAGE, &bootParams);

        Bootloader_ReservedMemInit(BOOTLOADER_SECOND_STAGE_RESERVED_MEMORY_START, \
                                   BOOTLOADER_SECOND_STAGE_RESERVED_MEMORY_LENGTH);

        if(bootHandle != NULL)
        {
            ((Bootloader_Config *)bootHandle)->scratchMemPtr = gAppImage;
            status = App_loadImages(bootHandle, &bootImageInfo);
            Bootloader_profileAddProfilePoint("App_loadImages");
        }
        else
        {
            DebugP_logError("Bootloader_open failed !!\r\n");
            status = SystemP_FAILURE;
        }

        if(bootHandle != NULL)
        {
            Bootloader_profileUpdateAppimageSize(Bootloader_getMulticoreImageSize(bootHandle));
            Bootloader_profileUpdateMediaAndClk(BOOTLOADER_MEDIA_FLASH, OSPI_getInputClk(gOspiHandle[CONFIG_OSPI_SBL]));
        }

        /*
         * Print the SBL log BEFORE releasing the other cores.
         */
        if(SystemP_SUCCESS == status)
        {
            /* Use CONFIG_UART_SBL (UART0) for SBL logs */
            DebugP_uartSetDrvIndex(CONFIG_UART_SBL);

            Bootloader_profilePrintProfileLog();
            DebugP_log("Image loading done, switching to application ...\r\n");
            DebugP_log("Starting RTOS/Baremetal applications\r\n");
            DebugP_log("All tests have passed\r\n");
            UART_flushTxFifo(gUartHandle[CONFIG_UART_SBL]);

            status = App_runCpus(bootHandle, &bootImageInfo);
        }

        Bootloader_close(bootHandle);
    }

    if(status != SystemP_SUCCESS )
    {
        /* Use CONFIG_UART_SBL (UART0) for SBL logs */
        DebugP_uartSetDrvIndex(CONFIG_UART_SBL);

        /* Open UART to print failure log */
        DebugP_logError("Stage 2 booting failed!!\r\n");
    }

    /* Deinitialise the flash and driver peripheral used by boot-loader before starting other cores,
     * so that other systems can access and re-initialise it. */
    App_boardDriversClose();
    Drivers_close();

    /* Delete the task upon completion */
    vTaskDelete(NULL);
}

int main()
{
    Bootloader_profileReset();

    /* Init SOC-specific modules */
    System_init();
    Bootloader_profileAddProfilePoint("System_init");
    Board_init();
    Bootloader_profileAddProfilePoint("Board_init");

    gDmTask = xTaskCreateStatic(dm_thread,
                                "dm_thread",
                                TASK_SIZE_DM,
                                NULL,
                                TASK_PRI_DM_THREAD,
                                gDmTaskStack,
                                &gDmTaskObj);
    configASSERT(gDmTask != NULL);

    gBootTask = xTaskCreateStatic(boot_app_ospi_main_thread,      /* Pointer to the function that implements the task. */
                                  "boot_thread",                    /* Text name for the task.  This is to facilitate debugging only. */
                                  TASK_SIZE,                        /* Stack depth in units of StackType_t typically uint32_t on 32b CPUs */
                                  NULL,                             /* Not using the task parameter. */
                                  TASK_PRI_BOOT_THREAD,             /* task priority, 0 is lowest priority, configMAX_PRIORITIES-1 is highest */
                                  gBootTaskStack,                   /* pointer to stack base */
                                  &gBootTaskObj );                  /* pointer to statically allocated task object memory */
    configASSERT(gBootTask != NULL);

    Bootloader_profileAddProfilePoint("FreeRTOS Task Created");

    /* Start the scheduler to start the tasks executing. */
    vTaskStartScheduler();

    /*
     * The following line should never be reached because vTaskStartScheduler()
     * will only return if there was not enough FreeRTOS heap memory available to
     * create the Idle and (if configured) Timer tasks.  Heap management, and
     * techniques for trapping heap exhaustion, are described in the book text.
     */
    DebugP_assertNoLog(0);

    return 0;
}