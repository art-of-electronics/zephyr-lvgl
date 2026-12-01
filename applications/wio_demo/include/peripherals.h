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
 * @param [in] enabled True to enable the LED.
 * @return 0 on success, negative errno on failure.
 */
int peripherals_led_set(bool enabled);

/**
 * @brief Toggle the onboard LED state.
 * @return 0 on success, negative errno on failure.
 */
int peripherals_led_toggle(void);

/**
 * @brief Start the onboard buzzer at the specified frequency.
 * @param [in] frequency Buzzer frequency in Hz.
 * @return 0 on success, negative errno on failure.
 */
int peripherals_buzzer_start(uint32_t frequency);

/**
 * @brief Stop the onboard buzzer.
 * @return 0 on success, negative errno on failure.
 */
int peripherals_buzzer_stop(void);

/**
 * @brief Read the current three-axis acceleration.
 * @param [out] acceleration Pointer to the acceleration output structure.
 * @return 0 on success, negative errno on failure.
 */
int peripherals_acceleration_get(peripherals_acceleration_t *const acceleration);

/**
 * @brief Check whether the specified button is currently pressed.
 * @param [in] button Button or joystick input identifier.
 * @return true if the input is pressed, false otherwise.
 */
bool peripherals_button_is_pressed(peripherals_button_t button);

/**
 * @brief Read the current onboard microphone sample.
 * @param[out] sample Pointer to the raw 12-bit ADC sample (0-4095).
 * @return 0 on success, negative errno on failure.
 */
int peripherals_microphone_get(uint16_t *const sample);

/**
 * @brief Read the current ambient light sensor sample.
 * @param[out] sample Pointer to the raw 12-bit ADC sample (0-4095).
 * @return 0 on success, negative errno on failure.
 */
int peripherals_light_get(uint16_t *const sample);

#endif // PERIPHERALS_H
