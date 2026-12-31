cmake_minimum_required(VERSION 3.20.0)

list(APPEND DTS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")

set(DTC_OVERLAY_FILE "${CMAKE_CURRENT_SOURCE_DIR}/stm32h7s78dk.overlay")

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(stm32h7s78_demo)

target_include_directories(app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_sources(app PRIVATE 
    src/main.c
    src/backlight.c
    src/display.c
    src/gui.c
    src/button.c
    src/performance.c
    src/metroid.c
    src/morph_ball.c
    src/ball_physics.c
    assets/metroid.c
    assets/morph_ball_varia.c
    assets/morph_ball_glow.c
)
