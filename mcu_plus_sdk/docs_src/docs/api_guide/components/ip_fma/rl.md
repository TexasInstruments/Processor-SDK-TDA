# Rate Limit – Periodic Software Readback of Static Configuration Registers {#IP_FMA_RL_PAGE}

[TOC]

## Overview

This safety mechanism periodically reads back the Rate Limit static
configuration registers and compares them with values captured before the
periodic check starts. This detects unintended changes caused by register
corruption or unexpected software writes. The mechanism only reads and compares
the configuration; it does not modify the hardware state.

The bare-metal example is located at
`$(MCU_PLUS_SDK_PATH)/examples/ip_fma/rl_ip_fma_app`. It checks the read
and write Rate Limit register groups. Each group contains the control,
committed-information-rate, peak-information-rate, burst-offset, and maximum
outstanding-transaction registers.

## Preconditions and Assumptions

* Use the TI `J722S-EVM` hardware platform.
* Configure the J722S MCU+ SDK build environment and TI Arm Clang toolchain.
* Use the MCU+ SDK boot and loading procedure appropriate for the board.

## Build Steps

Build the example from the MCU+ SDK root directory:

\code
cd $(MCU_PLUS_SDK_PATH)
make -f makefile.j722s ip_fma_rl_j722s-evm_mcu-r5fss0-0_nortos_ti-arm-clang PROFILE=release
\endcode

The application is built for the `mcu-r5fss0-0` core. The generated executable
is named `ip_fma_rl.release.out`; the build also generates application images
for the supported boot flows. Load the appropriate image on the J722S-EVM and
monitor the MCU core UART terminal.

## Execution Flow

The application performs the following steps:

* Initializes the system, board, and drivers.
* Reads the Rate Limit read and write register groups and stores them as the
  expected values.
* Performs ten periodic checks, separated by a software delay.
* Reads both register groups again and compares each group with its expected
  values.
* Reports a mismatch if any checked register value has changed, and prints the
  final test result.

## Example Readback Snippet

\code{.c}
IpFma_RlRegs readExpected, readActual;
IpFma_RlRegs writeExpected, writeActual;

/* Capture the expected configuration. */
IpFma_Rl_GetReadRegs(&readExpected);
IpFma_Rl_GetWriteRegs(&writeExpected);

/* Repeat this readback and comparison periodically. */
IpFma_Rl_GetReadRegs(&readActual);
IpFma_Rl_CompareRegs(&readExpected, &readActual);

IpFma_Rl_GetWriteRegs(&writeActual);
IpFma_Rl_CompareRegs(&writeExpected, &writeActual);
\endcode

## Output Logs

When the register values remain unchanged, the UART output is similar to the
following. The read-and-compare messages are repeated ten times.

\code
Start periodic readback of Rate Limit static configuration registers
Loading expected register values...
Success! The registers Read registers have been read successfully.
Success! The registers Write registers have been read successfully.
Register check starts...
Success! The registers Read registers have been read successfully.
Success! The registers *READ REGISTERS* have not been modified. Values MATCH!
Success! The registers Write registers have been read successfully.
Success! The registers *WRITE REGISTERS* have not been modified. Values MATCH!
Completes!!!
All tests have passed.
\endcode

If either group differs from its expected values, the application reports
`Values MISMATCH!` for that group and ends with `Test failed.`
