/**
 * @file metroid.h
 * @brief Metroid flight and breathing animation.
 */
#ifndef METROID_H
#define METROID_H

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdbool.h>
#include <lvgl.h>


/*****************************************************************************
                       PUBLIC DEFINES / MACROS / ENUMS
*****************************************************************************/

/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/
/**
 * @brief Create the Metroid image.
 * @param[in] parent Containment chamber.
 */
void metroid_init(lv_obj_t *parent);

/**
 * @brief Activate or hide the Metroid.
 * @param[in] active Animation active.
 */
void metroid_set_active(bool active);

/**
 * @brief Advance flight simulation.
 * @param[in] elapsed_ms Elapsed time in milliseconds.
 */
void metroid_update(uint32_t elapsed_ms);

#endif // METROID_H
