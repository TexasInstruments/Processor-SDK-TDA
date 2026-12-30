# SMS – TIFS Firmware, Firewall and MMR Readback Diagnostics {#IP_FMA_SMS_PAGE}

[TOC]

## Introduction

The SMS (Security Management Subsystem) hosts the TIFS (TI Foundational
Security) core together with its private peripherals – four DMTIMER instances,
the Windowed Watchdog RTI (WDT RTI), and the RTI and PWR memory-mapped registers
(MMRs) – as well as the system firewalls that enforce access control. SMS has
many configuration registers that set the firewall and security control
configuration, and these are set at boot time.

Software readback is essential for verifying that the applied configuration
matches the expected written configuration captured as a Golden Reference during
system initialization, especially in systems where register values may be
indirectly modified due to resets, low-power transitions, or other dynamic
changes. The readback does not modify any hardware state; it only retrieves and
checks the configuration.

The Golden Reference used for SMS readback verification is captured from the
written configuration during system initialization, after all SMS configuration
and MMR registers have been programmed. This initial readback establishes the
expected register state and is completed before any periodic readback check is
executed. Periodic readback always compares the runtime register values against
this captured Golden Reference.

The safety application core (here the WKUP R5F, running as the Device Manager
host) uses this software readback technique to make sure the **configuration**
and **MMR registers** are configured correctly.

The IP FMA library (`<mcu_plus_sdk>/source/ip_fma/src`) provides:

1. Functions to read the current state of the SMS MMR registers.
2. Functions to compare a captured Golden Reference with the runtime register
   values.

The example application additionally:

3. Reads back the firewall configuration and compares it against a Golden
   Reference, using the TIFS safety checker library
   (`<mcu_plus_sdk>/source/safety_checkers`).
4. Checks the TIFS firmware version through the Sciclient interface.

The example application can be found in the
`<mcu_plus_sdk>/examples/ip_fma/sms_ip_fma_app` directory.

## Readback Flow Overview

The SMS software readback mechanism is used in two distinct phases:

1. **Software readback of written configuration (Golden Reference capture)** –
   After system initialization and completion of all SMS configuration writes,
   the application reads the SMS DMTIMER, WDT RTI, RTI MMR and PWR MMR registers.
   The values read at this stage represent the written configuration and are
   stored as the Golden Reference. The registers are then read back once and
   compared against it.

2. **Periodic readback** – The current register values are read and compared
   against the previously captured Golden Reference to detect any unintended
   modification during runtime.

The firewall readback follows the same two phases: the firewall configuration is
captured once as its own Golden Reference and then periodically compared against
it.

## Preconditions and Assumptions

Here are some preconditions and assumptions for correct usage of the safety
mechanism:

* Use the TI `J722S-EVM` hardware platform.
* Make sure that the J722S MCU+ SDK build environment and TI Arm Clang
  toolchain are configured correctly. Required MCU+ SDK libraries (including the
  `safety_checkers` library) and boot components should be built before running
  the example.
* When executing the application through the SBL UART flashing flow, prepare
  the J722S-EVM for UART boot mode. Refer to the J722S MCU+ SDK EVM Setup and
  flashing documentation for boot-mode configuration and UART flashing
  instructions.

## Build Steps

To demonstrate the usage of the safety mechanism you need to build the example
application at the path `<mcu_plus_sdk>/examples/ip_fma/sms_ip_fma_app`.

**Step 1 - Build the example application:**

The `ip_fma` library sources are compiled directly as part of the example.
The application is built for the `wkup-r5fss0-0` core only.

The compile time flag `SMS_REG_READBACK_ENABLE` selects whether the SMS register
readback (the software readback of written configuration and the periodic
readback of the SMS registers) is built. The firewall readback and the TIFS
firmware version check are always built.
**NOTE**, by default, `SMS_REG_READBACK_ENABLE` is `0`, i.e. the SMS register
readback is not built and is reported as ignored. See Limitations and Notes
before setting it to `1`.

Always clean the example before building it. `make` does not track the value of
`SMS_REG_READBACK_ENABLE`, so without a clean the objects of the previous build
are reused with the previous value.

To build with the default value (`0`):

\code
cd <mcu_plus_sdk>
make -C examples/ip_fma/sms_ip_fma_app/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/ clean
make -C examples/ip_fma/sms_ip_fma_app/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/
\endcode

To build with the SMS register readback (`1`):

\code
cd <mcu_plus_sdk>
make -C examples/ip_fma/sms_ip_fma_app/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/ clean
make -C examples/ip_fma/sms_ip_fma_app/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/ DEFINES_release=-DSMS_REG_READBACK_ENABLE=1U
\endcode

