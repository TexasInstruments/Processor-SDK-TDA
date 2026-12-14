let path = require('path');

let device = "j722s";
const files_freertos_main_r5 = {
    common: [
        "dss_display.c",
        "dss_display_pattern.c",
        "main.c",
    ],
};

const files_freertos_c75 = {
    common: [
        "dru_load.c",
        "main.c",
    ],
};

const files_freertos_wkup_r5 = {
    common: [
        "sciclient_get_version.c",
        "main.c",
    ],
};

/* Sciserver (Device Manager) runs on wkup-r5fss0-0, the source is shared with
 * the sciclient_get_version example. */
const filedirs_freertos_wkup_r5 = {
    common: [
        "..",       /* core_os_combo base */
        "../../..", /* Example base */
        "$(MCU_PLUS_SDK_PATH)/examples/drivers/sciclient/sciclient_get_version"
    ],
};

const libdirs_freertos_wkup_r5f = {
    common: [
        "${MCU_PLUS_SDK_PATH}/source/kernel/freertos/lib",
        "${MCU_PLUS_SDK_PATH}/source/drivers/lib",
        "${MCU_PLUS_SDK_PATH}/source/board/lib",
        "${MCU_PLUS_SDK_PATH}/source/drivers/device_manager/sciserver/lib",
        "${MCU_PLUS_SDK_PATH}/source/drivers/device_manager/rm_pm_hal/lib",
        "${MCU_PLUS_SDK_PATH}/source/drivers/device_manager/sciclient_direct/lib",
        "${MCU_PLUS_SDK_PATH}/source/drivers/device_manager/self_reset/lib",
    ],
};

const libs_freertos_wkup_r5f = {
    common: [
        "freertos.j722s.r5f.ti-arm-clang.${ConfigName}.lib",
        "drivers.j722s.wkup-r5f.ti-arm-clang.${ConfigName}.lib",
        "board.j722s.r5f.ti-arm-clang.${ConfigName}.lib",
        "sciserver.j722s.wkup-r5f.ti-arm-clang.${ConfigName}.lib",
        "sciclient_direct.j722s.wkup-r5f.ti-arm-clang.${ConfigName}.lib",
        "rm_pm_hal.j722s.wkup-r5f.ti-arm-clang.${ConfigName}.lib",
        "self_reset.j722s.wkup-r5f.ti-arm-clang.${ConfigName}.lib",
    ],
};

const defines_wkup_r5 = {
    common: [
        "ENABLE_SCICLIENT_DIRECT",
    ],
};

const templates_freertos_wkup_r5f =
[
    {
        input: ".project/templates/j722s/common/linker_wkup-r5f.cmd.xdt",
        output: "linker.cmd",
        options: {
            heapSize: 0x10000,
            stackSize: 0x8000,
            irqStackSize: 0x1000,
            svcStackSize: 0x0100,
            fiqStackSize: 0x0100,
            abortStackSize: 0x0100,
            undefinedStackSize: 0x0100,
            dmStubstacksize: 0x0400,
        },
    },
    {
        input: ".project/templates/j722s/freertos/main_freertos_wkup.c.xdt",
        output: "../main.c",
        options: {
            entryFunction: "sciclient_get_version_main",
        },
    }
];

const files_nortos_main_r5 = {
    common: [
        "dss_display_test_v1.c",
        "dss_display_pattern.c",
        "main.c",
    ],
};

/* Relative to where the makefile will be generated
 * Typically at <example_folder>/<BOARD>/<core_os_combo>/<compiler>
 */
const filedirs_freertos_main_r5 = {
    common: [
        "..",       /* core_os_combo base */
        "../../..", /* Example base */
        "$(MCU_PLUS_SDK_PATH)/examples/drivers/dss/dss_test_pattern"
    ],
};

const filedirs_freertos_c75 = {
    common: [
        "..",       /* core_os_combo base */
        "../../..", /* Example base */
    ],
};

const filedirs_nortos_main_r5 = {
    common: [
        "..",       /* core_os_combo base */
        "../../..", /* Example base */
        "$(MCU_PLUS_SDK_PATH)/examples/drivers/dss/dss_test_pattern"
    ],
};

const libdirs_nortos_main_r5f = {
    common: [
        "${MCU_PLUS_SDK_PATH}/source/kernel/nortos/lib",
        "${MCU_PLUS_SDK_PATH}/source/drivers/lib",
        "${MCU_PLUS_SDK_PATH}/source/board/lib",
    ],
};

const libdirs_freertos_main_r5f = {
    common: [
        "${MCU_PLUS_SDK_PATH}/source/kernel/freertos/lib",
        "${MCU_PLUS_SDK_PATH}/source/drivers/lib",
        "${MCU_PLUS_SDK_PATH}/source/board/lib",
    ],
};

