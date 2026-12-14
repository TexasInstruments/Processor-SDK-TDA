# DSS – Hardware Underflow leading to SYNCLOST {#IP_FMA_DSS_UNDERFLOW_LEADING_TO_SYNCLOST_PAGE}

[TOC]

# Introduction

The Display Subsystem (DSS) reads the frames to be displayed from DDR through
its video pipes. Every pipe has a FIFO that is filled by DMA reads from DDR and
drained by the Video Port (VP) at the pixel clock rate. If the data does not
arrive in time, the FIFO of a pipe runs empty while the VP still needs pixels.
The DSS reports this condition as a pipe underflow, and reports SYNCLOST when the
VP loses the synchronization of the output timing.

This example generates DDR traffic with the DMA engines local to the C7x cores
while the DSS is displaying, and reads back the underflow and SYNCLOST counters
reported by the DSS driver.

The example consists of two applications that are built into one appimage and
run together:

* `dss_display.c` (`examples/ip_fma/dss_syncloss`) runs on the ARM MAIN R5F. It displays
  two frames on HDMI and reports the underflow count of each pipe and the
  SYNCLOST count of the Video Port at the end of the test.
* `dru_load.c` (`examples/ip_fma/dss_syncloss`) runs on both C7x cores. Each core uses
  its local Data Routing Unit (DRU) to copy a 1 MB block in DDR again and again
  while the display test is running.

# Supported Combinations {#IP_FMA_DSS_UNDERFLOW_LEADING_TO_SYNCLOST_COMBOS}

\cond SOC_J722S

 Parameter      | Value
 ---------------|-----------
 CPU + OS       | main-r5fss0-0 freertos (dss_app)
 ^              | c75ss0-0 freertos      (dru_app)
 ^              | c75ss1-0 freertos      (dru_app)
 Toolchain      | ti-arm-clang
 ^              | ti-c7000
 Board          | @VAR_BOARD_NAME_LOWER
 Example folder | examples/ip_fma/dss_syncloss

\endcond

The applications are packed into one multicore appimage with the following
core IDs:

 Core           | Application                               | Core ID
 ---------------|-------------------------------------------|---------
 wkup-r5fss0-0  | Sciserver (`sciclient_get_version.c`)      | 1
 main-r5fss0-0  | dss_app                                   | 2
 c75ss0-0       | dru_app                                   | 3
 c75ss1-0       | dru_app                                   | 4

# DSS Configuration

The display path is configured in the SysConfig file of dss_app
(`j722s-evm/main-r5fss0-0_freertos/example.syscfg`).

 Parameter        | SysConfig value                  | Generated value
 -----------------|----------------------------------|---------------------------------
 Display output   | `selectDisplayInterface = HDMI`  | `DSS_HDMI_INTERFACE`
 Overlay manager  | `selectOverlayManager = OVR2`    | `CSL_DSS_OVERLAY_ID_2`
 Video Port       | `selectVP = VP2`                 | `CSL_DSS_VP_ID_2`
 First pipe       | VID1, 1920x1080 in and out, scaler disabled, position (0,0)  | `CSL_DSS_VID_PIPE_ID_VID1`
 Second pipe      | VIDL1, 1920x1080 in and out, position (0,0) | `CSL_DSS_VID_PIPE_ID_VIDL1`

Both pipes read a 1920x1080 BGRA32 frame. The frame buffers
`gFirstPipelineFrameBuf` and `gSecondPipelineFrameBuf` are placed in the DDR
section `.dssFrameBuffer` and are filled with a test pattern by
`Disp_prepareFrameBuffer()` from
`examples/drivers/dss/dss_test_pattern/dss_display_pattern.c`.

The application changes one global DSS parameter. The priority of the DSS read
transactions on the CBA interconnect is set to the lowest level, so that the
other masters are served first:

\code
Dss_dctrlGlobalDssParamsInit(globalDssParams);
globalDssParams->cbaCfg.priHigh = 0x7U;
globalDssParams->cbaCfg.priLow  = 0x7U;
\endcode

