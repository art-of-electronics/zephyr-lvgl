/**
 * @file performance.h
 * @brief LVGL rendering and animation performance monitoring.
 */

#ifndef PERFORMANCE_H
#define PERFORMANCE_H

/**
 * @brief Initialize display performance monitoring.
 * @return 0 on success, negative errno on failure.
 */
int performance_init(void);

/**
 * @brief Execute and measure the LVGL timer handler.
 */
void performance_lvgl_process(void);

/**
 * @brief Register a completed animation update.
 */
void performance_animation_update(void);

/**
 * @brief Report and reset periodic performance statistics.
 */
void performance_report(void);

#endif // PERFORMANCE_H