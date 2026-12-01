/**
 * @file peripherals.c
 * @brief Onboard peripheral control implementation.
 *
 * Implements LED control and event-driven button
 * and joystick state handling.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/input/input.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/sys/util.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/adc.h>

#include <peripherals.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
LOG_MODULE_REGISTER(peripherals, LOG_LEVEL_INF);

#define LED_NODE            DT_ALIAS(led0)
#define BUTTONS_NODE        DT_NODELABEL(buttons)
#define JOYSTICK_NODE       DT_NODELABEL(joystick)
#define BUZZER_NODE         DT_PATH(zephyr_user)
#define ACCELEROMETER_NODE  DT_ALIAS(accel0)
#define OBOARD_ANALOG_NODE  DT_PATH(zephyr_user)

#define INPUT_RELEASED  (0)
#define BUZZER_DUTY_CYCLE_DIVISOR   (2U)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
static const struct gpio_dt_spec led_gpio = GPIO_DT_SPEC_GET(LED_NODE, gpios);
static const struct device *const buttons_dev = DEVICE_DT_GET(BUTTONS_NODE);
static const struct device *const joystick_dev = DEVICE_DT_GET(JOYSTICK_NODE);
static const struct pwm_dt_spec buzzer_pwm = PWM_DT_SPEC_GET(BUZZER_NODE);
static const struct device *const accelerometer_dev = DEVICE_DT_GET(ACCELEROMETER_NODE);
static const struct adc_dt_spec microphone_adc = ADC_DT_SPEC_GET_BY_NAME(OBOARD_ANALOG_NODE, microphone);
static const struct adc_dt_spec light_adc = ADC_DT_SPEC_GET_BY_NAME(OBOARD_ANALOG_NODE, light_sensor);

K_MUTEX_DEFINE(adc_mutex);

static atomic_t button_states = ATOMIC_INIT(0);
static bool initialized = false;

static const uint16_t button_codes[PERIPHERALS_BUTTON_COUNT] = {
    [PERIPHERALS_BUTTON_1]        = INPUT_KEY_0,
    [PERIPHERALS_BUTTON_2]        = INPUT_KEY_1,
    [PERIPHERALS_BUTTON_3]        = INPUT_KEY_2,

    [PERIPHERALS_JOYSTICK_UP]     = INPUT_KEY_UP,
    [PERIPHERALS_JOYSTICK_DOWN]   = INPUT_KEY_DOWN,
    [PERIPHERALS_JOYSTICK_LEFT]   = INPUT_KEY_LEFT,
    [PERIPHERALS_JOYSTICK_RIGHT]  = INPUT_KEY_RIGHT,
    [PERIPHERALS_JOYSTICK_SELECT] = INPUT_KEY_ENTER
};


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/
static void input_callback(struct input_event *event, void *user_data);


/*****************************************************************************
                          PRIVATE CALLBACK REGISTRATION
*****************************************************************************/
INPUT_CALLBACK_DEFINE_NAMED(DEVICE_DT_GET(BUTTONS_NODE), input_callback, NULL, buttons_callback);
INPUT_CALLBACK_DEFINE_NAMED(DEVICE_DT_GET(JOYSTICK_NODE), input_callback, NULL, joystick_callback);


/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
/**
 * @brief Convert an input event code to a button identifier.
 * @param [in] code Zephyr input event code.
 * @return Button identifier or PERIPHERALS_BUTTON_COUNT
 *         if the input code is unsupported.
 */
static peripherals_button_t input_code_to_button(uint16_t code)
{
    peripherals_button_t button = PERIPHERALS_BUTTON_COUNT;

    for (uint32_t index = 0U; (uint32_t)PERIPHERALS_BUTTON_COUNT > index; index++) {
        if (button_codes[index] == code) {
            button = (peripherals_button_t)index;
            break;
        }
    }

    return button;
}

/**
 * @brief Handle button and joystick input events.
 * @param [in] event Input event.
 * @param [in] user_data Optional callback user data.
 */
static void input_callback(struct input_event *event, void *user_data)
{
    peripherals_button_t button = PERIPHERALS_BUTTON_COUNT;
    bool pressed = false;

    ARG_UNUSED(user_data);

    if (NULL == event) {
        return;
    }

    if (INPUT_EV_KEY != event->type) {
        return;
    }

    button = input_code_to_button(event->code);
    if (PERIPHERALS_BUTTON_COUNT == button) {
        return;
    }

    pressed = (INPUT_RELEASED != event->value);
    atomic_set_bit_to(&button_states, (int)button, pressed);

    LOG_INF("Button %u: %s", (unsigned int)button, (true == pressed) ? ("PRESSED") : ("RELEASED"));
}

/**
 * @brief Read a single sample from the specified ADC channel.
 * @param[in] adc ADC channel specification.
 * @param[out] sample Pointer to the raw ADC sample.
 * @return 0 on success, negative errno on failure.
 */
