/**
 * @file performance.c
 * @brief LVGL rendering and animation performance monitoring.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>

#include <lvgl.h>

#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>
#include <zephyr/logging/log.h>

#include <performance.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
LOG_MODULE_REGISTER(performance, LOG_LEVEL_INF);

#define REPORT_PERIOD_MS        (1000U)
#define MILLISECONDS_PER_SECOND (1000U)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
typedef struct {
    uint32_t count;
    uint64_t total_cycles;
    uint32_t max_cycles;
} timing_stats_t;


typedef struct {
    uint32_t frames;
    uint32_t animations;

    timing_stats_t lvgl;
    timing_stats_t refresh;
    timing_stats_t render;
    timing_stats_t flush_wait;
} performance_stats_t;


typedef struct {
    uint32_t start;
    bool active;
} timing_measurement_t;


static performance_stats_t stats = {0};

static timing_measurement_t refresh_measurement = {0};
static timing_measurement_t render_measurement = {0};
static timing_measurement_t flush_wait_measurement = {0};

static uint32_t previous_report_tick = 0U;

static bool initialized = false;
static bool frame_rendered = false;


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
static void timing_stats_update(timing_stats_t *const timing, uint32_t cycles)
{
    timing->count++;
    timing->total_cycles += cycles;
    if (timing->max_cycles < cycles) {
        timing->max_cycles = cycles;
    }
}

static uint32_t timing_average_get(const timing_stats_t *const timing)
{
    if (0U == timing->count) {
        return 0U;
    }

    return (uint32_t)(k_cyc_to_us_floor64(timing->total_cycles) /
                      timing->count);
}

static uint32_t timing_maximum_get(const timing_stats_t *const timing)
{
    return k_cyc_to_us_floor32(timing->max_cycles);
}

static void measurement_start(timing_measurement_t *const measurement)
{
    measurement->start = k_cycle_get_32();
    measurement->active = true;
}

static void measurement_finish(timing_measurement_t *const measurement,
                               timing_stats_t *const timing)
{
    uint32_t elapsed_cycles = 0U;

    if (true != measurement->active) {
        return;
    }

    elapsed_cycles = k_cycle_get_32() - measurement->start;

    measurement->active = false;
    timing_stats_update(timing, elapsed_cycles);
}

static void display_event_handler(lv_event_t *event)
{
    lv_event_code_t code = lv_event_get_code(event);

    switch (code) {
    case LV_EVENT_REFR_START:
        frame_rendered = false;
        measurement_start(&refresh_measurement);
        break;
    case LV_EVENT_REFR_READY:
        if (true == frame_rendered) {
            measurement_finish(&refresh_measurement, &stats.refresh);
            stats.frames++;
        } else {
            refresh_measurement.active = false;
        }
        break;
    case LV_EVENT_RENDER_START:
        measurement_start(&render_measurement);
        break;
    case LV_EVENT_RENDER_READY:
        measurement_finish(&render_measurement, &stats.render);
        frame_rendered = true;
        break;
    case LV_EVENT_FLUSH_WAIT_START:
        measurement_start(&flush_wait_measurement);
        break;
    case LV_EVENT_FLUSH_WAIT_FINISH:
        measurement_finish(&flush_wait_measurement, &stats.flush_wait);
        break;
    default:
        break;
    }
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
int performance_init(void)
{
    lv_display_t *display = lv_display_get_default();

    if (true == initialized) {
        return -EALREADY;
    }

    if (NULL == display) {
        LOG_ERR("LVGL display is not available");
        return -ENODEV;
    }

    if (NULL == lv_display_add_event_cb(display, display_event_handler,
                                        LV_EVENT_ALL, NULL)) {
        return -ENOMEM;
    }

    previous_report_tick = k_uptime_get_32();
    initialized = true;

    LOG_INF("Performance monitoring initialized");
    return 0;
}

void performance_lvgl_process(void)
{
    uint32_t start_cycles = k_cycle_get_32();
    uint32_t elapsed_cycles = 0U;

    (void)lv_timer_handler();

    elapsed_cycles = k_cycle_get_32() - start_cycles;

    if (true == initialized) {
        timing_stats_update(&stats.lvgl, elapsed_cycles);
    }
}

void performance_animation_update(void)
{
    if (true == initialized) {
        stats.animations++;
    }
}

void performance_report(void)
{
    uint32_t current_tick = k_uptime_get_32();
    uint32_t elapsed_ms = 0U;

    uint32_t fps = 0U;
    uint32_t aps = 0U;

    if (true != initialized) {
        return;
    }

    elapsed_ms = current_tick - previous_report_tick;
    if (REPORT_PERIOD_MS > elapsed_ms) {
        return;
    }

    fps = (uint32_t)(((uint64_t)stats.frames *
                     MILLISECONDS_PER_SECOND) / elapsed_ms);
    aps = (uint32_t)(((uint64_t)stats.animations *
                     MILLISECONDS_PER_SECOND) / elapsed_ms);

    LOG_INF("APS: %u | FPS: %u", aps, fps);

    if (IS_ENABLED(CONFIG_PERFORMANCE_LOG_FULL)) {
        LOG_INF("LVGL avg: %u us | max: %u us",
                timing_average_get(&stats.lvgl),
                timing_maximum_get(&stats.lvgl));

        LOG_INF("Refresh avg: %u us | max: %u us",
                timing_average_get(&stats.refresh),
                timing_maximum_get(&stats.refresh));

        LOG_INF("Render avg: %u us | max: %u us",
                timing_average_get(&stats.render),
                timing_maximum_get(&stats.render));

        LOG_INF("Flush wait avg: %u us | max: %u us",
                timing_average_get(&stats.flush_wait),
                timing_maximum_get(&stats.flush_wait));
    }

    stats = (performance_stats_t){0};
    previous_report_tick = current_tick;
}
