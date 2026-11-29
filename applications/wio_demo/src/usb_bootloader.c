#include <errno.h>
#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/reboot.h>

#include "usb_bootloader.h"

#define BOOTLOADER_BAUD_RATE        (1200U)
#define BOOTLOADER_MAGIC            (0xF01669EFUL)
#define BOOTLOADER_POLL_PERIOD_MS   (10U)

#define SRAM_END_ADDRESS            \
    (DT_REG_ADDR(DT_NODELABEL(sram0)) + DT_REG_SIZE(DT_NODELABEL(sram0)))

static const struct device *const cdc_dev = DEVICE_DT_GET_ONE(zephyr_cdc_acm_uart);

static void bootloader_poll(struct k_work *work);

static K_WORK_DELAYABLE_DEFINE(bootloader_work, bootloader_poll);

static void bootloader_enter(void)
{
    volatile uint32_t *const magic = (volatile uint32_t *)(SRAM_END_ADDRESS - sizeof(uint32_t));
    *magic = BOOTLOADER_MAGIC;

    sys_reboot(SYS_REBOOT_COLD);
}

static void bootloader_poll(struct k_work *work)
{
    uint32_t baud_rate = 0U;
    int ret = 0;

    ARG_UNUSED(work);

    ret = uart_line_ctrl_get(cdc_dev, UART_LINE_CTRL_BAUD_RATE, &baud_rate);
    if ((0 == ret) && (BOOTLOADER_BAUD_RATE == baud_rate))
    {
        bootloader_enter();
    }

    (void)k_work_reschedule(&bootloader_work, K_MSEC(BOOTLOADER_POLL_PERIOD_MS));
}

int usb_bootloader_init(void)
{
    if (false == device_is_ready(cdc_dev))
    {
        return -ENODEV;
    }

    (void)k_work_schedule(&bootloader_work, K_MSEC(BOOTLOADER_POLL_PERIOD_MS));

    return 0;
}
