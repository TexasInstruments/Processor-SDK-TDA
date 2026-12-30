/*
 *  Copyright (c) Texas Instruments Incorporated 2026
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
 *  \file main_baremetal.c
 *
 *  \brief UDMA safety mechanism example application. 
 *   
 *   Performing a DMA transfer from source buffer on memory location
 *   0x9555_5555 to destination buffer on memory location 0xAAAA_AAAA, and
 *   back. Then another one from 0x9555_5555 to 0x41CE_3200 and back. This
 *   tests basic UDMA functionalities and all address lines. Besides  that
 *   it calculates CRC for the initial source buffer payload data, embedes
 *   it into the buffer, does the mentioned DMA transfer  and  then at the
 *   destination side checks the validity of the transfered data using the
 *   CRC. Also checks if overrun happened during the transfer.
 */

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#include <stdint.h>
#include <string.h>
#include <drivers/udma.h>
#include <kernel/dpl/DebugP.h>
#include <kernel/dpl/SystemP.h>
#include <kernel/dpl/CacheP.h>
#include <kernel/dpl/SemaphoreP.h>
#include <sdl/mcrc/v0/sdl_mcrc.h>
#include <drivers/hw_include/tistdtypes.h>
#include <drivers/udma/v0/include/udma_ch.h>
#include <sdl/mcrc/v0/soc/j722s/sdl_mcrc_soc.h>
#include <drivers/udma/v0/include/udma_types.h>
#include <drivers/udma/v0/soc/j722s/udma_soc.h>
#include <drivers/udma/v0/include/udma_event.h>
#include <drivers/udma/v0/include/udma_utils.h>
#include <drivers/udma/v0/include/csl_udmap_tr.h>
#include <drivers/udma/v0/include/csl_udmap_cppi5.h>
#include <sdl/mcrc/v0/sdl_mcrc_hw.h>
#include <drivers/udma/v0/udma_priv.h>
#include <dpl_interface.h>
#include <sdl/include/sdl_types.h>
#include "ti_drivers_config.h"
#include "ti_board_config.h"
#include "ti_drivers_open_close.h"
#include "ti_board_open_close.h"

/* ========================================================================== */
/*                           Macros & Typedefs                                */
/* ========================================================================== */

/**
 * Application test parameters
 */
/** \brief Number of bytes to copy and buffer allocation */
#define APP_NUM_BYTES         (128U)
/** \brief Padding size for testing the overrun */
#define PADDING_SIZE                    (64U)
/** \brief Size of buffers that includes payload and padding */
#define BUFFER_SIZE                     (APP_NUM_BYTES + PADDING_SIZE)

/**
 * Ring parameters
 */
/** \brief Number of ring entries - we can prime this much memcpy operations */
#define APP_RING_ENTRIES        (1U)
/** \brief Size (in bytes) of each ring entry (Size of pointer - 64-bit) */
#define APP_RING_ENTRY_SIZE     (sizeof(uint64_t))
/** \brief Total ring memory */
#define APP_RING_MEM_SIZE       (APP_RING_ENTRIES * APP_RING_ENTRY_SIZE)
/** \brief This ensures every channel memory is aligned */
#define APP_RING_MEM_SIZE_ALIGN ((APP_RING_MEM_SIZE + UDMA_CACHELINE_ALIGNMENT) & ~(UDMA_CACHELINE_ALIGNMENT - 1U))

/**
 *  \brief UDMA TR packet descriptor memory.
 *  This contains the CSL_UdmapCppi5TRPD + Padding to sizeof(CSL_UdmapTR15) +
 *  one Type_15 TR (CSL_UdmapTR15) + one TR response of 4 bytes.
 *  Since CSL_UdmapCppi5TRPD is less than CSL_UdmapTR15, size is just two times
 *  CSL_UdmapTR15 for alignment.
 */
#define APP_TRPD_SIZE         ((sizeof(CSL_UdmapTR15) * 2U) + 4U)
/** \brief This ensures every channel memory is aligned */
#define APP_TRPD_SIZE_ALIGN   ((APP_TRPD_SIZE + UDMA_CACHELINE_ALIGNMENT) & ~(UDMA_CACHELINE_ALIGNMENT - 1U))

/* Size of payload data in buffer, used for CRC values calculation */
#define PAYLOAD_SIZE                    ((uint32_t) 120U)
/* Align the size of the payload buffer data for CRC calculation using UDMA transfer to MCRC block */
#define PAYLOAD_SIZE_ALIGN              ((PAYLOAD_SIZE + UDMA_CACHELINE_ALIGNMENT) & ~(UDMA_CACHELINE_ALIGNMENT - 1U))

/* CRC channel parameters */
#define APP_MCRC_INSTANCE               (MCU_MCRC64_0)
#define APP_MCRC_CHANNEL                (SDL_MCRC_CHANNEL_1)
#define APP_MCRC_CH_CCITENR_MASK        (SDL_MCRC_INTR_CH1_CCITENR_MASK)
#define APP_MCRC_WATCHDOG_PRELOAD_VAL   ((uint32_t) 0U)
#define APP_MCRC_BLOCK_PRELOAD_VAL      ((uint32_t) 0U)

/* CRC size parameters */
#define APP_MCRC_PATTERN_SIZE           ((uint32_t) 4U)
#define APP_MCRC_SECT_CNT               ((uint32_t) 1U)

/* ========================================================================== */
/*                          Function Declarations                             */
/* ========================================================================== */

/**
 * \brief This function unifies complete DMA transfer test.
 * 
 *  Does the complete job of DMA buffers preparation, transfer execution using
 *  the given UDMA channel, validation and checking.
 * 
 *  \param  chHandle     UDMA channel handle.
 * 
 *  \return \ref         Udma_ErrorCodes
 */
static int32_t UdmaApp_MemcpyTest(Udma_ChHandle chHandle);

/**
 * \brief   This function does one single DMA transfer.
 * 
 *  Clears the destination buffers and initializes padding region of it.
 *  Ensures cache coherency by writing back buffers from cache before DMA
 *  and invalidating the cache after it. Actual DMA transfer is performed
 *  by invoking \ref UdmaApp_UdmaMemcpy function using the given
 *  UDMA channel.
 *  
 *  \param  chHandle     UDMA channel handle.
 *  \param  destBuf      Pointer to destination buffer.
 *  \param  srcBuf       Pointer to destination buffer.
 * 
 *  \return \ref         Udma_ErrorCodes
 */                                       
static int32_t UdmaApp_SingleTransfer(Udma_ChHandle chHandle,
                                          uint8_t *destBuf,
                                          uint8_t *srcBuf);

