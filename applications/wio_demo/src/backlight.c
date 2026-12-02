/**
 * @file backlight.c
 * @brief LCD backlight control implementation.
 *
 * Implements software PWM using a Zephyr kernel timer.
 */

 /*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

#include <backlight.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
LOG_MODULE_REGISTER(backlight, LOG_LEVEL_INF);

#define BACKLIGHT_MIN_BRIGHTNESS        (0U)
#define BACKLIGHT_MAX_BRIGHTNESS        (100U)
#define BACKLIGHT_DEFAULT_BRIGHTNESS    (100U)

#define BACKLIGHT_PWM_PERIOD_US         (10000U)

/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
static const struct gpio_dt_spec backlight_gpio = \
    GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), backlight_gpios);

static struct k_timer backlight_timer = {0};

static bool initialized = false;
static bool backlight_active = false;
static uint8_t current_brightness = BACKLIGHT_MIN_BRIGHTNESS;

static uint32_t on_time_us = 0U;
static uint32_t off_time_us = 0U;


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
/**
 * @brief Handle software PWM phase transitions.
 * @param timer Backlight PWM timer.
 */
static void backlight_timer_callback(struct k_timer *timer)
{
    uint32_t duration_us = 0U;
    int ret = 0;

    backlight_active = !backlight_active;

    ret = gpio_pin_set_dt(&backlight_gpio, (int)backlight_active);
    if (0 != ret) {
        LOG_ERR("Backlight GPIO error: %d", ret);
        return;
    }

    duration_us = (true == backlight_active) ? (on_time_us) : (off_time_us);

    k_timer_start(timer, K_USEC(duration_us), K_NO_WAIT);
}


/*****************************************************************************
                        PUBLIC FUNCTION IMPLEMENTATIONS
*****************************************************************************/
int backlight_init(void)
{
    int ret = 0;

    if (false == gpio_is_ready_dt(&backlight_gpio)) {
        return -ENODEV;
    }

    ret = gpio_pin_configure_dt(&backlight_gpio, GPIO_OUTPUT_INACTIVE);
    if (0 != ret) {
        return ret;
    }

    k_timer_init(&backlight_timer, backlight_timer_callback, NULL);
    initialized = true;

    return backlight_set_brightness(BACKLIGHT_DEFAULT_BRIGHTNESS);
}

int backlight_set_brightness(uint8_t brightness)
{
    unsigned int key = 0U;
    int ret = 0;

    if (false == initialized) {
        return -ENODEV;
    }

    if (BACKLIGHT_MAX_BRIGHTNESS < brightness) {
        return -EINVAL;
    }

    key = irq_lock();

    k_timer_stop(&backlight_timer);

    on_time_us = (BACKLIGHT_PWM_PERIOD_US * (uint32_t)brightness) / BACKLIGHT_MAX_BRIGHTNESS;
    off_time_us = BACKLIGHT_PWM_PERIOD_US - on_time_us;
    backlight_active = (BACKLIGHT_MIN_BRIGHTNESS != brightness);

    ret = gpio_pin_set_dt(&backlight_gpio, (int)backlight_active);
    if (0 == ret) {
        current_brightness = brightness;
        if ((BACKLIGHT_MIN_BRIGHTNESS < brightness) &&
            (BACKLIGHT_MAX_BRIGHTNESS > brightness)) {
            k_timer_start(&backlight_timer, K_USEC(on_time_us), K_NO_WAIT);
        }
    }

    irq_unlock(key);

    return ret;
}

uint8_t backlight_get_brightness(void)
{
    return current_brightness;
}
