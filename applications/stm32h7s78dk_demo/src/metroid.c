/**
 * @file metroid.c
 * @brief Metroid flight and breathing animation.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdint.h>

#include <assets.h>
#include <metroid.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
#define SPRITE_RADIUS       (72.0f)
#define FLIGHT_MARGIN       (82.0f)
#define BREATH_PERIOD_MS    (1800U)
#define STEERING_X_MS       (4900U)
#define STEERING_Y_MS       (3300U)
#define BREATH_SCALE        (256)
#define BREATH_X_AMPLITUDE  (18)
#define BREATH_Y_AMPLITUDE  (26)
#define FLEE_DURATION_MS    (650U)
#define FLEE_SPEED          (340.0f)
#define FLIGHT_SPEED_LIMIT  (145.0f)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
static lv_obj_t *image;
static lv_obj_t *chamber;
static float x, y, vx, vy;
static uint32_t phase_ms;
static uint32_t flee_ms;
static bool enabled;


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
/**
 * @brief Return a smooth periodic wave in the range [-1, 1].
 * @param[in] time_ms Elapsed time in milliseconds.
 * @param[in] period_ms Wave period in milliseconds.
 * @return Interpolated wave value.
 */
static float wave(uint32_t time_ms, uint32_t period_ms)
{
    float t = (float)(time_ms % period_ms) / (float)period_ms;
    t = (t < 0.5f) ? (2.0f * t) : (2.0f * (1.0f - t));
    return 2.0f * t * t * (3.0f - 2.0f * t) - 1.0f;
}

static void reflect(float *position, float *velocity, float limit)
{
    if (FLIGHT_MARGIN > *position) {
        *position = FLIGHT_MARGIN;
        *velocity = (*velocity < 0.0f) ? (-*velocity) : (*velocity);
    } else if ((limit - FLIGHT_MARGIN) < *position) {
        *position = limit - FLIGHT_MARGIN;
        *velocity = (*velocity > 0.0f) ? (-*velocity) : (*velocity);
    }
}

static float abs_f(float value)
{
    return (value < 0.0f) ? (-value) : (value);
}

/**
 * @brief Escape from the touch position immediately on press.
 */
static void on_touch(lv_event_t *event)
{
    (void)event;
    if (true != enabled) {
        return;
    }

    lv_indev_t *indev = lv_indev_active();
    if (NULL == indev) {
        return;
    }

    lv_point_t point;
    lv_area_t chamber_area;
    lv_indev_get_point(indev, &point);
    lv_obj_get_coords(chamber, &chamber_area);

    const float width = (float)lv_obj_get_width(chamber);
    const float height = (float)lv_obj_get_height(chamber);
    float dx = x - (float)(point.x - chamber_area.x1);
    float dy = y - (float)(point.y - chamber_area.y1);

    // A hit on the exact center has no direction; flee toward open space.
    if ((8.0f > abs_f(dx)) && (8.0f > abs_f(dy))) {
        dx = width * 0.5f - x;
        dy = height * 0.5f - y;
        if ((8.0f > abs_f(dx)) && (8.0f > abs_f(dy))) {
            dx = -vx;
            dy = -vy;
            if ((1.0f > abs_f(dx)) && (1.0f > abs_f(dy))) {
                dx = 1.0f;
            }
        }
    }

    // Avoid directing an escape straight into a nearby wall.
    if ((((FLIGHT_MARGIN + 24.0f) > x) && (0.0f > dx)) ||
        (((width - FLIGHT_MARGIN - 24.0f) < x) && (0.0f < dx))) {
        dx = -dx;
    }
    if ((((FLIGHT_MARGIN + 24.0f) > y) && (0.0f > dy)) ||
        (((height - FLIGHT_MARGIN - 24.0f) < y) && (0.0f < dy))) {
        dy = -dy;
    }

    const float norm = (abs_f(dx) > abs_f(dy)) ? (abs_f(dx)) : (abs_f(dy));
    if (0.0f < norm) {
        vx = FLEE_SPEED * dx / norm;
        vy = FLEE_SPEED * dy / norm;
        flee_ms = FLEE_DURATION_MS;
    }
}

static void render(void)
{
    float breath = wave(phase_ms, BREATH_PERIOD_MS);
    lv_image_set_scale_x(image, (uint32_t)(BREATH_SCALE + BREATH_X_AMPLITUDE * breath));
    lv_image_set_scale_y(image, (uint32_t)(BREATH_SCALE + BREATH_Y_AMPLITUDE * breath));
    lv_obj_set_pos(image, (int32_t)(x - SPRITE_RADIUS), (int32_t)(y - SPRITE_RADIUS));
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
void metroid_init(lv_obj_t *parent)
{
    chamber = parent;
    image = lv_image_create(parent);
    lv_image_set_src(image, &metroid);
    lv_obj_set_clickable(image, true);
    lv_obj_add_event_cb(image, on_touch, LV_EVENT_PRESSED, NULL);
    lv_obj_set_hidden(image, true);
}

void metroid_set_active(bool active)
{
    enabled = active;
    if (true == active) {
        phase_ms = 0U;
        flee_ms = 0U;
        x = (float)lv_obj_get_width(chamber) * 0.5f;
        y = (float)lv_obj_get_height(chamber) * 0.5f;
        vx = 110.0f;
        vy = -65.0f;
        render();
        lv_obj_set_hidden(image, false);
    } else {
        lv_obj_set_hidden(image, true);
    }
}

void metroid_update(uint32_t elapsed_ms)
{
    if (true != enabled) {
        return;
    }

    phase_ms += elapsed_ms;
    float dt = (float)elapsed_ms * 0.001f;

    if (0U < flee_ms) {
        flee_ms = (elapsed_ms < flee_ms) ? (flee_ms - elapsed_ms) : (0U);
        vx *= 1.0f - 0.55f * dt;
        vy *= 1.0f - 0.55f * dt;
    } else {
        // Resume the normal flight with a gradual return to cruise speed.
        float ax = 90.0f * wave(phase_ms + 900U, STEERING_X_MS);
        float ay = 95.0f * wave(phase_ms + 400U, STEERING_Y_MS);
        float drag_x = (abs_f(vx) > FLIGHT_SPEED_LIMIT) ? (2.5f) : (0.32f);
        float drag_y = (abs_f(vy) > FLIGHT_SPEED_LIMIT) ? (2.5f) : (0.32f);
        vx += (ax - drag_x * vx) * dt;
        vy += (ay - drag_y * vy) * dt;
    }
    x += vx * dt;
    y += vy * dt;

    reflect(&x, &vx, (float)lv_obj_get_width(chamber));
    reflect(&y, &vy, (float)lv_obj_get_height(chamber));
    render();
}
