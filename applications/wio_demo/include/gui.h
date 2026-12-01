/**
 * @file gui.h
 * @brief Application graphical user interface.
 *
 * Provides initialization and periodic processing
 * of the LVGL-based user interface.
 */

#ifndef GUI_H
#define GUI_H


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
 * @brief Initialize the graphical user interface.
 * @return 0 on success, negative errno on failure.
 */
int gui_init(void);

/**
 * @brief Process pending GUI operations.
 */
void gui_process(void);

#endif // GUI_H
