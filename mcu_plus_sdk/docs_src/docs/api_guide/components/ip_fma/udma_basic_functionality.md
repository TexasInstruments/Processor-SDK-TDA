# UDMA – Software test of basic functionality including error tests and Information Redundancy Techniques{#IP_FMA_UDMA_BASIC_FUNCTIONALITY}

[TOC]

# Introduction

This page provides documentation for the example application that implements software test of 
* Basic functionality including error tests
* Information Redundancy Techniques

The following workflow explains how to implement an example application that covers both safety mechanisms.

* The two transfer buffers are created and placed at fixed memory addresses. The
  addresses are chosen so that they are bitwise inverted with respect to each other, and a
  transfer between them toggles every address line. For example, memory location A
  at 0x9555_5555 and memory location B at 0xAAAA_AAAA. An address line that is stuck
  at a level, or shorted to a neighbouring line, places the data at a wrong address,
  which the CRC check at the destination then reports.

* A third transfer buffer is added in a different type of memory, for example on-chip
  SRAM at 0x7910_0000, so that the mechanism is not confined to external SDRAM. The
  three buffers give four transfers in total.

* An additional linker command file declares a named memory region at each of these
  addresses and places every buffer, through its own section, into one of them. The
  sections hold no load-time data, since the buffers are filled at run time.

* The transfer size is set to twice the burst size, so that every transfer spans more
  than a single burst. The burst size is typically 64 bytes, so the transfer size is
  128 bytes. The buffer itself is larger than the transfer size, because a guard region
  is appended behind it for the overrun check.

* The transfers are performed as follows:
  * The payload data buffer is filled.
  * The CRC signature value is calculated using the payload data. This is only done once!
  * Known payload data with the calculated CRC is transferred from memory location A
    (source) to memory location B (destination),
  * The padding region at the destination is checked for possible overrun during the DMA
    transfer,
  * The CRC is calculated at the destination side and compared to the CRC embedded in the
    transferred block,
  * The buffer is transferred from memory location B back to memory location A, and both
    checks are repeated (padding region check and CRC check),
  * Both directions are then repeated between memory location on SDRAM and the on-chip SRAM
    buffer.

* The transferred block is split into a payload part and a signature part. For a transfer
  size of 128 bytes, 120 bytes hold the payload and the two 32 bit words that follow hold
  the CRC signature:

\code
offset  |0 ...... 119 | 120..123 | 124..127 | 128 ........ 191 |
        |payload (120)|  CRC_L   |  CRC_H   |   padding (64)   |
        |___________________________________| ________________ |
         \___ 128 bytes moved by the DMA __/ \_____ guard ____/
\endcode

* The payload data buffer is filled and the CRC is calculated based on that data. The CRC
  is computed in the CRC hardware block rather than on the CPU, so that the check is
  independent of the core that issued the transfer. The MCRC block is configured in semi-CPU
  mode and fed by the DMA.

* The CRC value is embedded inside the transfered buffer, directly behind the payload, and the
  DMA transfer is performed. The data then carries its own checksum through the transfer.

* After the transfer, on the destination side, the transferred data is unpacked to extract
  the payload and the CRC data. The CRC is recalculated from the payload that was read back
  from the destination and compared with the CRC extracted from the transferred package.
  Comparing against the embedded copy rather than against a value held in a variable is what
  makes this a redundancy check on the transfer itself.

* This process is repeated for every transfer.

* For each transfer, the destination buffer is initialized so that the padding after the
  buffer contains known values, 64 bytes filled with 0xA5. The padding is never part of the
  transfer. After the transfer, this padding is verified to have remained unchanged. This
  ensures that the length logic is covered by checking that memory beyond
  (destination address + transfer size) is not corrupted.

* The payload area of the destination buffer is cleared before every transfer, so that a
  transfer which does not run at all is not mistaken for one that delivered correct data.

The implementation of this safety mechanism is done with the help of two main hardware blocks on the @VAR_SOC_NAME platform:
DMA Subsystem and MCRC block, so a few words on them in the following paragraphs.

The implementation is part of the IP FMA component:
* `examples/ip_fma/udma_basic_functionality` is the example application described on this page.
* `examples/ip_fma/udma_basic_functionality/udma_buffers_sections.cmd` is an
  additional linker command file that places the three transfer buffers at their
  fixed addresses.
* `examples/ip_fma/udma_basic_functionality/j722s-evm/main-r5fss0-0_nortos/example.syscfg`
  adds the UDMA driver instance `CONFIG_UDMA0`, so that the driver is initialised
  by the generated code rather than by the application.

# Supported Combinations {#IP_FMA_UDMA_COMBOS}

