/**
 * @file display.c
 * @brief Display and backlight initialization.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/logging/log.h>

#include <lvgl.h>

#include <backlight.h>
#include <display.h>
#include <gui.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
LOG_MODULE_REGISTER(display, LOG_LEVEL_INF);

#define DEFAULT_BRIGHTNESS  (50U)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
static const struct device *const display_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/

/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
int display_init(void)
{
    struct display_capabilities capabilities;
    int ret;

    if (true != device_is_ready(display_dev)) {
        LOG_ERR("Display device not ready");
        return -ENODEV;
    }

    if (NULL == lv_display_get_default()) {
        LOG_ERR("LVGL display not initialized");
        return -ENODEV;
    }

    display_get_capabilities(display_dev, &capabilities);
    lv_color_format_t color_format = lv_display_get_color_format(lv_display_get_default());

    LOG_INF("Resolution: %u x %u", capabilities.x_resolution, capabilities.y_resolution);
    LOG_INF("Display pixel format: 0x%02X", (unsigned int)capabilities.current_pixel_format);
    LOG_INF("LVGL color format: 0x%02X", (unsigned int)color_format);
    LOG_INF("LVGL color depth: %u bpp", (unsigned int)lv_color_format_get_bpp(color_format));

    ret = backlight_init();
    if (0 > ret) {
        return ret;
    }

    gui_init();

    lv_refr_now(lv_display_get_default());

    ret = display_blanking_off(display_dev);
    if ((0 > ret) && (-ENOSYS != ret)) {
        return ret;
    }

    ret = backlight_set_brightness(DEFAULT_BRIGHTNESS);
    if (0 > ret) {
        return ret;
    }

    LOG_INF("Display initialized");

    return 0;
}
