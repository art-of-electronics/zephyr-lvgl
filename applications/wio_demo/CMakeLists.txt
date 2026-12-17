cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(wio_demo)

target_include_directories(app PRIVATE include)

target_sources(app PRIVATE
    src/main.c
    src/usb_bootloader.c
    src/backlight.c
    src/peripherals.c
    src/microphone.c
    src/display.c
    src/gui.c
    src/morph_ball.c
    src/performance.c
    assets/metroid.c
    assets/morph_ball_fusion.c
    assets/morph_ball_gravity.c
    assets/morph_ball_varia.c
)