`SMS_REG_READBACK_ENABLE` is a compiler define, so it must be passed through
`DEFINES_release` exactly as shown above (`DEFINES_debug` when building with
`PROFILE=debug`). Passing it as a plain make variable, for example
`make ... SMS_REG_READBACK_ENABLE=1`, has no effect: the example is then built
with the default value `0`.

The application runs on the WKUP R5F, which is the Device Manager (DM) host;
this is the privileged context from which the SMS registers and the firewall
configuration are reachable. The build links the device-manager libraries and
the `safety_checkers` library, and defines `ENABLE_SCICLIENT_DIRECT`. Log output
is on the `WKUP_UART0` console.

**Step 2 - Verify the build.**
Check for `ip_fma_sms.release.appimage.hs_fs` in
`examples/ip_fma/sms_ip_fma_app/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/`.

**Step 3 - Flash and run via UART.**
Edit `tools/boot/sbl_prebuilt/j722s-evm/default_sbl_uart_hs_fs.cfg` to point
at the built appimage:

\code
--file=../../examples/ip_fma/sms_ip_fma_app/j722s-evm/wkup-r5fss0-0_nortos/ti-arm-clang/ip_fma_sms.release.appimage.hs_fs
\endcode

Then flash the board over UART:

\code
cd <mcu_plus_sdk>/tools/boot
python3 uart_bootloader.py -p /dev/ttyUSB2 --cfg=sbl_prebuilt/j722s-evm/default_sbl_uart_hs_fs.cfg
\endcode

## SMS Register Readback

### API

The IP FMA library provides a read function and a compare function for each SMS
register group:

| Register group | Base address             | Read function                    | Compare function                     |
|----------------|--------------------------|----------------------------------|--------------------------------------|
| DMTIMER0..3    | `CSL_SMS0_DMTIMER0_BASE` .. `CSL_SMS0_DMTIMER3_BASE` | `IpFma_Sms_GetDmtimerRegs()` | `IpFma_Sms_CompareDmtimerRegs()` |
| WDT RTI        | `CSL_SMS0_WDT_RTI_BASE`  | `IpFma_Sms_GetRtiRegs()`         | `IpFma_Sms_CompareRtiRegs()`         |
| RTI MMR        | `CSL_SMS0_RTI_BASE`      | `IpFma_Sms_GetRtiMmrRegs()`      | `IpFma_Sms_CompareRtiMmrRegs()`      |
| PWR MMR        | `CSL_SMS0_PWR_BASE`      | `IpFma_Sms_GetPwrMmrRegs()`      | `IpFma_Sms_ComparePwrMmrRegs()`      |

The base addresses are defined in `drivers/hw_include/j722s/cslr_soc_baseaddress.h`.

**Read functions** – `IpFma_Sms_Get<Group>Regs(uintptr_t baseAddr, IpFma_Sms<Group>Regs* out)`

Read the register group at `baseAddr` into `out`.

\code
baseAddr  [IN]  Base address of the register group
out       [OUT] Structure to be filled with the register values
\endcode

Returns:

\code
IPFMA_OK:      Success
IPFMA_E_PARAM: Invalid parameters passed
\endcode

**Compare functions** – `IpFma_Sms_Compare<Group>Regs(const IpFma_Sms<Group>Regs* expected, const IpFma_Sms<Group>Regs* actual)`

Compare the values in `actual` against `expected`. No hardware access is made.

\code
expected  [IN]  Golden Reference values
actual    [IN]  Runtime values, as returned by the read function
\endcode

Returns:

\code
IPFMA_OK:         All registers match
IPFMA_E_MISMATCH: Mismatch detected
IPFMA_E_PARAM:    Invalid parameters passed
\endcode

### Example Usage

Capture the written configuration as the Golden Reference:

\code{.c}
IpFma_SmsDmtimerRegs dmtimerGolden;
IpFma_SmsRtiRegs     rtiGolden;
IpFma_SmsRtiMmrRegs  rtiMmrGolden;
IpFma_SmsPwrMmrRegs  pwrMmrGolden;
IpFma_Status         status;

status = IpFma_Sms_GetDmtimerRegs(CSL_SMS0_DMTIMER0_BASE, &dmtimerGolden);
status = IpFma_Sms_GetRtiRegs(CSL_SMS0_WDT_RTI_BASE, &rtiGolden);
status = IpFma_Sms_GetRtiMmrRegs(CSL_SMS0_RTI_BASE, &rtiMmrGolden);
status = IpFma_Sms_GetPwrMmrRegs(CSL_SMS0_PWR_BASE, &pwrMmrGolden);
\endcode

