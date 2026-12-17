/**
 * @file backlight.h
 * @brief LCD backlight brightness control.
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

/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/
/**
 * @brief Initialize the LCD backlight controller.
 * @return 0 on success, negative errno on failure.
 */
int backlight_init(void);

/**
 * @brief Set the LCD backlight brightness.
 * @param[in] percent Brightness level (0-100%).
 * @return 0 on success, negative errno on failure.
 */
int backlight_set_brightness(uint8_t percent);

/**
 * @brief Get the current LCD backlight brightness.
 * @return Brightness level (0-100%).
 */
uint8_t backlight_get_brightness(void);

#endif // BACKLIGHT_H