\cond SOC_J722S

 Parameter      | Value
 ---------------|-----------
 CPU + OS       | main-r5fss0-0 nortos
 Toolchain      | ti-arm-clang
 Board          | @VAR_BOARD_NAME_LOWER
 Example folder | examples/ip_fma/udma_basic_functionality

\endcond

# DMA Instances

@VAR_SOC_NAME exposes five UDMA instances. Three of them belong to the DMA
subsystems and are available to every core, and two are DRUs local to the C7x
subsystems.

 UDMA instance            | Base address | Instance type             | Built for
 -------------------------|--------------|---------------------------|---------------
 `UDMA_INST_ID_BCDMA_0`   | 0x485C0100   | `LCDMA_BCDMA`             | all cores
 `UDMA_INST_ID_PKTDMA_0`  | 0x485C0000   | `LCDMA_PKTDMA`            | all cores
 `UDMA_INST_ID_BCDMA_1`   | 0x4E230000   | `LCDMA_BCDMA`             | all cores
 `UDMA_INST_ID_C7X_DRU_0` | 0x7C400000   | `C7X_DRU`                 | c75ss0-0
 `UDMA_INST_ID_C7X_DRU_1` | 0x7D400000   | `C7X_DRU`                 | c75ss1-0

All five are opened through the same `Udma_init` API, but they fall into two ID
ranges that are handled differently:

* `UDMA_INST_ID_START` to `UDMA_INST_ID_MAX` covers the BCDMA and PKTDMA
  instances, counted by `UDMA_NUM_INST_ID`.
* `UDMA_INST_ID_C7X_DRU_START` to `UDMA_INST_ID_C7X_DRU_MAX` covers the DRU
  instances, counted by `UDMA_NUM_INST_ID_C7X_DRU`.

The example uses `UDMA_INST_ID_BCDMA_0`, the block copy instance that moves data
between memory endpoints. It is reachable from every core, so the instance is
selected unconditionally and the build target does not have to be taken into
account.

The instance is configured in SysConfig as `CONFIG_UDMA0` with the `BCDMA_0`
instance and the default address translation functions. The generated code calls
`Udma_init` in `System_init()` and `Udma_deinit` in `System_deinit()`, and the
application takes the driver handle from the generated `gUdmaDrvObj` array.

# MCRC Instances

@VAR_SOC_NAME supports two MCRC instances, one in each domain. The example reaches
the MCU instance from a MAIN domain core, so the instance is a configuration
choice rather than a property of the build target.

 MCRC instance   | Base address | Domain | TISCI device
 ----------------|--------------|--------|--------------------------
 `MCU_MCRC64_0`  | 0x04D00000   | MCU    | `TISCI_DEV_MCU_MCRC64_0`
 `MCRC64_0`      | 0x30300000   | MAIN   | `TISCI_DEV_MCRC64_0`

Each instance offers four channels, `SDL_MCRC_CHANNEL_1` to
`SDL_MCRC_CHANNEL_4`, and both support 64 bit atomic writes.

The example runs on a MAIN domain core and uses the MCU instance, which is
reachable across the domain boundary on @VAR_BOARD_NAME. A build that has to stay
within one domain can use `MCRC64_0` instead; only the instance constant changes,
because the SDL API takes the instance as a parameter and the rest of the flow is
identical.

# Preconditions and Assumptions

* The board is a @VAR_BOARD_NAME.
* The SBL is built and the board is set to UART boot mode. See
  \ref UART_BOOTLOADER_PYTHON_SCRIPT and \ref BOOTMODE_UART.
* SDRAM is initialised by the boot chain before the application runs. Two of the
  three transfer buffers live in SDRAM at fixed addresses, and the application
  does not configure the memory controller itself.
* The address ranges occupied by the buffers are not used by any other core or by
  the boot chain. The buffers are bound to absolute addresses and are not
  allocated from the regions reserved for the application by the linker.
* The DMA and MCRC modules are already powered and clocked when the application
  starts.
* The SDL DPL layer is initialised before any MCRC call. The example does this
  itself, in its create step, because `SDL_MCRC_getBaseaddr` resolves every
  instance base address through `SDL_DPL_addrTranslate`.


# Execution Flow

The application runs the following sequence:

* Uses the UDMA driver instance that SysConfig has already initialised in
  `System_init()`.
* Creates the transfer completion semaphore, initialises the SDL DPL layer and
  the MCRC channel, opens a block copy channel with its three rings, registers the
  transfer completion and teardown callbacks, and enables the channel.
* Fills a payload buffer and calculates its CRC signature.
  This is the reference signature, and it is calculated only once.
