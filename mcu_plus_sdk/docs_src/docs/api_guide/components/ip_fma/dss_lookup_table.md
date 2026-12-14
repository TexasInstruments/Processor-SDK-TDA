# DSS – Software Refresh of Look-Up Table Memories Every Frame {#IP_FMA_DSS_LOOKUP_TABLE_PAGE}

[TOC]

# Introduction

A DSS video pipeline has a look-up table that can be used for one of two operations:

- Conversion of an 8-bit indexed bitmap format into RGB  (`CLUT mode`).
- Inverse gamma correction of non-linear RGB source data (`GAMMA mode`).

This is a fault avoidance mechanism: software rewrites the look-up table at the
end of every frame, as indicated by the VSYNC interrupt. Done at the end of the
frame, the rewrite does not interfere with the normal operation of the DSS. Any
bit-cell corruption that has occurred in the table is removed,so a fault is not
carried into the following output images.

The example configures a video pipeline through the DSS driver, queues frame
buffers to it and enables the refresh by setting `lutRefreshEnable` in
`Dss_DispParams`. It then runs 2000 frames in each of the two modes. The example
is located at `${SDK_INSTALL_PATH}/examples/ip_fma/dss_lookup_table`.

# Supported Combinations {#IP_FMA_DSS_LOOKUP_TABLE_COMBOS}

\cond SOC_J722S

 Parameter      | Value
 ---------------|-----------
 CPU + OS       | main-r5fss0-0 freertos
 Toolchain      | ti-arm-clang
 Board          | @VAR_BOARD_NAME_LOWER
 Example folder | examples/ip_fma/dss_lookup_table

\endcond

# Preconditions

- A monitor connected to the HDMI connector of the EVM. The example takes the
  VP, overlay and display interface from `example.syscfg` (HDMI, VP2, OVR2).
- Frame buffers are linked into the DDR region described by the
  `.dssFrameBuffer` linker section, as in the DSS display test.

# How the Refresh Works

The driver checks `lutRefreshEnable` in the end-of-frame handler of the display
driver, before the application callback is given. When it is set, the CLUT data
that was passed with the pipe configuration is written to the pipe again:

\code
/* Refresh CLUT data */
if(TRUE == instObj->pipeParams[instObj->pipeId].lutRefreshEnable)
{
    socInfo = Dss_getSocInfo();
    pipeRegs = socInfo->pipeRegs[instObj->pipeId];
    CSL_dssVidPipeSetClutConfig(pipeRegs,
        instObj->pipeParams[instObj->pipeId].pipeCfg.clutData);
}
\endcode

`Dss_dispParamsInit()` sets `lutRefreshEnable` to `FALSE`, so the refresh is
opt-in and other DSS applications are not affected. To support the example,
`CSL_dssVidPipeSetClutConfig()` is now a public CSL function and the pipe accepts
the `FVID2_DF_BITMAP8` format when computing the row increment.

# Pipe Configuration

The application selects the look-up table and turns the refresh on when it
fills in the display parameters of the pipe (`Dss_DispParams`), before they are
passed to the driver with `IOCTL_DSS_DISP_SET_DSS_PARAMS`:

\code
dispParams->lutRefreshEnable = gDispAppTestParams->lutRefreshEnable;

if (CLUT_MODE == appObj->lutMode)
{
    /* Load Color Look-up Table for the bitmap formats */
    for(uint32_t i = 0; i < CSL_DSS_NUM_LUT_ENTRIES; i++)
    {
        dispParams->pipeCfg.clutData[i] = gclutData[i];
    }
}
else if (GAMMA_MODE == appObj->lutMode)
{
    dispParams->pipeCfg.gammaEnable = TRUE;

    for(uint32_t i = 0; i < CSL_DSS_NUM_LUT_ENTRIES; i++)
    {
        dispParams->pipeCfg.clutData[i] = gClutInverseGammaData[i];
    }
}
\endcode

* `lutRefreshEnable` is the switch for the safety mechanism. With it set, the
  driver writes `clutData` to the pipe again at the end of every frame, as
  described in "How the Refresh Works". The test parameters set it for both
  modes.
* `clutData` is the table that is written to the hardware, `CSL_DSS_NUM_LUT_ENTRIES`
  (256) entries long. It is the same array that the driver uses for the refresh,
  so the table that is refreshed is always the one that was configured.
