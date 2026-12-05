/**
 * @file morph_ball.h
 * @brief Morph Ball animation and movement control.
 *
 * Provides graphical representation, movement simulation,
 * collision handling and interactive control of the Morph Ball.
 */

#ifndef MORPH_BALL_H
#define MORPH_BALL_H


/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <lvgl.h>


/*****************************************************************************
                       PUBLIC DEFINES / MACROS / ENUMS
*****************************************************************************/
/**
 * @brief Morph Ball operating modes.
 */
typedef enum {
    MORPH_BALL_MODE_AUTO = 0,
    MORPH_BALL_MODE_JOYSTICK,
    MORPH_BALL_MODE_GRAVITY,
    MORPH_BALL_MODE_SPRING_BALL,
    MORPH_BALL_MODE_COUNT
} morph_ball_mode_t;


/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/
/**
 * @brief Initialize the Morph Ball.
 * @param[in] parent Parent LVGL object defining the movement area.
 * @return 0 on success, negative errno on failure.
 */
int morph_ball_init(lv_obj_t *const parent);

/**
 * @brief Set the Morph Ball operating mode.
 * @param[in] mode Requested operating mode.
 * @return 0 on success, negative errno on failure.
 */
int morph_ball_mode_set(morph_ball_mode_t mode);

/**
 * @brief Get the current Morph Ball operating mode.
 * @return Current operating mode.
 */
morph_ball_mode_t morph_ball_mode_get(void);

/**
 * @brief Set the normalized movement direction.
 * @param[in] x Horizontal movement input.
 * @param[in] y Vertical movement input.
 * 
 * @note Input values are limited to the range from -1.0 to 1.0.
 *       A positive value represents movement to the right
 *       or toward the bottom of the display.
 */
void morph_ball_direction_set(float x, float y);

/**
 * @brief Reset the Morph Ball position.
 */
void morph_ball_reset(void);

/**
 * @brief Trigger a Spring Ball jump.
 * @return 0 on success, negative errno on failure.
 */
int morph_ball_jump(void);

/**
 * @brief Check whether the Morph Ball is grounded.
 * @return true if the Morph Ball is grounded, false otherwise.
 */
bool morph_ball_is_grounded(void);

#endif // MORPH_BALL_H
