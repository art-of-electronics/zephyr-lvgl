#ifndef RGB_V2_COPY_H
#define RGB_V2_COPY_H

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stddef.h>


/*****************************************************************************
                       PUBLIC DEFINES / MACROS / ENUMS
*****************************************************************************/

/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/
/**
 * @brief Copy one framebuffer segment into an SRAM bounce buffer.
 * @param destination Pointer to the internal SRAM destination.
 * @param source      Pointer to the PSRAM source.
 * @param size        Number of bytes to copy.
 *
 * @note The PIE implementation uses 16-byte vector accesses only
 *       when both addresses and the size are 16-byte aligned. Other cases
 *       use memcpy(). The caller must provide nonoverlapping buffers.
 */
void rgb_v2_copy_bounce(void *destination, const void *source, size_t size);

/**
 * @brief Verify the selected bounce-copy implementation at startup.
 * @return 0 on success, or a negative errno value on failure.
 */
int rgb_v2_copy_self_test(void);

#endif // RGB_V2_COPY_H