The pipe DMA parameters (FIFO thresholds and preload) keep the values set by
`Dss_dispParamsInit()`.

# DRU Instance Selection

@VAR_SOC_NAME has a DRU local to each C7x subsystem. The load generator uses
these DRUs, one per C7x core. The instance is selected in three places.

**UDMA driver instance (SysConfig).** The SysConfig file of each C7x selects the
local DRU of that core as the UDMA instance:

 Core      | SysConfig (`udma1.instance`) | Generated `instId`       | DRU registers (`udma_soc.c`)
 ----------|------------------------------|--------------------------|------------------------------
 c75ss0-0  | `C7X_DRU_0`                  | `UDMA_INST_ID_C7X_DRU_0` | `CSL_C7X256V0_DRU_BASE`
 c75ss1-0  | `C7X_DRU_1`                  | `UDMA_INST_ID_C7X_DRU_1` | `CSL_C7X256V1_DRU_BASE`

**UTC ID of the channel.** The UDMA driver handles a DRU as a UTC (Unified
Transfer Controller) instance, so the channel is opened as `UDMA_CH_TYPE_UTC`
with `utcId = UDMA_UTC_ID_MSMC_DRU0`:

\code
UdmaChPrms_init(&chPrms, UDMA_CH_TYPE_UTC);
chPrms.utcId = UDMA_UTC_ID_MSMC_DRU0;
retVal = Udma_chOpen(drvHandle, chHandle, UDMA_CH_TYPE_UTC, &chPrms);
\endcode

`UDMA_UTC_ID_MSMC_DRU0` is the only UTC ID of type DRU on @VAR_SOC_NAME (the
other two, `UDMA_UTC_ID_VPAC_TC0` and `UDMA_UTC_ID_DMPAC_TC0`, are of type
`UDMA_UTC_TYPE_DRU_VHWA`). The MSMC part of the name does not describe the
hardware on @VAR_SOC_NAME. The register base used for this UTC ID is selected by
the build define of the core in `source/drivers/udma/v0/soc/j722s/udma_soc.h`:

\code
#if defined (BUILD_C75X_1)
#define UDMA_UTC_BASE_DRU0                  (CSL_C7X256V0_DRU_BASE)
#elif defined (BUILD_C75X_2)
#define UDMA_UTC_BASE_DRU0                  (CSL_C7X256V1_DRU_BASE)
#else
#define UDMA_UTC_BASE_DRU0                  (CSL_VPAC0_IVPAC_TOP_0_CFG_SLV_DRU_UTC_VPAC0_DRU_MMR_CFG_DRU_DRU_BASE)
#endif
\endcode

The c75ss0-0 build is compiled with `BUILD_C75X_1` and the c75ss1-0 build with
`BUILD_C75X_2`, so on each C7x the channel is opened on the local DRU of that
core.

**Channel number and queue.** `UdmaChPrms_init()` sets `chNum` to
`UDMA_DMA_CH_ANY`, so `Udma_chOpen()` allocates the next free channel from the
channel range reserved for the core in
`source/drivers/udma/v0/soc/j722s/udma_rmcfg.c`. The channel is scheduled on DRU
queue 3 (`UDMA_DEFAULT_UTC_DRU_QUEUE_ID`).

**Why the C7x cores.** The TR submission function `Udma_chDruSubmitTr()` is
compiled only for C7x builds (`BUILD_C7X`) in
`source/drivers/udma/v0/udma_ch.c`, so the DRU load generator runs on the C7x
cores.

# DRU Load Configuration

 Parameter        | Value in dru_load.c
 -----------------|---------------------------------------------------------
 Channels per C7x | `DRU_NUM_CH` = 2
 Channel owner    | `CSL_DRU_OWNER_DIRECT_TR`
 TR type          | `CSL_UDMAP_TR_FLAGS_TYPE_4D_BLOCK_MOVE_REPACKING`
 Transfer size    | `DRU_LOAD_NUM_BYTES` = 1 MB (icnt0 = `DRU_LOAD_ICNT0` = 32768, icnt1 = 32)
 Load duration    | `DRU_LOAD_RUN_TIME_SEC` = 300 s

