/**
 * @file backlight.c
 * @brief LCD backlight control using STM32 LPTIM1 PWM.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/pinctrl.h>
#include <zephyr/drivers/reset.h>
#include <zephyr/drivers/clock_control.h>
#include <zephyr/drivers/clock_control/stm32_clock_control.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

#include <stm32_ll_lptim.h>

#include <backlight.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
LOG_MODULE_REGISTER(backlight, LOG_LEVEL_INF);

#define BACKLIGHT_NODE          DT_NODELABEL(lptim1)
#define BACKLIGHT_PWM_HZ        (1000U)
#define BACKLIGHT_MAX_LEVEL     (100U)
#define BACKLIGHT_TIMEOUT_US    (1000U)

#define BACKLIGHT_TIMER         LPTIM1
#define BACKLIGHT_CHANNEL       LL_LPTIM_CHANNEL_CH2
#define BACKLIGHT_PRESCALER     DT_PROP(BACKLIGHT_NODE, st_prescaler)

BUILD_ASSERT(BACKLIGHT_PRESCALER == 8, "Unsupported backlight prescaler");
BUILD_ASSERT(!IS_ENABLED(CONFIG_STM32_LPTIM_TIMER), "LPTIM must not be used as system timer");

PINCTRL_DT_DEFINE(BACKLIGHT_NODE);


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
static const struct gpio_dt_spec backlight_gpio = GPIO_DT_SPEC_GET(BACKLIGHT_NODE, backlight_gpios);
static const struct reset_dt_spec backlight_reset = RESET_DT_SPEC_GET(BACKLIGHT_NODE);
static const struct device *const clock_dev = DEVICE_DT_GET(STM32_CLOCK_CONTROL_NODE);
static const struct stm32_pclken backlight_clocks[] = STM32_DT_CLOCKS(BACKLIGHT_NODE);

static uint32_t period_ticks;
static uint8_t brightness;
static bool initialized;
static bool pwm_active;


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
/**
 * @brief Update the PWM compare register.
 * @param[in] compare Compare register value.
 * @return 0 on success, negative errno on failure.
 */
