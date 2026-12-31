/**
 * @file morph_ball.c
 * @brief Morph Ball drop, rolling and touch interaction.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <zephyr/kernel.h>

#include <assets.h>
#include <ball_physics.h>
#include <morph_ball.h>
#include <theme.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
#define SHOW_BALL_GLOW  (true)
#define BALL_RADIUS     (72.0f)
#define BALL_SIZE       (144)
#define GLOW_SIZE       (176)
#define GLOW_OFFSET     ((GLOW_SIZE - BALL_SIZE) / 2)
#define PHYSICS_STEP_MS (10U)
#define PHYSICS_STEP_S  (0.01f)
#define MAX_ELAPSED_MS  (100U)
#define RAD_TO_DECIDEG  (572.95779513f)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
static lv_obj_t *image;
static lv_obj_t *glow;
static lv_obj_t *chamber;
static ball_physics_t ball;
static uint32_t accumulator_ms;
static uint32_t random_state = 0xC73E1A5DU;
static bool enabled;


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
/**
 * @brief Generate a pseudo-random value for spawn position and direction.
 */
static uint32_t next_random(void)
{
    random_state ^= random_state << 13;
    random_state ^= random_state >> 17;
    random_state ^= random_state << 5;
    return random_state;
}

static void on_touch(lv_event_t *event)
{
    (void)event;
    if (true == enabled) {
        ball_physics_reverse(&ball);
    }
}

static void render(void)
{
    const int32_t x = (int32_t)(ball.x - BALL_RADIUS);
    const int32_t y = (int32_t)(ball.y - BALL_RADIUS);

    lv_image_set_rotation(image, (int32_t)(ball.angle * RAD_TO_DECIDEG));
    lv_obj_set_pos(image, x, y);

    if (NULL != glow) {
        if (true == ball.grounded) {
            lv_obj_set_pos(glow, x - GLOW_OFFSET, y - GLOW_OFFSET);
            if (true == lv_obj_is_hidden(glow)) {
                lv_obj_set_hidden(glow, false);
            }
        } else if (true != lv_obj_is_hidden(glow)) {
            lv_obj_set_hidden(glow, true);
        }
    }
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
void morph_ball_init(lv_obj_t *parent)
{
    chamber = parent;

    // Draw the precomputed alpha mask behind the ball, without a dynamic shadow.
    if (true == SHOW_BALL_GLOW) {
        glow = lv_image_create(parent);
        lv_image_set_src(glow, &morph_ball_glow);
        lv_obj_set_clickable(glow, false);
        lv_obj_set_scrollable(glow, false);
        lv_obj_set_style_image_recolor(glow, lv_color_hex(SAMUS_GREEN), LV_PART_MAIN);
        lv_obj_set_style_image_recolor_opa(glow, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_hidden(glow, true);
    }

    image = lv_image_create(parent);
    lv_image_set_src(image, &morph_ball_varia);
    lv_image_set_pivot(image, BALL_SIZE / 2, BALL_SIZE / 2);
    lv_obj_set_clickable(image, true);
    lv_obj_add_event_cb(image, on_touch, LV_EVENT_PRESSED, NULL);
    lv_obj_set_hidden(image, true);
}

void morph_ball_set_active(bool active)
{
    enabled = active;
    if (true == active) {
        accumulator_ms = 0U;
        random_state ^= k_cycle_get_32() ^ k_uptime_get_32();
        if (0U == random_state) {
            random_state = 0xC73E1A5DU;
        }

        const float width = (float)lv_obj_get_width(chamber);
        const uint32_t range = (uint32_t)(width - 2.0f * BALL_RADIUS);
        const float spawn_x = BALL_RADIUS + (float)(next_random() % (range + 1U));
        const bool roll_right = (next_random() & 1U) != 0U;

        ball_physics_init(&ball, width, (float)lv_obj_get_height(chamber),
                          BALL_RADIUS, spawn_x, roll_right);
        render();
        lv_obj_set_hidden(image, false);
    } else {
        lv_obj_set_hidden(image, true);
        if (NULL != glow) {
            lv_obj_set_hidden(glow, true);
        }
    }
}

void morph_ball_update(uint32_t elapsed_ms)
{
    if (true != enabled) {
        return;
    }

    accumulator_ms += (elapsed_ms > MAX_ELAPSED_MS) ? (MAX_ELAPSED_MS) : (elapsed_ms);
    while (PHYSICS_STEP_MS <= accumulator_ms) {
        ball_physics_step(&ball, PHYSICS_STEP_S);
        accumulator_ms -= PHYSICS_STEP_MS;
    }

    render();
}