* **CLUT mode.** The input is an 8-bit indexed picture (`FVID2_DF_BITMAP8`).
  `clutData` is the colour table `gclutData` (from `dss_display_buffer1.h`),
  which turns each index into an RGB colour. `gammaEnable` is not set.
* **GAMMA mode.** The input is a 32-bit picture (`FVID2_DF_BGRA32_8888`).
  `gammaEnable` switches on the inverse gamma correction of the pipe, and
  `clutData` is the inverse gamma table `gClutInverseGammaData` (from
  `dss_display_buffer2.h`). The pipe uses the same table memory in both modes,
  which is why one refresh function covers both.

# Look-Up Table Format {#IP_FMA_DSS_LOOKUP_TABLE_FORMAT}

The tables in `dss_display_buffer1.h` and `dss_display_buffer2.h` are written for
the DSS of @VAR_SOC_NAME, which has 256 entries and 8 bits per colour channel.
Every entry carries its own index:

 Bits  | Field
 ------|------
 31:24 | INDEX
 23:16 | R
 15:8  | G
 7:0   | B

\note The DSS of j784s4 and j721s2 uses 1024 entries with 10 bits per channel
(`INDEX[31] | R[29:20] | G[19:10] | B[9:0]`). A table written for those devices
cannot be used as it is: the channels are read from the wrong bits, the colours
are distorted in CLUT mode and the picture is almost black in GAMMA mode. Convert
such a table by keeping the 8 most significant bits of each channel and, for the
inverse gamma table, by taking entry `4 * i` of the 1024 entry table as entry `i`.

# Execution Flow

1. **Startup.** FVID2 and DSS are initialized and a DCTRL handle is created.
2. **CLUT mode.** A single pipe (`VID1`) shows a 480x360 `FVID2_DF_BITMAP8`
   image, progressive, with no scaling. The 256 entry CLUT (`gclutData`) maps
   the indexed pixels to RGB.
3. **GAMMA mode.** The pipe shows a 480x360 `FVID2_DF_BGRA32_8888` image with
   `gammaEnable` set and an inverse gamma table (`gClutInverseGammaData`).
4. **Frame loop.** The pipe callback posts a semaphore. The application dequeues
   the frame and queues it again, 2000 times. The driver refreshes the table on
   every frame.
5. **Cleanup.** The pipe is stopped, underflow and sync lost counters are
   checked, and the driver instances and DCTRL path are deleted.

## Frame Loop

The loop that runs the 2000 frames of each mode is driven by the pipe callback.
The callback does not touch the display or the table, it only wakes the loop:

\code
static int32_t DispApp_pipeCbFxn(Fvid2_Handle handle, void *appData)
{
    DispApp_InstObj *instObj = (DispApp_InstObj *) appData;

    (void) SemaphoreP_post(&instObj->syncSem);
    return (FVID2_SOK);
}
\endcode

The loop waits for the semaphore, takes the displayed frame back from the driver
and puts it in the driver queue again:

\code
(void) SemaphoreP_pend(&instObj->syncSem, SystemP_WAIT_FOREVER);
retVal = Fvid2_dequeue(instObj->drvHandle, &frmList, 0U, FVID2_TIMEOUT_NONE);
if(FVID2_SOK == retVal)
{
    retVal = Fvid2_queue(instObj->drvHandle, &frmList, 0U);   /* same frame goes back */
}
\endcode

* One pass of the loop is one displayed frame.
* The same frame is queued again every time, so the DSS keeps displaying the
  same picture.
* `FVID2_EAGAIN` from `Fvid2_dequeue()` is expected for the first callback, when
  no frame has been returned yet, and is not treated as an error.
* The table refresh is not part of this loop. The driver does it in its
  end-of-frame handler, before it gives the callback to the application.

## Frame Buffers

The buffer that the DSS displays depends on the mode. It is chosen when the
frames are queued to the driver, in `DispApp_allocAndQueueFrames()`:

\code
if (CLUT_MODE == appObj->lutMode)
{
    frm[frmId].addr[0U] = (uint64_t)&gDispArray1[0];
}
else if (GAMMA_MODE == appObj->lutMode)
{
    frm[frmId].addr[0U] = (uint64_t)&gDispArray2[0];
}
\endcode

* `gDispArray1` (`dss_display_buffer1.h`) is the 8-bit indexed picture for CLUT
  mode and `gDispArray2` (`dss_display_buffer2.h`) is the 32-bit picture for
  GAMMA mode.
* Both frames that are queued to the driver (`DISP_APP_MAX_FRAMES_PER_HANDLE`)
  point to the same buffer, so only one picture is displayed in a mode.
