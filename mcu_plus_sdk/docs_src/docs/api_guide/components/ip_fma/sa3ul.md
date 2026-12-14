# SA3UL Software Read-back of Written Configuration {#IP_FMA_SA3UL_REGS_READBACK_PAGE}

[TOC]

# Overview

This safety mechanism monitors and verifies the configuration of the Security
Accelerator (SA3UL, also called SA_UL). The SA3UL provides the cryptographic
services of the device, so the integrity of its configuration registers is
essential for correct and safe operation of the system.

This example covers the SA3UL FMA software diagnostic identified in the TI
Functional Safety Manual as *Software Read-back of Written Configuration*:

* A baseline (expected) *golden* snapshot of the SA3UL dynamic configuration
  registers is captured at start-up, and the register values are read back and
  compared against that baseline to detect any unexpected change, such as a
  bit-flip caused by radiation or interference, or an unauthorised software
  modification. The mechanism does not write or modify any register; it only
  reads the registers back and checks them against the snapshot.

The SA3UL read-back is provided as two mechanisms:

* **SAUL5** - read-back of the SA3UL **dynamic** configuration registers.
* **SAUL6** - **periodic** read-back of the SA3UL **static** configuration
  registers.

This example implements the **SAUL5** mechanism. The dynamic configuration
registers live in the following SA3UL sub-modules:

* MMRS region
* MMRA region
* ECC region
* TRNG (EIP-76d) MMR region

\note On `J722S` the PKA (EIP-29t2) MMR region is part of the dynamic
configuration set on other Jacinto devices, but it is TIFS-only here: a read from
the main R5F raises an external abort, so it is excluded from the read-back. See
the limitations below.

This safety mechanism is a part of the IP FMA structure along with its baremetal
example application. It can be found in the
`<mcu_plus_sdk>/examples/ip_fma/sa3ul_dynamic_regs_readback` directory.

This SM code is a part of the MCU+ SDK repository. Read operations are done via
IP FMA library functions whose source code can be found inside
`<mcu_plus_sdk>/source/ip_fma/src`. The IP FMA library implements the SA3UL
register check and defines the dynamic configuration register groups.

# Preconditions and Assumptions

Here are some preconditions and assumptions for the correct usage of the SM:

* Use the following TI hardware platform: `J722S`.
* The example runs on `main-r5fss0-0`. SA3UL (SA_UL) is a main-domain peripheral
  that the main R5F can read.
* The target register space is mapped as a strongly-ordered, non-bufferable
  (Device) memory region for the CPU by the MPU (`CONFIG_MPU_REGISTER` in
  `example.syscfg`). This ensures that a register write has completed before the
  read-back is initiated.

# Build Steps

To demonstrate the usage of the safety mechanism you need to build an example
application at the path
`<mcu_plus_sdk>/examples/ip_fma/sa3ul_dynamic_regs_readback`.

**Step 1 - Build the example application:**

The `ip_fma` library sources are compiled directly as part of the example.
You can build this application for only the `main-r5fss0-0` core.

\code
cd <mcu_plus_sdk>
make -C examples/ip_fma/sa3ul_dynamic_regs_readback/j722s-evm/main-r5fss0-0_nortos/ti-arm-clang/
\endcode

**Step 2 - Verify the build.**
Check for `sa3ul_dynamic_regs_readback.release.appimage.hs_fs` in
`examples/ip_fma/sa3ul_dynamic_regs_readback/j722s-evm/main-r5fss0-0_nortos/ti-arm-clang/`.

**Step 3 - Flash and run via UART.**
Edit `tools/boot/sbl_prebuilt/j722s-evm/default_sbl_uart_hs_fs.cfg` to point
at your built appimage:

\code
--file=../../examples/ip_fma/sa3ul_dynamic_regs_readback/j722s-evm/main-r5fss0-0_nortos/ti-arm-clang/sa3ul_dynamic_regs_readback.release.appimage.hs_fs
\endcode

Then flash the board over UART:

\code
cd <mcu_plus_sdk>/tools/boot
python3 uart_bootloader.py -p /dev/ttyUSB2 --cfg=sbl_prebuilt/j722s-evm/default_sbl_uart_hs_fs.cfg
\endcode

# Execution Flow

After the build, load and run the application via UART boot as described above.
The result of building this example application is the
`sa3ul_dynamic_regs_readback.release.appimage.hs_fs` image, flashed onto the
board using `uart_bootloader.py`.

Also bear in mind that this code is prepared and compiled for the
`main-r5fss0-0` core, so the application runs on this core which means that
application logs are expected on the configured debug UART interface.

The application flow is:

* The application reads the specified dynamic configuration registers and stores
  them as a *golden reference* (`IpFma_Sa3ul_GetDynamicRegsCfg`).
* The registers are read back again and each value is compared against the golden
  reference (`IpFma_Sa3ul_VerifyDynamicRegsCfg`).
* If a mismatch is detected, an error status (`IPFMA_E_MISMATCH`) is returned to
  trigger the system safety mechanisms.

Inside the application there is an example of how the SAUL5 API is used:

\code
/* Create a golden reference buffer and populate it */
uintptr_t goldenRefRegData[IP_FMA_SA3UL_DYNAMIC_REGDUMP_BUFFER_SIZE];
status = IpFma_Sa3ul_GetDynamicRegsCfg(goldenRefRegData);

/* Read the registers back and compare against the golden reference */
if (IPFMA_OK == status)
{
    status = IpFma_Sa3ul_VerifyDynamicRegsCfg(goldenRefRegData);
}
\endcode

After the application is executed you will get log messages like this:

\code
SA3UL registers read successfully.
SUCCESS: All tests have passed!
\endcode

This log demonstrates a positive use case where the application captures the
baseline register values, then reads them back and compares them. All expected
and actual register values match, indicating that the SA3UL configuration is
consistent, so all tests pass.

The comparison mechanism reports a mismatch if any read-back register value
differs from the captured baseline, which would indicate an unexpected change in
the SA3UL configuration.

# Limitations and Notes

* This diagnostic performs read-back and compare only; it does not modify any
  SA3UL register.
* The PKA (EIP-29t2) region is TIFS-only on `J722S`; a read from the main R5F
  raises an external abort, so it is excluded from the read-back. Its register
  count is not part of `IP_FMA_SA3UL_DYNAMIC_REGDUMP_BUFFER_SIZE`.