/**
 * @file morph_ball.c
 * @brief Morph Ball animation and movement simulation.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <math.h>

#include <lvgl.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <morph_ball.h>
#include <theme.h>
#include <performance.h>

#include <morph_ball_assets.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
LOG_MODULE_REGISTER(morph_ball, LOG_LEVEL_INF);

#define BALL_SIZE                   (48)
#define BALL_CORE_SIZE              (18)
#define BALL_BORDER_WIDTH           (3)

#define TIMER_PERIOD_MS             (16U)
#define MAX_DELTA_TIME_MS           (100U)
#define MILLISECONDS_PER_SECOND     (1000.0f)

#define AUTO_SPEED_X                (100.0f)
#define AUTO_SPEED_Y                (75.0f)

#define JOYSTICK_SPEED              (150.0f)

#define DIRECTION_MIN               (-1.0f)
#define DIRECTION_MAX               (1.0f)

#define AUTO_RESTITUTION            (1.0f)
#define JOYSTICK_RESTITUTION        (0.0f)

#define GRAVITY_ACCELERATION        (600.0f)
#define GRAVITY_MAX_SPEED           (220.0f)
#define GRAVITY_FRICTION            (1.5f)
#define GRAVITY_RESTITUTION         (0.65f)
#define GRAVITY_STOP_SPEED          (3.0f)

#define SPRING_GRAVITY              (800.0f)
#define SPRING_JUMP_SPEED           (320.0f)
#define SPRING_HORIZONTAL_SPEED     (150.0f)
#define SPRING_MAX_FALL_SPEED       (400.0f)
#define SPRING_RESTITUTION          (0.0f)
#define SPRING_GROUND_TOLERANCE     (0.5f)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
#define BALL_RADIUS             ((float)BALL_SIZE / 2.0f)

#define ROTATION_FULL           (3600.0f)
#define ROTATION_RAD_TO_DEG10   (572.957795f)
#define ROTATION_PER_PIXEL      (ROTATION_RAD_TO_DEG10 / BALL_RADIUS)

#define METROID_PULSE_PERIOD_MS (1200U)
#define METROID_PULSE_AMPLITUDE (13.0f)
#define METROID_SCALE_DEFAULT   (256U)

#define TWO_PI                  (6.283185307f)

typedef struct {
    float x;
    float y;

    float velocity_x;
    float velocity_y;

    float direction_x;
    float direction_y;

    float rotation;
    uint32_t pulse_elapsed_ms;

    morph_ball_mode_t mode;
} morph_ball_state_t;

static morph_ball_state_t state = {
    .mode = MORPH_BALL_MODE_AUTO,
};

static lv_obj_t *movement_area = NULL;
static lv_obj_t *ball = NULL;
static lv_timer_t *movement_timer = NULL;

static uint32_t previous_tick = 0U;


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
static float value_clamp(float value, float minimum, float maximum)
{
    if (minimum > value) {
        return minimum;
    }

    if (maximum < value) {
        return maximum;
    }

    return value;
}

static void ball_rotation_update(float delta_x, float delta_y)
{
    float distance = 0.0f;

    if (MORPH_BALL_MODE_AUTO == state.mode) {
        return;
    }

    if (MORPH_BALL_MODE_SPRING_BALL == state.mode) {
        distance = delta_x;
    } else {
        distance = sqrtf(delta_x * delta_x + delta_y * delta_y);

        if ((0.0f > delta_x) ||
            ((0.0f == delta_x) && (0.0f > delta_y))) {
            distance = -distance;
        }
    }

    if (0.0f == distance) {
        return;
    }

    state.rotation += distance * ROTATION_PER_PIXEL;
    while (ROTATION_FULL <= state.rotation) {
        state.rotation -= ROTATION_FULL;
    }
    while (0.0f > state.rotation) {
        state.rotation += ROTATION_FULL;
    }

    lv_image_set_rotation(ball, (int32_t)state.rotation);
}

static void ball_create(void)
{
    ball = lv_image_create(movement_area);

    lv_obj_remove_style_all(ball);
    lv_obj_set_scrollable(ball, false);

    lv_image_set_src(ball, &metroid);

    lv_image_set_pivot(ball, BALL_SIZE / 2, BALL_SIZE / 2);
    lv_image_set_antialias(ball, true);
}

static void metroid_pulse_update(uint32_t elapsed_ms)
{
    float phase = 0.0f;
    float pulse = 0.0f;

    uint32_t scale = METROID_SCALE_DEFAULT;

    if (MORPH_BALL_MODE_AUTO != state.mode) {
        return;
    }

    state.pulse_elapsed_ms += elapsed_ms;
    if (METROID_PULSE_PERIOD_MS <= state.pulse_elapsed_ms) {
        state.pulse_elapsed_ms %= METROID_PULSE_PERIOD_MS;
    }

    phase = TWO_PI * (float)state.pulse_elapsed_ms /
            (float)METROID_PULSE_PERIOD_MS;
    pulse = sinf(phase) * METROID_PULSE_AMPLITUDE;
    scale = (uint32_t)roundf((float)METROID_SCALE_DEFAULT + pulse);
    if (scale != lv_image_get_scale(ball)) {
        lv_image_set_scale(ball, scale);
    }
}

static void ball_appearance_update(void)
{
    const lv_image_dsc_t *image = &metroid;

    if (NULL == ball) {
        return;
    }

    switch (state.mode) {
    case MORPH_BALL_MODE_AUTO:
        image = &metroid;
        break;
    case MORPH_BALL_MODE_JOYSTICK:
        image = &morph_ball_fusion;
        break;
    case MORPH_BALL_MODE_GRAVITY:
        image = &morph_ball_gravity;
        break;
    case MORPH_BALL_MODE_SPRING_BALL:
        image = &morph_ball_varia;
        break;
    default:
        break;
    }

    lv_image_set_src(ball, image);

    state.rotation = 0.0f;
    lv_image_set_rotation(ball, 0);

    lv_image_set_rotation(ball, 0);
    lv_image_set_scale(ball, METROID_SCALE_DEFAULT);
}

static void ball_position_update(void)
{
    lv_obj_set_pos(ball, (int32_t)state.x, (int32_t)state.y);
}

static void velocity_limit(float maximum_speed)
{
    float magnitude_squared = 0.0f;
    float scale = 0.0f;

    magnitude_squared = (state.velocity_x * state.velocity_x) +
                        (state.velocity_y * state.velocity_y);

    if ((maximum_speed * maximum_speed) < magnitude_squared) {
        scale = maximum_speed / sqrtf(magnitude_squared);
        state.velocity_x *= scale;
        state.velocity_y *= scale;
    }
}

static void gravity_velocity_update(float delta_time)
{
    float acceleration_x = 0.0f;
    float acceleration_y = 0.0f;
    float damping = 0.0f;

    acceleration_x = state.direction_x * GRAVITY_ACCELERATION;
    acceleration_y = state.direction_y * GRAVITY_ACCELERATION;

    // Integrate acceleration
    state.velocity_x += acceleration_x * delta_time;
    state.velocity_y += acceleration_y * delta_time;

    // Apply velocity damping
    damping = 1.0f / (1.0f + (GRAVITY_FRICTION * delta_time));
    state.velocity_x *= damping;
    state.velocity_y *= damping;

    velocity_limit(GRAVITY_MAX_SPEED);

    // Eliminate residual movement in the neutral position
    if ((0.0f == state.direction_x) && 
        (GRAVITY_STOP_SPEED > fabsf(state.velocity_x))) {
        state.velocity_x = 0.0f;
    }

    if ((0.0f == state.direction_y) && 
        (GRAVITY_STOP_SPEED > fabsf(state.velocity_y))) {
        state.velocity_y = 0.0f;
    }
}

static float ground_position_get(void)
{
    float position = 0.0f;

    position = (float)(lv_obj_get_content_height(movement_area) - BALL_SIZE);
    if (0.0f > position) {
        position = 0.0f;
    }

    return position;
}

static void spring_velocity_update(float delta_time)
{
    state.velocity_x = state.direction_x * SPRING_HORIZONTAL_SPEED;

    if (true == morph_ball_is_grounded()) {
        state.velocity_y = 0.0f;
    } else {
        state.velocity_y += SPRING_GRAVITY * delta_time;
        if (SPRING_MAX_FALL_SPEED < state.velocity_y) {
            state.velocity_y = SPRING_MAX_FALL_SPEED;
        }
    }
}

static void velocity_update(float delta_time)
{
    float magnitude_squared = 0.0f;
    float magnitude = 0.0f;

    switch (state.mode) {
    case MORPH_BALL_MODE_AUTO:
        break;
    case MORPH_BALL_MODE_JOYSTICK:
        magnitude_squared = (state.direction_x * state.direction_x) +
                            (state.direction_y * state.direction_y);

        state.velocity_x = state.direction_x;
        state.velocity_y = state.direction_y;

        // Prevent increased speed during diagonal movement
        if (1.0f < magnitude_squared) {
            magnitude = sqrtf(magnitude_squared);
            state.velocity_x /= magnitude;
            state.velocity_y /= magnitude;
        }
        state.velocity_x *= JOYSTICK_SPEED;
        state.velocity_y *= JOYSTICK_SPEED;
        break;
    case MORPH_BALL_MODE_GRAVITY:
        gravity_velocity_update(delta_time);
        break;
    case MORPH_BALL_MODE_SPRING_BALL:
        spring_velocity_update(delta_time);
        break;
    default:
        state.velocity_x = 0.0f;
        state.velocity_y = 0.0f;
        break;
    }
}

static void physics_update(float delta_time)
{
    state.x += state.velocity_x * delta_time;
    state.y += state.velocity_y * delta_time;
}

static void collision_process(void)
{
    float maximum_x = (float)(lv_obj_get_content_width(movement_area) - BALL_SIZE);
    float maximum_y = (float)(lv_obj_get_content_height(movement_area) - BALL_SIZE);
    float restitution = 0.0f;

    switch (state.mode) {
    case MORPH_BALL_MODE_AUTO:
        restitution = AUTO_RESTITUTION;
        break;
    case MORPH_BALL_MODE_GRAVITY:
        restitution = GRAVITY_RESTITUTION;
        break;
    case MORPH_BALL_MODE_SPRING_BALL:
        restitution = SPRING_RESTITUTION;
        break;
    case MORPH_BALL_MODE_JOYSTICK:
    default:
        restitution = JOYSTICK_RESTITUTION;
        break;
    }

    if (0.0f > maximum_x) {
        maximum_x = 0.0f;
    }

    if (0.0f > maximum_y) {
        maximum_y = 0.0f;
    }

    // Horizontal boundaries
    if (0.0f >= state.x) {
        state.x = 0.0f;

        if (0.0f > state.velocity_x) {
            state.velocity_x = -state.velocity_x * restitution;
        }
    } else if (maximum_x <= state.x) {
        state.x = maximum_x;

        if (0.0f < state.velocity_x) {
            state.velocity_x = -state.velocity_x * restitution;
        }
    }

    // Vertical boundaries
    if (0.0f >= state.y) {
        state.y = 0.0f;

        if (0.0f > state.velocity_y) {
            state.velocity_y = -state.velocity_y * restitution;
        }
    } else if (maximum_y <= state.y) {
        state.y = maximum_y;

        if (0.0f < state.velocity_y) {
            state.velocity_y = -state.velocity_y * restitution;
        }
    }
}

static void movement_timer_handler(lv_timer_t *timer)
{
    uint32_t current_tick = lv_tick_get();
    uint32_t elapsed_ms = current_tick - previous_tick;

    float delta_time = 0.0f;
    float previous_x = state.x;
    float previous_y = state.y;

    ARG_UNUSED(timer);

    previous_tick = current_tick;

    // Prevent excessive movement after long rendering delays
    if (MAX_DELTA_TIME_MS < elapsed_ms) {
        elapsed_ms = MAX_DELTA_TIME_MS;
    }
    delta_time = (float)elapsed_ms / MILLISECONDS_PER_SECOND;

    velocity_update(delta_time);
    physics_update(delta_time);
    collision_process();
    ball_position_update();
    if (MORPH_BALL_MODE_AUTO == state.mode) {
        metroid_pulse_update(elapsed_ms);
    } else {
        ball_rotation_update((state.x - previous_x), (state.y - previous_y));
    }

    performance_animation_update();
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
int morph_ball_init(lv_obj_t *const parent)
{
    if (NULL == parent) {
        return -EINVAL;
    }

    if (NULL != movement_timer) {
        return -EALREADY;
    }

    movement_area = parent;
    lv_obj_update_layout(movement_area);

    ball_create();

    if (NULL == ball) {
        return -ENOMEM;
    }

    state.mode = MORPH_BALL_MODE_AUTO;
    state.velocity_x = AUTO_SPEED_X;
    state.velocity_y = AUTO_SPEED_Y;

    morph_ball_reset();

    previous_tick = lv_tick_get();
    movement_timer = lv_timer_create(movement_timer_handler, TIMER_PERIOD_MS, NULL);
    if (NULL == movement_timer) {
        lv_obj_delete(ball);
        ball = NULL;
        movement_area = NULL;
        return -ENOMEM;
    }

    LOG_INF("Morph Ball engine initialized");
    return 0;
}

int morph_ball_mode_set(morph_ball_mode_t mode)
{
    if (NULL == movement_timer) {
        return -ENODEV;
    }

    if (MORPH_BALL_MODE_COUNT <= (uint32_t)mode) {
        return -EINVAL;
    }

    if (state.mode == mode) {
        return 0;
    }

    state.mode = mode;
    state.direction_x = 0.0f;
    state.direction_y = 0.0f;

    if (MORPH_BALL_MODE_AUTO == mode) {
        state.velocity_x = AUTO_SPEED_X;
        state.velocity_y = AUTO_SPEED_Y;
    } else {
        state.velocity_x = 0.0f;
        state.velocity_y = 0.0f;
    }

    ball_appearance_update();

    LOG_INF("Morph Ball mode changed: %u", (unsigned int)mode);
    return 0;
}

morph_ball_mode_t morph_ball_mode_get(void)
{
    return state.mode;
}

void morph_ball_direction_set(float x, float y)
{
    state.direction_x = value_clamp(x, DIRECTION_MIN, DIRECTION_MAX);
    state.direction_y = value_clamp(y, DIRECTION_MIN, DIRECTION_MAX);
}

void morph_ball_reset(void)
{
    if ((NULL == movement_area) || (NULL == ball)) {
        return;
    }

    lv_obj_update_layout(movement_area);

    state.x = (float)(lv_obj_get_content_width(movement_area) - BALL_SIZE) / 2.0f;
    state.y = (float)(lv_obj_get_content_height(movement_area) - BALL_SIZE) / 2.0f;

    state.rotation = 0.0f;
    lv_image_set_rotation(ball, 0);

    collision_process();
    ball_position_update();
}

bool morph_ball_is_grounded(void)
{
    float ground_position = 0.0f;

    if (NULL == movement_area) {
        return false;
    }

    if (MORPH_BALL_MODE_SPRING_BALL != state.mode) {
        return false;
    }

    ground_position = ground_position_get();
    return ((state.y >= (ground_position - SPRING_GROUND_TOLERANCE)) &&
            (0.0f <= state.velocity_y));
}

int morph_ball_jump(void)
{
    if (NULL == movement_timer) {
        return -ENODEV;
    }

    if (MORPH_BALL_MODE_SPRING_BALL != state.mode) {
        return -ENOTSUP;
    }

    if (true != morph_ball_is_grounded()) {
        return -EBUSY;
    }

    state.velocity_y = -SPRING_JUMP_SPEED;

    return 0;
}
