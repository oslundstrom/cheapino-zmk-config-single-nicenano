/*
 * Arduino-style "1200 baud touch": when the host sets the CDC ACM (USB log)
 * port to 1200 baud, reboot into the bootloader, the same way &bootloader
 * does (retention boot mode → Adafruit UF2 bootloader on the nice!nano).
 * Lets the PC put a plugged-in half into flashing mode, e.g.
 *     stty -F /dev/ttyACMx 1200
 *
 * Not used on the PCA10059 dongle: its stock Nordic open bootloader only
 * enters DFU on a pin reset (RESET button). Tested 2026-12-02: GPREGRET=0xB1
 * survived a soft reset untouched, so the bootloader never checks it.
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/init.h>
#include <zephyr/drivers/uart/cdc_acm.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/retention/bootmode.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define MAGIC_BAUD 1200

static void reboot_to_bootloader(struct k_work *work) {
    int ret = bootmode_set(BOOT_MODE_TYPE_BOOTLOADER);
    if (ret < 0) {
        LOG_ERR("1200 baud touch: failed to set boot mode (%d)", ret);
        return;
    }
    sys_reboot(SYS_REBOOT_WARM);
}

static K_WORK_DELAYABLE_DEFINE(reboot_work, reboot_to_bootloader);

static void dte_rate_changed(const struct device *dev, uint32_t rate) {
    if (rate == MAGIC_BAUD) {
        LOG_INF("1200 baud touch: rebooting to bootloader");
        /* Let the SET_LINE_CODING control transfer complete first. */
        k_work_schedule(&reboot_work, K_MSEC(100));
    }
}

#define CDC_ACM_NODE DT_COMPAT_GET_ANY_STATUS_OKAY(zephyr_cdc_acm_uart)

static int usb_1200_bootloader_init(void) {
    const struct device *cdc = DEVICE_DT_GET(CDC_ACM_NODE);

    if (!device_is_ready(cdc)) {
        LOG_WRN("1200 baud touch: CDC ACM device not ready");
        return 0;
    }
    return cdc_acm_dte_rate_callback_set(cdc, dte_rate_changed);
}

SYS_INIT(usb_1200_bootloader_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
