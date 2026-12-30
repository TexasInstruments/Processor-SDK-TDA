# CBA – Software Test for Hardware Detection of Transactions to Undefined Target {#IP_FMA_CBA_INVALID_TRANSACTION_ERROR_PAGE}

[TOC]

# Overview

This safety mechanism verifies that the CBA (CBASS) interconnect hardware detects
a transaction issued to an undefined target. When a transaction's address does
not match any target in the memory map, the interconnect terminates it in the
null slave and returns an addressing (decode) error in the read/write status
signal. On a Cortex-R5F this addressing error is reported back to the core as a
synchronous external data abort, and the transaction is captured in the CBASS
error (ERR) exception-logging registers so software can determine which
transaction caused it.

This safety mechanism (SM) is implemented as a part of the IP FMA structure as
it is intended to be a safety diagnostics test for the CBASS module. It is
identified in the TI Functional Safety Manual as the *Software Test for Hardware
Detection for Transactions to Undefined Target* safety mechanism.

The hardware detection itself is the mechanism under test: the test deliberately
issues a read to an address that is not mapped to any target, and verifies that
the hardware detected the invalid transaction and reported it as a synchronous
external data abort to the core. The data abort is caught by a custom handler
that decodes the fault status (DFSR/DFAR) and reads back the CBASS0 error (ERR)
exception log, which identifies the offending transaction. The test then checks
that CBASS0 logged the transaction with the decode error code, the faulting
address, a read access and the priv ID of the issuing core.

This safety mechanism is a part of the IP FMA structure along with its baremetal
example application. The application registers the data abort handler, issues the
invalid transaction, and checks and reports the decoded fault together with the
transaction logged by CBASS0. It can be found in the
`<mcu_plus_sdk>/examples/ip_fma/cba_invalid_transaction_error` directory.

This SM code is a part of the MCU+ SDK repository. The test is self-contained in
the example `main_baremetal.c`: it overrides the weak data abort hook
`HwiP_user_data_abort_handler_c` provided by the MCU+ SDK DPL layer, which reads
and decodes the R5F fault status registers and delivers them to the handler.

# Preconditions and Assumptions

Here are some preconditions and assumptions for the correct usage of the SM:

* Use the following TI hardware platform: `J722S`.
* The example runs on the `wkup-r5fss0-0` core. It only reads the
  freely-accessible CBASS0 ERR registers and provokes a data abort; it issues no
  TISCI/firewall-control requests.
* The expected priv ID in the CBASS0 exception log is `CBA_INVALID_TXN_PRIV_ID`
  (`212`), the default priv ID of `wkup-r5fss0-0` (WKUP_R5FSS0 CPU0).
* The undefined-target address is selected through the `CBA_INVALID_TXN_ADDR` macro
  (default `0x6F000000`). On `J722S` the `0x6E000000`-`0x70000000` range is
  unallocated, and the default MPU configuration maps `0x0`-`0x7FFFFFFF` as Device
  memory, so a read there reaches the interconnect (rather than raising an MPU
  background fault) and is terminated in the null slave. Retarget
  `CBA_INVALID_TXN_ADDR` if a different reserved address is preferred.
* The test relies on the MCU+ SDK DPL data abort path: the asm exception vector
  reads the R5F fault status registers, decodes DFSR into status/sd/rw and reads
  DFAR, and calls the application-provided `HwiP_user_data_abort_handler_c`. The
  handler returns and execution resumes at the instruction after the faulting
  read.

# Build Steps

To demonstrate the usage of the safety mechanism you need to build an example
application at the path
`<mcu_plus_sdk>/examples/ip_fma/cba_invalid_transaction_error`.

**Step 1 - Build the example application:**

You can build this application for only the `wkup-r5fss0-0` core.

\code
cd <mcu_plus_sdk>
make -C examples/ip_fma/cba_invalid_transaction_error/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/
\endcode

**Step 2 - Verify the build.**
Check for `cba_invalid_transaction_error.release.appimage.hs_fs` in
`examples/ip_fma/cba_invalid_transaction_error/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/`.