/**
 * \brief   This function actually does the DMA transfer memcpy.
 * 
 *  Invokes the actual DMA transfer by updating TRDP, and submitting it to
 *  channel. The function makes sure the transfer is done by waiting for
 *  return descriptor in completion ring using the semaphor and then popping 
 *  the response from that completion ring. 
 * 
 *  \param  chHandle     UDMA channel handle.
 *  \param  destBuf      Pointer to destination buffer.
 *  \param  srcBuf       Pointer to destination buffer.
 *  \param  length       Transfer size in bytes.
 * 
 *  \return \ref         Udma_ErrorCodes
 */
static int32_t UdmaApp_UdmaMemcpy(Udma_ChHandle chHandle,
                                        void *destBuf,
                                        void *srcBuf,
                                        uint32_t length);

/**
 * \brief   This function calculates the CRC utilizing DMA and MCRC blocks.
 * 
 *  Invokes the DMA transfer from \ref srcBuf to the input of MCRC block
 *  by preparing the TRPD and submitting it to given UDMA channel. By
 *  invoking this transfer CRC signature value is calculated which can be 
 *  obtained using the CRC API.
 * 
 *  \param  chHandle     UDMA channel handle.
 *  \param  srcBuf       Pointer to destination buffer.
 *  \param  length       Transfer size in bytes.
 * 
 *  \return \ref         Udma_ErrorCodes
 */ 
static int32_t UdmaApp_UdmaCrc(Udma_ChHandle chHandle,
                                     void *srcBuf,
                                     uint32_t length);

/**
 * \brief   Function for extraction payload and embbeded CRC from buffer.
 * 
 *  Pointer to buffer \ref buf has a payload and CRC values embedded inside
 *  of it. This function extract them and then calculates new CRC values
 *  based on the payload data. Finally it compares the calculated and 
 *  extracted CRC values and prints appropriate messages.
 * 
 *  \param  chHandle     UDMA channel handle.
 *  \param  buf          Pointer to buffer containing payload and CRC data
 * 
 *  \return \ref         Udma_ErrorCodes
 */ 
static int32_t UdmaApp_ExtractPayloadAndCrc(Udma_ChHandle chHandle, 
                                                  uint8_t *buf);

/**
 * \brief   This function checks if overrun happend during DMA transfer.
 * 
 *  Pointer to buffer passed as a parameter has a padding region initialized 
 *  to some known values. Padding region comes right after the buffer payload
 *  data. After the DMA transfer this function is called to check if that
 *  region is modified and prints appropriate messages.
 * 
 *  \param  buf          Pointer to buffer with initialzed padding region
 * 
 *  \return \ref         Udma_ErrorCodes
 */ 
static int32_t UdmaApp_CheckOverrun(uint8_t *buf);

/**
 * \brief   DMA-comletion event callback function.
 * 
 *  This function is invoked by the UDMA driver when an event that
 *  indicates DMA completion happens. It signals the waiting task
 *  by posting some application level semaphor. This callback runs
 *  in interrupt context.
 * 
 *  \param  eventHandle     UDMA event handle
 *  \param  eventType       Event type reported by the driver
 *  \param  appData         Application data pointer provided at registration
 *                          Currently unused  
 * 
 *  \return None
 */ 
static void UdmaApp_UdmaEventDmaCb(Udma_EventHandle eventHandle,
                                         uint32_t eventType,
                                         void *appData);
/**
 * \brief   UDMA teardown-completion event callback function.
 * 
 *  This function is invoked by the UDMA driver whean a teardown packet 
 *  completion event is generated for the registered channel. On receiving
 *  a teardown event (UDMA_EVENT_TYPE_TEARDOWN_PACKET), it dequeues the
 *  teardown response from the teardown completion queue. 
 * 
 *  \param  eventHandle     UDMA event handle
 *  \param  eventType       Event type reported by the driver
 *  \param  appData         Application data pointer provided at registration
 *                          Currently unused 
 * 
 *  \return None
 */ 
static void UdmaApp_UdmaEventTdCb(Udma_EventHandle eventHandle,
                                        uint32_t eventType,
                                        void *appData);

/**
 * \brief   This function does UDMA parameters, channel and CRC configuration.
 * 
 *  Initializes the UDMA channel and CRC channel. Creates a semaphore used for
 *  completion waiting. Initializes the channel paremeters on opens it.
 *  Registers all events and finally enables the channel.
 * 
 *  \param  drvHandle   UDMA driver handle
 *  \param  chHandle    UDMA channel handle

 * 
 *  \return \ref        Udma_ErrorCodes
 */ 
static int32_t UdmaApp_Create(Udma_DrvHandle drvHandle, 
                                    Udma_ChHandle chHandle);

/**
 * \brief   UDMA driver cleanup function.
 * 
 *  This function disables UDMA channel, unregisters all events, closes
 *  the channel and deletes semaphor used for waiting on completion.
 *  Only the steps that \ref UdmaApp_Create completed successfully are
 *  undone, so it is safe to call after a partially failed create.
 * 
 *  \param  drvHandle   UDMA driver handle
 *  \param  chHandle    UDMA channel handle

 * 
 *  \return \ref        Udma_ErrorCodes
 */ 
static int32_t UdmaApp_Delete(Udma_DrvHandle drvHandle, 
                                    Udma_ChHandle chHandle);

/**
 * \brief   Initializes UDMA TRPD for a linear DMA transfer.
 * 
 *  This function prepares a single Transfer Request (TR) of type 15 inside
 *  the given TR packet descriptor (TRPD) memory. It configures the TR to 
 *  copy \ref length bytes from \ref srcBuf to \ref destBuf using linear 
 *  addressing, enables completion events, and associates the TRPD with the
 *  channel's completion queue ring.
 * 
 *  \param  chHandle    UDMA channel handle
 *  \param  pTrpdMem    Pointer to TRPD memory buffer to be populated
 *  \param  destBuf     Pointer to the DMA transfer destination buffer
 *  \param  srcBuf      Pointer to the DMA transfer source buffer
 *  \param  length      Size of the DMA transfer 
 * 
 *  \return None
 */ 
static void UdmaApp_UdmaTrpdInit(Udma_ChHandle chHandle,
                                       uint8_t *pTrpdMem,
                                       const void *destBuf,
                                       const void *srcBuf,
                                       uint32_t length);

/**
 * \brief   Initializes UDMA TRPD to stream data into an MCRC block.
 * 
 *  This function prepares a single Type-15 Transfer Request (TR) inside the
 *  provided TR packet descriptor (TRPD) to feed a source buffer into a CRC 
 *  hardware block (e.g. MCRC) via DMA. 
 * 
 *  \param  chHandle    UDMA channel handle
 *  \param  pTrpdMem    Pointer to TRPD memory buffer to be populated
 *  \param  destBuf     Pointer to the DMA transfer destination buffer, 
 *                      in this case address of the CRC PSA signature
 *                      register
 *  \param  srcBuf      Pointer to the DMA transfer source buffer
 *  \param  length      Size of the DMA transfer           
 * 
 *  \return None
 */ 
