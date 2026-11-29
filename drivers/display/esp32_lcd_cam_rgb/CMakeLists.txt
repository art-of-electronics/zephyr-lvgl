cmake_minimum_required(VERSION 3.20.0)

zephyr_library()

zephyr_library_sources(
    display_esp32_lcd_cam_rgb.c
    rgb_scanout.c
    rgb_bounce_state.c
    rgb_frame_manager.c
    rgb_dirty.c
    rgb_rotation.c
    rgb_copy.c
)

zephyr_library_sources_ifdef(CONFIG_ESP32_LCD_RGB_COPY_PIE rgb_pie_copy.S)
