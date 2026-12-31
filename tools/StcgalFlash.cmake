# 共享烧录配置：解析可用的 Python 解释器（含 stcgal / pyserial）并定义 flash 目标。
# 由各工程 src/CMakeLists.txt 通过 include(${CMAKE_CURRENT_SOURCE_DIR}/../tools/StcgalFlash.cmake) 引入。

# Python 解释器解析优先级：
# 1. STCGAL_PYTHON_OVERRIDE 手动指定
# 2. 已激活的虚拟环境 / Conda 环境
# 3. 仓库根 .venv 或工程内 .venv
# 4. 系统 PATH 中的 python3 / python
set(STCGAL_PYTHON_OVERRIDE "" CACHE FILEPATH
    "Manual Python interpreter for stcgal (highest priority)")

function(_stcgal_python_usable py out_var)
    if(NOT py OR NOT EXISTS "${py}")
        set(${out_var} FALSE PARENT_SCOPE)
        return()
    endif()

    execute_process(
        COMMAND "${py}" -c "import stcgal, serial"
        RESULT_VARIABLE _stcgal_py_result
        OUTPUT_QUIET
        ERROR_QUIET
    )

    if(_stcgal_py_result EQUAL 0)
        set(${out_var} TRUE PARENT_SCOPE)
    else()
        set(${out_var} FALSE PARENT_SCOPE)
    endif()
endfunction()

set(_stcgal_py_chosen "")
set(_stcgal_py_source "")

# 1. 手动指定解释器
if(STCGAL_PYTHON_OVERRIDE)
    _stcgal_python_usable("${STCGAL_PYTHON_OVERRIDE}" _stcgal_py_ok)

    if(_stcgal_py_ok)
        set(_stcgal_py_chosen "${STCGAL_PYTHON_OVERRIDE}")
        set(_stcgal_py_source "manual override")
    else()
        message(FATAL_ERROR
            "STCGAL_PYTHON_OVERRIDE is invalid or lacks stcgal/pyserial: "
            "${STCGAL_PYTHON_OVERRIDE}")
    endif()
endif()

# 2. 虚拟环境
if(NOT _stcgal_py_chosen)
    set(_stcgal_venv_candidates "")

    if(DEFINED ENV{VIRTUAL_ENV})
        if(WIN32)
            list(APPEND _stcgal_venv_candidates "$ENV{VIRTUAL_ENV}/Scripts/python.exe")
        else()
            list(APPEND _stcgal_venv_candidates "$ENV{VIRTUAL_ENV}/bin/python")
        endif()
    endif()

    if(DEFINED ENV{CONDA_PREFIX})
        if(WIN32)
            list(APPEND _stcgal_venv_candidates "$ENV{CONDA_PREFIX}/python.exe")
        else()
            list(APPEND _stcgal_venv_candidates "$ENV{CONDA_PREFIX}/bin/python")
        endif()
    endif()

    # 仓库根 .venv（由 scripts/setup.py 创建）与工程内 .venv
    if(WIN32)
        list(APPEND _stcgal_venv_candidates
            "${CMAKE_SOURCE_DIR}/../.venv/Scripts/python.exe"
            "${CMAKE_SOURCE_DIR}/.venv/Scripts/python.exe")
    else()
        list(APPEND _stcgal_venv_candidates
            "${CMAKE_SOURCE_DIR}/../.venv/bin/python"
            "${CMAKE_SOURCE_DIR}/.venv/bin/python")
    endif()

    list(REMOVE_DUPLICATES _stcgal_venv_candidates)

    foreach(_py IN LISTS _stcgal_venv_candidates)
        _stcgal_python_usable("${_py}" _stcgal_py_ok)

        if(_stcgal_py_ok)
            set(_stcgal_py_chosen "${_py}")
            set(_stcgal_py_source "virtual environment")
            break()
        endif()
    endforeach()

    if(NOT _stcgal_py_chosen AND _stcgal_venv_candidates)
        message(STATUS
            "Virtual environment Python found but not usable. "
            "It may not have stcgal/pyserial installed; trying system Python.")
    endif()
endif()

# 3. 系统环境
if(NOT _stcgal_py_chosen)
    unset(_STCGAL_PYTHON_FROM_PATH CACHE)
    find_program(_STCGAL_PYTHON_FROM_PATH NAMES python3 python)

    if(_STCGAL_PYTHON_FROM_PATH)
        _stcgal_python_usable("${_STCGAL_PYTHON_FROM_PATH}" _stcgal_py_ok)

        if(_stcgal_py_ok)
            set(_stcgal_py_chosen "${_STCGAL_PYTHON_FROM_PATH}")
            set(_stcgal_py_source "system environment")
        endif()
    endif()
endif()

# 4. 结果处理
if(NOT _stcgal_py_chosen)
    message(FATAL_ERROR
        "No Python interpreter with 'stcgal' and 'pyserial' found.\n"
        "建议先运行仓库根的一键配置脚本：\n"
        "  python3 scripts/setup.py\n"
        "或手动创建虚拟环境并安装依赖：\n"
        "  pip install stcgal pyserial\n"
        "详情参考 c51_template/README.md 的“虚拟环境”说明。")
endif()