static void UdmaApp_CrcUdmaTrpdInit(Udma_ChHandle chHandle,
                                          uint8_t *pTrpdMem,
                                          const void *srcBuf,
                                          const void *destBuf,
                                          uint32_t length);

/* ========================================================================== */
/*                            Global Variables                                */
/* ========================================================================== */

/*
 * UDMA driver objects
 */
static Udma_ChObject    gUdmaChObj;
static Udma_EventObject gUdmaCqEventObj;
static Udma_EventObject gUdmaTdCqEventObj;

/*
 * UDMA Memories
 */
static uint8_t gTxRingMem[APP_RING_MEM_SIZE_ALIGN] __attribute__((aligned(UDMA_CACHELINE_ALIGNMENT)));
static uint8_t gTxCompRingMem[APP_RING_MEM_SIZE_ALIGN] __attribute__((aligned(UDMA_CACHELINE_ALIGNMENT)));
static uint8_t gTxTdCompRingMem[APP_RING_MEM_SIZE_ALIGN] __attribute__((aligned(UDMA_CACHELINE_ALIGNMENT)));
static uint8_t gUdmaTrpdMem[APP_TRPD_SIZE_ALIGN] __attribute__((aligned(UDMA_CACHELINE_ALIGNMENT)));

/*
 * CRC calculation buffer
 */
static uint8_t gCrcBuf[PAYLOAD_SIZE_ALIGN] __attribute__((aligned(UDMA_CACHELINE_ALIGNMENT), section(".data"))) = {1U};

/* 
 * UDMA Transfers buffers
 */
/** \brief Buffer set to section .udma_ddr_55 on address 0x9555_5555 in SDRAM. */
static uint8_t gBufDdr_55Pattern[BUFFER_SIZE] __attribute__((section(".udma_ddr_55")));
/** \brief Buffer set to section .udma_ddr_aa on address 0xAAAA_AAAA in SDRAM. */
static uint8_t gBufDdr_AAPattern[BUFFER_SIZE] __attribute__((section(".udma_ddr_aa")));
/** \brief Buffer set to section .udma_sram on address 0x79100000 in SRAM. */
static uint8_t gBufSram_91Pattern[BUFFER_SIZE] __attribute__((section(".udma_sram")));

/* Semaphore to indicate transfer completion */
static SemaphoreP_Object gUdmaAppDoneSem;

/* Global test pass/fail flag */
static volatile int32_t gUdmaAppResult = UDMA_SOK;

/*
 * Resources acquired by UdmaApp_Create. Each flag is set only once the
 * corresponding step succeeded, so that UdmaApp_Delete releases exactly
 * what was acquired, also when UdmaApp_Create fails part way through.
 */
static uint32_t gUdmaAppSemCreated        = FALSE;
static uint32_t gUdmaAppChOpened          = FALSE;
static uint32_t gUdmaAppCqEventRegistered = FALSE;
static uint32_t gUdmaAppTdEventRegistered = FALSE;
static uint32_t gUdmaAppChEnabled         = FALSE;

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

/*
 * UDMA memcpy test
 */
int32_t UdmaApp_MemcpyMain(void)
{
    int32_t         retVal     = UDMA_SOK;
    int32_t         status     = UDMA_SOK;
    Udma_DrvHandle  drvHandle  = &gUdmaDrvObj[CONFIG_UDMA0];
    Udma_ChHandle   chHandle   = &gUdmaChObj;

    DebugP_log("[INFO] UDMA memcpy application started...\r\n");

    retVal = UdmaApp_Create(drvHandle, chHandle);
    if (UDMA_SOK != retVal)
    {
        DebugP_log("[ERROR] UDMA App create failed!!\r\n");
    }
    else
    {
        DebugP_log("[INFO] UDMA App create successful!\r\n");

        retVal = UdmaApp_MemcpyTest(chHandle);
        if (UDMA_SOK != retVal)
        {
            DebugP_log("[ERROR] UDMA App memcpy test failed!!\r\n");
        }
        else
        {
            Udma_ChStats chStats;

            retVal = Udma_chGetStats(chHandle, &chStats);
            if (UDMA_SOK == retVal)
            {
                DebugP_log("\nUDMA App memcpy test statistics:\r\n");
                DebugP_log("Completed packet count       : %d\r\n", chStats.packetCnt);
                DebugP_log("Completed payload byte count : %d\r\n", chStats.completedByteCnt);
                DebugP_log("Started byte count           : %d\r\n\n", chStats.startedByteCnt);
            }
        }
    }

    status = UdmaApp_Delete(drvHandle, chHandle);

    if (UDMA_SOK != status)
    {
        DebugP_log("[ERROR] UDMA App delete failed!!\r\n");
        if (UDMA_SOK == retVal)
        {
            retVal = status;
        }
    }
    else
    {
        DebugP_log("[INFO] UDMA App delete successful!\r\n");
    }

    if ((UDMA_SOK == retVal) && (UDMA_SOK == gUdmaAppResult))
    {
        DebugP_log("UDMA memcpy using TR15 block copy Passed!!\r\n");
        DebugP_log("All tests have passed!!\r\n");
    }
    else
    {
        DebugP_log("UDMA memcpy using TR15 block copy Failed!!\r\n");
        DebugP_log("Some tests have failed!!\r\n");
    }

    return retVal;
}

