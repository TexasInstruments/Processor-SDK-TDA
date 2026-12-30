# CBA – Software Test of Endpoint Firewall Configuration {#IP_FMA_CBA_FIREWALL_ACCESS_MANAGEMENT_PAGE}

[TOC]

# Overview

This safety mechanism is intended to verify that the static firewall (FW)
configuration of a CBA (CBASS) endpoint matches the safety-application firewall
configuration of that endpoint. Since the CBASS firewalls enforce access
isolation between masters and memory/peripheral regions, maintaining the
integrity of the per-endpoint firewall region configuration is essential for
correct isolation and safe operation of the system.

The firewall test of the endpoint reflects the safety-application firewall
configuration of that endpoint. The safety application **declares** its firewall
configuration for the endpoint: which regions it uses and, for each used region,
the expected control, permission and start/end address values. The test reads
back the endpoint and verifies it against this declared configuration. This holds
even if the endpoint carries other firewall configuration that is not part of the
safety application, pending the analysis that the quality-managed (QM) endpoint
configuration cannot cause interference. Each firewall region is classified and
checked according to the declared configuration:

* A region that the safety application **uses** is read back in full and verified
  against the declared expected values: the region enable (CONTROL) register, the
  permission registers and the start/end address registers.
* A region that is **not used** by the safety application is read back and checked
  through its region enable (CONTROL) register only.

This safety mechanism (SM) is implemented as a part of the IP FMA structure as
it is intended to be a safety diagnostics test for the CBASS module.

The declared safety-application configuration is the expected reference. The
firewall registers are periodically read back and compared against the declared
expected values to detect any configuration that does not match the safety
application's intended firewall setup. A used region is compared in full; an
unused region is compared through its region enable register only.

This safety mechanism is a part of the IP FMA structure along with its baremetal
example application. The application declares the expected firewall configuration
for the endpoint (in the `gCbaExpectedFwCfg` table), opens read access to the
firewall control region, and then periodically reads back and verifies the
endpoint against the declared configuration. It can be found in the
`<mcu_plus_sdk>/examples/ip_fma/cba_firewall_access_management` directory.

This SM code is a part of the MCU+ SDK repository.
Read operations are done via IP FMA library functions which source code can be
found inside `<mcu_plus_sdk>/source/ip_fma/src`. IP FMA library implements the
CBASS endpoint firewall check and defines the static configuration register
offsets.

# Preconditions and Assumptions

Here are some preconditions and assumptions for the correct usage of the SM:

* Use the following TI hardware platform: `J722S`.
* The example must run on the configured safety host, which on `J722S` is
  `wkup-r5fss0-0`. The CBASS firewall control registers are read-blocked until
  TIFS is asked to allow it via `TISCI_MSG_ALLOW_FWL_CTRL_READ`, and TIFS honors
  that request only from the host configured as `.safety_host` in the board
  configuration.
* The example reaches TIFS directly through `sciclient_direct`, which is linked
  as part of the `wkup-r5fss0-0` build.
* The endpoint under test and the number of firewall regions checked are selected
  through the `CBA_APP_CBASS_FW_BASE` and `CBA_APP_CBASS_FW_NUM_REGIONS` macros.
  `CBA_APP_CBASS_FW_BASE` is the firewall MMR aperture base `CSL_CBASS0_FW_BASE`
  (`0x45000000`), which selects firewall id 0 — on `J722S` the DDR32SS0 SDRAM
  firewall.
* The safety application's expected firewall configuration is declared in the
  `gCbaExpectedFwCfg` table: for each region a `used` flag and, for used regions,
  the expected `control` / `permission[3]` / start and end address values. The
  shipped values are the real j722s power-on configuration of firewall id 0
  (region 0 an enabled background region granting full access; regions 1..15
  unused). **A safety integrator must replace this table with the firewall
  configuration their safety application actually programs for the endpoint.**

# Build Steps

To demonstrate the usage of the safety mechanism you need to build an example
application at the path
`<mcu_plus_sdk>/examples/ip_fma/cba_firewall_access_management`.

**Step 1 - Build the example application:**

The `ip_fma` library sources are compiled directly as part of the example.
You can build this application for only the `wkup-r5fss0-0` core.

\code
cd <mcu_plus_sdk>
make -C examples/ip_fma/cba_firewall_access_management/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/
\endcode

**Step 2 - Verify the build.**
Check for `cba_firewall_access_management.release.appimage.hs_fs` in
`examples/ip_fma/cba_firewall_access_management/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/`.