Compare the Golden Reference with the runtime register values:

\code{.c}
IpFma_SmsRtiRegs rtiActual;

status = IpFma_Sms_GetRtiRegs(CSL_SMS0_WDT_RTI_BASE, &rtiActual);

if (IPFMA_OK == status)
{
    status = IpFma_Sms_CompareRtiRegs(&rtiGolden, &rtiActual);

    if (IPFMA_E_MISMATCH == status)
    {
        /* ... mismatch detected ... */
    }
    else if (IPFMA_OK == status)
    {
        /* ... registers not modified ... */
    }
}
\endcode

## Firewall Readback

The firewall readback reuses the TIFS safety checker library. The application
asks TIFS to open read access to the firewall configuration, captures it once as
the firewall Golden Reference, and then periodically compares the live firewall
configuration against it.

\code{.c}
SafetyCheckers_tifsReqFwlOpen();
SafetyCheckers_tifsGetFwlCfg(gpSmsFwlConfig, gSmsFwlConfigSize);

sc = SafetyCheckers_tifsVerifyFwlCfg(gpSmsFwlConfig, gSmsFwlConfigSize);

SafetyCheckers_tifsReqFwlClose();
\endcode

## TIFS Firmware Version Check

The example application also checks the TIFS firmware version to make sure the
TIFS core is intact. The request is sent from the WKUP R5F to TIFS through the
Sciclient interface, which is initialized as part of `Drivers_open()`. The check
passes when TIFS acknowledges the request; the reported version string and
revision are printed.

\code{.c}
struct tisci_msg_version_req  request = {0};
struct tisci_msg_version_resp response;
const Sciclient_ReqPrm_t reqPrm =
{
    TISCI_MSG_VERSION,
    TISCI_MSG_FLAG_AOP,
    (const uint8_t *)&request,
    (uint32_t)sizeof(request),
    SystemP_WAIT_FOREVER
};
Sciclient_RespPrm_t respPrm =
{
    0U,
    (uint8_t *)&response,
    (uint32_t)sizeof(response)
};

if ((SystemP_SUCCESS == Sciclient_service(&reqPrm, &respPrm)) &&
    (TISCI_MSG_FLAG_ACK == respPrm.flags))
{
    /* ... TIFS responded, check passed ... */
}
else
{
    /* ... check failed ... */
}
\endcode

## Execution Flow

The application runs the diagnostics in the following order:

1. **Firewall readback** – opens firewall read access, captures the firewall
   Golden Reference, compares the live firewall configuration against it five
   times (one second apart), and closes firewall access.
2. **TIFS firmware version check** – requests the TIFS firmware version five
   times.
3. **Software readback of written configuration** – captures the DMTIMER0..3,
   WDT RTI, RTI MMR and PWR MMR Golden Reference and reads it back once.
4. **Periodic readback** – compares all SMS register groups against the Golden
   Reference captured in step 3 five times (one second apart).

Steps 3 and 4 run only when `SMS_REG_READBACK_ENABLE` is `1`; otherwise each is
reported as ignored.

A pass/fail result is reported for each diagnostic, followed by an overall
result.

With the default `SMS_REG_READBACK_ENABLE` value of `0`, the following log is
expected:

\code
 ------------FIREWALL READBACK TESTS------------
Success! The registers *FIREWALL* have not been modified(they match the golden reference).
Success! The registers *FIREWALL* have not been modified(they match the golden reference).
Success! The registers *FIREWALL* have not been modified(they match the golden reference).
Success! The registers *FIREWALL* have not been modified(they match the golden reference).
Success! The registers *FIREWALL* have not been modified(they match the golden reference).
 Firewall readback tests have passed.


 ------------TIFS FIRMWARE VERSION PERIODIC CHECK------------


--------- Test TIFS firmware version ---------

DMSC Firmware Version <version string>
Firmware revision <revision>
DMSC Firmware Version <version string>
Firmware revision <revision>
DMSC Firmware Version <version string>
Firmware revision <revision>
DMSC Firmware Version <version string>
Firmware revision <revision>
DMSC Firmware Version <version string>
Firmware revision <revision>

TIFS firmware version check PASSED!



 ------------READBACK TESTS------------
 Readback tests are ignored: SMS_REG_READBACK_ENABLE is 0.


 ------------PERIODIC READBACK TESTS------------
 Periodic readback tests are ignored: SMS_REG_READBACK_ENABLE is 0.
SMS IP FMA Example: All tests have passed!
\endcode

With `SMS_REG_READBACK_ENABLE` set to `1`, the firewall readback and TIFS
firmware version check output is the same, followed by the SMS register readback
output:

