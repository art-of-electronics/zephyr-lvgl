/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdint.h>
#include <math.h>
#include <errno.h>

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>

#include <usb_bootloader.h>
#include <backlight.h>
#include <peripherals.h>
#include <microphone.h>
#include <display.h>
#include <gui.h>
#include <morph_ball.h>
#include <performance.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

#define BACKLIGHT_DEFAULT_PERCENT   (35U)
#define FEEDBACK_DURATION_MS        (50U)
#define FEEDBACK_FREQUENCY_HZ       (4500U)

#define GUI_PROCESS_PERIOD_MS       (2U)

#define GRAVITY_SAMPLE_PERIOD_MS    (20U)
#define GRAVITY_INPUT_SCALE         (9.80665f)
#define GRAVITY_DEAD_ZONE           (0.35f)
#define GRAVITY_FILTER_ALPHA        (0.25f)

#define GRAVITY_AXIS_X_SIGN         (-1.0f)
#define GRAVITY_AXIS_Y_SIGN         (1.0f)

#define SPRING_JUMP_FREQUENCY_HZ    (3000U)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
typedef struct {
    float offset_x;
    float offset_y;

    float filtered_x;
    float filtered_y;

    uint32_t previous_sample_tick;

    bool calibrated;
} gravity_control_t;

static gravity_control_t gravity_control = {0};

static bool button_previous_states[PERIPHERALS_BUTTON_COUNT] = {false};


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/
static void feedback_stop_handler(struct k_work *work);


/*****************************************************************************
                          PRIVATE CALLBACK REGISTRATION
*****************************************************************************/
K_WORK_DELAYABLE_DEFINE(feedback_work, feedback_stop_handler);


/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
static void feedback_stop_handler(struct k_work *work)
{
    ARG_UNUSED(work);

    (void)peripherals_buzzer_stop();
    (void)peripherals_led_set(false);
}

static void feedback_start(uint32_t frequency)
{
    (void)peripherals_buzzer_start(frequency);
    (void)peripherals_led_set(true);

    (void)k_work_reschedule(&feedback_work, K_MSEC(FEEDBACK_DURATION_MS));
}

static int gravity_calibrate(void)
{
    peripherals_acceleration_t acceleration = {0};
    int ret = 0;

    ret = peripherals_acceleration_get(&acceleration);
    if (0 != ret) {
        return ret;
    }

    gravity_control.offset_x = acceleration.x;
    gravity_control.offset_y = acceleration.y;

    gravity_control.filtered_x = 0.0f;
    gravity_control.filtered_y = 0.0f;

    gravity_control.previous_sample_tick = k_uptime_get_32();
    gravity_control.calibrated = true;

    LOG_INF("Gravity neutral position calibrated");
    return 0;
}

static bool spring_jump_process(void)
{
    int ret = 0;

    ret = morph_ball_jump();
    if (0 == ret) {
        feedback_start(SPRING_JUMP_FREQUENCY_HZ);
        return true;
    }

    return false;
}

static void spring_process(void)
{
    if (MORPH_BALL_MODE_SPRING_BALL != morph_ball_mode_get()) {
        return;
    }

    if (true == microphone_event_get()) {
        (void)spring_jump_process();
    }
}

static void button_action_process(peripherals_button_t button)
{
    int ret = 0;

    switch (button) {
    case PERIPHERALS_BUTTON_1:
        ret = morph_ball_mode_set(MORPH_BALL_MODE_AUTO);
        break;
    case PERIPHERALS_BUTTON_2:
        ret = morph_ball_mode_set(MORPH_BALL_MODE_SPRING_BALL);
        break;
    case PERIPHERALS_BUTTON_3:
        ret = gravity_calibrate();
        if (0 == ret) {
            ret = morph_ball_mode_set(MORPH_BALL_MODE_GRAVITY);
        }
        break;
    case PERIPHERALS_JOYSTICK_SELECT:
        ret = morph_ball_mode_set(MORPH_BALL_MODE_JOYSTICK);
        break;
    default:
        return;
    }

    if (0 != ret) {
        LOG_ERR("Morph Ball mode selection failed: %d", ret);
        return;
    }

    microphone_enable(
        MORPH_BALL_MODE_SPRING_BALL == morph_ball_mode_get());

    gui_mode_update();
}

static void buttons_process(void)
{
    bool pressed = false;

    for (uint32_t i = 0U; i < PERIPHERALS_BUTTON_COUNT; i++) {
        pressed = peripherals_button_is_pressed((peripherals_button_t)i);
        if ((true == pressed) && (false == button_previous_states[i])) {
            if ((PERIPHERALS_JOYSTICK_UP == i) &&
                (MORPH_BALL_MODE_SPRING_BALL == morph_ball_mode_get())) {
                (void)spring_jump_process();
            } else {
                feedback_start(FEEDBACK_FREQUENCY_HZ);
                button_action_process((peripherals_button_t)i);
            }
        }

        button_previous_states[i] = pressed;
    }
}

