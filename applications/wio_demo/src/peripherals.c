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

#include <peripherals.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
LOG_MODULE_REGISTER(peripherals, LOG_LEVEL_INF);

#define LED_NODE        DT_ALIAS(led0)
#define BUTTONS_NODE    DT_NODELABEL(buttons)
#define JOYSTICK_NODE   DT_NODELABEL(joystick)

#define INPUT_RELEASED  (0)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
static const struct gpio_dt_spec led_gpio = GPIO_DT_SPEC_GET(LED_NODE, gpios);
static const struct device *const buttons_dev = DEVICE_DT_GET(BUTTONS_NODE);
static const struct device *const joystick_dev = DEVICE_DT_GET(JOYSTICK_NODE);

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
 * @param code Zephyr input event code.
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
 * @param event Input event.
 * @param user_data Optional callback user data.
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


/*****************************************************************************
                        PUBLIC FUNCTION IMPLEMENTATIONS
*****************************************************************************/
int peripherals_init(void)
{
    int ret = 0;

    if (false == gpio_is_ready_dt(&led_gpio)) {
        LOG_ERR("LED GPIO device not ready");
        return -ENODEV;
    }

    if (false == device_is_ready(buttons_dev)) {
        LOG_ERR("Buttons device not ready");
        return -ENODEV;
    }

    if (false == device_is_ready(joystick_dev)) {
        LOG_ERR("Joystick device not ready");
        return -ENODEV;
    }

    ret = gpio_pin_configure_dt(&led_gpio, GPIO_OUTPUT_INACTIVE);
    if (0 != ret) {
        LOG_ERR("LED GPIO configuration failed: %d", ret);
        return ret;
    }

    initialized = true;
    LOG_INF("Onboard peripherals initialized");

    return 0;
}

int peripherals_led_set(bool enabled)
{
    if (false == initialized) {
        return -ENODEV;
    }

    return gpio_pin_set_dt(&led_gpio, (int)enabled);
}

int peripherals_led_toggle(void)
{
    if (false == initialized) {
        return -ENODEV;
    }

    return gpio_pin_toggle_dt(&led_gpio);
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