* Copies that payload into the source buffer and appends the two
  signature words directly behind it, so that the block carries its own checksum.
* Runs four transfers, each followed by the same two checks.
* Reads the channel statistics, disables the channel, unregisters the events,
  closes the channel and deletes the semaphore. If the create step failed part
  way through, only the resources that were actually acquired are released. The
  driver itself is de-initialised by `System_deinit()`.

The four transfers are:

 \# | Source       | Destination  | Path
 ---|--------------|--------------|--------------------
 1  | 0x9555_5555  | 0xAAAA_AAAA  | SDRAM to SDRAM
 2  | 0xAAAA_AAAA  | 0x9555_5555  | SDRAM to SDRAM
 3  | 0x9555_5555  | 0x7910_0000  | SDRAM to SRAM
 4  | 0x7910_0000  | 0x9555_5555  | SRAM  to SDRAM

For every transfer the application does the following:

* Clears the 128 byte payload area of the destination buffer and fills the 64
  byte guard region behind it with 0xA5, so that a transfer which does not run at
  all cannot be mistaken for one that delivered correct data.
* Writes back the source and the destination buffer from the cache, so that the
  DMA sees the same content the CPU wrote.
* Builds a Type 15 Transfer Request in the TR packet descriptor, queues the
  descriptor into the free queue, and waits on the semaphore that the completion
  callback posts.
* Pops the descriptor from the completion queue, verifies that the returned
  pointer matches the one that was submitted, and checks that the TR response
  status reports the transfer as complete.
* Invalidates the destination buffer in the cache, so that the CPU reads what the
  DMA wrote rather than a stale cache line.
* Verifies that all 64 guard bytes still hold 0xA5.
* Copies the 120 payload bytes back from the destination into the scratch buffer,
  calculates their CRC signature, and compares it against the two signature words
  embedded in that same destination buffer.

A failure at any step skips the remaining steps and the remaining transfers, and
is carried into the final verdict.

The CRC signature is calculated by the MCRC block rather than by the CPU. The
application resets the MCRC channel, configures it for the pattern count that
matches the buffer, and submits a Transfer Request whose destination is the PSA
signature register and whose destination strides are all zero. The destination
address therefore does not advance, and every 4 byte pattern of the buffer is
written into the same register and compressed into the running signature. The
application then polls the compression complete interrupt status before it reads
the signature back.

## Transfer Snippet

Each of the four transfers follows the same pattern. The transfer runs first, and
the two checks are chained through `retVal` so that a failed transfer is not
followed by checks on data that was never delivered.

\code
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
\endcode

## Check Snippet

The two checks are the safety mechanism itself. The guard region check reads the
64 bytes that follow the transferred block and reports any byte that no longer
holds the pattern it was initialised with:

\code
for (i = 0U; i < PADDING_SIZE; i++)
{
    if (buf[UDMA_TEST_APP_NUM_BYTES + i] != 0xA5U)
    {
        DebugP_log("... Overrun Check Fail. Padding region at +%u bytes ", i);
        DebugP_log("(addr=0x%08X) unexpected!\r\n",
                   (uint32_t)(uintptr_t)&buf[UDMA_TEST_APP_NUM_BYTES + i]);
        retVal = UDMA_EFAIL;
    }
}
\endcode

The CRC check recalculates the signature over the payload that was read back from
the destination and compares it against the signature that travelled inside the
same buffer:

\code
/* Recalculate the CRC over the payload found at the destination */
memcpy(crcDestBuf, buf, PAYLOAD_SIZE);
retVal = UdmaApp_UdmaCrc(chHandle, crcDestBuf, PAYLOAD_SIZE);

SDL_MCRC_Signature_t sectSignVal;
SDL_MCRC_getPSASectorSig(MCRC_INSTANCE, MCRC_CHANNEL, &sectSignVal);

/* Compare it against the signature embedded behind the payload */
uint32_t *crcPtr = (uint32_t *)(buf + PAYLOAD_SIZE);

if ((crcPtr[0] == sectSignVal.regL) && (crcPtr[1] == sectSignVal.regH))
{
    DebugP_log("...CRC Check Successful. Signature values MATCH!\r\n");
}
else
{
    DebugP_log("...CRC Check Fail. Signature values DO NOT MATCH!\r\n");
    retVal = UDMA_EFAIL;
}
\endcode

The comparison is made against the copy that was transferred, not against a value
held in a variable on the CPU side. A transfer that corrupts either the payload or
the signature therefore breaks the match.

# Build Steps

Build the example,

\code
cd ${SDK_INSTALL_PATH}
make -s -C examples/ip_fma/udma_basic_functionality/j722s-evm/main-r5fss0-0_nortos/ti-arm-clang all
\endcode

