/*
 * Soft-off with failure diagnostics. Mirrors zmk_pm_soft_off() (app/src/pm.c):
 *   1. suspend every device (errors ignored), disabling kscan-as-wakeup;
 *   2. arm the zmk,soft-off-wakeup-sources (here: thumb-key wakers);
 *   3. suspend remaining devices, checking errors;
 *   4. sys_poweroff().
 * ZMK returns from step 3 on error and only resumes the devices from step 3,
 * which leaves BLE/kscan dead without powering off. Here we record the failing
 * device and reboot instead; the record is logged after the reboot.
 *
 * The kscan is NOT suspended through PM: ZMK's charlieplex driver
 * (kscan_charlieplex_pm_action) always calls interrupt_configure on SUSPEND,
 * even without interrupt-gpios, dereferencing a NULL GPIO port and faulting.
 * Instead scanning is stopped via the kscan API and its pins are disconnected
 * here; the wakeup triggers then take over the thumb pins.
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/init.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>
#include <zephyr/sys/poweroff.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/linker/section_tags.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/kscan.h>
#include <zephyr/fatal.h>
#include <zephyr/logging/log.h>

#include "cheapino_soft_off.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define FAIL_MAGIC 0x50FF0FF5

struct soft_off_failure {
    uint32_t magic;
    int err;
    char dev_name[40];
};

static __noinit struct soft_off_failure last_failure;

#if DT_HAS_COMPAT_STATUS_OKAY(zmk_soft_off_wakeup_sources)
#define DEVICE_WITH_SEP(node_id, prop, idx) DEVICE_DT_GET(DT_PROP_BY_IDX(node_id, prop, idx)),
static const struct device *wakers[] = {
    DT_FOREACH_PROP_ELEM(DT_INST(0, zmk_soft_off_wakeup_sources), wakeup_sources, DEVICE_WITH_SEP)};
#endif

#define KSCAN_NODE DT_CHOSEN(zmk_kscan)
#define KSCAN_GPIO_SPEC(idx, _) GPIO_DT_SPEC_GET_BY_IDX(KSCAN_NODE, gpios, idx)
static const struct device *const kscan_dev = DEVICE_DT_GET(KSCAN_NODE);
static const struct gpio_dt_spec kscan_gpios[] = {
    LISTIFY(DT_PROP_LEN(KSCAN_NODE, gpios), KSCAN_GPIO_SPEC, (, ))};

static void stop_kscan(void) {
    kscan_disable_callback(kscan_dev);
    /* Let an in-flight scan pass (we may run outside the system workqueue). */
    k_msleep(20);
    for (size_t i = 0; i < ARRAY_SIZE(kscan_gpios); i++) {
        gpio_pin_configure_dt(&kscan_gpios[i], GPIO_DISCONNECTED);
    }
}

static void fail_and_reboot(const struct device *dev, int err) {
    last_failure.magic = FAIL_MAGIC;
    last_failure.err = err;
    strncpy(last_failure.dev_name, dev ? dev->name : "?", sizeof(last_failure.dev_name) - 1);
    last_failure.dev_name[sizeof(last_failure.dev_name) - 1] = '\0';
    sys_reboot(SYS_REBOOT_WARM);
}

void cheapino_soft_off(void) {
    const struct device *devs;
    size_t count = z_device_get_all_static(&devs);

    /* 0. Stop the key scanner without PM (see header comment). */
    stop_kscan();

    /* 1. Suspend everything except the kscan, errors ignored as in ZMK. */
    for (size_t i = 0; i < count; i++) {
        const struct device *dev = &devs[i];
        if (dev == kscan_dev) {
            continue;
        }
        if (pm_device_wakeup_is_enabled(dev)) {
            pm_device_wakeup_enable(dev, false);
        }
        pm_device_action_run(dev, PM_DEVICE_ACTION_SUSPEND);
    }

#if DT_HAS_COMPAT_STATUS_OKAY(zmk_soft_off_wakeup_sources)
    /* 2. Arm the wakeup sources. */
    for (size_t i = 0; i < ARRAY_SIZE(wakers); i++) {
        pm_device_wakeup_enable(wakers[i], true);
        int ret = pm_device_action_run(wakers[i], PM_DEVICE_ACTION_RESUME);
        if (ret < 0 && ret != -EALREADY) {
            fail_and_reboot(wakers[i], ret);
        }
    }
#endif

    /* 3. Suspend whatever is left, checking errors (as zmk_pm_suspend_devices). */
    for (const struct device *dev = devs + count - 1; dev >= devs; dev--) {
        if (dev == kscan_dev) {
            continue;
        }
        if (!device_is_ready(dev) || pm_device_is_busy(dev) || pm_device_wakeup_is_enabled(dev) ||
            pm_device_runtime_is_enabled(dev)) {
            continue;
        }
        int ret = pm_device_action_run(dev, PM_DEVICE_ACTION_SUSPEND);
        if (ret == -ENOSYS || ret == -ENOTSUP || ret == -EALREADY) {
            continue;
        }
        if (ret < 0) {
            fail_and_reboot(dev, ret);
        }
    }

    /* 4. Off. Wakes (as a reset) on one of the armed wakeup keys. */
    sys_poweroff();
}

/*
 * Reboot instead of halting on a fatal error: a halted half looks "off" but
 * drains the battery and cannot be woken by its keys. The fault is recorded
 * and logged after the reboot, like a soft-off failure.
 */
void k_sys_fatal_error_handler(unsigned int reason, const struct arch_esf *esf) {
    ARG_UNUSED(esf);
    last_failure.magic = FAIL_MAGIC;
    last_failure.err = (int)reason;
    strncpy(last_failure.dev_name, "FATAL ERROR (reason=err)", sizeof(last_failure.dev_name) - 1);
    last_failure.dev_name[sizeof(last_failure.dev_name) - 1] = '\0';
    sys_reboot(SYS_REBOOT_COLD);
    CODE_UNREACHABLE;
}

/* Report a recorded failure a few times after boot, once the log port is up. */
static struct soft_off_failure reported;
static int report_count;

static void report_work_cb(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(report_work, report_work_cb);

static void report_work_cb(struct k_work *work) {
    LOG_ERR("soft-off failed before reboot: device '%s' refused suspend (err %d)",
            reported.dev_name, reported.err);
    if (++report_count < 6) {
        k_work_schedule(&report_work, K_SECONDS(10));
    }
}

static int report_init(void) {
    if (last_failure.magic == FAIL_MAGIC) {
        reported = last_failure;
        last_failure.magic = 0;
        k_work_schedule(&report_work, K_SECONDS(3));
    } else {
        LOG_INF("soft-off: no failure recorded");
    }
    return 0;
}

SYS_INIT(report_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