In Direct TR mode the C7x writes the TR directly into the submit registers of
the DRU channel with `Udma_chDruSubmitTr()`. No UDMA ring is used.

The completion event of a DRU channel is routed through the C7x local CLEC, so
it is registered with `HwiP_construct()` and not with `Udma_eventRegister()`.
The DRU local event `128 + druChNum` is mapped to the C7x interrupt
`druChNum + 32`:

\code
druChNum = Udma_chGetNum(chHandle);
HwiP_Params_init(&hwiPrms);
hwiPrms.eventId  = DRU_LOCAL_EVENT_START + druChNum;
hwiPrms.intNum   = druChNum + 32U;
hwiPrms.callback = App_druEventCb;
hwiPrms.args     = (void *)(uintptr_t)ch;
status = HwiP_construct(&gDruTestHwiObj[ch], &hwiPrms);
\endcode

# Preconditions and Assumptions

* The board is a @VAR_BOARD_NAME with an HDMI monitor connected.
* The SBL is built and the board is set to UART boot mode. See
  \ref UART_BOOTLOADER_PYTHON_SCRIPT and \ref BOOTMODE_UART.
* All applications are booted from one appimage, so that the DRU load is
  running while the display test is running. `DRU_LOAD_RUN_TIME_SEC` (300 s) is
  longer than the display test (`DISP_NUM_FRAMES_COUNT` = 24000 pipe callbacks).
* USART0 is used by dss_app. In the C7x SysConfig files, c75ss0-0 logs on MCU
  UART0 and c75ss1-0 has the UART log disabled.

# Execution Flow

## dss_app (main-r5fss0-0)

* Fills the frame buffers of both pipes with a test pattern.
* Initializes the DSS driver and configures VP2, OVR2, the HDMI output and the
  global DSS parameters.
* Creates the display driver for VID1 and VIDL1, queues the frames and starts
  the display.
* Waits until `DISP_NUM_FRAMES_COUNT` pipe callbacks have been received. Every
  callback dequeues the displayed frame and queues it again, and increments
  `gLoopCount`. The callbacks of both pipes are counted, so the `fps` value
  printed at the end is the sum over both pipes.
* Stops the display and reads the error counters:
  * the underflow count of each pipe with `IOCTL_DSS_DISP_GET_CURRENT_STATUS`,
  * the SYNCLOST count of the Video Port with
    `IOCTL_DSS_DCTRL_GET_VP_ERROR_STATS`.
* Prints `All tests have passed!!` if the driver calls succeeded and SYNCLOST
  was reported, otherwise `Some tests have failed!!`.

## dru_app (c75ss0-0 and c75ss1-0)

* Opens `DRU_NUM_CH` channels on the local DRU in Direct TR mode and registers
  one interrupt per channel.
* Builds one 1 MB TR and executes it once on channel 0. The destination buffer
  is compared with the source buffer to check the TR and the channel setup
  before the load starts.
* Submits the same TR on every channel. All channels use the same source and
  destination buffers.
* In the completion callback of a channel, counts the finished TR and submits
  it again on the same channel, so that every channel always has one TR in
  flight.
* Prints the copied amount every second for `DRU_LOAD_RUN_TIME_SEC` seconds.
* Stops resubmitting, waits for the last TR of every channel and closes the
  channels.

\code
/* DRU completion callback (ISR context) */
if(gDruLoadRun != 0U)
{
    gDruDoneCnt[ch]++;
    Udma_chDruSubmitTr(gDruChHandle[ch], (const CSL_UdmapTR *)&gDruTr);
}
else
{
    SemaphoreP_post(&gDruTestDoneSem);
}
\endcode

The throughput printed by dru_app is the average since the start of the load,
computed from the number of finished 1 MB TRs. The `DDR traffic` value is twice
the copy value, because every copied byte is read once and written once.

