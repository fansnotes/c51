# 固件目标：main.c homework.c ds1302.c lcd1602.c delay.c -> main.ihx -> main.hex / main.bin
add_executable(main main.c homework.c ds1302.c lcd1602.c delay.c)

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

# 共享烧录配置（解释器解析与 flash / flash-auto 目标，见仓库根 tools/StcgalFlash.cmake）
include("${CMAKE_CURRENT_SOURCE_DIR}/../../tools/StcgalFlash.cmake")
