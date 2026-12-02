// #include <errno.h>
#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>

#include <usb_bootloader.h>
#include <backlight.h>
#include <peripherals.h>
#include <display.h>
#include <gui.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

#define BACKLIGHT_DEFAULT_PERCENT   (65U)
#define FEEDBACK_DURATION_MS    (50U)
#define FEEDBACK_FREQUENCY_HZ   (4500U)

#define GUI_PROCESS_PERIOD_MS       (5U)

static void feedback_stop_handler(struct k_work *work);

static bool button_previous_states[PERIPHERALS_BUTTON_COUNT] = {false};

K_WORK_DELAYABLE_DEFINE(feedback_work, feedback_stop_handler);


/**
 * @brief Stop audible and visual button feedback.
 * @param[in] work Work item associated with the feedback timeout.
 */
static void feedback_stop_handler(struct k_work *work)
{
    ARG_UNUSED(work);

    (void)peripherals_buzzer_stop();
    (void)peripherals_led_set(false);
}

/**
 * @brief Trigger audible and visual button feedback.
 */
static void feedback_start(void)
{
    (void)peripherals_buzzer_start(FEEDBACK_FREQUENCY_HZ);
    (void)peripherals_led_set(true);

    (void)k_work_reschedule(&feedback_work, K_MSEC(FEEDBACK_DURATION_MS));
}

/**
 * @brief Process button and joystick state changes.
 */
static void buttons_process(void)
{
    bool pressed = false;

    for (uint32_t i = 0U; i < PERIPHERALS_BUTTON_COUNT; i++) {
        pressed = peripherals_button_is_pressed((peripherals_button_t)i);

        if ((true == pressed) && (false == button_previous_states[i])) {
            feedback_start();
        }

        button_previous_states[i] = pressed;
    }
}

int main (void) {
    int ret = 0;

    ret = usb_bootloader_init();
    if (0 != ret) {
        return ret;
    }

    ret = backlight_init();
    if (0 != ret) {
        LOG_ERR("Backlight init failed: %d", ret);
        return ret;
    }

    ret = backlight_set_brightness(BACKLIGHT_DEFAULT_PERCENT);
    if (0 != ret) {
        LOG_ERR("Backlight control failed: %d", ret);
    }

    ret = peripherals_init();
    if (0 != ret) {
        LOG_ERR("Peripherals initialization failed: %d", ret);
        return ret;
    }

    ret = peripherals_buzzer_start(1000U);
    if (0 != ret) {
        LOG_ERR("Buzzer start failed: %d", ret);
    }

    k_msleep(200U);

    ret = peripherals_buzzer_start(2000U);
    if (0 != ret) {
        LOG_ERR("Buzzer frequency change failed: %d", ret);
    }

    k_msleep(200U);

    ret = peripherals_buzzer_stop();
    if (0 != ret) {
        LOG_ERR("Buzzer stop failed: %d", ret);
    }

    ret = display_init();
    if (0 != ret) {
        return ret;
    }

    ret = gui_init();
    if (0 != ret) {
        return ret;
    }

    while (true) {
        buttons_process();
        gui_process();

        k_msleep(GUI_PROCESS_PERIOD_MS);
    }
}
