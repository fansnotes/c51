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
# STCGAL_PYTHON / STCGAL_PORT 为缓存变量，可用 cmake -DSTCGAL_PYTHON=... -DSTCGAL_PORT=... 覆盖
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND AND "${STCGAL_PYTHON}" STREQUAL "")
    set(STCGAL_PYTHON "${Python3_EXECUTABLE}" CACHE FILEPATH
        "Python interpreter that has stcgal and pyserial installed" FORCE)
else()
    set(STCGAL_PYTHON "" CACHE FILEPATH
        "Python interpreter that has stcgal and pyserial installed")
endif()
if("${STCGAL_PYTHON}" STREQUAL "")
    message(FATAL_ERROR "Python3 interpreter not found. Please configure with -DSTCGAL_PYTHON=<path-to-python>")
endif()
set(STCGAL_PORT "/dev/ttyUSB0" CACHE STRING "Serial port used for flashing")
set(STCGAL_PATCH "${CMAKE_SOURCE_DIR}/tools/stcgal_patch.py")
add_custom_target(flash
    COMMAND ${STCGAL_PYTHON} -u ${STCGAL_PATCH} -P stc89 -p ${STCGAL_PORT} -a ${CMAKE_BINARY_DIR}/src/main.hex
    DEPENDS main
    JOB_POOL console
    COMMENT "Flashing via stcgal with DTR-falling-edge patch on ${STCGAL_PORT}"
)