**Step 3 - Flash and run via UART.**
Edit `tools/boot/sbl_prebuilt/j722s-evm/default_sbl_uart_hs_fs.cfg` to point
at your built appimage:

\code
--file=../../examples/ip_fma/cba_invalid_transaction_error/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/cba_invalid_transaction_error.release.appimage.hs_fs
\endcode

Then flash the board over UART:

\code
cd <mcu_plus_sdk>/tools/boot
python3 uart_bootloader.py -p /dev/ttyUSB2 --cfg=sbl_prebuilt/j722s-evm/default_sbl_uart_hs_fs.cfg
\endcode

# Execution Flow

After the build, load and run the application via UART boot as described above.
The result of building this example application is the
`cba_invalid_transaction_error.release.appimage.hs_fs` image, flashed onto the board using
`uart_bootloader.py`.

Also bear in mind that this code is prepared and compiled for the
`wkup-r5fss0-0` core, so the application runs on this core which means that
application logs are expected on the configured debug UART interface.

The application registers its data abort handler, issues a read to the undefined
target `CBA_INVALID_TXN_ADDR`, and the hardware terminates the transaction in the
null slave. The resulting synchronous external data abort is caught, and the
handler decodes the fault and reads the CBASS0 ERR exception log. The application
then checks that the abort occurred on the expected address, was a synchronous
external abort and was caused by a read. It also checks that CBASS0 logged the
transaction (`ERR_INTR_RAW_STAT` set) with code `0x00` (CBASS decode error), the
address `CBA_INVALID_TXN_ADDR`, a read access, and priv ID
`CBA_INVALID_TXN_PRIV_ID`.

After the application is executed you will get log messages like this:

\code
CBA: invalid-transaction addressing-error test
Triggering invalid read at 0x6f000000 ...

Data abort exception was invoked on address 0x6f000000
Fault type: Synchronous External Abort
Access: read operation
Error type: AXI Decode error (DECERR)

CBASS0 exception log:
  Code: 0x00 (CBASS decode)
  Address: 0x6f000000
  Access: read
  Priv ID: 212 (wkup-r5fss0-0)

All tests have passed!
\endcode

This log demonstrates the positive use case: the invalid transaction to the
undefined target `0x6f000000` is detected by the hardware and reported as a
synchronous external data abort caused by a read. The main CBASS0 ERR block
logged the offending transaction with the CBASS decode error code, the faulting
address `0x6f000000`, a read access and the priv ID of `wkup-r5fss0-0`, and all
checks pass.

The reported error type is `AXI Decode error (DECERR)`: for an address that maps
to no target, no slave decodes the transaction, so a decode error is the expected
and correct hardware response (an `SLVERR` would instead mean a target exists but
rejected the access).

# Limitations and Notes

* The hardware detection is the mechanism under test. The test confirms detection
  by verifying that the undefined-target read raised a synchronous external data
  abort on the expected address for a read access, and that CBASS0 logged the
  transaction with the decode error code. The `DECERR`/`SLVERR` distinction
  reported by the core is for information only and does not affect the result.
* `DECERR` is the expected outcome for an undefined target on `J722S`. The test
  does not require `SLVERR`.
* Only the main CBASS0 ERR block logs the transaction on `J722S`: a read from
  `wkup-r5fss0-0` to `0x6F000000` routes to the main CBASS null slave, so the
  MCU_CBASS and WKUP_CBASS ERR blocks stay empty. The test therefore checks only
  the CBASS0 ERR block. The CBASS GLB blocks log firewall violations, not decode
  errors, so they are not read.
* The example does not clear the CBASS0 exception log after the test.
* The undefined-target address is `CBA_INVALID_TXN_ADDR` (default `0x6F000000`).
  Changing it to another unmapped address that is still within an MPU-accessible
  Device region lets the transaction reach the interconnect and null-slave.
* The example performs a single invalid transaction and reports the decoded
  fault. It must be run on a core whose default MPU maps the target address as
  accessible Device memory; otherwise an MPU fault is raised before the
  transaction reaches the interconnect.
