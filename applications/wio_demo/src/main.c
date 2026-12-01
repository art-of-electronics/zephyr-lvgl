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

#define GUI_PROCESS_PERIOD_MS       (5U)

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

    ret = display_init();
    if (0 != ret) {
        return ret;
    }

    ret = gui_init();
    if (0 != ret) {
        return ret;
    }

    while (true) {
        gui_process();

        k_msleep(GUI_PROCESS_PERIOD_MS);
    }
}
