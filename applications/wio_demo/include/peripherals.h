/**
 * @file peripherals.h
 * @brief Onboard peripheral control.
 *
 * Provides a unified interface for the onboard LED,
 * buzzer, accelerometer, buttons and joystick.
 */

#ifndef PERIPHERALS_H
#define PERIPHERALS_H

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdint.h>


/*****************************************************************************
                       PUBLIC DEFINES / MACROS / ENUMS
*****************************************************************************/
typedef enum {
    PERIPHERALS_BUTTON_1 = 0,
    PERIPHERALS_BUTTON_2,
    PERIPHERALS_BUTTON_3,
    PERIPHERALS_JOYSTICK_UP,
    PERIPHERALS_JOYSTICK_DOWN,
    PERIPHERALS_JOYSTICK_LEFT,
    PERIPHERALS_JOYSTICK_RIGHT,
    PERIPHERALS_JOYSTICK_SELECT,
    PERIPHERALS_BUTTON_COUNT
} peripherals_button_t;

typedef struct {
    float x;
    float y;
    float z;
} peripherals_acceleration_t;


/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/
/**
 * @brief Initialize onboard peripherals.
 * @return 0 on success, negative errno on failure.
 */
int peripherals_init(void);

/**
 * @brief Set the onboard LED state.
 * @param enabled True to enable the LED.
 * @return 0 on success, negative errno on failure.
 */
int peripherals_led_set(bool enabled);

/**
 * @brief Toggle the onboard LED state.
 * @return 0 on success, negative errno on failure.
 */
int peripherals_led_toggle(void);

/**
 * @brief Get the current button state.
 * @param button Button or joystick identifier.
 * @return True if pressed, false otherwise.
 */
int peripherals_buzzer_start(uint32_t frequency);


int peripherals_buzzer_stop(void);

int peripherals_acceleration_get(peripherals_acceleration_t *const acceleration);

bool peripherals_button_is_pressed(peripherals_button_t button);

#endif // PERIPHERALS_H
