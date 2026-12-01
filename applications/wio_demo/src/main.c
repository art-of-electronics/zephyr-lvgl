// #include <errno.h>
#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>

#include <usb_bootloader.h>
#include <backlight.h>
#include <peripherals.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

#define BACKLIGHT_DEFAULT_PERCENT   (65U)

// Temporary defines
#define TEST_DELAY_MS               (2000U)
#define PERIPHERALS_TEST_PERIOD_MS  (20U)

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
/*
    while (true) {

        ret = peripherals_led_set(peripherals_button_is_pressed(PERIPHERALS_BUTTON_1));
        if (0 != ret) {
            LOG_ERR("LED control failed: %d", ret);
        }

        k_msleep(PERIPHERALS_TEST_PERIOD_MS);
    }
*/
/*
    peripherals_acceleration_t acceleration = {0};

    while (true) {
        ret = peripherals_acceleration_get(&acceleration);
        if (0 == ret) {
            LOG_INF("Acceleration: X=%.3f Y=%.3f Z=%.3f m/s^2",
                    (double)acceleration.x,
                    (double)acceleration.y,
                    (double)acceleration.z);
        } else {
            LOG_ERR("Acceleration read failed: %d", ret);
        }

        k_msleep(200U);
    }
*/
    uint16_t microphone_sample = 0U;
    uint16_t light_sample = 0U;

    while (true) {
        ret = peripherals_microphone_get(&microphone_sample);
        if (0 != ret) {
            LOG_ERR("Microphone read failed: %d", ret);
        }

        ret = peripherals_light_get(&light_sample);
        if (0 != ret) {
            LOG_ERR("Light sensor read failed: %d", ret);
        }

        LOG_INF("Microphone: %u | Light: %u",
                (unsigned int)microphone_sample,
                (unsigned int)light_sample);

        k_msleep(100U);
    }
}
