# SA3UL Periodic Software Read-back of Static Configuration {#IP_FMA_SA3UL_STATIC_REGS_READBACK_PAGE}

[TOC]

# Overview

This safety mechanism monitors and verifies the configuration of the Security
Accelerator (SA3UL, also called SA_UL). The SA3UL provides the cryptographic
services of the device, so the integrity of its configuration registers is
essential for correct and safe operation of the system.

This example covers the SA3UL FMA software diagnostic identified in the TI
Functional Safety Manual as *Periodic Software Read-back of Static Configuration
Registers*:

* A baseline (expected) *golden* snapshot of the SA3UL static configuration
  registers is captured at start-up, and the register values are read back and
  compared against that baseline **periodically** to detect any unexpected
  change, such as a bit-flip caused by radiation or interference, or an
  unauthorised software modification. The periodic read-back provides a
  diagnostic for inadvertent writes to, or disturbance of, these registers. The
  mechanism does not write or modify any register; it only reads the registers
  back and checks them against the snapshot.

The SA3UL read-back is provided as two mechanisms:

* **SAUL5** - read-back of the SA3UL **dynamic** configuration registers.
* **SAUL6** - **periodic** read-back of the SA3UL **static** configuration
  registers.

This example implements the **SAUL6** mechanism. The static configuration
registers live in the following SA3UL sub-modules:

* MMRA region
* TRNG (EIP-76d) MMR region

\note On `J722S` the PKA (EIP-29t2) MMR region is part of the static
configuration set on other Jacinto devices, but it is TIFS-only here: a read from
the main R5F raises an external abort, so it is excluded from the read-back. See
the limitations below.

This safety mechanism is a part of the IP FMA structure along with its baremetal
example application. It can be found in the
`<mcu_plus_sdk>/examples/ip_fma/sa3ul_static_regs_readback` directory.

This SM code is a part of the MCU+ SDK repository. Read operations are done via
IP FMA library functions whose source code can be found inside
`<mcu_plus_sdk>/source/ip_fma/src`. The IP FMA library implements the SA3UL
register check and defines the static configuration register groups.

# Preconditions and Assumptions

Here are some preconditions and assumptions for the correct usage of the SM:

* Use the following TI hardware platform: `J722S`.
* The example runs on `main-r5fss0-0`. SA3UL (SA_UL) is a main-domain peripheral
  that the main R5F can read.
* The target register space is mapped as a strongly-ordered, non-bufferable
  (Device) memory region for the CPU by the MPU (`CONFIG_MPU_REGISTER` in
  `example.syscfg`). This ensures that register accesses complete in order.

# Build Steps

To demonstrate the usage of the safety mechanism you need to build an example
application at the path
`<mcu_plus_sdk>/examples/ip_fma/sa3ul_static_regs_readback`.

**Step 1 - Build the example application:**

The `ip_fma` library sources are compiled directly as part of the example.
You can build this application for only the `main-r5fss0-0` core.

\code
cd <mcu_plus_sdk>
make -C examples/ip_fma/sa3ul_static_regs_readback/j722s-evm/main-r5fss0-0_nortos/ti-arm-clang/
\endcode

**Step 2 - Verify the build.**
Check for `sa3ul_static_regs_readback.release.appimage.hs_fs` in
`examples/ip_fma/sa3ul_static_regs_readback/j722s-evm/main-r5fss0-0_nortos/ti-arm-clang/`.

**Step 3 - Flash and run via UART.**
Edit `tools/boot/sbl_prebuilt/j722s-evm/default_sbl_uart_hs_fs.cfg` to point
at your built appimage:

\code
--file=../../examples/ip_fma/sa3ul_static_regs_readback/j722s-evm/main-r5fss0-0_nortos/ti-arm-clang/sa3ul_static_regs_readback.release.appimage.hs_fs
\endcode

Then flash the board over UART:

\code
cd <mcu_plus_sdk>/tools/boot
python3 uart_bootloader.py -p /dev/ttyUSB2 --cfg=sbl_prebuilt/j722s-evm/default_sbl_uart_hs_fs.cfg
\endcode

# Execution Flow

After the build, load and run the application via UART boot as described above.
The result of building this example application is the
`sa3ul_static_regs_readback.release.appimage.hs_fs` image, flashed onto the
board using `uart_bootloader.py`.

Also bear in mind that this code is prepared and compiled for the
`main-r5fss0-0` core, so the application runs on this core which means that
application logs are expected on the configured debug UART interface.

The application flow is:

* The application reads the specified static configuration registers and stores
  them as a *golden reference* (`IpFma_Sa3ul_GetStaticRegsCfg`).
* The registers are read back and each value is compared against the golden
  reference (`IpFma_Sa3ul_VerifyStaticRegsCfg`) on a periodic basis, pausing
  between passes. No hardware timer is required: the diagnostic is simply a
  repeated read-back and compare over time.
* If a mismatch is detected, an error status (`IPFMA_E_MISMATCH`) is returned to
  trigger the system safety mechanisms.

Inside the application there is an example of how the SAUL6 API is used:

\code
/* Capture the golden reference snapshot once at start-up */
uintptr_t goldenRefRegData[IP_FMA_SA3UL_STATIC_REGDUMP_BUFFER_SIZE];
status = IpFma_Sa3ul_GetStaticRegsCfg(goldenRefRegData);

/* Periodically read the registers back and compare against the golden reference */
for (uint32_t runCount = 0U; runCount < SA3UL_PERIODIC_CHECK_NUMBER_OF_RUNS; runCount++)
{
    ClockP_usleep(SA3UL_PERIODIC_CHECK_PERIOD_US);
    status = IpFma_Sa3ul_VerifyStaticRegsCfg(goldenRefRegData);
}
\endcode

After the application is executed you will get log messages like this:

\code
SA3UL static register periodic readback starts...
Golden snapshot captured (7 registers), status=0.
SUCCESS: SA3UL static registers MATCH golden reference.
SUCCESS: SA3UL static registers MATCH golden reference.
SUCCESS: SA3UL static registers MATCH golden reference.
SUCCESS: SA3UL static registers MATCH golden reference.
SUCCESS: SA3UL static registers MATCH golden reference.
SUCCESS: All tests have passed!
\endcode

This log demonstrates a positive use case where the application captures the
baseline register values, then periodically reads them back and compares them.
All expected and actual register values match on every pass, indicating that the
SA3UL configuration is consistent, so all tests pass.

The comparison mechanism reports a mismatch if any read-back register value
differs from the captured baseline, which would indicate an unexpected change in
the SA3UL configuration.

# Limitations and Notes

* This diagnostic performs read-back and compare only; it does not modify any
  SA3UL register.
* The PKA (EIP-29t2) region is TIFS-only on `J722S`; a read from the main R5F
  raises an external abort, so it is excluded from the read-back. Its register
  count is not part of `IP_FMA_SA3UL_STATIC_REGDUMP_BUFFER_SIZE`.
