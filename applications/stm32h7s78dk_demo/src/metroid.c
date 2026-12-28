/**
 * @file metroid.c
 * @brief Metroid flight, breathing and Phazon discharge animation.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdint.h>

#include <zephyr/kernel.h>

#include <assets.h>
#include <metroid.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
#define SHOW_PHAZON_EFFECT         (true)

#define SPRITE_RADIUS              (72.0f)
#define FLIGHT_MARGIN              (82.0f)
#define BREATH_PERIOD_MS           (1800U)
#define STEERING_X_MS              (4900U)
#define STEERING_Y_MS              (3300U)
#define BREATH_SCALE               (256)
#define BREATH_X_AMPLITUDE         (18)
#define BREATH_Y_AMPLITUDE         (26)
#define FLEE_DURATION_MS           (650U)
#define FLEE_SPEED                 (340.0f)
#define FLIGHT_SPEED_LIMIT         (145.0f)

#define PHAZON_DURATION_MS         (1500U)
#define PHAZON_RECOVERY_MS         (400U)
#define PHAZON_PULSE_MS            (220U)
#define PHAZON_COLOR               (0x168DFFU)
#define PHAZON_RECOLOR_MAX         (200U)
#define PHAZON_OPACITY_LOSS        (72U)
#define PHAZON_PULSE_LOSS          (36U)

#define LIGHTNING_COUNT            (4U)
#define LIGHTNING_POINTS           (6U)
#define LIGHTNING_MIN_PERIOD_MS    (30U)
#define LIGHTNING_MAX_PERIOD_MS    (80U)
#define LIGHTNING_MIN_RADIUS       (48)
#define LIGHTNING_MAX_RADIUS       (130)
#define LIGHTNING_JITTER           (13)
#define LIGHTNING_DIRECTION_SCALE  (100)
#define LIGHTNING_GLOW_COLOR       (0x168DFFU)
#define LIGHTNING_CORE_COLOR       (0xCFF6FFU)
#define LIGHTNING_GLOW_WIDTH       (5)
#define LIGHTNING_CORE_WIDTH       (2)
#define LIGHTNING_GLOW_OPA         (150U)
#define RANDOM_SEED                (0xA91F5B73U)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
typedef struct {
    lv_obj_t *glow;
    lv_obj_t *core;
    lv_point_precise_t points[LIGHTNING_POINTS];
    int32_t offset_x;
    int32_t offset_y;
    bool visible;
} lightning_t;

static const lv_point_t directions[] = {
    { 100,    0}, { 92,  38}, { 71,  71}, { 38,  92},
    {   0,  100}, {-38,  92}, {-71,  71}, {-92,  38},
    {-100,    0}, {-92, -38}, {-71, -71}, {-38, -92},
    {   0, -100}, { 38, -92}, { 71, -71}, { 92, -38},
};

static lightning_t lightning[LIGHTNING_COUNT];
static uint32_t random_state = RANDOM_SEED;
static uint32_t phazon_ms;
static uint32_t lightning_ms;
static bool phazon_ready;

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
 * @brief Generate a pseudo-random value for the electrical discharge.
 * @return Pseudo-random value.
 */
static uint32_t next_random(void)
{
    random_state ^= random_state << 13;
    random_state ^= random_state >> 17;
    random_state ^= random_state << 5;
    return random_state;
}

/**
 * @brief Create a non-interactive line with a transparent background.
 * @param[in] color Line color.
 * @param[in] width Line width in pixels.
 * @return Line object or NULL on allocation failure.
 */