const includes_freertos_r5f = {
    common: [
        "${MCU_PLUS_SDK_PATH}/source/kernel/freertos/FreeRTOS-Kernel/include",
        "${MCU_PLUS_SDK_PATH}/source/kernel/freertos/portable/TI_ARM_CLANG/ARM_CR5F",
        "${MCU_PLUS_SDK_PATH}/source/kernel/freertos/config/j722s/r5f",
    ],
};

const libs_nortos_main_r5f = {
    common: [
        "nortos.j722s.r5f.ti-arm-clang.${ConfigName}.lib",
        "drivers.j722s.main-r5f.ti-arm-clang.${ConfigName}.lib",
        "board.j722s.r5f.ti-arm-clang.${ConfigName}.lib",
    ],
};

const libs_freertos_main_r5f = {
    common: [
        "freertos.j722s.r5f.ti-arm-clang.${ConfigName}.lib",
        "drivers.j722s.main-r5f.ti-arm-clang.${ConfigName}.lib",
        "board.j722s.r5f.ti-arm-clang.${ConfigName}.lib",
    ],
};

const lnkfiles = {
    common: [
        "linker.cmd",
    ]
};

const syscfgfile = "../example.syscfg"

const readmeDoxygenPageTag = "IP_FMA_DSS_UNDERFLOW_LEADING_TO_SYNCLOST_PAGE";

const templates_freertos_main_r5f =
[
    {
        input: ".project/templates/j722s/common/linker_main-r5f.cmd.xdt",
        output: "linker.cmd",
        options: {
            heapSize: 0x10000,
            stackSize: 0x8000,
            irqStackSize: 0x1000,
            svcStackSize: 0x1000,
            fiqStackSize: 0x0100,
            abortStackSize: 0x0100,
            undefinedStackSize: 0x0100,
            dmStubstacksize: 0x0400,
            dssFrameBuf: "true"
        },
    },
    {
        input: ".project/templates/j722s/freertos/main_freertos.c.xdt",
        output: "../main.c",
        options: {
            entryFunction: "dss_display_main",
        },
    }

];

const templates_nortos_main_r5f =
[
    {
        input: ".project/templates/j722s/common/linker_main-r5f_nortos.cmd.xdt",
        output: "linker.cmd",
        options: {
            heapSize: 0x10000,
            stackSize: 0x8000,
            irqStackSize: 0x1000,
            svcStackSize: 0x1000,
            fiqStackSize: 0x0100,
            abortStackSize: 0x0100,
            undefinedStackSize: 0x0100,
            dmStubstacksize: 0x0400,
            dssFrameBuf: "true"
        },
    },
    {
        input: ".project/templates/j722s/nortos/main_nortos.c.xdt",
        output: "../main.c",
        options: {
            entryFunction: "dss_display_main",
        },
    }
];

const libdirs_freertos_c75 = {
    common: [
        "${MCU_PLUS_SDK_PATH}/source/kernel/freertos/lib",
        "${MCU_PLUS_SDK_PATH}/source/drivers/lib",
        "${MCU_PLUS_SDK_PATH}/source/board/lib",
    ],
};

const includes_freertos_c75 = {
    common: [
        "${MCU_PLUS_SDK_PATH}/source/kernel/freertos/FreeRTOS-Kernel/include",
        "${MCU_PLUS_SDK_PATH}/source/kernel/freertos/portable/TI_CGT/DSP_C75X",
        "${MCU_PLUS_SDK_PATH}/source/kernel/freertos/config/j722s/c75x",
    ],
};

const libs_freertos_c75ss0 = {
    common: [
        "freertos.j722s.c75x.ti-c7000.${ConfigName}.lib",
        "drivers.j722s.c75ss0-0.ti-c7000.${ConfigName}.lib",
    ],
};

const libs_freertos_c75ss1 = {
    common: [
        "freertos.j722s.c75x.ti-c7000.${ConfigName}.lib",
        "drivers.j722s.c75ss1-0.ti-c7000.${ConfigName}.lib",
    ],
};

const templates_freertos_c75 =
[
    {
        input: ".project/templates/j722s/common/linker_c75ss.cmd.xdt",
        output: "linker.cmd",
    },
    {
        input: ".project/templates/j722s/freertos/main_freertos.c.xdt",
        output: "../main.c",
        options: {
            entryFunction: "dru_load_main",
            stackSize: 64*1024,
        },
    }
];