# Fault-Injection Scenario

The fault is injected by the DRU traffic of both C7x cores. The DSS reads its
frames from DDR while both DRUs copy 1 MB blocks in DDR without pause. When the
data requested by a pipe does not arrive in time, the pipe reports underflow,
and the Video Port reports SYNCLOST.

The control test runs dss_app alone with the same DSS configuration. In this
case no underflow and no SYNCLOST is reported (see \ref IP_FMA_DSS_SAMPLE_OUTPUT).

## Reading the SYNCLOST Counter of the Video Port

\note `pErrorStats->vpId` must be set before the error stats are read, otherwise
SYNCLOST is never reported.

The DSS driver counts SYNCLOST events separately for every Video Port.
`IOCTL_DSS_DCTRL_GET_VP_ERROR_STATS` returns the counter of the Video Port given
in the `vpId` field of `Dss_DctrlVpErrorStats`, so `vpId` is an input of this
IOCTL. dss_app sets it to the Video Port used by the display:

\code
/* DispApp_initDssParams(): Video Port used by the display */
vpParams->vpId = gDssVpParams[dssInstanceNum].vpId;

/* DispApp_delete(): read the error counters of the same Video Port */
pErrorStats->vpId = gDssVpParams[dssInstanceNum].vpId;
retVal = Fvid2_control(appObj->dctrlHandle, IOCTL_DSS_DCTRL_GET_VP_ERROR_STATS,
                       pErrorStats, NULL);
\endcode

`gDssObjects[].errorStats` is not initialized by the application. Without the
second assignment `vpId` is 0 (`CSL_DSS_VP_ID_1`), the IOCTL returns the counter
of VP1, while the display runs on VP2 (`CSL_DSS_VP_ID_2`), and the application
reports `Sync Lost did NOT occur`.

# Build Steps

The three cores are built as one system project. From the SDK root folder,

\code
make -C examples/ip_fma/dss_syncloss/j722s-evm/system_freertos scrub all
\endcode

The appimage `ip_fma_dss_underflow_leading_to_synclost_system.release.appimage.hs_fs`
is generated in the `system_freertos` folder. See \ref MAKEFILE_BUILD_PAGE for the
makefile build. CCS builds the same system project (`system.projectspec`).

# Steps to Run the Example

* Point the appimage path in
  `tools/boot/sbl_prebuilt/@VAR_BOARD_NAME_LOWER/default_sbl_uart_hs_fs.cfg` to
  `ip_fma_dss_underflow_leading_to_synclost_system.release.appimage.hs_fs`.
* Send the SBL and the appimage over UART as described in
  \ref UART_BOOTLOADER_PYTHON_SCRIPT.
* Connect to the UART terminals within 5 seconds of the script finishing:
  * USART0 shows the dss_app log.
  * MCU UART0 shows the dru_app log of c75ss0-0.

# Sample Output {#IP_FMA_DSS_SAMPLE_OUTPUT}

## dss_app without DRU Load

Only dss_app is running. No underflow and no SYNCLOST are reported.

\code
DispApp_init() - DONE !!!
DSS display application started...
Display create complete!!
Starting display ... !!!
Display in progress ... DO NOT HALT !!!
Number of frames = 24000, elapsed msec = 200018, fps = 119.99
Underflow did not occur
Underflow did not occur
Sync Lost did NOT occur
Display delete complete!!
DispApp_deInit() - DONE !!!
Some tests have failed!!
\endcode

## dss_app with DRU Load

dss_app runs together with dru_app on both C7x cores. Inst 0 is VID1 and Inst 1
is VIDL1.

\code
DispApp_init() - DONE !!!
DSS display application started...
Display create complete!!
Starting display ... !!!
Display in progress ... DO NOT HALT !!!
Number of frames = 24000, elapsed msec = 200018, fps = 119.99
Underflow did occur: Number of underflows for Inst 0: 1545574
Underflow did occur: Number of underflows for Inst 1: 1455943
Sync Lost did occur: Number of sync lost: 2194424
Display delete complete!!
DispApp_deInit() - DONE !!!
All tests have passed!!
\endcode