static void joystick_process(void)
{
    morph_ball_mode_t mode = morph_ball_mode_get();

    float direction_x = 0.0f;
    float direction_y = 0.0f;

    if ((MORPH_BALL_MODE_JOYSTICK != mode) &&
        (MORPH_BALL_MODE_SPRING_BALL != mode)) {
        return;
    }

    if (true == peripherals_button_is_pressed(PERIPHERALS_JOYSTICK_LEFT)) {
        direction_x -= 1.0f;
    }

    if (true == peripherals_button_is_pressed(PERIPHERALS_JOYSTICK_RIGHT)) {
        direction_x += 1.0f;
    }

    if (MORPH_BALL_MODE_JOYSTICK == mode) {
        if (true == peripherals_button_is_pressed(PERIPHERALS_JOYSTICK_UP)) {
            direction_y -= 1.0f;
        }

        if (true == peripherals_button_is_pressed(PERIPHERALS_JOYSTICK_DOWN)) {
            direction_y += 1.0f;
        }
    }

    morph_ball_direction_set(direction_x, direction_y);
}

static float gravity_normalize(float acceleration)
{
    float normalized = 0.0f;

    if (GRAVITY_DEAD_ZONE >= fabsf(acceleration)) {
        return 0.0f;
    }

    if (0.0f < acceleration) {
        acceleration -= GRAVITY_DEAD_ZONE;
    } else {
        acceleration += GRAVITY_DEAD_ZONE;
    }

    normalized = acceleration / (GRAVITY_INPUT_SCALE - GRAVITY_DEAD_ZONE);
    if (1.0f < normalized) {
        normalized = 1.0f;
    } else if (-1.0f > normalized) {
        normalized = -1.0f;
    }

    return normalized;
}

static void gravity_process(void)
{
    peripherals_acceleration_t acceleration = {0};
    uint32_t current_tick = k_uptime_get_32();
    uint32_t elapsed_ms = 0U;

    float direction_x = 0.0f;
    float direction_y = 0.0f;

    int ret = 0;

    if (MORPH_BALL_MODE_GRAVITY != morph_ball_mode_get()) {
        return;
    }

    if (true != gravity_control.calibrated) {
        return;
    }

    elapsed_ms = current_tick - gravity_control.previous_sample_tick;
    if (GRAVITY_SAMPLE_PERIOD_MS > elapsed_ms) {
        return;
    }

    gravity_control.previous_sample_tick = current_tick;

    ret = peripherals_acceleration_get(&acceleration);
    if (-ENODATA == ret) {
        return;
    }
    if (0 != ret) {
        morph_ball_direction_set(0.0f, 0.0f);
        LOG_ERR("Acceleration read failed: %d", ret);
        return;
    }

    acceleration.x -= gravity_control.offset_x;
    acceleration.y -= gravity_control.offset_y;

    // Exponential moving average filter
    gravity_control.filtered_x += GRAVITY_FILTER_ALPHA * 
                                  (acceleration.x - gravity_control.filtered_x);
    gravity_control.filtered_y += GRAVITY_FILTER_ALPHA *
                                  (acceleration.y - gravity_control.filtered_y);

    direction_x = gravity_normalize(gravity_control.filtered_y * GRAVITY_AXIS_X_SIGN);
    direction_y = gravity_normalize(gravity_control.filtered_x * GRAVITY_AXIS_Y_SIGN);

    morph_ball_direction_set(direction_x, direction_y);
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
int main (void) {
    int ret = 0;

    ret = usb_bootloader_init();
    if (0 != ret) {
        return ret;
    }

    ret = backlight_init();
    if (0 != ret) {
        LOG_ERR("Backlight init failed: %d", ret);
        return ret;
    }

    ret = backlight_set_brightness(BACKLIGHT_DEFAULT_PERCENT);
    if (0 != ret) {
        LOG_ERR("Backlight control failed: %d", ret);
    }

    ret = peripherals_init();
    if (0 != ret) {
        LOG_ERR("Peripherals initialization failed: %d", ret);
        return ret;
    }

    ret = peripherals_buzzer_start(1000U);
    if (0 != ret) {
        LOG_ERR("Buzzer start failed: %d", ret);
    }

    k_msleep(200U);

    ret = peripherals_buzzer_start(2000U);
    if (0 != ret) {
        LOG_ERR("Buzzer frequency change failed: %d", ret);
    }

    k_msleep(200U);

    ret = peripherals_buzzer_stop();
    if (0 != ret) {
        LOG_ERR("Buzzer stop failed: %d", ret);
    }

    ret = display_init();
    if (0 != ret) {
        return ret;
    }

    ret = gui_init();
    if (0 != ret) {
        return ret;
    }

    ret = performance_init();
    if (0 != ret) {
        LOG_ERR("Performance monitoring initialization failed: %d", ret);
        return ret;
    }

    while (true) {
        buttons_process();
        joystick_process();
        gravity_process();
        spring_process();
        gui_process();

        performance_report();

        k_msleep(GUI_PROCESS_PERIOD_MS);
    }
}
