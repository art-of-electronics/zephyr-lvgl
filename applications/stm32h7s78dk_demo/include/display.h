/**
 * @file display.h
 * @brief Display initialization and LVGL user interface setup.
 */

#ifndef DISPLAY_H
#define DISPLAY_H


/*****************************************************************************
                                    INCLUDES
*****************************************************************************/

/*****************************************************************************
                       PUBLIC DEFINES / MACROS / ENUMS
*****************************************************************************/

/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/
/**
 * @brief Initialize the application display.
 * @return 0 on success, negative errno on failure.
 */
int display_init(void);

#endif // DISPLAY_H