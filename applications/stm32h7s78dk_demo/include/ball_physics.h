/**
 * @file ball_physics.h
 * @brief Morph Ball drop and rolling simulation.
 */
#ifndef BALL_PHYSICS_H
#define BALL_PHYSICS_H

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdbool.h>


/*****************************************************************************
                       PUBLIC DEFINES / MACROS / ENUMS
*****************************************************************************/
typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    float angle;
    float radius;
    float width;
    float height;
    bool grounded;
    bool roll_right;
} ball_physics_t;


/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/
/**
 * @brief Reset the body and start a drop from above the chamber.
 * @param[out] ball Body state.
 * @param[in] width Chamber width in pixels.
 * @param[in] height Chamber height in pixels.
 * @param[in] radius Body radius in pixels.
 * @param[in] spawn_x Initial horizontal center position.
 * @param[in] roll_right Initial rolling direction.
 */
void ball_physics_init(ball_physics_t *ball, float width, float height, float radius,
                       float spawn_x, bool roll_right);

/**
 * @brief Advance the simulation by one timestep.
 * @param[in,out] ball Body state.
 * @param[in] dt Time step in seconds.
 */
void ball_physics_step(ball_physics_t *ball, float dt);

/**
 * @brief Reverse the current or pending rolling direction.
 * @param[in,out] ball Body state.
 */
void ball_physics_reverse(ball_physics_t *ball);

#endif // BALL_PHYSICS_H
