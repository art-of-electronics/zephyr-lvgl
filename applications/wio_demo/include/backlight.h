/**
 * @file backlight.h
 * @brief LCD backlight control.
 *
 * Provides software PWM-based brightness control
 * for the LCD backlight.
 */

#ifndef BACKLIGHT_H
#define BACKLIGHT_H


/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdint.h>


/*****************************************************************************
                       PUBLIC DEFINES / MACROS / ENUMS
*****************************************************************************/
#define BRIGHTNESS_STEP (25U)
#define BRIGHTNESS_MIN  (0U)
#define BRIGHTNESS_MAX  (100U)


/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/
/**
 * @brief Initialize the LCD backlight.
 * @return 0 on success, negative errno on failure.
 */
int backlight_init(void);

/**
 * @brief Set the LCD backlight brightness.
 * @param brightness Brightness in the range of 0 to 100 percent.
 * @return 0 on success, negative errno on failure.
 */
int backlight_set_brightness(uint8_t brightness);

/**
 * @brief Get the current LCD backlight brightness.
 * @return Brightness in percent.
 */
uint8_t backlight_get_brightness(void);

#endif // BACKLIGHT_H
