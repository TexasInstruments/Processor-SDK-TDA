# DDR – Periodic Software Readback of Static Configuration Registers {#IP_FMA_DDR_PAGE}

[TOC]

## Overview

The DDR subsystem (DDR32SS0 on J722S) provides the external SDRAM interface. Its
static configuration registers (virtual-to-physical address mapping, priority
maps, hazard/arbitration thresholds and the inline-ECC region configuration) are
programmed once during initialization (by the SBL/boot flow) and are expected to
remain constant during operation.

This safety mechanism is intended to **periodically read back** the DDR static
configuration registers after initialization and verify that they still match the
values captured at start-up. Periodic readback of configuration registers provides
a diagnostic for inadvertent writes, resets, or disturbances that could silently
corrupt the DDR configuration. It does not modify any hardware state; it only reads
and compares. It is identified as `DDR12` in the TI Functional Safety Manual as the
*Periodic Software Readback of Subsystem Static Configuration Registers* safety
mechanism.

After initialization, a golden snapshot of the DDR SSCFG static-config registers is
captured and then periodically re-read and compared against the golden values. Any
difference indicates that a static configuration register was inadvertently
modified, providing a diagnostic for silent corruption of the DDR configuration.

This safety mechanism is a part of the IP FMA structure with its bare-metal example
application, which can be found inside the
`$(MCU_PLUS_SDK_PATH)/examples/ip_fma/ddr_ip_fma_app` directory. Register readback
and comparison are done via **IP FMA library** functions, whose source code can be
found inside `$(MCU_PLUS_SDK_PATH)/source/ip_fma/src`. The **IP FMA library**
implements the DDR register check and defines the static configuration register
offsets.

## Preconditions and Assumptions

Here are some preconditions and assumptions for correct usage of the safety
mechanism:

* Use the TI `J722S-EVM` hardware platform.
* Make sure that the J722S MCU+ SDK build environment and TI Arm Clang toolchain
  are configured correctly. Required MCU+ SDK libraries and boot components should
  be built before running the example.
* DDR (including the inline-ECC region configuration) is initialized by the SBL
  before the application runs. The application captures the post-init register
  state as the golden baseline.
* When executing the application through the SBL UART flashing flow, prepare the
  J722S-EVM for UART boot mode. Refer to the J722S MCU+ SDK EVM Setup and flashing
  documentation for boot-mode configuration and UART flashing instructions.

## Build Steps

To demonstrate the usage of the safety mechanism you need to build the example
application at the path `$(MCU_PLUS_SDK_PATH)/examples/ip_fma/ddr_ip_fma_app/`,
which captures the golden DDR static-config snapshot and performs the periodic
readback and comparison.

1. First build this example:

    \code
    cd $(MCU_PLUS_SDK_PATH)
    make -C examples/ip_fma/ddr_ip_fma_app/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/
    \endcode

    Note that this code is prepared and compiled for the `wkup-r5fss0-0` core
    using the TI Arm Clang toolchain. The application runs on the WKUP R5F core
    and its log output is available through the UART interface configured for the
    example (WKUP UART).

2. Verify that the build process completed successfully. The build should produce
   the application image
   `ip_fma_ddr.release.appimage.hs_fs` in
   `examples/ip_fma/ddr_ip_fma_app/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/`.

3. Load or flash the generated application on the J722S-EVM using the selected
   MCU+ SDK execution method.

## Execution Flow

After the drivers are opened, the application runs two tests back-to-back. Each
test performs the same sequence:

* A golden snapshot of the DDR SSCFG static-config registers is captured as the
  baseline.
* The same registers are then periodically re-read and compared against the golden
  snapshot.
* A match or mismatch of the compared values is reported on each readback.
* After the configured number of readbacks, a summary with the number of checks and
  mismatches is reported.

The two tests differ only in whether a fault is injected:

* **Test 1 – with fault injection (expect MISMATCH):** on every readback the value
  of `ECC_CTRL_REG` in the readback copy is corrupted before the comparison (see
  \ref IP_FMA_DDR_FAULT_INJECTION). The test passes if the comparison detects the
  injected fault, i.e. if at least one MISMATCH is reported.