static lv_obj_t *create_lightning_line(uint32_t color, int32_t width)
{
    lv_obj_t *line = lv_line_create(chamber);
    if (NULL == line) {
        return NULL;
    }

    lv_obj_remove_style_all(line);
    lv_obj_set_size(line, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_scrollable(line, false);
    lv_obj_set_clickable(line, false);
    lv_obj_set_style_line_color(line, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_line_width(line, width, LV_PART_MAIN);
    lv_obj_set_style_line_opa(line, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_hidden(line, true);

    return line;
}

/**
 * @brief Initialize the reusable discharge objects.
 */
static void phazon_init(void)
{
    random_state ^= k_cycle_get_32() ^ k_uptime_get_32();
    if (0U == random_state) {
        random_state = RANDOM_SEED;
    }

    for (uint32_t i = 0U; LIGHTNING_COUNT > i; i++) {
        lightning[i].glow = create_lightning_line(LIGHTNING_GLOW_COLOR, LIGHTNING_GLOW_WIDTH);
        lightning[i].core = create_lightning_line(LIGHTNING_CORE_COLOR, LIGHTNING_CORE_WIDTH);

        if ((NULL == lightning[i].glow) || (NULL == lightning[i].core)) {
            for (uint32_t j = 0U; i >= j; j++) {
                if (NULL != lightning[j].glow) {
                    lv_obj_delete(lightning[j].glow);
                    lightning[j].glow = NULL;
                }
                if (NULL != lightning[j].core) {
                    lv_obj_delete(lightning[j].core);
                    lightning[j].core = NULL;
                }
            }
            return;
        }
    }

    lv_obj_set_style_image_recolor(image, lv_color_hex(PHAZON_COLOR), LV_PART_MAIN);
    lv_obj_set_style_image_recolor_opa(image, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_image_opa(image, LV_OPA_COVER, LV_PART_MAIN);
    phazon_ready = true;
}

/**
 * @brief Set the visibility of one discharge.
 * @param[in,out] bolt Discharge state.
 * @param[in] visible Discharge visibility.
 */
static void lightning_set_visible(lightning_t *bolt, bool visible)
{
    if (visible != bolt->visible) {
        lv_obj_set_hidden(bolt->glow, true != visible);
        lv_obj_set_hidden(bolt->core, true != visible);
        bolt->visible = visible;
    }
}

/**
 * @brief Reset sprite colors and hide the discharge objects.
 */
static void phazon_reset(void)
{
    if (true != phazon_ready) {
        return;
    }

    phazon_ms = 0U;
    lightning_ms = 0U;
    lv_obj_set_style_image_recolor_opa(image, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_image_opa(image, LV_OPA_COVER, LV_PART_MAIN);

    for (uint32_t i = 0U; LIGHTNING_COUNT > i; i++) {
        lightning_set_visible(&lightning[i], false);
    }
}

/**
 * @brief Generate a jagged polyline with a tight local bounding box.
 * @param[in,out] bolt Discharge state.
 * @param[in] dir Radial direction.
 */
static void lightning_generate(lightning_t *bolt, lv_point_t dir)
{
    const int32_t start = LIGHTNING_MIN_RADIUS + (int32_t)(next_random() % 14U);
    const int32_t end = LIGHTNING_MAX_RADIUS - (int32_t)(next_random() % 25U);
    int32_t min_x = 0;
    int32_t min_y = 0;

    // Invalidate the previous geometry before modifying its shared point array.
    lv_obj_invalidate(bolt->glow);
    lv_obj_invalidate(bolt->core);

    for (uint32_t i = 0U; LIGHTNING_POINTS > i; i++) {
        const int32_t radius = start + (end - start) * (int32_t)i / (int32_t)(LIGHTNING_POINTS - 1U);
        const int32_t jitter = ((0U == i) || ((LIGHTNING_POINTS - 1U) == i)) ?
                               (0) : ((int32_t)(next_random() % (2U * LIGHTNING_JITTER + 1U)) - LIGHTNING_JITTER);
        const int32_t px = (dir.x * radius - dir.y * jitter) / LIGHTNING_DIRECTION_SCALE;
        const int32_t py = (dir.y * radius + dir.x * jitter) / LIGHTNING_DIRECTION_SCALE;

        bolt->points[i].x = px;
        bolt->points[i].y = py;

        if ((0U == i) || (min_x > px)) {
            min_x = px;
        }
        if ((0U == i) || (min_y > py)) {
            min_y = py;
        }
    }

    // LVGL line coordinates are relative to the object origin.
    bolt->offset_x = min_x;
    bolt->offset_y = min_y;

    for (uint32_t i = 0U; LIGHTNING_POINTS > i; i++) {
        bolt->points[i].x -= min_x;
        bolt->points[i].y -= min_y;
    }

    lv_line_set_points(bolt->glow, bolt->points, LIGHTNING_POINTS);
    lv_line_set_points(bolt->core, bolt->points, LIGHTNING_POINTS);
}

/**
 * @brief Update discharge positions relative to the flying sprite.
 */
static void lightning_render(void)
{
    for (uint32_t i = 0U; LIGHTNING_COUNT > i; i++) {
        lightning_t *bolt = &lightning[i];

        if (true == bolt->visible) {
            const int32_t px = (int32_t)x + bolt->offset_x;
            const int32_t py = (int32_t)y + bolt->offset_y;

            lv_obj_set_pos(bolt->glow, px, py);
            lv_obj_set_pos(bolt->core, px, py);
        }
    }
}

/**
 * @brief Generate a new burst of electrical discharges.
 * @param[in] strength Effect intensity in the range [0, 255].
 */
static void lightning_burst(uint32_t strength)
{
    const uint32_t direction_count = sizeof(directions) / sizeof(directions[0]);
    const uint32_t base = next_random() % direction_count;
    const uint32_t count = 2U + next_random() % (LIGHTNING_COUNT - 1U);

    for (uint32_t i = 0U; LIGHTNING_COUNT > i; i++) {
        lightning_t *bolt = &lightning[i];

        if (count > i) {
            const uint32_t dir = (base + i * (direction_count / LIGHTNING_COUNT) +
                                  next_random() % (direction_count / LIGHTNING_COUNT)) % direction_count;

            lightning_generate(bolt, directions[dir]);
            lv_obj_set_style_line_opa(bolt->glow,
                                      (lv_opa_t)(strength * LIGHTNING_GLOW_OPA / LV_OPA_COVER),
                                      LV_PART_MAIN);
            lv_obj_set_style_line_opa(bolt->core, (lv_opa_t)strength, LV_PART_MAIN);
            lightning_set_visible(bolt, true);
        } else {
            lightning_set_visible(bolt, false);
        }
    }

    lightning_ms = LIGHTNING_MIN_PERIOD_MS +
                   next_random() % (LIGHTNING_MAX_PERIOD_MS - LIGHTNING_MIN_PERIOD_MS + 1U);
}

/**
 * @brief Advance the Phazon effect and its recovery phase.
 * @param[in] elapsed_ms Elapsed time in milliseconds.
 */
static void phazon_update(uint32_t elapsed_ms)
{
    if ((true != phazon_ready) || (0U == phazon_ms)) {
        return;
    }

    if (phazon_ms <= elapsed_ms) {
        phazon_reset();
        return;
    }

    phazon_ms -= elapsed_ms;

    const uint32_t strength = (phazon_ms < PHAZON_RECOVERY_MS) ?
                              (phazon_ms * LV_OPA_COVER / PHAZON_RECOVERY_MS) : (LV_OPA_COVER);
    const float pulse = (wave(phase_ms, PHAZON_PULSE_MS) + 1.0f) * 0.5f;
    const uint32_t opacity_loss = PHAZON_OPACITY_LOSS + (uint32_t)(PHAZON_PULSE_LOSS * pulse);

    lv_obj_set_style_image_recolor_opa(image,
                                      (lv_opa_t)(strength * PHAZON_RECOLOR_MAX / LV_OPA_COVER),
                                      LV_PART_MAIN);
    lv_obj_set_style_image_opa(image,
                              (lv_opa_t)(LV_OPA_COVER - strength * opacity_loss / LV_OPA_COVER),
                              LV_PART_MAIN);

    if (lightning_ms <= elapsed_ms) {
        lightning_burst(strength);
    } else {
        lightning_ms -= elapsed_ms;
    }

    lightning_render();
}

/**
 * @brief Activate or retrigger the Phazon effect.
 */
static void phazon_start(void)
{
    if (true != phazon_ready) {
        return;
    }

    phazon_ms = PHAZON_DURATION_MS + PHAZON_RECOVERY_MS;
    lightning_ms = 0U;
    phazon_update(0U);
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

    phazon_start();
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

    if (true == SHOW_PHAZON_EFFECT) {
        phazon_init();
    }
}

void metroid_set_active(bool active)
{
    enabled = active;
    phazon_reset();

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
    phazon_update(elapsed_ms);
}