\code
 ------------READBACK TESTS------------

 Get TIFS DMTIMER0 configuration.
 The registers *DMTIMER0* have not been modified(they match the golden reference).

 Get TIFS DMTIMER1 configuration.
 The registers *DMTIMER1* have not been modified(they match the golden reference).

 Get TIFS DMTIMER2 configuration.
 The registers *DMTIMER2* have not been modified(they match the golden reference).

 Get TIFS DMTIMER3 configuration.
 The registers *DMTIMER3* have not been modified(they match the golden reference).

 Get TIFS WDT RTI configuration.
 The registers *TIFS WDT RTI* have not been modified(they match the golden reference).

 Get TIFS RTI MMR configuration.
 The registers *TIFS RTI MMR* have not been modified(they match the golden reference).

 Get TIFS PWR MMR configuration.
 The registers *TIFS PWR MMR* have not been modified(they match the golden reference).
 Register readback is successful.


 ------------PERIODIC READBACK TESTS------------
 The registers *DMTIMER0* have not been modified(they match the golden reference).
 The registers *DMTIMER1* have not been modified(they match the golden reference).
 The registers *DMTIMER2* have not been modified(they match the golden reference).
 The registers *DMTIMER3* have not been modified(they match the golden reference).
 The registers *TIFS WDT RTI* have not been modified(they match the golden reference).
 The registers *TIFS RTI MMR* have not been modified(they match the golden reference).
 The registers *TIFS PWR MMR* have not been modified(they match the golden reference).
 Periodic readback successful.
 The registers *DMTIMER0* have not been modified(they match the golden reference).
 The registers *DMTIMER1* have not been modified(they match the golden reference).
 The registers *DMTIMER2* have not been modified(they match the golden reference).
 The registers *DMTIMER3* have not been modified(they match the golden reference).
 The registers *TIFS WDT RTI* have not been modified(they match the golden reference).
 The registers *TIFS RTI MMR* have not been modified(they match the golden reference).
 The registers *TIFS PWR MMR* have not been modified(they match the golden reference).
 Periodic readback successful.
 The registers *DMTIMER0* have not been modified(they match the golden reference).
 The registers *DMTIMER1* have not been modified(they match the golden reference).
 The registers *DMTIMER2* have not been modified(they match the golden reference).
 The registers *DMTIMER3* have not been modified(they match the golden reference).
 The registers *TIFS WDT RTI* have not been modified(they match the golden reference).
 The registers *TIFS RTI MMR* have not been modified(they match the golden reference).
 The registers *TIFS PWR MMR* have not been modified(they match the golden reference).
 Periodic readback successful.
 The registers *DMTIMER0* have not been modified(they match the golden reference).
 The registers *DMTIMER1* have not been modified(they match the golden reference).
 The registers *DMTIMER2* have not been modified(they match the golden reference).
 The registers *DMTIMER3* have not been modified(they match the golden reference).
 The registers *TIFS WDT RTI* have not been modified(they match the golden reference).
 The registers *TIFS RTI MMR* have not been modified(they match the golden reference).
 The registers *TIFS PWR MMR* have not been modified(they match the golden reference).
 Periodic readback successful.
 The registers *DMTIMER0* have not been modified(they match the golden reference).
 The registers *DMTIMER1* have not been modified(they match the golden reference).
 The registers *DMTIMER2* have not been modified(they match the golden reference).
 The registers *DMTIMER3* have not been modified(they match the golden reference).
 The registers *TIFS WDT RTI* have not been modified(they match the golden reference).
 The registers *TIFS RTI MMR* have not been modified(they match the golden reference).
 The registers *TIFS PWR MMR* have not been modified(they match the golden reference).
 Periodic readback successful.
 Periodic readback tests have passed.
SMS IP FMA Example: All tests have passed!
\endcode

## Limitations and Notes

* The SMS register readback requires a TIFS build that grants read access to the
  SMS registers, and is built only when `SMS_REG_READBACK_ENABLE` is `1`.
* The firewall readback runs on the WKUP R5F (the Device Manager host): the
  firewall control registers read-abort until read access is granted in response
  to `SafetyCheckers_tifsReqFwlOpen()`, and that request is honored from the DM
  host.
* On J722S, TIFS NAKs the firewall **close** request (`0x902D`) while honoring
  the **open** request (`0x902C`); the application therefore treats a failed
  firewall close as expected and non-fatal.
* The TIFS firmware version check uses the Sciclient interface rather than a
  direct register read, so it is unaffected by the firewall configuration.
* All checks rely on the Sciclient / Device Manager messaging path, which is
  initialized as part of `Drivers_open()`.
