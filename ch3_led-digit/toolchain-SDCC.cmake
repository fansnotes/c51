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

find_program(CMAKE_C_COMPILER sdcc ${_sdcc_paths})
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
            -P ${CMAKE_SOURCE_DIR}/cmake/pack_ihx.cmake
        COMMENT "Converting ${target}.ihx to .hex/.bin")
endfunction()