static int adc_sample_get(const struct adc_dt_spec *const adc, uint16_t *const sample)
{
    uint16_t raw_sample = 0U;
    struct adc_sequence sequence = {
        .buffer = &raw_sample,
        .buffer_size = sizeof(raw_sample),
    };

    int ret = 0;

    if ((NULL == adc) || (NULL == sample)) {
        return -EINVAL;
    }

    ret = adc_sequence_init_dt(adc, &sequence);
    if (0 != ret) {
        return ret;
    }

    ret = k_mutex_lock(&adc_mutex, K_FOREVER);
    if (0 != ret) {
        return ret;
    }

    ret = adc_channel_setup_dt(adc);
    if (0 == ret) {
        ret = adc_read_dt(adc, &sequence);
    }

    (void)k_mutex_unlock(&adc_mutex);

    if (0 == ret) {
        *sample = raw_sample;
    }

    return ret;
}


/*****************************************************************************
                        PUBLIC FUNCTION IMPLEMENTATIONS
*****************************************************************************/
int peripherals_init(void)
{
    int ret = 0;

    if (true != gpio_is_ready_dt(&led_gpio)) {
        LOG_ERR("LED GPIO device not ready");
        return -ENODEV;
    }

    if (true != device_is_ready(buttons_dev)) {
        LOG_ERR("Buttons device not ready");
        return -ENODEV;
    }

    if (true != device_is_ready(joystick_dev)) {
        LOG_ERR("Joystick device not ready");
        return -ENODEV;
    }

    if (true != pwm_is_ready_dt(&buzzer_pwm)) {
        LOG_ERR("Buzzer PWM device is not ready");
        return -ENODEV;
    }

    if (true != device_is_ready(accelerometer_dev)) {
        LOG_ERR("Accelerometer device is not ready");
        return -ENODEV;
    }

    if (true != adc_is_ready_dt(&microphone_adc)) {
        LOG_ERR("Microphone ADC device is not ready");
        return -ENODEV;
    }

    if (true != adc_is_ready_dt(&light_adc)) {
        LOG_ERR("Light sensor ADC device is not ready");
        return -ENODEV;
    }

    ret = gpio_pin_configure_dt(&led_gpio, GPIO_OUTPUT_INACTIVE);
    if (0 != ret) {
        LOG_ERR("LED GPIO configuration failed: %d", ret);
        return ret;
    }

    ret = pwm_set_pulse_dt(&buzzer_pwm, 0U);
    if (0 != ret) {
        LOG_ERR("Buzzer initialization failed: %d", ret);
        return ret;
    }

    ret = adc_channel_setup_dt(&microphone_adc);
    if (0 != ret) {
        LOG_ERR("Microphone ADC configuration failed: %d", ret);
        return ret;
    }

    ret = adc_channel_setup_dt(&light_adc);
    if (0 != ret) {
        LOG_ERR("Light sensor ADC configuration failed: %d", ret);
        return ret;
    }

    initialized = true;
    LOG_INF("Onboard peripherals initialized");

    return 0;
}

int peripherals_led_set(bool enabled)
{
    if (true != initialized) {
        return -ENODEV;
    }

    return gpio_pin_set_dt(&led_gpio, (int)enabled);
}

int peripherals_led_toggle(void)
{
    if (true != initialized) {
        return -ENODEV;
    }

    return gpio_pin_toggle_dt(&led_gpio);
}

int peripherals_buzzer_start(uint32_t frequency)
{
    uint32_t period = 0U;
    uint32_t pulse = 0U;

    if (true != initialized) {
        return -ENODEV;
    }

    if (0U == frequency) {
        return -EINVAL;
    }

    period = PWM_HZ(frequency);
    pulse = period / BUZZER_DUTY_CYCLE_DIVISOR;

    if (0U == pulse) {
        return -EINVAL;
    }

    return pwm_set_dt(&buzzer_pwm, period, pulse);
}

int peripherals_buzzer_stop(void)
{
    if (true != initialized) {
        return -ENODEV;
    }

    return pwm_set_pulse_dt(&buzzer_pwm, 0U);
}

int peripherals_acceleration_get(peripherals_acceleration_t *const acceleration)
{
    struct sensor_value values[3] = {0};
    int ret = 0;

    if (true != initialized) {
        return -ENODEV;
    }

    if (NULL == acceleration) {
        return -EINVAL;
    }

    ret = sensor_sample_fetch(accelerometer_dev);
    if (0 != ret) {
        return ret;
    }

    ret = sensor_channel_get(accelerometer_dev, SENSOR_CHAN_ACCEL_XYZ, values);
    if (0 != ret) {
        return ret;
    }

    acceleration->x = sensor_value_to_float(&values[0]);
    acceleration->y = sensor_value_to_float(&values[1]);
    acceleration->z = sensor_value_to_float(&values[2]);

    return 0;
}

bool peripherals_button_is_pressed(peripherals_button_t button)
{
    bool pressed = false;

    if ((true == initialized) && 
        ((uint32_t)PERIPHERALS_BUTTON_COUNT > (uint32_t)button)) {
        pressed = atomic_test_bit(&button_states, (int)button);
    }

    return pressed;
}

int peripherals_microphone_get(uint16_t *const sample)
{
    if (true != initialized) {
        return -ENODEV;
    }

    return adc_sample_get(&microphone_adc, sample);
}


int peripherals_light_get(uint16_t *const sample)
{
    if (true != initialized) {
        return -ENODEV;
    }

    return adc_sample_get(&light_adc, sample);
}