* The buffers are `const` arrays in the application image, so they are loaded
  into DDR together with the application and are not copied anywhere at run
  time. The DSS reads them from DDR with its DMA for every frame.

# Build Steps

The example uses the DSS driver, which is part of the drivers library. The
driver was changed to support this example (the `lutRefreshEnable` parameter),
so the drivers library has to be built first. From the SDK root folder,

\code
make -s -C source/drivers -f makefile.j722s.main-r5f.ti-arm-clang all PROFILE=release
\endcode

Then build the example,

\code
make -s -f makefile.j722s ip_fma_dss_lookup_table_j722s-evm_main-r5fss0-0_freertos_ti-arm-clang
\endcode

The application image `ip_fma_dss_lookup_table.release.appimage.hs_fs` is
generated in
`examples/ip_fma/dss_lookup_table/j722s-evm/main-r5fss0-0_freertos/ti-arm-clang`.

# Steps to Run the Example

* Connect an HDMI monitor to the EVM.
* Point the appimage path in
  `tools/boot/sbl_prebuilt/@VAR_BOARD_NAME_LOWER/default_sbl_uart_hs_fs.cfg` to
  the image that was built.
* Send the SBL and the appimage over UART as described in
  \ref UART_BOOTLOADER_PYTHON_SCRIPT.
* Connect to the UART terminal to see the application logs. The two pictures
  appear one after the other on the monitor, first the CLUT picture and then
  the GAMMA picture, each for about half of a minute.

# Sample Output

\code
DispApp_init() - DONE !!!
DSS display application started...

=================================================
RUN CLUT MODE
=================================================

DispApp_allocAndQueueFrames: Starting...
DispApp_allocAndQueueFrames: numFrames=2
Queuing frame 0, addr=0xa22bf000...
Frame 0 queued successfully
Queuing frame 1, addr=0xa22bf000...
Frame 1 queued successfully
DispApp_allocAndQueueFrames: Done. retVal=0
Display create complete!!

=================================================
DSS LUT Refresh: Enabled (every frame)
=================================================

Starting display ... !!!
Display in progress ... DO NOT HALT !!!
Underflow did not occur
Sync Lost did not occur
Display delete complete!!
Number of frames = 2000, elapsed msec = 33356, fps = 59.96
DSS display application started...

=================================================
RUN GAMMA MODE
=================================================

DispApp_allocAndQueueFrames: Starting...
DispApp_allocAndQueueFrames: numFrames=2
Queuing frame 0, addr=0xa2216000...
Frame 0 queued successfully
Queuing frame 1, addr=0xa2216000...
Frame 1 queued successfully
DispApp_allocAndQueueFrames: Done. retVal=0
Display create complete!!

=================================================
DSS LUT Refresh: Enabled (every frame)
=================================================

Starting display ... !!!
Display in progress ... DO NOT HALT !!!
Underflow did not occur
Sync Lost did not occur
Display delete complete!!
Number of frames = 2000, elapsed msec = 33357, fps = 59.96
DispApp_deInit() - DONE !!!
All tests have passed!!

\endcode

In CLUT mode a test picture with colour bars is shown, and in GAMMA mode five
colour bars. The refresh writes the same values that are already in the table,
so the picture does not change.

# Limitations and Notes

* The example does not inject a fault into the look-up table. It shows how the
  refresh is enabled and that running it every frame does not disturb the
  display (no underflow, no sync lost, 60 fps). Because the refresh writes the
  same values that are already in the table, the picture is identical with and
  without it, so a passing run does not by itself prove that a corrupted table
  would be repaired.
* To observe the refresh, set a breakpoint in `CSL_dssVidPipeSetClutConfig()`
  and check that it is called once per frame, or change an entry of the table
  by hand while the example is running and check that the original value is
  restored by the next frame.
* The refresh is done in the end-of-frame handler of the display driver, so it
  covers the pipe look-up table (CLUT or inverse gamma) that is enabled with
  `lutRefreshEnable`. The gamma table of the video port is not refreshed by this
  example.
* Only one pipe (`VID1`) is used. Each video pipe that needs the safety
  mechanism has to set `lutRefreshEnable` in its own `Dss_DispParams`.
* The frame buffers and tables are `const` arrays in the application image and
  are read by the DSS from DDR. The tables follow the format described in
  \ref IP_FMA_DSS_LOOKUP_TABLE_FORMAT.

# See Also

\ref IP_FMA_PAGE