static int32_t UdmaApp_MemcpyTest(Udma_ChHandle chHandle)
{
    int32_t     retVal = UDMA_SOK;
    uint32_t    i;

    /* Pointers to the buffers involved in DMA transfer */
    uint8_t     *srcBuf;
    uint8_t     *destBuf;  
    uint8_t     *payloadData = &gCrcBuf[0U];

    /* Fill the buffer with payload data */
    for (i = 0; i < PAYLOAD_SIZE; i++)
    {
        payloadData[i] = i;
    }

    /* Calculate the CRC signature value using the payload data */
    DebugP_log("Initial CRC calculation based on the payload data\r\n");
    retVal = UdmaApp_UdmaCrc(chHandle, payloadData, PAYLOAD_SIZE);

    if (UDMA_SOK == retVal)
    {
        DebugP_log("\r\n");

        /* Get the CRC signature value */
        SDL_MCRC_Signature_t sectSignVal;
        SDL_MCRC_InstType    instance = APP_MCRC_INSTANCE;
        SDL_MCRC_Channel_t   channel  = APP_MCRC_CHANNEL;
        SDL_MCRC_getPSASectorSig(instance, channel, &sectSignVal);

        /* DMA transfer from memory address 0x9555_5555 to 0xAAAA_AAAA */
        srcBuf  = &gBufDdr_55Pattern[0U];
        destBuf = &gBufDdr_AAPattern[0U];
        /* Append calculated CRC values at the end of srcBuf */
        memcpy(srcBuf, payloadData, PAYLOAD_SIZE);
        memcpy(srcBuf + PAYLOAD_SIZE, &sectSignVal.regL, sizeof(uint32_t));
        memcpy(srcBuf + PAYLOAD_SIZE + sizeof(uint32_t), &sectSignVal.regH, sizeof(uint32_t));

        /* DMA Transfer function call */
        retVal = UdmaApp_SingleTransfer(chHandle, destBuf, srcBuf);
    }

    if (UDMA_SOK == retVal)
    {
        /* Check the padding region for possible overrun during the DMA transfer */
        retVal = UdmaApp_CheckOverrun(destBuf);
    }
    if (UDMA_SOK == retVal)
    {
        /* Calculate CRC at the destination side and compare it to the CRC values embedded inside the buffer */
        retVal = UdmaApp_ExtractPayloadAndCrc(chHandle, destBuf);
    }

    DebugP_log("\r\n");

    if (UDMA_SOK == retVal)
    {
        /* DMA transfer from memory address 0xAAAA_AAAA to 0x9555_5555 */
        srcBuf  = &gBufDdr_AAPattern[0];
        destBuf = &gBufDdr_55Pattern[0];
        retVal = UdmaApp_SingleTransfer(chHandle, destBuf, srcBuf);

        if (UDMA_SOK == retVal)
        {
            /* Check the padding region for possible overrun during the DMA transfer */
            retVal = UdmaApp_CheckOverrun(destBuf);
        }
        
        if (UDMA_SOK == retVal)
        {
             /* Calculate CRC at the destination side and compare it to the CRC values embedded inside the buffer */
            retVal = UdmaApp_ExtractPayloadAndCrc(chHandle, destBuf);
        }

    }

    DebugP_log("\r\n");

    if (UDMA_SOK == retVal)
    {
        /* DMA transfer from memory address 0x9555_5555 to 0x79100000 */
        srcBuf  = &gBufDdr_55Pattern[0];
        destBuf = &gBufSram_91Pattern[0];
        retVal = UdmaApp_SingleTransfer(chHandle, destBuf, srcBuf);

        if (UDMA_SOK == retVal)
        {
            /* Check the padding region for possible overrun during the DMA transfer */
            retVal = UdmaApp_CheckOverrun(destBuf);
        }

        if (UDMA_SOK == retVal)
        {
            /* Calculate CRC at the destination side and compare it to the CRC values embedded inside the buffer */
            retVal = UdmaApp_ExtractPayloadAndCrc(chHandle, destBuf);
        }

    }

    DebugP_log("\r\n");

    if (UDMA_SOK == retVal)
    {
        /* DMA transfer from memory address 0x79100000 to 0x9555_5555 */
        srcBuf  = &gBufSram_91Pattern[0];
        destBuf = &gBufDdr_55Pattern[0];
        retVal = UdmaApp_SingleTransfer(chHandle, destBuf, srcBuf);

        if (UDMA_SOK == retVal)
        {
            /* Check the padding region for possible overrun during the DMA transfer */
            retVal = UdmaApp_CheckOverrun(destBuf);
        }

        if (UDMA_SOK == retVal)
        {
            /* Calculate CRC at the destination side and compare it to the CRC values embedded inside the buffer */
            retVal = UdmaApp_ExtractPayloadAndCrc(chHandle, destBuf);
        }
    }

    return (retVal);
}

static int32_t UdmaApp_SingleTransfer(Udma_ChHandle chHandle, uint8_t *destBuf, uint8_t *srcBuf)
{
    int32_t retVal = UDMA_SOK;
    uint32_t i;

    DebugP_log("DMA Transfer of buffer from address 0x%X", (uint32_t)(uintptr_t)srcBuf);
    DebugP_log(" to address 0x%X\r\n", (uint32_t)(uintptr_t)destBuf);
    

    /* Make sure destination buffer is set to all zeros */
    for (i = 0U; i < APP_NUM_BYTES; i++)
    {
        destBuf[i] = 0U;
    }
    /* Initialize padding region of destination buffer */
    for (i = 0U; i < PADDING_SIZE; i++)
    {
        destBuf[APP_NUM_BYTES+i] = 0xA5;
    }

    /* Writeback source and destination buffer */
    CacheP_wb(srcBuf, APP_NUM_BYTES, CacheP_TYPE_ALL);
    CacheP_wb(destBuf, APP_NUM_BYTES + PADDING_SIZE, CacheP_TYPE_ALL);

    /* Perform UDMA memcpy */
    retVal = UdmaApp_UdmaMemcpy(chHandle, destBuf, srcBuf, APP_NUM_BYTES);

    /* Invalidate destination buffer */
    CacheP_inv(destBuf, APP_NUM_BYTES + PADDING_SIZE, CacheP_TYPE_ALL);

    if (UDMA_SOK == retVal)
    {
        DebugP_log("... DMA transfer successful!\r\n");
    }

    return retVal;
}

static int32_t UdmaApp_UdmaMemcpy(Udma_ChHandle chHandle, void *destBuf, void *srcBuf, uint32_t length)
{
    int32_t     retVal = UDMA_SOK;
    uint32_t   *pTrResp, trRespStatus;
    uint64_t    pDesc = 0;
    uint8_t    *trpdMem = &gUdmaTrpdMem[0U];

    /* Update TR packet descriptor */
    UdmaApp_UdmaTrpdInit(chHandle, trpdMem, destBuf, srcBuf, length);

    /* Submit TRPD to channel */
    retVal = Udma_ringQueueRaw(Udma_chGetFqRingHandle(chHandle), (uint64_t) Udma_defaultVirtToPhyFxn(trpdMem, 0U, NULL));
    if (UDMA_SOK != retVal)
    {
        DebugP_log("[ERROR] Channel queue failed!!\r\n");
    }

    if (UDMA_SOK == retVal)
    {
        /* Wait for return descriptor in completion ring - this marks the
         * transfer completion */
        SemaphoreP_pend(&gUdmaAppDoneSem, SystemP_WAIT_FOREVER);

        /* Response received in completion queue */
        retVal = Udma_ringDequeueRaw(Udma_chGetCqRingHandle(chHandle), &pDesc);
        if (UDMA_SOK != retVal)
        {
            DebugP_log("[ERROR] No descriptor after callback!!\r\n");
            retVal = UDMA_EFAIL;
        }
    }

    if (UDMA_SOK == retVal)
    {
        /*
         * Sanity check
         */
        /* Check returned descriptor pointer */
        if (((uint64_t) Udma_defaultPhyToVirtFxn(pDesc, 0U, NULL)) != ((uint64_t) trpdMem))
        {
            DebugP_log("[ERROR] TR descriptor pointer returned doesn't "
                   "match the submitted address!!\r\n");
            retVal = UDMA_EFAIL;
        }
    }

    if (UDMA_SOK == retVal)
    {
        /* Invalidate cache */
        CacheP_inv(&gUdmaTrpdMem[0U], APP_TRPD_SIZE, CacheP_TYPE_ALL);

        /* check TR response status */
        pTrResp = (uint32_t *) (trpdMem + (sizeof(CSL_UdmapTR15) * 2U));
        trRespStatus = CSL_FEXT(*pTrResp, UDMAP_TR_RESPONSE_STATUS_TYPE);
        if (trRespStatus != CSL_UDMAP_TR_RESPONSE_STATUS_COMPLETE)
        {
            DebugP_log("[ERROR] TR Response not completed!!\r\n");
            retVal = UDMA_EFAIL;
        }
    }

    return (retVal);
}

