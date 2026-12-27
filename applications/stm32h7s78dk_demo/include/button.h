/**
 * @file button.h
 * @brief Debounced USER button handling.
 */
#ifndef BUTTON_H
#define BUTTON_H

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdbool.h>


/*****************************************************************************
                       PUBLIC DEFINES / MACROS / ENUMS
*****************************************************************************/

/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/
/**
 * @brief Initialize the USER button.
 * @return 0 on success, negative errno on failure.
 */
int button_init(void);

/**
 * @brief Poll the button for a debounced press.
 * @return true once per press.
 */
bool button_pressed(void);

#endif // BUTTON_H
