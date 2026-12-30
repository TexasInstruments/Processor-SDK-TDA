# Boot App (Stage 2 Bootloader) {#EXAMPLES_DRIVERS_BOOT_APP_OSPI}

[TOC]

# Introduction

\cond SOC_J722S

This is the second stage of the two stage boot flow on J722S.

    ROM -> SBL (sbl_ospi, stage 1) -> boot_app_ospi (stage 2) -> customer applications

 Stage   | Example    | Runs from | Responsibility
 --------|------------|-----------|---------------
 Stage 1 | \ref EXAMPLES_DRIVERS_SBL_OSPI_BOOT_APP "SBL OSPI Boot App" | OCM RAM | Start-up tests that must run before any other core is up (PBIST,LBIST), DDR init, HSM boot, load boot_app into DDR and jump to it
 Stage 2 | boot_app   | DDR       | Remaining safety tests, load and start all other cores from the customer appimage

The stage 1 SBL is limited by the size of the OCM RAM. Moving the booting of the other cores into boot_app
frees up this memory and leaves room for more safety tests, which run from DDR.

boot_app_ospi runs on WKUP R5F. The SDL APIs it uses only run from WKUP R5F. DDR is left initialised by stage 1,
boot_app_ospi does not initialise DDR again. The DM (sciclient server) is initialized as a separate task in the boot_app_ospi appimage and loaded by stage 1 onto WKUP R5F.

The customer appimage read by boot_app_ospi is loaded as follows:

- WKUP R5F entry: skipped, boot_app_ospi is running on it.
- MCU R5F, MAIN R5F, C75SS0/1 and A53SS0/1 entries: loaded and started.

\endcond

# Supported Combinations

\cond SOC_J722S

 Parameter      | Value
 ---------------|-----------
 CPU + OS       | wkup-r5fss0-0 freertos (boot_app_ospi)
 Toolchain      | ti-arm-clang
 Boards         | @VAR_BOARD_NAME_LOWER
 Example folder | examples/drivers/boot/boot_app_ospi

\endcond

# Flash Layout (OSPI)

 Image                       | Flash offset
 ----------------------------|-------------
 sbl_ospi (stage 1, tiimage) | 0x0
 HSM binary (optional)       | 0x80000
 boot_app_ospi (stage 2 appimage) | 0xC0000, read by the SBL (appImageOffset of sbl_ospi)
 Customer multicore appimage | 0x100000, read by boot_app (appImageOffset of boot_app_ospi)

# Steps to Run the Example

- **When using CCS projects to build**, import the CCS project for the required combination
  and build it using the CCS project menu (see \ref CCS_PROJECTS_PAGE).
- **When using makefiles to build**, note the required combination and build using
  make command (see \ref MAKEFILE_BUILD_PAGE)
- Build \ref EXAMPLES_DRIVERS_SBL_OSPI and this example. Building boot_app_ospi copies its appimage to
  `tools/boot/sbl_prebuilt/<board>/`.
- Use the standard `default_sbl_ospi_<security_type>.cfg` (or `default_sbl_ospi_hsm_<security_type>.cfg` to also flash the HSM binary)
  to flash sbl_ospi, boot_app_ospi and the customer appimage. See \ref BASIC_STEPS_TO_FLASH_FILES.

\cond SOC_J722S
# Sample Output

Stage 1 prints:

\code
Starting stage 1 boot
... stage 1 profile log ...
Image loading done, switching to application ...
Stage 1 ended loading stage 2 boot app
\endcode

Stage 2 (boot_app_ospi) prints:

\code
... stage 2 profile log ...
Image loading done, switching to application ...
Starting RTOS/Baremetal applications
\endcode
\endcond

# Adding Safety Tests

Add the tests at the `Safety tests` marker in `main.c`, between `Board_driversOpen()` and the loading of the customer appimage.
Tests that are destructive and need all other cores to be held in reset, or that need a core/instance reset, belong in stage 1.

# See Also

\ref EXAMPLES_DRIVERS_SBL_OSPI