set(STCGAL_PYTHON "${_stcgal_py_chosen}" CACHE FILEPATH
    "Python interpreter that has stcgal and pyserial installed" FORCE)

message(STATUS "Flash Python [${_stcgal_py_source}]: ${STCGAL_PYTHON}")

if(_stcgal_py_source STREQUAL "system environment")
    message(STATUS
        "提示：当前使用系统 Python 进行烧录。建议优先使用虚拟环境，"
        "可运行 python3 scripts/setup.py 配置；详情参考 c51_template/README.md。")
endif()

set(STCGAL_PORT "/dev/ttyUSB0" CACHE STRING "Serial port used for flashing")

# ---------------------------------------------------------------------------
# 两个烧录目标，行为由**目标名**决定，不受配置期开关影响：
#
#   make flash        原生 stcgal，手动冷启动。不带 -a，看到 Waiting for MCU 时
#                     自行给板子断电再上电。适用于所有 STC89 板子，是默认路径。
#   make flash-auto   板级补丁自动断电重启。仅适用于带「一键自动下载电路」的板子
#                     （本仓库参考板：普中 A2 / STC89C52RC）。
#
# 这样切到子项目里 `cmake .. && make && make flash` 永远是通用的手动冷启动，
# 不会因为之前用 scripts/setup.py 配置过就变成自动复位。自动断电重启只在
# 显式使用 flash-auto（scripts/setup.py 烧录时调用）时发生。
#
# 补丁适用范围的依据：
#   reference/普中51单片机开发攻略.pdf  §6.1.4 下载电路：CH340 的 RTS/DTR 驱动
#   MOS 管 Q3 给单片机断电后上电，故「无需冷启动」是这块板子的硬件特性。
#   reference/开发板原理图/STC89C52RC开发板原理图.pdf（CH340G + Q3 电源开关）
# 没有该电路的板子（裸 CH340 模块 + 最小系统）用 flash-auto 也不会生效。
# ---------------------------------------------------------------------------

# 仅作用于 flash-auto：补丁的复位时序
set(STCGAL_RESET_MODE "dtr-falling" CACHE STRING
    "Reset timing for the flash-auto target: dtr-falling, dtr-rising, rts-falling, rts-rising, dtr-rts")
set_property(CACHE STCGAL_RESET_MODE PROPERTY STRINGS
    dtr-falling dtr-rising rts-falling rts-rising dtr-rts)
set(STCGAL_RESET_CMD "" CACHE STRING
    "Optional shell command to power-cycle the board (applies to both flash targets)")

set(_stcgal_patch_modes dtr-falling dtr-rising rts-falling rts-rising dtr-rts)
if(NOT STCGAL_RESET_MODE IN_LIST _stcgal_patch_modes)
    message(FATAL_ERROR
        "Invalid STCGAL_RESET_MODE='${STCGAL_RESET_MODE}'. "
        "Valid values: ${_stcgal_patch_modes}. "
        "注意：手动冷启动请使用 flash 目标，它不接受复位模式。")
endif()

set(_stcgal_hex "${CMAKE_BINARY_DIR}/src/main.hex")
set(_stcgal_common_args -P stc89 -p "${STCGAL_PORT}")

# --- flash：原生 stcgal + 手动冷启动（通用默认） ---------------------------
# 通用包装器只加握手超时与排错提示，不改复位时序
set(_stcgal_manual_args ${_stcgal_common_args})
if(STCGAL_RESET_CMD)
    # stcgal 只在 autoreset 为真时才执行 -r，故外部电源命令需同时给 -a
    list(APPEND _stcgal_manual_args -a -r "${STCGAL_RESET_CMD}")
endif()
list(APPEND _stcgal_manual_args "${_stcgal_hex}")

add_custom_target(flash
    COMMAND "${STCGAL_PYTHON}" -u "${CMAKE_CURRENT_LIST_DIR}/stcgal_run.py"
            ${_stcgal_manual_args}
    DEPENDS main
    JOB_POOL console
    VERBATIM
    COMMENT "Flashing via stcgal (manual power-cycle) on ${STCGAL_PORT}"
)

# --- flash-auto：板级补丁自动断电重启（仅参考板这类带下载电路的板子） -------
set(_stcgal_auto_args --reset-mode "${STCGAL_RESET_MODE}" ${_stcgal_common_args} -a)
if(STCGAL_RESET_CMD)
    list(APPEND _stcgal_auto_args -r "${STCGAL_RESET_CMD}")
endif()
list(APPEND _stcgal_auto_args "${_stcgal_hex}")

add_custom_target(flash-auto
    COMMAND "${STCGAL_PYTHON}" -u "${CMAKE_CURRENT_LIST_DIR}/stcgal_patch.py"
            ${_stcgal_auto_args}
    DEPENDS main
    JOB_POOL console
    VERBATIM
    COMMENT "Flashing via stcgal (auto power-cycle, reset=${STCGAL_RESET_MODE}) on ${STCGAL_PORT}"
)

message(STATUS "Flash targets: 'flash' = manual power-cycle (generic); "
               "'flash-auto' = board patch auto power-cycle (reset=${STCGAL_RESET_MODE})")
message(STATUS "  make flash 时需手动给板子断电再上电；"
               "参考板普中 A2 可用 make flash-auto 或 python3 scripts/setup.py --flash <工程>")