static void UdmaApp_UdmaEventDmaCb(Udma_EventHandle eventHandle, uint32_t eventType, void *appData)
{
    if (UDMA_EVENT_TYPE_DMA_COMPLETION == eventType)
    {
        SemaphoreP_post(&gUdmaAppDoneSem);
    }
    else
    {
        gUdmaAppResult = UDMA_EFAIL;
    }

    return;
}

static void UdmaApp_UdmaEventTdCb(Udma_EventHandle eventHandle, uint32_t eventType, void *appData)
{
    int32_t             retVal;
    uint64_t            tdRespWord = 0U;
    CSL_UdmapTdResponse tdResp;
    Udma_RingHandle     tdCqRingHandle;

    if (UDMA_EVENT_TYPE_TEARDOWN_PACKET == eventType)
    {
        /* Response received in Teardown completion queue */
        tdCqRingHandle = Udma_chGetTdCqRingHandle(&gUdmaChObj);
        retVal = Udma_ringDequeueRaw(tdCqRingHandle, &tdRespWord);
        if (UDMA_SOK != retVal)
        {
            /* [ERROR] No TD response after callback!! */
            gUdmaAppResult = UDMA_EFAIL;
        }
        else
        {
            CSL_udmapGetTdResponse(tdRespWord, &tdResp);
        }
    }
    else
    {
        gUdmaAppResult = UDMA_EFAIL;
    }

    return;
}

static int32_t UdmaApp_Create(Udma_DrvHandle drvHandle, Udma_ChHandle chHandle)
{
    int32_t             retVal = UDMA_SOK;
    uint32_t            chType;
    Udma_ChPrms         chPrms;
    Udma_ChTxPrms       txPrms;
    Udma_ChRxPrms       rxPrms;

    Udma_EventHandle    tdCqEventHandle;
    Udma_EventPrms      tdCqEventPrms;

    Udma_EventHandle    cqEventHandle;
    Udma_EventPrms      cqEventPrms;

    /* Transfer completion semaphore. */
    retVal = SemaphoreP_constructBinary(&gUdmaAppDoneSem, 0);
    if(retVal != SystemP_SUCCESS)
    {
        DebugP_log("[ERROR] Instance semaphore create failed!!\r\n");
        retVal = UDMA_EFAIL;
    }
    else
    {
        gUdmaAppSemCreated = TRUE;
    }

    /* SDL address translation layer. */
    if (UDMA_SOK == retVal)
    {
        if (SDL_PASS != SDL_TEST_dplInit())
        {
            DebugP_log("[ERROR] SDL DPL init failed!!\r\n");
            retVal = UDMA_EFAIL;
        }
    }

    /* MCRC channel init. */
    if (UDMA_SOK == retVal)
    {
        if (SDL_PASS != SDL_MCRC_init(APP_MCRC_INSTANCE,
                                      APP_MCRC_CHANNEL,
                                      APP_MCRC_WATCHDOG_PRELOAD_VAL,
                                      APP_MCRC_BLOCK_PRELOAD_VAL))
        {
            DebugP_log("[ERROR] MCRC init failed!!\r\n");
            retVal = UDMA_EFAIL;
        }
    }


     /* Init channel parameters for a memory-to-memory TR based transfer */
    if (UDMA_SOK == retVal)
    {
        /* Init channel parameters */
        chType = UDMA_CH_TYPE_TR_BLK_COPY;
        UdmaChPrms_init(&chPrms, chType);
        /* Free queue: the application queues a TRPD here, the DMA picks it up */
        chPrms.fqRingPrms.ringMem       = &gTxRingMem[0U];
        chPrms.fqRingPrms.elemCnt       = 1;
        chPrms.fqRingPrms.ringMemSize   = chPrms.fqRingPrms.elemCnt * sizeof(uint64_t);

        /* Completion queue: the DMA returns the TRPD here once it is done */
        chPrms.cqRingPrms.ringMem       = &gTxCompRingMem[0U];
        chPrms.cqRingPrms.elemCnt       = 1;
        chPrms.cqRingPrms.ringMemSize   = chPrms.fqRingPrms.elemCnt * sizeof(uint64_t);

        /* Teardown completion queue: used when the channel is torn down */
        chPrms.tdCqRingPrms.ringMem     = &gTxTdCompRingMem[0U];
        chPrms.tdCqRingPrms.elemCnt     = 1;
        chPrms.tdCqRingPrms.ringMemSize = chPrms.fqRingPrms.elemCnt * sizeof(uint64_t);

        /* Open channel for block copy */
        retVal = Udma_chOpen(drvHandle, chHandle, chType, &chPrms);
        if(UDMA_SOK != retVal)
        {
            DebugP_log("[ERROR] UDMA channel open failed!!\r\n");
        }
        else
        {
            gUdmaAppChOpened = TRUE;
        }
    }

    if (UDMA_SOK == retVal)
    {
        /* Config TX channel - reads from the source buffer. */
        UdmaChTxPrms_init(&txPrms, chType);
        retVal = Udma_chConfigTx(chHandle, &txPrms);
        if(UDMA_SOK != retVal)
        {
            DebugP_log("[ERROR] UDMA TX channel config failed!!\r\n");
        }
    }

    if (UDMA_SOK == retVal)
    {
        /* Config RX channel - which is implicitly paired to TX channel in block copy mode. */
        UdmaChRxPrms_init(&rxPrms, chType);
        retVal = Udma_chConfigRx(chHandle, &rxPrms);
        if(UDMA_SOK != retVal)
        {
            DebugP_log("[ERROR] UDMA RX channel config failed!!\r\n");
        }
    }

    if (UDMA_SOK == retVal)
    {
        /* Register ring completion callback */
        cqEventHandle = &gUdmaCqEventObj;
        UdmaEventPrms_init(&cqEventPrms);
        cqEventPrms.eventType         = UDMA_EVENT_TYPE_DMA_COMPLETION;
        cqEventPrms.eventMode         = UDMA_EVENT_MODE_SHARED;
        cqEventPrms.chHandle          = chHandle;
        cqEventPrms.masterEventHandle = Udma_eventGetGlobalHandle(drvHandle);
        cqEventPrms.eventCb           = &UdmaApp_UdmaEventDmaCb;
        retVal = Udma_eventRegister(drvHandle, cqEventHandle, &cqEventPrms);
        if (UDMA_SOK != retVal)
        {
            DebugP_log("[ERROR] UDMA CQ event register failed!!\r\n");
        }
        else
        {
            gUdmaAppCqEventRegistered = TRUE;
        }
    }

    if (UDMA_SOK == retVal)
    {
        /* Teardown completion event, raised when the channel is disabled */
        tdCqEventHandle = &gUdmaTdCqEventObj;
        UdmaEventPrms_init(&tdCqEventPrms);
        tdCqEventPrms.eventType         = UDMA_EVENT_TYPE_TEARDOWN_PACKET;
        tdCqEventPrms.eventMode         = UDMA_EVENT_MODE_SHARED;
        tdCqEventPrms.chHandle          = chHandle;
        tdCqEventPrms.masterEventHandle = Udma_eventGetGlobalHandle(drvHandle);
        tdCqEventPrms.eventCb           = &UdmaApp_UdmaEventTdCb;
        retVal = Udma_eventRegister(drvHandle, tdCqEventHandle, &tdCqEventPrms);
        if (UDMA_SOK != retVal)
        {
            DebugP_log("[ERROR] UDMA Teardown CQ event register failed!!\r\n");
        }
        else
        {
            gUdmaAppTdEventRegistered = TRUE;
        }
    }

    if (UDMA_SOK == retVal)
    {
        /* Channel enable */
        retVal = Udma_chEnable(chHandle);
        if(UDMA_SOK != retVal)
        {
            DebugP_log("[ERROR] UDMA channel enable failed!!\r\n");
        }
        else
        {
            gUdmaAppChEnabled = TRUE;
        }
    }

    return (retVal);
}

