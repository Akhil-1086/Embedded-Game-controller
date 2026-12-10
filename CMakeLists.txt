cmake_minimum_required(VERSION 3.13)

if (NOT DEFINED ENV{PICO_SDK_PATH})
    message(FATAL_ERROR "Set PICO_SDK_PATH to your local Raspberry Pi Pico SDK checkout.")
endif()
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(treasure_quest C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

set(TQ_FLASH_SIZE_BYTES "2097152" CACHE STRING "Physical flash capacity in bytes; final 4 KiB sector stores score")
set(TQ_DISPLAY_DRIVER "src/hardware/display_ili9341.c" CACHE STRING "Display driver source implementing include/display.h")
if(TQ_FLASH_SIZE_BYTES LESS 4096)
    message(FATAL_ERROR "TQ_FLASH_SIZE_BYTES must be greater than the 4 KiB high-score reservation.")
endif()
add_executable(treasure_quest
    src/main.c
    src/hardware/buttons.c
    src/hardware/buzzer.c
    src/graphics/framebuffer.c
    src/graphics/text.c
    src/graphics/sprite.c
    src/game/game.c
    src/game/levels.c
    src/game/snake.c
    src/game/bounce.c
    src/system/performance.c
    src/system/storage.c
    src/system/multicore.c
    src/system/power_manager.c

)
target_sources(treasure_quest PRIVATE ${TQ_DISPLAY_DRIVER})
target_include_directories(treasure_quest PRIVATE include)
target_compile_definitions(treasure_quest PRIVATE SCORE_FLASH_BYTES=${TQ_FLASH_SIZE_BYTES})
target_link_options(treasure_quest PRIVATE "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/treasure_quest.map")
target_link_libraries(treasure_quest
    pico_stdlib
    hardware_spi
    hardware_pwm
    hardware_dma
    hardware_clocks
    pico_multicore
    pico_flash
    pico_bootrom
    pico_low_power
)
pico_enable_stdio_usb(treasure_quest 1)
pico_enable_stdio_uart(treasure_quest 0)
pico_add_extra_outputs(treasure_quest)
