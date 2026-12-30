# CBA – Periodic Software Read-back of Static Configuration Registers {#IP_FMA_CBA_PAGE}

[TOC]

# Overview

This safety mechanism periodically monitors and verifies the static
configuration of the CBA (CBASS) firewall and related control registers. Since
the CBASS firewalls enforce access isolation between masters and memory/peripheral
regions, maintaining the integrity of their configuration registers is essential
for correct isolation and safe operation of the system.

CBASS configuration registers may be affected by software errors, misconfigurations,
or unexpected hardware behavior. Periodic software readback is therefore used to
verify that the CBASS static configuration has not changed unexpectedly. The
mechanism is non-intrusive: it only reads registers and compares them against a
baseline captured at start-up, it never modifies hardware state.

This safety mechanism (SM) is implemented as part of the IP FMA structure. It is
identified as `CBA` in the TI Functional Safety Manual as the *Periodic Software
Read Back of Static Configuration Registers* safety mechanism.

A baseline (expected) snapshot of the Error (ERR), Firewall (FW), Isolation
Control (ISC) and QoS/MAP register groups is captured at start-up. The register
values are then periodically read back and compared against that baseline to
detect any unexpected change.

This SM is a part of the MCU+ SDK repository along with its baremetal example
application. The application opens read access to the firewall control region,
captures the baseline register values, and then periodically reads back and
compares the ERR, FW, ISC and QoS/MAP register groups. It can be found in the
`<mcu_plus_sdk>/examples/ip_fma/cba_ip_fma_app` directory.

Read operations are done via IP FMA library functions whose source can be found
in `<mcu_plus_sdk>/source/ip_fma/src`. The IP FMA library implements the CBASS
register check and defines the static configuration register offsets.

# Preconditions and Assumptions

Here are some preconditions and assumptions for the correct usage of the SM:

* Use the following TI hardware platform: `J722S`.
* The example must run on the configured safety host, which on `J722S` is
  `wkup-r5fss0-0`. The CBASS firewall control registers (FW/ISC) are read-blocked
  until TIFS is asked to allow access via `TISCI_MSG_ALLOW_FWL_CTRL_READ`, and
  TIFS honors that request only from the host configured as `.safety_host` in the
  board configuration.
* The example reaches TIFS directly through `sciclient_direct`, which is linked
  as part of the `wkup-r5fss0-0` build.
* The registers are read from the **main** CBASS0 instance
  (`CSL_CBASS0_{ERR,FW,ISC,QOS}_BASE`). On `J722S` the main CBASS0 is the only
  central instance that provides the full FW/ISC/ERR/QoS register set
  (`MCU_CBASS0` has no FW block).

# Build Steps

To demonstrate the usage of the safety mechanism you need to build the example
application at the path `<mcu_plus_sdk>/examples/ip_fma/cba_ip_fma_app`.

**Step 1 - Build the example application.**

The `ip_fma` library sources are compiled directly as part of the example.
This application is built for the `wkup-r5fss0-0` core only.

\code
cd <mcu_plus_sdk>
make -C examples/ip_fma/cba_ip_fma_app/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/
\endcode

**Step 2 - Verify the build.**
Check for `cba_ip_fma_app.release.appimage.hs_fs` in
`examples/ip_fma/cba_ip_fma_app/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/`.

**Step 3 - Flash and run via UART.**
Edit `tools/boot/sbl_prebuilt/j722s-evm/default_sbl_uart_hs_fs.cfg` to point
at your built appimage:

\code
--file=../../examples/ip_fma/cba_ip_fma_app/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/cba_ip_fma_app.release.appimage.hs_fs
\endcode

Then flash the board over UART:

\code
cd <mcu_plus_sdk>/tools/boot
python3 uart_bootloader.py -p /dev/ttyUSB2 --cfg=sbl_prebuilt/j722s-evm/default_sbl_uart_hs_fs.cfg
\endcode

# Execution Flow

After the build, load and run the application via UART boot as described above.
The application runs on the `wkup-r5fss0-0` core, so its logs appear on the
configured debug UART interface.

The application flow is:

1. **Initialization** – standard board/driver bring-up (`System_init`,
   `Board_init`, `Drivers_open`, `Board_driversOpen`), then prints
   `Application Init Done`.

2. **Open firewall control read access** – sends
   `TISCI_MSG_ALLOW_FWL_CTRL_READ` to TIFS. This is required so the FW/ISC
   firewall control registers can be read. If TIFS does not grant it (for
   example when the application is not running on the configured safety host),
   the readback is aborted.

3. **Baseline capture** – reads the ERR, FW, ISC and QoS/MAP register groups
   once and stores them as the expected values.

