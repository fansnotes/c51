# 固件目标：main.c + homework.c + delay.c -> main.ihx -> main.hex / main.bin
add_executable(main main.c homework.c delay.c)

target_include_directories(main PRIVATE "${CMAKE_SOURCE_DIR}/include")

target_compile_options(main PRIVATE
    $<IF:$<COMPILE_LANGUAGE:C>,-mmcs51 --model-small --std-c23 --debug --no-xinit-opt --opt-code-size,>
    $<IF:$<COMPILE_LANGUAGE:ASM>,-plosgff,>
)

target_link_options(main PRIVATE
    -mmcs51 --debug
)

# 生成 build/src/main.hex 与 main.bin
ihx_to_hex(main)

# 一键烧录：通过工程自带的 DTR 时序补丁脚本调用 stcgal，规避裸 stcgal 的时序 bug
# Python 解释器解析优先级：
# 1. STCGAL_PYTHON_OVERRIDE 手动指定
# 2. 当前激活的虚拟环境 / Conda 环境 / 项目内 .venv
# 3. 系统 PATH 中的 python3 / python
# 4. 最终使用系统环境时输出提示，全部不可用时报错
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

    if(WIN32)
        list(APPEND _stcgal_venv_candidates "${CMAKE_SOURCE_DIR}/.venv/Scripts/python.exe")
    else()
        list(APPEND _stcgal_venv_candidates "${CMAKE_SOURCE_DIR}/.venv/bin/python")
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
        "建议优先创建并激活虚拟环境，然后安装依赖：\n"
        "  pip install stcgal pyserial\n"
        "详情参考 c51_template/README.md 的“虚拟环境”说明。")
endif()

set(STCGAL_PYTHON "${_stcgal_py_chosen}" CACHE FILEPATH
    "Python interpreter that has stcgal and pyserial installed" FORCE)

message(STATUS "Flash Python [${_stcgal_py_source}]: ${STCGAL_PYTHON}")

if(_stcgal_py_source STREQUAL "system environment")
    message(STATUS
        "提示：当前使用系统 Python 进行烧录。建议优先使用虚拟环境，"
        "并在其中安装 stcgal/pyserial；详情参考 c51_template/README.md 的“虚拟环境”说明。")
endif()

set(STCGAL_PORT "/dev/ttyUSB0" CACHE STRING "Serial port used for flashing")
set(STCGAL_PATCH "${CMAKE_SOURCE_DIR}/tools/stcgal_patch.py")
add_custom_target(flash
    COMMAND "${STCGAL_PYTHON}" -u "${STCGAL_PATCH}" -P stc89 -p "${STCGAL_PORT}" -a "${CMAKE_BINARY_DIR}/src/main.hex"
    DEPENDS main
    JOB_POOL console
    COMMENT "Flashing via stcgal with DTR-falling-edge patch on ${STCGAL_PORT}"
)