static int32_t UdmaApp_Delete(Udma_DrvHandle drvHandle, Udma_ChHandle chHandle)
{
    int32_t             retVal = UDMA_SOK;
    int32_t             status, tempRetVal;
    uint64_t            pDesc;

    if (TRUE == gUdmaAppChEnabled)
    {
        status = Udma_chDisable(chHandle, UDMA_DEFAULT_CH_DISABLE_TIMEOUT);
        if (UDMA_SOK != status)
        {
            DebugP_log("[ERROR] UDMA channel disable failed!!\r\n");
            retVal = status;
        }
        gUdmaAppChEnabled = FALSE;
    }

    if (TRUE == gUdmaAppChOpened)
    {
        /* Flush any pending request from the free queue */
        while (1)
        {
            tempRetVal = Udma_ringFlushRaw(Udma_chGetFqRingHandle(chHandle), &pDesc);
            if (UDMA_ETIMEOUT == tempRetVal)
            {
                break;
            }
        }
    }

    if (TRUE == gUdmaAppTdEventRegistered)
    {
        /* Unregister the teardown completion event */
        status = Udma_eventUnRegister(&gUdmaTdCqEventObj);
        if (UDMA_SOK != status)
        {
            DebugP_log("[ERROR] UDMA teardown CQ event unregister failed!!\r\n");

            if (UDMA_SOK == retVal)
            {
                retVal = status;
            }
        }
        gUdmaAppTdEventRegistered = FALSE;
    }

    if (TRUE == gUdmaAppCqEventRegistered)
    {
        /* Unregister the ring completion event */
        status = Udma_eventUnRegister(&gUdmaCqEventObj);
        if (UDMA_SOK != status)
        {
            DebugP_log("[ERROR] UDMA CQ event unregister failed!!\r\n");

            if (UDMA_SOK == retVal)
            {
                retVal = status;
            }
        }
        gUdmaAppCqEventRegistered = FALSE;
    }

    if (TRUE == gUdmaAppChOpened)
    {
        status = Udma_chClose(chHandle);
        if (UDMA_SOK != status)
        {
            DebugP_log("[ERROR] UDMA channel close failed!!\r\n");

            if (UDMA_SOK == retVal)
            {
                retVal = status;
            }
        }
        gUdmaAppChOpened = FALSE;
    }

    if (TRUE == gUdmaAppSemCreated)
    {
        /* Delete the instance semaphore */
        SemaphoreP_destruct(&gUdmaAppDoneSem);
        gUdmaAppSemCreated = FALSE;
    }

    return (retVal);
}

static void UdmaApp_UdmaTrpdInit(Udma_ChHandle chHandle, uint8_t *pTrpdMem, const void *destBuf, const void *srcBuf, uint32_t patternSize)
{
    CSL_UdmapCppi5TRPD *pTrpd = (CSL_UdmapCppi5TRPD *) pTrpdMem;
    CSL_UdmapTR15 *pTr = UdmaUtils_getTrpdTr15Pointer(pTrpdMem, 0U);
    uint32_t *pTrResp = (uint32_t *) (pTrpdMem + (sizeof(CSL_UdmapTR15) * 2U));
    uint32_t cqRingNum = Udma_chGetCqRingNum(chHandle);

    /* Make TRPD */
    UdmaUtils_makeTrpd((uint8_t *)pTrpd, UDMA_TR_TYPE_15, 1U, cqRingNum);

    /* Setup TR */
    pTr->flags    = CSL_FMK(UDMAP_TR_FLAGS_TYPE, 15)                                            |
                    CSL_FMK(UDMAP_TR_FLAGS_STATIC, 0U)                                          |
                    CSL_FMK(UDMAP_TR_FLAGS_EOL, 0U)                                             |   /* NA */
                    CSL_FMK(UDMAP_TR_FLAGS_EVENT_SIZE, CSL_UDMAP_TR_FLAGS_EVENT_SIZE_COMPLETION)|
                    CSL_FMK(UDMAP_TR_FLAGS_TRIGGER0, CSL_UDMAP_TR_FLAGS_TRIGGER_NONE)           |
                    CSL_FMK(UDMAP_TR_FLAGS_TRIGGER0_TYPE, CSL_UDMAP_TR_FLAGS_TRIGGER_TYPE_ALL)  |
                    CSL_FMK(UDMAP_TR_FLAGS_TRIGGER1, CSL_UDMAP_TR_FLAGS_TRIGGER_NONE)           |
                    CSL_FMK(UDMAP_TR_FLAGS_TRIGGER1_TYPE, CSL_UDMAP_TR_FLAGS_TRIGGER_TYPE_ALL)  |
                    CSL_FMK(UDMAP_TR_FLAGS_CMD_ID, 0x25U)                                       |   /* This will come back in TR response */
                    CSL_FMK(UDMAP_TR_FLAGS_SA_INDIRECT, 0U)                                     |
                    CSL_FMK(UDMAP_TR_FLAGS_DA_INDIRECT, 0U)                                     |
                    CSL_FMK(UDMAP_TR_FLAGS_EOP, 1U);
    pTr->icnt0    = patternSize;
    pTr->icnt1    = 1U;
    pTr->icnt2    = 1U;
    pTr->icnt3    = 1U;
    pTr->dim1     = pTr->icnt0;
    pTr->dim2     = (pTr->icnt0 * pTr->icnt1);
    pTr->dim3     = (pTr->icnt0 * pTr->icnt1 * pTr->icnt2);
    pTr->addr     = (uint64_t) Udma_defaultVirtToPhyFxn(srcBuf, 0U, NULL);
    pTr->fmtflags = 0x00000000U;        /* Linear addressing, 1 byte per elem.
                                           Replace with CSL-FL API */
    pTr->dicnt0   = patternSize;
    pTr->dicnt1   = 1U;
    pTr->dicnt2   = 1U;
    pTr->dicnt3   = 1U;
    pTr->ddim1    = pTr->dicnt0;
    pTr->ddim2    = (pTr->dicnt0 * pTr->dicnt1);
    pTr->ddim3    = (pTr->dicnt0 * pTr->dicnt1 * pTr->dicnt2);
    pTr->daddr    = (uint64_t) Udma_defaultVirtToPhyFxn(destBuf, 0U, NULL);

    /* Clear TR response memory */
    *pTrResp = 0xFFFFFFFFU;

    /* Writeback cache */
    CacheP_wb(pTrpdMem, APP_TRPD_SIZE, CacheP_TYPE_ALL);

    return;
}

