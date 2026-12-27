/**
 * @file performance.h
 * @brief LVGL animation and rendering performance monitoring.
 */
#ifndef PERFORMANCE_H
#define PERFORMANCE_H

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdbool.h>
#include <stdint.h>
#include <lvgl.h>


/*****************************************************************************
                       PUBLIC DEFINES / MACROS / ENUMS
*****************************************************************************/

/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/
/**
 * @brief Initialize the performance overlay and display events.
 * @param[in] screen Parent screen.
 * @param[in] enable_print_report Enable periodic log reports.
 * @return 0 on success, negative errno on failure.
 */
int performance_init(lv_obj_t *screen, bool enable_print_report);

/**
 * @brief Record one LVGL handler invocation.
 * @param[in] elapsed_cycles Elapsed hardware cycles.
 */
void performance_record_lvgl_handler(uint32_t elapsed_cycles);

/** @brief Update the performance report when due. */
void performance_report(void);

/** @brief Record a completed LVGL refresh. */
void performance_frame_record(void);

/** @brief Record one animation update. */
void performance_animation_record(void);

#endif // PERFORMANCE_H
