/**
 * @file microphone.c
 * @brief Microphone-based sound event detection.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdbool.h>
#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>

#include <microphone.h>
#include <peripherals.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
#define MICROPHONE_THREAD_STACK_SIZE    (1536U)
#define MICROPHONE_THREAD_PRIORITY      (5)

#define MICROPHONE_SAMPLE_PERIOD_MS     (2U)
#define MICROPHONE_IDLE_PERIOD_MS       (20U)
#define MICROPHONE_WINDOW_MS            (40U)

#define MICROPHONE_THRESHOLD            (800U)
#define MICROPHONE_REARM_THRESHOLD      (250U)

#define MICROPHONE_COOLDOWN_MS          (400U)
#define MICROPHONE_SUPPRESSION_MS       (150U)

#define MICROPHONE_ADC_MAX              (4095U)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
typedef struct {
    uint16_t minimum;
    uint16_t maximum;

    uint32_t window_start;
    uint32_t previous_event_tick;

    bool armed;
    bool valid;
} microphone_state_t;

static microphone_state_t state = {
    .minimum = MICROPHONE_ADC_MAX,
    .maximum = 0U,
    .armed = true,
};

static atomic_t detection_enabled = ATOMIC_INIT(0);
static atomic_t event_pending = ATOMIC_INIT(0);
static atomic_t suppression_tick = ATOMIC_INIT(0);
static atomic_t reset_requested = ATOMIC_INIT(0);


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
/**
 * @brief Reset the microphone measurement window.
 * @param[in] current_tick Current system uptime in milliseconds.
 */
static void microphone_window_reset(uint32_t current_tick)
{
    state.minimum = MICROPHONE_ADC_MAX;
    state.maximum = 0U;

    state.window_start = current_tick;
    state.valid = false;
}

/**
 * @brief Process a microphone ADC sample.
 * @param[in] sample Raw ADC sample.
 * @param[in] current_tick Current system uptime in milliseconds.
 */
static void microphone_sample_process(uint16_t sample, uint32_t current_tick)
{
    uint16_t amplitude = 0U;
    uint32_t elapsed_ms = 0U;

    if (false == state.valid) {
        state.window_start = current_tick;
        state.valid = true;
    }

    if (state.minimum > sample) {
        state.minimum = sample;
    }

    if (state.maximum < sample) {
        state.maximum = sample;
    }

    elapsed_ms = current_tick - state.window_start;
    if (MICROPHONE_WINDOW_MS > elapsed_ms) {
        return;
    }

    amplitude = state.maximum - state.minimum;

    if (true == state.armed) {
        elapsed_ms = current_tick - state.previous_event_tick;

        if ((MICROPHONE_THRESHOLD <= amplitude) &&
            (MICROPHONE_COOLDOWN_MS <= elapsed_ms)) {

            atomic_set(&event_pending, 1);

            state.previous_event_tick = current_tick;
            state.armed = false;
        }
    } else {
        if (MICROPHONE_REARM_THRESHOLD >= amplitude) {
            state.armed = true;
        }
    }

    microphone_window_reset(current_tick);
}

/**
 * @brief Execute periodic microphone sampling and event detection.
 *
 * @param[in] arg1 Unused thread argument.
 * @param[in] arg2 Unused thread argument.
 * @param[in] arg3 Unused thread argument.
 */
static void microphone_thread(void *arg1, void *arg2, void *arg3)
{
    uint16_t sample = 0U;
    uint32_t current_tick = 0U;
    uint32_t elapsed_ms = 0U;
    int ret = 0;

    ARG_UNUSED(arg1);
    ARG_UNUSED(arg2);
    ARG_UNUSED(arg3);

    while (true) {
        current_tick = k_uptime_get_32();

        if (0 != atomic_set(&reset_requested, 0)) {
            microphone_window_reset(current_tick);
            state.armed = true;
        }

        if (0 == atomic_get(&detection_enabled)) {
            microphone_window_reset(current_tick);

            k_msleep(MICROPHONE_IDLE_PERIOD_MS);
            continue;
        }

        elapsed_ms = current_tick - (uint32_t)atomic_get(&suppression_tick);
        if (MICROPHONE_SUPPRESSION_MS > elapsed_ms) {
            microphone_window_reset(current_tick);

            k_msleep(MICROPHONE_SAMPLE_PERIOD_MS);
            continue;
        }

        ret = peripherals_microphone_get(&sample);
        if (0 == ret) {
            microphone_sample_process(sample, current_tick);
        } else {
            microphone_window_reset(current_tick);
        }

        k_msleep(MICROPHONE_SAMPLE_PERIOD_MS);
    }
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
void microphone_enable(bool enabled)
{
    atomic_set(&detection_enabled, 0);
    atomic_set(&event_pending, 0);
    atomic_set(&reset_requested, 1);

    if (true == enabled) {
        atomic_set(&detection_enabled, 1);
    }
}


void microphone_suppress(void)
{
    atomic_set(&suppression_tick, (atomic_val_t)k_uptime_get_32());

    atomic_set(&event_pending, 0);
    atomic_set(&reset_requested, 1);
}


bool microphone_event_get(void)
{
    return (0 != atomic_set(&event_pending, 0));
}


/*****************************************************************************
                           THREAD DEFINITION
*****************************************************************************/
K_THREAD_DEFINE(microphone_tid, MICROPHONE_THREAD_STACK_SIZE, microphone_thread,
                NULL, NULL, NULL, MICROPHONE_THREAD_PRIORITY, 0, 0);
