/**
 * @file main.c
 * @brief STM32H7S78-DK application entry point.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <lvgl.h>

#include <button.h>
#include <display.h>
#include <gui.h>
#include <performance.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
#define GUI_REFRESH_MS  (1U)

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/

/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/

/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
int main(void)
{
    LOG_INF("STM32H7S78-DK Morph Ball Demo");

    int ret = display_init();

    if (0 > ret) {
        LOG_ERR("Display initialization failed: %d", ret);
        return ret;
    }

    ret = button_init();
    if (0 > ret) {
        LOG_ERR("USER button initialization failed: %d", ret);
    }

    while (true) {
        if (true == button_pressed()) {
            gui_toggle_mode();
        }

        uint32_t start_cycles = k_cycle_get_32();
        lv_timer_handler();
        performance_record_lvgl_handler(k_cycle_get_32() - start_cycles);
        performance_report();
        k_sleep(K_MSEC(GUI_REFRESH_MS));
    }

    return 0;
}
