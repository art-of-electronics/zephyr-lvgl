/**
 * @file usb_bootloader.h
 * @brief USB CDC ACM bootloader activation.
 */

#ifndef USB_BOOTLOADER_H
#define USB_BOOTLOADER_H

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/

/*****************************************************************************
                       PUBLIC DEFINES / MACROS / ENUMS
*****************************************************************************/

/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/
/**
 * @brief Initialize USB CDC ACM and bootloader support.
 * @return 0 on success, negative errno on failure.
 */
int usb_bootloader_init(void);

#endif // USB_BOOTLOADER_H
