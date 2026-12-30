#!/bin/bash
#
#  Copyright (C) 2026 Texas Instruments Incorporated - http://www.ti.com/
#
#  Redistribution and use in source and binary forms, with or without
#  modification, are permitted provided that the following conditions
#  are met:
#
#    Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
#
#    Redistributions in binary form must reproduce the above copyright
#    notice, this list of conditions and the following disclaimer in the
#    documentation and/or other materials provided with the
#    distribution.
#
#    Neither the name of Texas Instruments Incorporated nor the names of
#    its contributors may be used to endorse or promote products derived
#    from this software without specific prior written permission.
#
#  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
#  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
#  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
#  A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
#  OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
#  SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
#  LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
#  DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
#  THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
#  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
#  OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

WORKAREA="${WORKAREA:-/mnt/workarea/tda54}"
TOOLS="${PSDK_TOOLS_PATH:-$HOME/ti}"
fail=0

check_glob() {
    if compgen -G "$1" >/dev/null; then
        echo "ok:      $1"
    else
        echo "MISSING: $1"
        fail=1
    fi
}

check_path() {
    if [ -e "$1" ]; then
        echo "ok:      $1"
    else
        echo "MISSING: $1"
        fail=1
    fi
}

# Toolchains and SDK tools under PSDK_TOOLS_PATH (home volume)
check_glob "${TOOLS}/ti-cgt-armllvm_*"
check_glob "${TOOLS}/ti-cgt-c7000_*"
check_glob "${TOOLS}/gcc-arm-*-aarch64-none-elf"
check_glob "${TOOLS}/gcc-arm-*-arm-none-linux-gnueabihf"
# SysConfig is not needed for tda54 (its build number is intentionally empty,
# so the setup download 404s). Other SoCs populate SYSCONFIG_BUILD and need it.
if [ "${SOC}" != "tda54" ]; then
    check_glob "${TOOLS}/sysconfig_*"
fi
# RISC-V compiler and rustc are only installed by setup_psdk_rtos.sh for tda54
if [ "${SOC}" = "tda54" ]; then
    check_glob "${TOOLS}/xpack-riscv-none-elf-gcc-*"
    check_glob "${TOOLS}/cargo_*/bin/rustc"
fi

# Linux target filesystem and toolchain in the workarea
check_path "${WORKAREA}/targetfs"
check_path "${WORKAREA}/bootfs"
check_path "${WORKAREA}/toolchain/sysroots"

# Component versions written by the setup script
check_glob "${WORKAREA}/.component_versions_*_env"

# Container-side packages and vhwa_c_models symlink
if ! dpkg -s libc6:i386 >/dev/null 2>&1; then
    echo "MISSING: apt package libc6:i386"
    fail=1
else
    echo "ok:      apt package libc6:i386"
fi
check_path /usr/lib/x86_64-linux-gnu/libApicalSIM.so.1

if [ "${fail}" -ne 0 ]; then
    echo "check_setup: FAILED - re-run 'make docker_build' after fixing the cause" >&2
    exit 1
fi
echo "check_setup: all expected dependencies present"
