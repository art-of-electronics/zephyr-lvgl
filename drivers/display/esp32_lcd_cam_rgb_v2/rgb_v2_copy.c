/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <zephyr/sys/util.h>

#include "rgb_v2_copy.h"


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
#define RGB_V2_PIE_ALIGNMENT    (16U)
#define RGB_V2_TEST_BYTES       (256U)
#define RGB_V2_TEST_GUARD       (16U)

#if defined(CONFIG_ESP32_LCD_RGB_V2_COPY_PIE)
/* CPENABLE[3] selects the ESP32-S3 TIE/PIE coprocessor. */
#define RGB_V2_PIE_CP_MASK      BIT(3)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/

/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
extern void rgb_v2_pie_copy_aligned16(void *destination, const void *source, size_t size);

static void rgb_v2_pie_copy(void *destination, const void *source, size_t size)
{
    uint32_t original_cpenable = 0U;
    uint32_t enabled_cpenable = 0U;

    __asm__ volatile("rsr.cpenable %0" : "=r"(original_cpenable));
    enabled_cpenable = original_cpenable | RGB_V2_PIE_CP_MASK;

    if (enabled_cpenable != original_cpenable) {
        __asm__ volatile("wsr.cpenable %0\n\trsync" :: "r"(enabled_cpenable) : "memory");
    }

    rgb_v2_pie_copy_aligned16(destination, source, size);

    if (enabled_cpenable != original_cpenable) {
        __asm__ volatile("wsr.cpenable %0\n\trsync" :: "r"(original_cpenable) : "memory");
    }
}
#endif


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
void rgb_v2_copy_bounce(void *destination, const void *source, size_t size)
{
#if defined(CONFIG_ESP32_LCD_RGB_V2_COPY_PIE)
    if ((0U != size) &&
        (0U == (((uintptr_t)destination | (uintptr_t)source | size) &
                (RGB_V2_PIE_ALIGNMENT - 1U)))) {
        rgb_v2_pie_copy(destination, source, size);
        return;
    }
#endif
    memcpy(destination, source, size);
}

int rgb_v2_copy_self_test(void)
{
#if defined(CONFIG_ESP32_LCD_RGB_V2_COPY_PIE)
    uint8_t source[RGB_V2_TEST_BYTES] __aligned(RGB_V2_PIE_ALIGNMENT) = {0};
    uint8_t destination[RGB_V2_TEST_BYTES] __aligned(RGB_V2_PIE_ALIGNMENT) = {0};
    const size_t test_sizes[] = {16U, 32U, 48U, 64U, 128U, 240U};
    size_t i = 0U;
    size_t j = 0U;

    for (i = 0U; i < RGB_V2_TEST_BYTES; ++i) {
        source[i] = (uint8_t)(((i * 37U) + 11U) & UINT8_MAX);
    }

    for (i = 0U; i < ARRAY_SIZE(test_sizes); ++i) {
        memset(destination, 0xA5, sizeof(destination));
        rgb_v2_copy_bounce(destination, source, test_sizes[i]);

        if (0 != memcmp(destination, source, test_sizes[i])) {
            return -EIO;
        }
        for (j = test_sizes[i]; j < RGB_V2_TEST_BYTES; ++j) {
            if (0xA5U != destination[j]) {
                return -EOVERFLOW;
            }
        }
    }

    /* Verify unaligned source and destination use the generic path. */
    memset(destination, 0xA5, sizeof(destination));
    rgb_v2_copy_bounce(&destination[1], &source[1], RGB_V2_TEST_BYTES - RGB_V2_TEST_GUARD - 1U);
    if (0 != memcmp(&destination[1], &source[1], RGB_V2_TEST_BYTES - RGB_V2_TEST_GUARD - 1U)) {
        return -EIO;
    }
#endif
    return 0;
}