**Step 3 - Flash and run via UART.**
Edit `tools/boot/sbl_prebuilt/j722s-evm/default_sbl_uart_hs_fs.cfg` to point
at your built appimage:

\code
--file=../../examples/ip_fma/cba_firewall_access_management/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/cba_firewall_access_management.release.appimage.hs_fs
\endcode

Then flash the board over UART:

\code
cd <mcu_plus_sdk>/tools/boot
python3 uart_bootloader.py -p /dev/ttyUSB2 --cfg=sbl_prebuilt/j722s-evm/default_sbl_uart_hs_fs.cfg
\endcode

# Execution Flow

After the build, load and run the application via UART boot as described above.
The result of building this example application is the
`cba_firewall_access_management.release.appimage.hs_fs` image, flashed onto the board using
`uart_bootloader.py`.

Also bear in mind that this code is prepared and compiled for the
`wkup-r5fss0-0` core, so the application runs on this core which means that
application logs are expected on the configured debug UART interface.

The application requests read access to the firewall control region and then, for
`CBA_PERIODIC_REGCHECK_NUM` cycles, reads back the endpoint (used regions in
full, unused regions through the enable register only) and verifies it against
the declared configuration. After the last cycle it makes a best-effort attempt
to restore the default firewall control-read setting (see Limitations: on the
current j722s TIFS this `FORBID` request is declined, so the grant is left in
place and is re-established on reset).

After the application is executed you will get log messages like this:

\code
Application Init Done
Firewall open successful


***************************************************
Periodic Register Readback


Comparing expected-actual FW register values...
.. values MATCH!


***************************************************
Periodic Register Readback


Comparing expected-actual FW register values...
.. values MATCH!


***************************************************
Periodic Register Readback


Comparing expected-actual FW register values...
.. values MATCH!

 All tests have passed!

 Application DONE!
\endcode

This log demonstrates a positive use case where the application opens read access
to the firewall control region and periodically reads back the endpoint and
verifies it against the declared values. All checks match, indicating that the
endpoint firewall configuration matches the safety application's intended setup,
and all tests pass. Only the comparison result is reported; firewall register
values are not printed, so the firewall configuration is not exposed on the debug
UART. `Firewall close successful` is printed only if TIFS accepts the firewall
control-read cleanup request; on the current j722s TIFS it is declined, which
does not affect the test result (see Limitations).

region 0 is the only region the safety application declares as used, so it is
read back in full and verified against the declared expected values, while
regions 1 to 15 are declared unused and are checked through the region enable
register only. The declared values shipped with the example are the real j722s
power-on configuration of firewall id 0 and will differ for another endpoint or a
different safety-application configuration.

The comparison mechanism reports `.. values MISMATCH!` for a cycle if any
read-back register value differs from the declared safety-application
configuration, which would indicate that the endpoint firewall configuration does
not match the safety application's intended setup.

# Limitations and Notes

* The firewall test reflects the safety-application firewall configuration of the
  endpoint, declared in the `gCbaExpectedFwCfg` table. A safety integrator must
  populate this table with the firewall configuration their safety application
  programs for the endpoint. Other firewall configuration that is not part of the
  safety application is covered only through the region enable register, pending
  the analysis that the QM endpoint configuration cannot cause interference.
* For a region that is not used by the safety application, only the region enable
  register is read back and compared; the permission and address registers are
  not accessed.
* The example targets a single endpoint (firewall id 0 at `CSL_CBASS0_FW_BASE` by
  default) and up to \ref IPFMA_CBA_FW_NUM_REGIONS firewall regions. Retarget
  by changing `CBA_APP_CBASS_FW_BASE` / `CBA_APP_CBASS_FW_NUM_REGIONS` and the
  declared configuration.
* The example performs read-back and compare only. It must run on the configured
  safety host (`wkup-r5fss0-0`); on any other host TIFS denies
  `TISCI_MSG_ALLOW_FWL_CTRL_READ` and the firewall control registers cannot be
  read.
* The example opens firewall control-read access with
  `TISCI_MSG_ALLOW_FWL_CTRL_READ (0x902C)` and, after the last cycle, makes a
  best-effort attempt to close it with `TISCI_MSG_FORBID_FWL_CTRL_READ (0x902D)`.
  On the current j722s TIFS the `FORBID` request is declined (healthy transport,
  ACK bit clear); the decline is not reported on the UART and does not affect the
  test result. The control-read grant is per-host TIFS state that is
  re-established on reset, so leaving it open is benign.
