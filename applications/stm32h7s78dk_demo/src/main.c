/**
 * @file main.c
 * @brief STM32H7S78-DK application entry point.
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <lvgl.h>

#include <display.h>

#define GUI_REFRESH_MS  (1U)

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

int main(void)
{
    LOG_INF("STM32H7S78-DK Morph Ball Demo");

    int ret = display_init();

    if (ret < 0) {
        LOG_ERR("Display initialization failed: %d", ret);
        return ret;
    }

    while (true) {
        lv_timer_handler();
        k_sleep(K_MSEC(GUI_REFRESH_MS));
    }

    return 0;
}