## dru_app on c75ss0-0

\code
[DRU] DRU load generator started ...
[DRU] ch 0 opened (DRU ch 0)
[DRU] ch 1 opened (DRU ch 1)
[DRU] Load started, 2 channels
[DRU] 1716 MB copied, 1715 MB/s copy, 3430 MB/s DDR traffic
[DRU] 3110 MB copied, 1552 MB/s copy, 3104 MB/s DDR traffic
[DRU] 4508 MB copied, 1499 MB/s copy, 2998 MB/s DDR traffic
[DRU] 5897 MB copied, 1470 MB/s copy, 2940 MB/s DDR traffic
[DRU] 7292 MB copied, 1454 MB/s copy, 2908 MB/s DDR traffic
[DRU] 8691 MB copied, 1444 MB/s copy, 2888 MB/s DDR traffic
[DRU] 10082 MB copied, 1436 MB/s copy, 2872 MB/s DDR traffic
[DRU] 11489 MB copied, 1432 MB/s copy, 2864 MB/s DDR traffic
[DRU] 12880 MB copied, 1427 MB/s copy, 2854 MB/s DDR traffic
[DRU] 14270 MB copied, 1422 MB/s copy, 2844 MB/s DDR traffic
[DRU] 15656 MB copied, 1419 MB/s copy, 2838 MB/s DDR traffic
...
[DRU] 442103 MB copied, 1558 MB/s copy, 3116 MB/s DDR traffic
[DRU] 444074 MB copied, 1560 MB/s copy, 3120 MB/s DDR traffic
[DRU] 446051 MB copied, 1561 MB/s copy, 3122 MB/s DDR traffic
[DRU] 448061 MB copied, 1563 MB/s copy, 3126 MB/s DDR traffic
[DRU] 450046 MB copied, 1564 MB/s copy, 3128 MB/s DDR traffic
[DRU] 452019 MB copied, 1565 MB/s copy, 3130 MB/s DDR traffic
[DRU] 454021 MB copied, 1567 MB/s copy, 3134 MB/s DDR traffic
[DRU] 455994 MB copied, 1568 MB/s copy, 3136 MB/s DDR traffic
[DRU] 457977 MB copied, 1570 MB/s copy, 3140 MB/s DDR traffic
[DRU] 459943 MB copied, 1571 MB/s copy, 3142 MB/s DDR traffic
[DRU] 461931 MB copied, 1572 MB/s copy, 3144 MB/s DDR traffic
[DRU] 463914 MB copied, 1574 MB/s copy, 3148 MB/s DDR traffic
[DRU] 465908 MB copied, 1575 MB/s copy, 3150 MB/s DDR traffic
[DRU] 467916 MB copied, 1576 MB/s copy, 3152 MB/s DDR traffic
[DRU] 469909 MB copied, 1578 MB/s copy, 3156 MB/s DDR traffic
[DRU] 471908 MB copied, 1579 MB/s copy, 3158 MB/s DDR traffic
[DRU] 473921 MB copied, 1580 MB/s copy, 3160 MB/s DDR traffic
[DRU] 477354 MB copied, 1587 MB/s copy, 3174 MB/s DDR traffic
[DRU] 482095 MB copied, 1597 MB/s copy, 3194 MB/s DDR traffic
All tests have passed!!
\endcode

The number of underflows, the number of SYNCLOST events and the throughput
printed by dru_app differ from run to run.

# Limitations and Notes

* Only the display path VID1 + VIDL1 -> OVR2 -> VP2 -> HDMI is covered.
* The control test (dss_app alone) prints `Some tests have failed!!`, because no
  fault is injected and no SYNCLOST is reported.
* Only c75ss0-0 prints a log. c75ss1-0 runs the same code with the UART log
  disabled.
* The DSS CBA priority stays at the lowest level for the whole test.

# See Also

\ref IP_FMA_PAGE
