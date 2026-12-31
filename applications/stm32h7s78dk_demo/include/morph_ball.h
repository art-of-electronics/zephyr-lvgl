/**
 * @file morph_ball.h
 * @brief Morph Ball animation.
 */
#ifndef MORPH_BALL_H
#define MORPH_BALL_H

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
 * @brief Create the Morph Ball image.
 * @param[in] parent Containment chamber.
 */
void morph_ball_init(lv_obj_t *parent);

/**
 * @brief Activate or hide the Morph Ball.
 * @param[in] active Animation active.
 */
void morph_ball_set_active(bool active);

/**
 * @brief Advance the Morph Ball simulation.
 * @param[in] elapsed_ms Elapsed time in milliseconds.
 */
void morph_ball_update(uint32_t elapsed_ms);

#endif // MORPH_BALL_H