static int backlight_set_compare(uint32_t compare)
{
    LL_LPTIM_ClearFlag_CMP2OK(BACKLIGHT_TIMER);
    LL_LPTIM_OC_SetCompareCH2(BACKLIGHT_TIMER, compare);

    if (true != WAIT_FOR(LL_LPTIM_IsActiveFlag_CMP2OK(BACKLIGHT_TIMER), BACKLIGHT_TIMEOUT_US, k_busy_wait(1))) {
        return -ETIMEDOUT;
    }

    return 0;
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
int backlight_init(void)
{
    uint32_t clock_rate;
    int ret;

    if (true == initialized) {
        return 0;
    }

    if ((true != gpio_is_ready_dt(&backlight_gpio)) ||
        (true != device_is_ready(clock_dev)) ||
        (true != device_is_ready(backlight_reset.dev))) {
        return -ENODEV;
    }

    // Keep the backlight disabled during initialization.
    ret = gpio_pin_configure_dt(&backlight_gpio, GPIO_OUTPUT_INACTIVE);
    if (0 > ret) {
        return ret;
    }

    ret = clock_control_on(clock_dev, (clock_control_subsys_t)&backlight_clocks[0]);
    if (0 > ret) {
        return ret;
    }

    ret = clock_control_configure(clock_dev, (clock_control_subsys_t)&backlight_clocks[1], NULL);
    if (0 > ret) {
        return ret;
    }

    ret = clock_control_get_rate(clock_dev, (clock_control_subsys_t)&backlight_clocks[0], &clock_rate);
    if (0 > ret) {
        return ret;
    }

    period_ticks = DIV_ROUND_CLOSEST(clock_rate, BACKLIGHT_PRESCALER * BACKLIGHT_PWM_HZ);

    if ((BACKLIGHT_MAX_LEVEL > period_ticks) || (65536U < period_ticks)) {
        return -ERANGE;
    }

    ret = reset_line_toggle_dt(&backlight_reset);
    if (0 > ret) {
        return ret;
    }

    // Configure LPTIM while disabled.
    LL_LPTIM_SetClockSource(BACKLIGHT_TIMER, LL_LPTIM_CLK_SOURCE_INTERNAL);
    LL_LPTIM_SetPrescaler(BACKLIGHT_TIMER, LL_LPTIM_PRESCALER_DIV8);
    LL_LPTIM_SetCounterMode(BACKLIGHT_TIMER, LL_LPTIM_COUNTER_MODE_INTERNAL);
    LL_LPTIM_SetWaveform(BACKLIGHT_TIMER, LL_LPTIM_OUTPUT_WAVEFORM_PWM);
    LL_LPTIM_SetUpdateMode(BACKLIGHT_TIMER, LL_LPTIM_UPDATE_MODE_ENDOFPERIOD);

    LL_LPTIM_TrigSw(BACKLIGHT_TIMER);
    LL_LPTIM_CC_SetChannelMode(BACKLIGHT_TIMER, BACKLIGHT_CHANNEL, LL_LPTIM_CCMODE_OUTPUT_PWM);
    LL_LPTIM_OC_SetPolarity(BACKLIGHT_TIMER, BACKLIGHT_CHANNEL, LL_LPTIM_OUTPUT_POLARITY_INVERSE);

    // Enable timer before accessing ARR and CCR2.
    LL_LPTIM_Enable(BACKLIGHT_TIMER);
    k_busy_wait(2);

    LL_LPTIM_ClearFlag_ARROK(BACKLIGHT_TIMER);
    LL_LPTIM_SetAutoReload(BACKLIGHT_TIMER, period_ticks - 1U);

    if (true != WAIT_FOR(LL_LPTIM_IsActiveFlag_ARROK(BACKLIGHT_TIMER), BACKLIGHT_TIMEOUT_US, k_busy_wait(1))) {
        LL_LPTIM_Disable(BACKLIGHT_TIMER);
        return -ETIMEDOUT;
    }

    ret = backlight_set_compare(0U);
    if (0 > ret) {
        LL_LPTIM_Disable(BACKLIGHT_TIMER);
        return ret;
    }

    LL_LPTIM_CC_EnableChannel(BACKLIGHT_TIMER, BACKLIGHT_CHANNEL);
    LL_LPTIM_StartCounter(BACKLIGHT_TIMER, LL_LPTIM_OPERATING_MODE_CONTINUOUS);

    brightness = 0U;
    pwm_active = false;
    initialized = true;

    LOG_INF("LPTIM clock: %u Hz", clock_rate);
    LOG_INF("PWM prescaler: %u", BACKLIGHT_PRESCALER);
    LOG_INF("PWM frequency: %u Hz", BACKLIGHT_PWM_HZ);
    LOG_INF("PWM period: %u ticks", period_ticks);
    LOG_INF("Backlight initialized");

    return 0;
}

int backlight_set_brightness(uint8_t percent)
{
    uint32_t pulse;
    int ret;

    if (true != initialized) {
        return -ENODEV;
    }

    if (BACKLIGHT_MAX_LEVEL < percent) {
        return -EINVAL;
    }

    // Handle exact 0% and 100% using a static GPIO level.
    if ((0U == percent) || (BACKLIGHT_MAX_LEVEL == percent)) {
        ret = gpio_pin_configure_dt(&backlight_gpio,
                                    (percent == 0U) ? (GPIO_OUTPUT_INACTIVE) : (GPIO_OUTPUT_ACTIVE));
        if (0 > ret) {
            return ret;
        }
        pwm_active = false;
    } else {
        pulse = (period_ticks * percent) / BACKLIGHT_MAX_LEVEL;

        ret = backlight_set_compare(pulse - 1U);
        if (0 > ret) {
            // Prevent further writes after synchronization failure.
            initialized = false;
            gpio_pin_configure_dt(&backlight_gpio, GPIO_OUTPUT_INACTIVE);
            return ret;
        }

        if (true != pwm_active) {
            // Allow the preloaded compare value to become active.
            k_sleep(K_MSEC(2));

            ret = pinctrl_apply_state(PINCTRL_DT_DEV_CONFIG_GET(BACKLIGHT_NODE), PINCTRL_STATE_DEFAULT);
            if (0 > ret) {
                return ret;
            }

            pwm_active = true;
        }
    }

    brightness = percent;

    return 0;
}

uint8_t backlight_get_brightness(void)
{
    return brightness;
}
