/**
 * @file ball_physics.c
 * @brief Initial gravity-driven drop followed by wall-to-wall rolling.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <ball_physics.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
#define GRAVITY      (780.0f)
#define ROLL_SPEED   (240.0f)
#define TWO_PI       (6.28318530718f)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/

/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
static float clamp(float x, float lo, float hi)
{
    return (x < lo) ? (lo) : ((x > hi) ? (hi) : (x));
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
void ball_physics_init(ball_physics_t *ball, float width, float height, float radius,
                       float spawn_x, bool roll_right)
{
    *ball = (ball_physics_t) {
        .x = clamp(spawn_x, radius, width - radius),
        .y = -radius,
        .radius = radius,
        .width = width,
        .height = height,
        .roll_right = roll_right,
    };
}

void ball_physics_step(ball_physics_t *ball, float dt)
{
    const float r = ball->radius;
    const float floor_y = ball->height - r;

    if (true != ball->grounded) {
        ball->vy += GRAVITY * dt;
        ball->y += ball->vy * dt;

        if (floor_y <= ball->y) {
            ball->y = floor_y;
            ball->vy = 0.0f;
            ball->vx = (true == ball->roll_right) ? (ROLL_SPEED) : (-ROLL_SPEED);
            ball->grounded = true;
        }

        return;
    }

    // Roll at constant speed; preserve overshoot when reflecting at a wall.
    const float previous_x = ball->x;
    const float right = ball->width - r;
    ball->x += ball->vx * dt;

    if (r >= ball->x) {
        ball->x = 2.0f * r - ball->x;
        ball->vx = ROLL_SPEED;
        ball->roll_right = true;
    } else if (right <= ball->x) {
        ball->x = 2.0f * right - ball->x;
        ball->vx = -ROLL_SPEED;
        ball->roll_right = false;
    }

    ball->y = floor_y;
    // Signed displacement gives the net angular change even during reflection.
    ball->angle += (ball->x - previous_x) / r;
    while (TWO_PI <= ball->angle) {
        ball->angle -= TWO_PI;
    }
    while (0.0f > ball->angle) {
        ball->angle += TWO_PI;
    }
}

void ball_physics_reverse(ball_physics_t *ball)
{
    ball->roll_right = !ball->roll_right;
    if (true == ball->grounded) {
        ball->vx = -ball->vx;
    }
}
