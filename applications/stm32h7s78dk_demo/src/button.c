/**
 * @file button.c
 * @brief USER button handling via the Zephyr input subsystem.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <errno.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>

#include <button.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
LOG_MODULE_REGISTER(button, LOG_LEVEL_INF);

#define BUTTON_NODE         DT_ALIAS(sw0)
#define BUTTON_DEVICE       DEVICE_DT_GET(DT_PARENT(BUTTON_NODE))
#define BUTTON_CODE         DT_PROP(BUTTON_NODE, zephyr_code)
#define BUTTON_MIN_PRESS_MS (80U)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
static atomic_t initialized = ATOMIC_INIT(0);
static atomic_t press_pending = ATOMIC_INIT(0);
static uint32_t last_press_ms;


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
/**
 * @brief Record a debounced press without accessing LVGL from the input thread.
 */
static void input_callback(struct input_event *event, void *user_data)
{
    ARG_UNUSED(user_data);

    if ((1 != atomic_get(&initialized)) || (INPUT_EV_KEY != event->type) ||
        (BUTTON_CODE != event->code) || (1 != event->value)) {
        return;
    }

    uint32_t now_ms = k_uptime_get_32();

    // Reject closely spaced duplicate press events, without delaying a valid press.
    if (BUTTON_MIN_PRESS_MS > (now_ms - last_press_ms)) {
        return;
    }

    last_press_ms = now_ms;
    atomic_set(&press_pending, 1);
}

INPUT_CALLBACK_DEFINE(BUTTON_DEVICE, input_callback, NULL);


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
int button_init(void)
{
    if (true != device_is_ready(BUTTON_DEVICE)) {
        return -ENODEV;
    }

    last_press_ms = k_uptime_get_32() - BUTTON_MIN_PRESS_MS;
    atomic_set(&press_pending, 0);
    atomic_set(&initialized, 1);

    LOG_INF("USER button initialized (gpio-keys)");
    return 0;
}

bool button_pressed(void)
{
    return atomic_cas(&press_pending, 1, 0);
}
