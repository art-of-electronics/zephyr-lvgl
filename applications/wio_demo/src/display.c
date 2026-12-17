/**
 * @file display.c
 * @brief Display initialization and control.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/display.h>
#include <zephyr/logging/log.h>

#include <display.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
LOG_MODULE_REGISTER(display, LOG_LEVEL_INF);

#define DISPLAY_NODE    DT_CHOSEN(zephyr_display)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
static const struct device *const display_dev = DEVICE_DT_GET(DISPLAY_NODE);


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/

/*****************************************************************************
                        PUBLIC FUNCTION IMPLEMENTATIONS
*****************************************************************************/
int display_init(void)
{
    struct display_capabilities capabilities = {0};
    int ret = 0;

    if (true != device_is_ready(display_dev)) {
        LOG_ERR("Display device is not ready");
        return -ENODEV;
    }

    display_get_capabilities(display_dev, &capabilities);

    ret = display_blanking_off(display_dev);
    if (0 != ret) {
        LOG_ERR("Display activation failed: %d", ret);
        return ret;
    }

    LOG_INF("Display initialized: %u x %u",
            (unsigned int)capabilities.x_resolution,
            (unsigned int)capabilities.y_resolution);

    return 0;
}