const buildOptionCombos = [
    { device: device, cpu: "wkup-r5fss0-0", cgt: "ti-arm-clang", board: "j722s-evm", os: "freertos", isPartOfSystemProject: true},
    { device: device, cpu: "main-r5fss0-0", cgt: "ti-arm-clang", board: "j722s-evm", os: "freertos", isPartOfSystemProject: true},
    { device: device, cpu: "c75ss0-0",      cgt: "ti-c7000",     board: "j722s-evm", os: "freertos", isPartOfSystemProject: true},
    { device: device, cpu: "c75ss1-0",      cgt: "ti-c7000",     board: "j722s-evm", os: "freertos", isPartOfSystemProject: true},
];

/* System project: builds all the cores below and packs them into a single
 * multicore appimage (j722s-evm/system_freertos), so that one image loaded by
 * the SBL starts every core at the same time. This is needed because the DRU
 * load on the C7x cores must be running while the display test runs on the
 * main R5F; a standalone dss_app image would not generate any DDR traffic and
 * would not report SYNCLOST.
 *
 *   wkup-r5fss0-0 : sciserver (sources shared with sciclient_get_version)
 *   main-r5fss0-0 : dss_app, the display test (dss_display.c)
 *   c75ss0-0      : DRU load generator (dru_load.c)
 *   c75ss1-0      : DRU load generator (dru_load.c)
 *
 * The generated system_freertos/makefile is not edited by hand, it is
 * regenerated by "make gen-buildfiles".
 */
const systemProjects =[
    {
        name: "ip_fma_dss_underflow_leading_to_synclost",
        tag: "freertos",
        skipProjectSpec: false,
        readmeDoxygenPageTag: readmeDoxygenPageTag,
        board: "j722s-evm",
        projects: [
            { device: device, cpu: "wkup-r5fss0-0", cgt: "ti-arm-clang", board: "j722s-evm", os: "freertos"},
            { device: device, cpu: "main-r5fss0-0", cgt: "ti-arm-clang", board: "j722s-evm", os: "freertos"},
            { device: device, cpu: "c75ss0-0",      cgt: "ti-c7000",     board: "j722s-evm", os: "freertos"},
            { device: device, cpu: "c75ss1-0",      cgt: "ti-c7000",     board: "j722s-evm", os: "freertos"},
        ],
    },
];

function getComponentProperty() {
    let property = {};

    property.dirPath = path.resolve(__dirname, "..");
    property.type = "executable";
    property.name = "ip_fma_dss_underflow_leading_to_synclost";
    property.isInternal = false;
    property.isLinuxFwGen = true;
    property.buildOptionCombos = buildOptionCombos;

    return property;
}

function getComponentBuildProperty(buildOption) {
    let build_property = {};

    build_property.lnkfiles = lnkfiles;
    build_property.syscfgfile = syscfgfile;
    build_property.readmeDoxygenPageTag = readmeDoxygenPageTag;

    if(buildOption.cpu.match(/wkup-r5f*/)) {
        build_property.files = files_freertos_wkup_r5;
        build_property.filedirs = filedirs_freertos_wkup_r5;
        build_property.includes = includes_freertos_r5f;
        build_property.libdirs = libdirs_freertos_wkup_r5f;
        build_property.libs = libs_freertos_wkup_r5f;
        build_property.templates = templates_freertos_wkup_r5f;
        build_property.defines = defines_wkup_r5;
    }
    else if(buildOption.cpu.match(/main-r5f*/)) {
        if(buildOption.os.match(/freertos*/) )
        {
            build_property.files = files_freertos_main_r5;
            build_property.filedirs = filedirs_freertos_main_r5;
            build_property.includes = includes_freertos_r5f;
            build_property.libdirs = libdirs_freertos_main_r5f;
            build_property.libs = libs_freertos_main_r5f;
            build_property.templates = templates_freertos_main_r5f;
        }
        else
        {
            build_property.files = files_nortos_main_r5;
            build_property.filedirs = filedirs_nortos_main_r5;
            build_property.libdirs = libdirs_nortos_main_r5f;
            build_property.libs = libs_nortos_main_r5f;
            build_property.templates = templates_nortos_main_r5f;
        }
    }
    else if(buildOption.cpu.match(/c75ss*/)) {
        build_property.files = files_freertos_c75;
        build_property.filedirs = filedirs_freertos_c75;
        build_property.includes = includes_freertos_c75;
        build_property.libdirs = libdirs_freertos_c75;
        build_property.templates = templates_freertos_c75;
        build_property.libs = buildOption.cpu.match(/c75ss0-0/) ? libs_freertos_c75ss0 : libs_freertos_c75ss1;
    }
    return build_property;
}

function getSystemProjects(device)
{
    return systemProjects;
}

module.exports = {
    getComponentProperty,
    getComponentBuildProperty,
    getSystemProjects,
};