# SBL OSPI Boot App (Stage 1 Bootloader) {#EXAMPLES_DRIVERS_SBL_OSPI_BOOT_APP}

[TOC]

# Introduction

This is the first stage bootloader (stage 1) of the two stage boot flow on J722S.

    ROM -> sbl_ospi_boot_app (stage 1) -> boot_app_ospi (stage 2) -> customer applications

The stage 1 SBL runs from OCM RAM and is limited by its size. It runs the start-up safety tests that must complete
before other cores are up, initialises DDR, boots the HSM, and loads boot_app into DDR. It then jumps to boot_app,
which boots all other cores from the customer appimage. Moving the booting of the other cores into boot_app frees
OCM RAM and leaves room for more safety tests, which run from DDR.

 Stage   | Example                                        | Runs from | Responsibility
 --------|------------------------------------------------|-----------|---------------
 Stage 1 | sbl_ospi_boot_app (this example)               | OCM RAM   | PBIST, LBIST, DDR init, HSM boot, load boot_app into DDR and jump to it
 Stage 2 | \ref EXAMPLES_DRIVERS_BOOT_APP_OSPI "boot_app"      | DDR       | Remaining safety tests, load and start all other cores from the customer appimage

# Supported Combinations

 Parameter      | Value
 ---------------|-----------
 CPU + OS       | wkup-r5fss0-0 nortos
 Toolchain      | ti-arm-clang
 Boards         | j722s-evm
 Example folder | examples/drivers/boot/sbl_ospi_boot_app

# Flash Layout (OSPI)

 Image                       | Flash offset
 ----------------------------|-------------
 sbl_ospi_boot_app (stage 1) | 0x0, ROM loads from here
 HSM binary (optional)       | 0x80000
 boot_app (stage 2 appimage) | 0xC0000, read by stage 1 (appImageOffset of sbl_ospi_boot_app)
 Customer multicore appimage | 0x100000, read by boot_app (appImageOffset of boot_app)

# Steps to Run the Example

- **When using CCS projects to build**, import the CCS project for the required combination
  and build it using the CCS project menu (see \ref CCS_PROJECTS_PAGE).
- **When using makefiles to build**, note the required combination and build using
  make command (see \ref MAKEFILE_BUILD_PAGE)
- Build \ref EXAMPLES_DRIVERS_BOOT_APP_OSPI and this example. Building boot_app copies its appimage to
  `tools/boot/sbl_prebuilt/j722s-evm/`.
- Build a customer multicore appimage to boot (for example hello_world for `main-r5fss0-0_freertos`).
- To flash, use the prebuilt configuration file below. It flashes sbl_ospi_boot_app, boot_app and the customer appimage.
  Use the file that matches your security type. See \ref BASIC_STEPS_TO_FLASH_FILES.

        ${SDK_INSTALL_PATH}/tools/boot/sbl_prebuilt/j722s-evm/default_sbl_ospi_boot_app_hs_fs.cfg

- To also flash the HSM binary, use the dedicated configuration file default_sbl_ospi_hsm_<security_type> and
  make sure the HSM binary is present at offset 0x80000.
- Boot the EVM in OSPI NOR boot mode.

Since this is a bootloader, the example runs on every boot from flash. It is not loaded with CCS.

# Sample Output

After flashing and booting the EVM, the UART console shows:

\code
Starting stage 1 boot
... stage 1 profile log ...
Image loading done, switching to application ...
Stage 1 ended loading stage 2 boot app
\endcode

Stage 2 (boot_app) then runs and boots the customer applications. The complete log is not shown.

# See Also

- \ref EXAMPLES_DRIVERS_BOOT_APP_OSPI
- \ref DRIVERS_BOOTLOADER_PAGE
