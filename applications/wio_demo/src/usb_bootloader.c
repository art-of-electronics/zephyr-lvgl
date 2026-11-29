/**
 * @file usb_bootloader.c
 * @brief Event-driven USB bootloader activation.
 *
 * Implements the CDC ACM 1200 baud mechanism for
 * automatic activation of the Adafruit UF2 bootloader
 * on SAMD51-based devices.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <errno.h>
#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/usb/usbd.h>
#include <zephyr/logging/log.h>

#include "usb_bootloader.h"


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
LOG_MODULE_REGISTER(usb_bootloader, LOG_LEVEL_INF);

/* Bootloader configuration. */
#define BOOTLOADER_BAUD_RATE        (1200U)
#define BOOTLOADER_MAGIC            (0xF01669EFUL)

#define SRAM_END_ADDRESS            \
    (DT_REG_ADDR(DT_NODELABEL(sram0)) + DT_REG_SIZE(DT_NODELABEL(sram0)))

/* USB device configuration. */
#define USB_VENDOR_ID               (0x2FE3U)
#define USB_PRODUCT_ID              (0x0004U)
#define USB_CONFIGURATION_ID        (1U)
#define USB_MAX_POWER               (125U)

#define USB_DEVICE_SUBCLASS         (0x02U)
#define USB_DEVICE_PROTOCOL         (0x01U)

#define USB_MANUFACTURER            "Zephyr Multiverse"
#define USB_PRODUCT                 "Wio Terminal"
#define USB_CONFIGURATION_NAME      "CDC ACM Configuration"
#define USB_CDC_ACM_CLASS_NAME      "cdc_acm_0"


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
/* CDC ACM device. */
static const struct device *const cdc_dev = DEVICE_DT_GET_ONE(zephyr_cdc_acm_uart);

/* USB device context and descriptors. */
USBD_DEVICE_DEFINE(usb_ctx, DEVICE_DT_GET(DT_NODELABEL(zephyr_udc0)),
                   USB_VENDOR_ID, USB_PRODUCT_ID);
USBD_DESC_LANG_DEFINE(usb_lang);
USBD_DESC_MANUFACTURER_DEFINE(usb_manufacturer, USB_MANUFACTURER);
USBD_DESC_PRODUCT_DEFINE( usb_product, USB_PRODUCT);

#if defined(CONFIG_HWINFO)
USBD_DESC_SERIAL_NUMBER_DEFINE(usb_serial);
#endif

USBD_DESC_CONFIG_DEFINE(usb_config_desc, USB_CONFIGURATION_NAME);
USBD_CONFIGURATION_DEFINE(usb_config, 0U, USB_MAX_POWER, &usb_config_desc);


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
/**
 * @brief Enter the Adafruit UF2 bootloader.
 * @note Writes the bootloader magic value to the last word of SRAM and performs a system reset.
 */
static void bootloader_enter(void)
{
    volatile uint32_t *const magic = (volatile uint32_t *)(SRAM_END_ADDRESS - sizeof(uint32_t));
    *magic = BOOTLOADER_MAGIC;

    sys_reboot(SYS_REBOOT_COLD);
}

/**
 * @brief Handle USB device notifications.
 * @note Activates the bootloader when the host sets the CDC ACM baud rate to 1200 baud.
 */
static void usb_msg_callback(struct usbd_context *const ctx, const struct usbd_msg *const msg)
{
    uint32_t baud_rate = 0U;
    int ret = 0;

    ARG_UNUSED(ctx);

    if (USBD_MSG_CDC_ACM_LINE_CODING != msg->type) {
        return;
    }

    if (cdc_dev != msg->dev) {
        return;
    }

    ret = uart_line_ctrl_get(msg->dev, UART_LINE_CTRL_BAUD_RATE, &baud_rate);
    if (0 != ret) {
        LOG_ERR("Failed to read CDC ACM baud rate: %d", ret);
        return;
    }

    if (BOOTLOADER_BAUD_RATE == baud_rate) {
        bootloader_enter();
    }
}

/**
 * @brief Initialize USB device descriptors.
 * @return 0 on success, negative errno on failure.
 */
static int usb_descriptors_init(void)
{
    int ret = 0;

    ret = usbd_add_descriptor(&usb_ctx, &usb_lang);
    if (0 != ret) {
        return ret;
    }

    ret = usbd_add_descriptor(&usb_ctx, &usb_manufacturer);
    if (0 != ret) {
        return ret;
    }

    ret = usbd_add_descriptor(&usb_ctx, &usb_product);
    if (0 != ret) {
        return ret;
    }

#if defined(CONFIG_HWINFO)
    ret = usbd_add_descriptor(&usb_ctx, &usb_serial);
    if (0 != ret) {
        return ret;
    }
#endif

    return 0;
}

/**
 * @brief Initialize the USB device configuration.
 * @return 0 on success, negative errno on failure.
 */
static int usb_configuration_init(void)
{
    int ret = 0;

    ret = usbd_add_configuration(&usb_ctx, USBD_SPEED_FS, &usb_config);
    if (0 != ret) {
        return ret;
    }

    ret = usbd_register_class(&usb_ctx, USB_CDC_ACM_CLASS_NAME,
                              USBD_SPEED_FS, USB_CONFIGURATION_ID);
    if (0 != ret) {
        return ret;
    }

    ret = usbd_device_set_code_triple(&usb_ctx, USBD_SPEED_FS, USB_BCC_MISCELLANEOUS, 
                                      USB_DEVICE_SUBCLASS,USB_DEVICE_PROTOCOL);

    return ret;
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
int usb_bootloader_init(void)
{
    int ret = 0;

    if (false == device_is_ready(cdc_dev)) {
        return -ENODEV;
    }

    ret = usb_descriptors_init();
    if (0 != ret) {
        LOG_ERR("USB descriptors initialization failed: %d", ret);
        return ret;
    }

    ret = usb_configuration_init();
    if (0 != ret) {
        LOG_ERR("USB configuration failed: %d", ret);
        return ret;
    }

    ret = usbd_msg_register_cb(&usb_ctx, usb_msg_callback);
    if (0 != ret) {
        LOG_ERR("USB callback registration failed: %d", ret);
        return ret;
    }

    ret = usbd_init(&usb_ctx);
    if (0 != ret) {
        LOG_ERR("USB initialization failed: %d", ret);
        return ret;
    }

    ret = usbd_enable(&usb_ctx);
    if (0 != ret) {
        LOG_ERR("USB activation failed: %d", ret);
        return ret;
    }

    LOG_INF("USB bootloader support initialized");

    return 0;
}