The application image `ip_fma_udma_basic_functionalty.release.appimage.hs_fs` is generated in the
same folder. See \ref MAKEFILE_BUILD_PAGE for the makefile build, or
\ref CCS_PROJECTS_PAGE if CCS projects are used instead.

# Steps to Run the Example

* Point the appimage path in
  `tools/boot/sbl_prebuilt/@VAR_BOARD_NAME_LOWER/default_sbl_uart_hs_fs.cfg` to
  the image that was built.
* Send the SBL and the appimage over UART as described in
  \ref UART_BOOTLOADER_PYTHON_SCRIPT.
* Connect to the UART terminal within 5 seconds of the script finishing to see
  the application logs.

# Sample Output

Shown below is the output of the main R5F build:

\code
[INFO] UDMA memcpy application started...
[INFO] UDMA App create successful!
Initial CRC calculation based on the payload data
MCRC PSA reg addr: 0x04D00060
...CRC Signature Value - L: 0xc78b7498, H: 0x1f4ab693

DMA Transfer of buffer from address 0x95555555 to address 0xAAAAAAAA
... DMA transfer successful!
Check the padding/guard region of the destination buffer for overrun:
... Overrun Check Successful. Padding/guard region intact!
Calculate CRC values on destination side: 
MCRC PSA reg addr: 0x04D00060
...CRC Signature Value - L: 0xc78b7498, H: 0x1f4ab693
Compare embedded and calculated CRC values on destination side: 
...CRC Check Successful. Signature values MATCH!

DMA Transfer of buffer from address 0xAAAAAAAA to address 0x95555555
... DMA transfer successful!
Check the padding/guard region of the destination buffer for overrun:
... Overrun Check Successful. Padding/guard region intact!
Calculate CRC values on destination side: 
MCRC PSA reg addr: 0x04D00060
...CRC Signature Value - L: 0xc78b7498, H: 0x1f4ab693
Compare embedded and calculated CRC values on destination side: 
...CRC Check Successful. Signature values MATCH!

DMA Transfer of buffer from address 0x95555555 to address 0x79100000
... DMA transfer successful!
Check the padding/guard region of the destination buffer for overrun:
... Overrun Check Successful. Padding/guard region intact!
Calculate CRC values on destination side: 
MCRC PSA reg addr: 0x04D00060
...CRC Signature Value - L: 0xc78b7498, H: 0x1f4ab693
Compare embedded and calculated CRC values on destination side: 
...CRC Check Successful. Signature values MATCH!

DMA Transfer of buffer from address 0x79100000 to address 0x95555555
... DMA transfer successful!
Check the padding/guard region of the destination buffer for overrun:
... Overrun Check Successful. Padding/guard region intact!
Calculate CRC values on destination side: 
MCRC PSA reg addr: 0x04D00060
...CRC Signature Value - L: 0xc78b7498, H: 0x1f4ab693
Compare embedded and calculated CRC values on destination side: 
...CRC Check Successful. Signature values MATCH!

UDMA App memcpy test statistics:
Completed packet count       : 9
Completed payload byte count : 1112
Started byte count           : 1112

[INFO] UDMA App delete successful!
UDMA memcpy using TR15 block copy Passed!!
All tests have passed!!
\endcode

# Limitations and Notes

* The comparison passes whenever the calculated and the embedded signatures are
  equal. That is also the case if the MCRC block returns a constant value, because
  the embedded signature was itself produced by an earlier read of the same block.
  A passing run therefore does not on its own prove that the CRC path works. A
  fault injection run, in which a byte of the destination payload or of the guard
  region is corrupted before the check, is needed to confirm that the mechanism
  detects the fault.
* The coverage is fixed. All four transfers move 128 bytes, and the guard region
  is 64 bytes sitting directly behind the transferred block. An overrun that
  reaches further than 64 bytes past the destination, or one that writes before
  the destination rather than after it, is not detected, and no other transfer
  size is exercised.
* The example waits for the transfer completion semaphore with
  `SystemP_WAIT_FOREVER`. A transfer that never completes, for example because the
  destination address does not respond, stops the application instead of being
  reported as a timeout.
* The return value of the initial CRC calculation is overwritten before it is
  checked, so a failure of that first calculation is not reported. All later CRC
  comparisons would then run against a reference signature that is not valid.
* The example runs on a MAIN domain core but uses the MCU domain MCRC instance,
  which works on @VAR_BOARD_NAME. A build that has to stay within one domain
  should use `MCRC64_0` instead.

# See Also

\ref IP_FMA_PAGE