static void UdmaApp_CrcUdmaTrpdInit(Udma_ChHandle chHandle, uint8_t *pTrpdMem, const void *srcBuf, const void *destBuf, uint32_t length)
{
    CSL_UdmapTR15 *pTr = UdmaUtils_getTrpdTr15Pointer(pTrpdMem, 0U);
    uint32_t *pTrResp = (uint32_t *) (pTrpdMem + (sizeof(CSL_UdmapTR15) * 2U));
    uint32_t cqRingNum = Udma_chGetCqRingNum(chHandle);
    uint32_t cCnt;

    /* Make TRPD */
    UdmaUtils_makeTrpd(pTrpdMem, UDMA_TR_TYPE_15, 1U, cqRingNum);

    /* Setup TR */
    cCnt = 1;
    while ((length / cCnt) > 0x7FFFU)
    {
        cCnt = cCnt * 2;
    }
    pTr->flags    = CSL_FMK(UDMAP_TR_FLAGS_TYPE, 15)                                            |
                    CSL_FMK(UDMAP_TR_FLAGS_STATIC, 0U)                                          |
                    CSL_FMK(UDMAP_TR_FLAGS_EOL, 0U)                                             |   /* NA */
                    CSL_FMK(UDMAP_TR_FLAGS_EVENT_SIZE, CSL_UDMAP_TR_FLAGS_EVENT_SIZE_COMPLETION)|
                    CSL_FMK(UDMAP_TR_FLAGS_TRIGGER0, CSL_UDMAP_TR_FLAGS_TRIGGER_NONE)           |
                    CSL_FMK(UDMAP_TR_FLAGS_TRIGGER0_TYPE, CSL_UDMAP_TR_FLAGS_TRIGGER_TYPE_ALL)  |
                    CSL_FMK(UDMAP_TR_FLAGS_TRIGGER1, CSL_UDMAP_TR_FLAGS_TRIGGER_NONE)           |
                    CSL_FMK(UDMAP_TR_FLAGS_TRIGGER1_TYPE, CSL_UDMAP_TR_FLAGS_TRIGGER_TYPE_ALL)  |
                    CSL_FMK(UDMAP_TR_FLAGS_CMD_ID, 0x25U)                                       |   /* This will come back in TR response */
                    CSL_FMK(UDMAP_TR_FLAGS_SA_INDIRECT, 0U)                                     |
                    CSL_FMK(UDMAP_TR_FLAGS_DA_INDIRECT, 0U)                                     |
                    CSL_FMK(UDMAP_TR_FLAGS_EOP, 1U);
    pTr->icnt0    = length;
    pTr->icnt1    = 1U;
    pTr->icnt2    = 1U;
    pTr->icnt3    = 1U;
    pTr->dim1     = pTr->icnt0;
    pTr->dim2     = (pTr->icnt0 * pTr->icnt1);
    pTr->dim3     = (pTr->icnt0 * pTr->icnt1 * pTr->icnt2);
    pTr->addr     = (uint64_t) Udma_defaultVirtToPhyFxn(srcBuf, 0U, NULL);
    pTr->fmtflags = 0x00000000U;        /* Linear addressing, 1 byte per elem.
                                           Replace with CSL-FL API */
    pTr->dicnt0   = APP_MCRC_PATTERN_SIZE;
    pTr->dicnt1   = (length / pTr->dicnt0) / cCnt;
    pTr->dicnt2   = cCnt;
    pTr->dicnt3   = 1U;
    pTr->ddim1    = 0U;
    pTr->ddim2    = 0U;
    pTr->ddim3    = 0U;
    pTr->daddr    = (uint64_t) Udma_defaultVirtToPhyFxn(destBuf, 0U, NULL);

    /* Clear TR response memory */
    *pTrResp = 0xFFFFFFFFU;

    /* Writeback cache */
    CacheP_wb(pTrpdMem, APP_TRPD_SIZE, CacheP_TYPE_ALL);

    return;
}