* **Test 2 – without fault injection (expect MATCH):** the real readback values are
  compared. The test passes if every readback MATCHes the golden snapshot.

The overall result is a pass only if both tests pass. The readback is read-only: it
never modifies any DDR configuration state.

## Example Readback Snippet

\code{.c}
// Capture the golden snapshot of the DDR static-config registers.
IpFma_DdrSubsystemRegs golden;
IpFma_Ddr_GetSubsystemRegs(DDR_SS_CFG_READ_BASE, &golden);

/******************************************************
               Periodic readback
******************************************************/

// Read the actual values and compare periodically.
IpFma_DdrSubsystemRegs actual;
IpFma_Status status = IpFma_Ddr_GetSubsystemRegs(DDR_SS_CFG_READ_BASE, &actual);
if (status == IPFMA_OK)
    status = IpFma_Ddr_CompareSubsystemRegs(&golden, &actual);

if (status == IPFMA_OK)
    DebugP_log("DDR Periodic Register Readback: DDR static config registers MATCH\r\n");
else
    DebugP_log("DDR Periodic Register Readback: MISMATCH detected\r\n");
\endcode

## Output Logs

After the application is loaded and executed, log messages similar to the following
are expected:

\code
DDR Periodic Register Readback with fault injection (expect MISMATCH)
  Golden DDR static-config snapshot captured
  Readback #0: DDR static config registers MISMATCH detected
  Readback #1: DDR static config registers MISMATCH detected
  Readback #2: DDR static config registers MISMATCH detected
  Test summary: 3 checks, 3 mismatches

DDR Periodic Register Readback without fault injection (expect MATCH)
  Golden DDR static-config snapshot captured
  Readback #0: DDR static config registers MATCH
  Readback #1: DDR static config registers MATCH
  Readback #2: DDR static config registers MATCH
  Test summary: 3 checks, 0 mismatches
All tests have passed!
\endcode

In Test 1 every readback reports a MISMATCH because the fault is injected on each
readback; this is the expected result and the test is considered passed. If either
test does not produce its expected result, `Some tests have failed` is printed
instead.

## Fault-injection scenarios {#IP_FMA_DDR_FAULT_INJECTION}

In normal operation every readback matches the golden snapshot, so the mismatch
(diagnostic) path of the safety mechanism would never be exercised. To demonstrate
that the readback actually detects a corrupted configuration, fault injection is
part of the default execution flow (Test 1): no source change or rebuild is needed.

The fault is injected inside `DdrApp_registerCheck()` in
`examples/ip_fma/ddr_ip_fma_app/main_baremetal.c`. When the `injectFault` argument
is set, the `ECC_CTRL_REG` value in the readback copy is replaced with the bitwise
inverse of its golden value before the comparison, which guarantees a difference:

\code{.c}
status = IpFma_Ddr_GetSubsystemRegs(DDR_SS_CFG_READ_BASE, &actual);

if ((status == IPFMA_OK) && (injectFault == 1U))
{
    /* Fault injection: corrupt the ECC_CTRL value in the readback copy only
     * (HW is not modified), so the comparison must report a MISMATCH. */
    actual.ecc_ctrl_reg = ~gDdrGoldenRegs.ecc_ctrl_reg;
}

if (status == IPFMA_OK)
{
    status = IpFma_Ddr_CompareSubsystemRegs(&gDdrGoldenRegs, &actual);
}
\endcode

Only the software copy of the readback values is corrupted; the DDR hardware
configuration is never modified. The two tests are invoked from `main()`:

\code{.c}
if ( (SystemP_SUCCESS == DdrApp_TestPeriodicReadbackApp(1U)) &&
     (SystemP_SUCCESS == DdrApp_TestPeriodicReadbackApp(0U)) )
{
    DebugP_log("All tests have passed!\r\n");
}
else
{
    DebugP_log("Some tests have failed\r\n");
}
\endcode

Test 1 (`injectFault = 1U`) passes only if the injected fault is detected, and
Test 2 (`injectFault = 0U`) passes only if no mismatch is reported.

## Limitations and Notes

No known limitations.
