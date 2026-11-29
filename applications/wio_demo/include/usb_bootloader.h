#ifndef USB_BOOTLOADER_H
#define USB_BOOTLOADER_H

/**
 * @file usb_bootloader.h
 * @brief USB-triggered bootloader activation.
 *
 * Provides automatic entry into the Adafruit UF2
 * bootloader using the CDC ACM 1200 baud mechanism.
 */

/**
 * @brief  Initialize USB bootloader monitoring.
 * @return 0 on success, negative errno on failure.
 */
int usb_bootloader_init(void);

#endif // USB_BOOTLOADER_H