static int32_t UdmaApp_UdmaCrc(Udma_ChHandle chHandle, void *srcBuf, uint32_t length)
{
    int32_t                     retVal      = UDMA_SOK;
    uint16_t                    timeout     = 0xFFFF;
    uint64_t                    pDesc       = 0;
    uint8_t                     *trpdMem    = &gUdmaTrpdMem[0U];
    SDL_MCRC_InstType           instance    = APP_MCRC_INSTANCE;
    SDL_MCRC_Channel_t          channel     = APP_MCRC_CHANNEL;
    SDL_MCRC_Signature_t        sectSignVal;
    SDL_MCRC_SignatureRegAddr_t psaSignRegAddr;
    uint32_t                    patternCnt  = length / APP_MCRC_PATTERN_SIZE;
    uint32_t                    *pTrResp, trRespStatus;

    sectSignVal.regL = 0U;
    sectSignVal.regH = 0U;

    /* Writeback source buffer */
    CacheP_wb(srcBuf, PAYLOAD_SIZE, CacheP_TYPE_ALL);

    /* Get CRC PSA signature register address */
    SDL_MCRC_getPSASigRegAddr(instance, channel, &psaSignRegAddr);
    DebugP_log("MCRC PSA reg addr: 0x%08X\r\n", psaSignRegAddr.regL);
    SDL_MCRC_channelReset(instance, channel);
    SDL_MCRC_config(instance, channel, patternCnt, APP_MCRC_SECT_CNT, SDL_MCRC_OPERATION_MODE_SEMICPU);

    /* Update TR packet descriptor */
    UdmaApp_CrcUdmaTrpdInit(chHandle, trpdMem, srcBuf, (void *)(uintptr_t) psaSignRegAddr.regL, length);

    /* Submit TRPD to channel */ // Transfer paket deskriptor
    retVal = Udma_ringQueueRaw(Udma_chGetFqRingHandle(chHandle), (uint64_t) Udma_defaultVirtToPhyFxn(trpdMem, 0U, NULL));
    if (UDMA_SOK != retVal)
    {
        DebugP_log("[ERROR] Channel queue failed!!\r\n");
    }

    if (UDMA_SOK == retVal)
    {
        /* Wait for return descriptor in completion ring - this marks the
         * transfer completion */
        SemaphoreP_pend(&gUdmaAppDoneSem, SystemP_WAIT_FOREVER);

        /* Response received in completion queue */
        retVal = Udma_ringDequeueRaw(Udma_chGetCqRingHandle(chHandle), &pDesc);
        if (UDMA_SOK != retVal)
        {
            DebugP_log("[ERROR] No descriptor after callback!!\r\n");
            retVal = UDMA_EFAIL;
        }
    }

    if (UDMA_SOK == retVal)
    {
        /*
         * Sanity check
         */
        /* Check returned descriptor pointer */
        if (((uint64_t) Udma_defaultPhyToVirtFxn(pDesc, 0U, NULL)) != ((uint64_t) trpdMem))
        {
            DebugP_log("[ERROR] TR descriptor pointer returned doesn't "
                   "match the submitted address!!\r\n");
            retVal = UDMA_EFAIL;
        }
    }

    if (UDMA_SOK == retVal)
    {
        /* Invalidate cache */
        CacheP_inv(&gUdmaTrpdMem[0U], APP_TRPD_SIZE, CacheP_TYPE_ALL);

        /* check TR response status */
        pTrResp = (uint32_t *) (trpdMem + (sizeof(CSL_UdmapTR15) * 2U));
        trRespStatus = CSL_FEXT(*pTrResp, UDMAP_TR_RESPONSE_STATUS_TYPE);
        if (trRespStatus != CSL_UDMAP_TR_RESPONSE_STATUS_COMPLETE)
        {
            DebugP_log("[ERROR] TR Response not completed!!\r\n");
            retVal = UDMA_EFAIL;
        }
    }

    if (UDMA_SOK == retVal)
    {
        uint32_t intrStatus;

        /* Wait here till CRC compression complete is set. */
        while (timeout > 0U)
        {
            SDL_MCRC_getIntrStatus(APP_MCRC_INSTANCE, APP_MCRC_CHANNEL, &intrStatus);
            if ((intrStatus & APP_MCRC_CH_CCITENR_MASK) == 0x1U)
            {
                break;
            }
            timeout--;
        }

        if (0 == timeout)
        {
            DebugP_log("[ERROR] MCRC timed out during test!!\r\n");
            retVal = UDMA_ETIMEOUT;
        }
        else
        {
            SDL_MCRC_getPSASectorSig(APP_MCRC_INSTANCE, APP_MCRC_CHANNEL, &sectSignVal);
            DebugP_log("...CRC Signature Value - L: 0x%08x, ", sectSignVal.regL);
            DebugP_log("H: 0x%08x\r\n", sectSignVal.regH);
            
            SDL_MCRC_clearIntr(APP_MCRC_INSTANCE, APP_MCRC_CHANNEL, SDL_MCRC_CHANNEL_IRQSTATUS_RAW_MAIN_ALL);
        }
    }

    return (retVal);
}

static int32_t UdmaApp_ExtractPayloadAndCrc(Udma_ChHandle chHandle, uint8_t *buf)
{
    int32_t retVal = UDMA_SOK;

    if (UDMA_SOK == retVal)
    {
        /* Pointer to the buffer prepared for UDMA CRC transfer*/
        uint8_t *crcDestBuf = &gCrcBuf[0];
        /* Fill the crcDestBuf with only the payload data from buf */
        memcpy(crcDestBuf, buf, PAYLOAD_SIZE);

        /* Calculate CRC from the destination buffer payload data */
        DebugP_log("Calculate CRC values on destination side: \r\n");
        retVal = UdmaApp_UdmaCrc(chHandle, crcDestBuf, PAYLOAD_SIZE);

        /* Get the CRC signature value */
        SDL_MCRC_Signature_t sectSignVal;
        SDL_MCRC_getPSASectorSig(APP_MCRC_INSTANCE, APP_MCRC_CHANNEL, &sectSignVal);

        if (UDMA_SOK == retVal)
        {
            /* Compare the embedded and calculated CRC signature values */
            DebugP_log("Compare embedded and calculated CRC values on destination side: \r\n");
            /* After the UDMA memcpy, extract CRCs and compare them */
            uint32_t *crcPtr = (uint32_t *)(buf + PAYLOAD_SIZE);

            if ((crcPtr[0] == sectSignVal.regL) && (crcPtr[1] == sectSignVal.regH))
            {
                DebugP_log("...CRC Check Successful. Signature values MATCH!\r\n");
                retVal = UDMA_SOK;
            }
            else
            {
                DebugP_log("...CRC Check Fail. Signature values DO NOT MATCH!\r\n");
                retVal = UDMA_EFAIL;
            }

        }
    }

    return retVal;
}

static int32_t UdmaApp_CheckOverrun(uint8_t *buf)
{
    uint32_t i;
    int32_t retVal = UDMA_SOK;
    

    DebugP_log("Check the padding/guard region of the destination buffer for overrun:\r\n");

    for (i = 0U; i < PADDING_SIZE; i++)
    {
        if (buf[APP_NUM_BYTES + i] != 0xA5U)
        {
            DebugP_log("... Overrun Check Fail. Padding region at +%u bytes ", i);
            DebugP_log("(addr=0x%08X) unexpected!\r\n", (uint32_t)(uintptr_t)&buf[APP_NUM_BYTES + i]);

            retVal = UDMA_EFAIL;
        }
    }
    
    if (UDMA_SOK == retVal)
    {
        DebugP_log("... Overrun Check Successful. Padding/guard region intact!\r\n");
    }
    
    return retVal;
}

int main(void)
{
    int32_t status  = SystemP_SUCCESS;
    int32_t retVal  = UDMA_SOK;

    /* 
     * Initialize SoC: DPL, Sciclient, power/clocks, pinmux and MPU regions.
     * The MPU regions set up here are what make the DDR and MSRAM test
     * buffers accessible.
     */
    System_init();
    Board_init();

    /* Open the UART used for the console log */
    Drivers_open();
    status = Board_driversOpen();
    DebugP_assert(SystemP_SUCCESS == status);

    /* Run the UDMA diagnostic test */
    retVal = UdmaApp_MemcpyMain();

    Board_driversClose();
    Drivers_close();

    Board_deinit();
    System_deinit();

    return (retVal);
}