4. **Periodic readback** – for `CBA_PERIODIC_REGCHECK_NUM` cycles, re-reads each
   group and compares it against the baseline, printing `.. values MATCH!` or
   `.. values MISMATCH!` per group. Each group is checked independently, so one
   group's mismatch never suppresses the others. On the **last cycle** a fault is
   injected first (see *Fault-injection scenario* below), so the ERR group is
   expected to report `MISMATCH!`.

5. **Restore and finish** – requests `TISCI_MSG_FORBID_FWL_CTRL_READ` to restore
   the default (see Limitations), prints the aggregate result and
   `Application DONE!`.

The register groups checked are:

Group    | Base address              | Registers read
---------|---------------------------|------------------------------------------------
ERR      | `CSL_CBASS0_ERR_BASE`     | `PID`, `DESTINATION_ID`, `EOI`
FW       | `CSL_CBASS0_FW_BASE`      | endpoint 0 (DDR_HPT), regions 0–15: control, permission[0..2], start/end address (low/high)
ISC      | `CSL_CBASS0_ISC_BASE`     | first endpoint (block base + 0x400), single region: control, start-address-low, end-address-high, plus region def_control
QoS/MAP  | `CSL_CBASS0_QOS_BASE`     | first endpoint (block base + 0x400): `GRP_MAP1`, `GRP_MAP2`, `MAP0`

After the application is executed you will see log messages like this:

\code
Application Init Done
Firewall open successful


***************************************************
Periodic Register Readback


Comparing expected-actual ERROR register values...
.. values MATCH!


Comparing expected-actual FW register values...
.. values MATCH!


Comparing expected-actual ISC register values...
.. values MATCH!


Comparing expected-actual QoS/MAP register values...
.. values MATCH!


***************************************************
Periodic Register Readback


Comparing expected-actual ERROR register values...
.. values MATCH!


Comparing expected-actual FW register values...
.. values MATCH!


Comparing expected-actual ISC register values...
.. values MATCH!


Comparing expected-actual QoS/MAP register values...
.. values MATCH!


***************************************************
Periodic Register Readback

---------------------------------------------------
CBASS Tests:
CBASS ERR DEST_ID fault injection ... Done.
---------------------------------------------------


Comparing expected-actual ERROR register values...
.. values MISMATCH!


Comparing expected-actual FW register values...
.. values MATCH!


Comparing expected-actual ISC register values...
.. values MATCH!


Comparing expected-actual QoS/MAP register values...
.. values MATCH!

 All tests have passed!

 Application DONE!
\endcode

For the first cycles the application reads back and compares the ERR, FW, ISC and
QoS/MAP register groups and all values match, indicating the CBASS static
configuration is consistent. On the last cycle a fault is injected before the
readback, so the ERR group reports `.. values MISMATCH!` while the other groups
still match. The comparison reports `.. values MISMATCH!` for a group whenever any
read-back register value differs from the captured baseline, which indicates an
unexpected change in the CBASS static configuration.

# Fault-injection scenario

To demonstrate that the diagnostic actually detects a disturbance (the
*diagnostic testability* aspect of CBA), the example injects a fault on the last
readback cycle. Before that cycle's comparison, `CbaApp_FaultInject()` performs a
controlled write to a real R/W CBASS static register — the ERR `DESTINATION_ID`
register — modelling an inadvertent write. The following ERR readback therefore no
longer matches the golden baseline, and the comparison reports
`.. values MISMATCH!`. After the loop, `CbaApp_FaultRestore()` writes the original
value back so the hardware is left as it was captured.

The overall result is `All tests have passed!` when the injected fault is correctly
detected (ERR mismatches on the last cycle) and no other group mismatches
unexpectedly. If the ERR group had *not* mismatched, the disturbance would have
gone undetected and the run would report `Some tests have failed.`.

The fault-injection code lives in a separate file,
`<mcu_plus_sdk>/examples/ip_fma/cba_ip_fma_app/cba_fault_inject.c`.

# Limitations and Notes

* `J722S` mcu_plus_sdk ships no `CSL_CBASS_ERR_*` or `CSL_CBASS_QOS_*` register
  symbols (only FW/GLB/ISC overlays exist in `vpac/v4/cslr_cbass.h`). The ERR,
  ISC and QoS/MAP register offsets are therefore defined directly in
  `ip_fma_cba.c` from the `J722S` CBASS0 register map in the Technical Reference
  Manual.
* At the end of the run the application requests
  `TISCI_MSG_FORBID_FWL_CTRL_READ` to restore the default access setting. On
  `J722S`, TIFS NAKs this message, so `Firewall close successful` is not printed;
  this is expected and does not affect the readback result.
* The example must run on the configured safety host (`wkup-r5fss0-0`). On any
  other host TIFS denies `TISCI_MSG_ALLOW_FWL_CTRL_READ` and the FW/ISC firewall
  control registers cannot be read.
