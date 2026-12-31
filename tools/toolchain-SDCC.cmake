# SDCC toolchain file for STC89C52RC (Intel MCS-51 / 8051)
# 跨平台：从 PATH 自动定位 sdcc；可用 -DSDCC_LOCATION=<dir> 指定工具目录。

# 捕获本文件目录，供后面函数内引用 pack_ihx.cmake（函数执行时 CMAKE_CURRENT_LIST_DIR 会指向 src/）
set(SDCC_TOOLCHAIN_DIR "${CMAKE_CURRENT_LIST_DIR}")

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_VERSION 1)
set(CMAKE_SYSTEM_PROCESSOR 8051)
set(CMAKE_CROSSCOMPILING TRUE)

# 未指定目录时，先从 PATH 找到 sdcc，再由其所在目录定位其余工具
if("${SDCC_LOCATION}" STREQUAL "")
    find_program(SDCC_PROGRAM sdcc)
    if(SDCC_PROGRAM)
        get_filename_component(SDCC_LOCATION "${SDCC_PROGRAM}" DIRECTORY)
    endif()
endif()

if(NOT "${SDCC_LOCATION}" STREQUAL "")
    set(_sdcc_paths PATHS "${SDCC_LOCATION}" NO_DEFAULT_PATH)
else()
    set(_sdcc_paths "")  # 回退到系统默认 PATH 搜索
endif()

# 本仓库要求的最低 SDCC 版本。
# 4.5.0 起才支持 --std-c23，且 <mcs51/stc89.h> 提供 TF0_VECTOR / SI0_VECTOR 等
# 中断向量宏、多文件中断向量表行为才正确。低于此版本会在编译期报难懂的错误，
# 因此在工具链加载阶段就拦下来。
set(SDCC_MIN_VERSION "4.5.0")

find_program(CMAKE_C_COMPILER sdcc ${_sdcc_paths})

if(NOT CMAKE_C_COMPILER)
    message(FATAL_ERROR
        "sdcc not found in PATH. 请安装 SDCC >= ${SDCC_MIN_VERSION} 并加入 PATH，"
        "或用 -DSDCC_LOCATION=<sdcc 的 bin 目录> 指定。\n"
        "一键配置：python3 scripts/setup.py --install-system")
endif()

execute_process(
    COMMAND "${CMAKE_C_COMPILER}" --version
    OUTPUT_VARIABLE _sdcc_version_output
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)
if(_sdcc_version_output MATCHES " ([0-9]+\\.[0-9]+\\.[0-9]+) #")
    set(SDCC_VERSION "${CMAKE_MATCH_1}")
    if(SDCC_VERSION VERSION_LESS SDCC_MIN_VERSION)
        message(FATAL_ERROR
            "SDCC >= ${SDCC_MIN_VERSION} required (found ${SDCC_VERSION} at ${CMAKE_C_COMPILER}).\n"
            "本工程使用 --std-c23 与 <mcs51/stc89.h> 的中断向量宏，旧版本无法编译。\n"
            "Ubuntu 22.04/24.04 的 apt 版本偏低，请从 https://sdcc.sourceforge.net/ 安装新版，"
            "再用 -DSDCC_LOCATION=<新版 bin 目录> 指定。")
    endif()
    message(STATUS "SDCC version: ${SDCC_VERSION} (required >= ${SDCC_MIN_VERSION})")
else()
    # 解析不出版本号时不放行：可能是伪装成 sdcc 的其它程序或损坏的安装
    message(FATAL_ERROR
        "Cannot parse SDCC version from '${CMAKE_C_COMPILER} --version'.\n"
        "Output: ${_sdcc_version_output}\n"
        "需要 SDCC >= ${SDCC_MIN_VERSION}，请确认该路径指向真正的 SDCC 编译器。")
endif()

find_program(CMAKE_ASM_COMPILER sdas8051 ${_sdcc_paths})
find_program(CMAKE_C_COMPILER_LINKER sdcc ${_sdcc_paths})
find_program(CMAKE_ASM_COMPILER_LINKER sdld ${_sdcc_paths})
find_program(CMAKE_OBJCOPY sdobjcopy ${_sdcc_paths})
find_program(CMAKE_PACKIHX packihx ${_sdcc_paths})
find_program(CMAKE_MAKEBIN makebin ${_sdcc_paths})
find_program(CMAKE_SDAR sdar ${_sdcc_paths})

set(CMAKE_AR "${CMAKE_SDAR}" CACHE FILEPATH "The SDCC librarian" FORCE)

# 交叉编译时跳过可执行文件链接检测
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
option(BUILD_SHARED_LIBS "build shared libraries" OFF)

# 头文件与库查找根目录：从 sdcc 可执行文件位置推导（sdcc 在 <prefix>/bin，数据通常在 <prefix>/share/sdcc）
if(CMAKE_C_COMPILER)
    get_filename_component(_sdcc_bin_dir "${CMAKE_C_COMPILER}" DIRECTORY)
    get_filename_component(_sdcc_prefix "${_sdcc_bin_dir}/.." ABSOLUTE)
    set(_sdcc_data "${_sdcc_prefix}/share/sdcc")
    if(EXISTS "${_sdcc_data}")
        set(CMAKE_FIND_ROOT_PATH "${_sdcc_data}")
    endif()
endif()
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

# 将 .ihx 转为 .hex/.bin 并打印固件大小，交给跨平台 CMake 脚本处理
function(ihx_to_hex target)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND}
            -DPACKIHX=${CMAKE_PACKIHX}
            -DMAKEBIN=${CMAKE_MAKEBIN}
            -DIHX=${CMAKE_CURRENT_BINARY_DIR}/${target}.ihx
            -DHEX=${CMAKE_CURRENT_BINARY_DIR}/${target}.hex
            -DBIN=${CMAKE_CURRENT_BINARY_DIR}/${target}.bin
            -P ${SDCC_TOOLCHAIN_DIR}/pack_ihx.cmake
        COMMENT "Converting ${target}.ihx to .hex/.bin")
endfunction()
