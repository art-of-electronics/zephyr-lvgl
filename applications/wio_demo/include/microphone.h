/**
 * @file microphone.h
 * @brief Microphone-based sound event detection.
 */

#ifndef MICROPHONE_H
#define MICROPHONE_H

#include <stdbool.h>

/**
 * @brief Enable or disable microphone event detection.
 * @param[in] enabled Detection enable state.
 */
void microphone_enable(bool enabled);

/**
 * @brief Temporarily suppress microphone event detection.
 */
void microphone_suppress(void);

/**
 * @brief Retrieve and clear a pending microphone event.
 * @return true if a sound event was detected, false otherwise.
 */
bool microphone_event_get(void);

#endif // MICROPHONE_H
