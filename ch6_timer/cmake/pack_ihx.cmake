# 跨平台将 SDCC 的 .ihx 转为 .hex/.bin 并打印固件大小。
# 由 toolchain-SDCC.cmake 的 ihx_to_hex() 通过 -P 调用，
# 期望传入：PACKIHX、MAKEBIN、IHX、HEX、BIN

if(NOT PACKIHX OR NOT MAKEBIN OR NOT IHX OR NOT HEX OR NOT BIN)
    message(FATAL_ERROR "pack_ihx.cmake requires -DPACKIHX= -DMAKEBIN= -DIHX= -DHEX= -DBIN=")
endif()

execute_process(COMMAND "${PACKIHX}" "${IHX}" OUTPUT_VARIABLE _hex_content RESULT_VARIABLE _r1)
if(NOT _r1 EQUAL 0)
    message(FATAL_ERROR "packihx failed: ${_r1}")
endif()
file(WRITE "${HEX}" "${_hex_content}")

execute_process(COMMAND "${MAKEBIN}" -p "${HEX}" "${BIN}" RESULT_VARIABLE _r2)
if(NOT _r2 EQUAL 0)
    message(FATAL_ERROR "makebin failed: ${_r2}")
endif()

file(SIZE "${BIN}" _size)
message(STATUS "Firmware bytes size: ${_size}")
