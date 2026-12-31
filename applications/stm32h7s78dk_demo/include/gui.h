/**
 * @file gui.h
 * @brief Application graphical user interface.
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
 */
void gui_init(void);

/**
 * @brief Toggle the active animation mode.
 */
void gui_toggle_mode(void);

#endif // GUI_H
