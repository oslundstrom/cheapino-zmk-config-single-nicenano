/*
 * When ZMK's idle timer decides to deep-sleep (ZMK_ACTIVITY_SLEEP), power off
 * through zmk_pm_soft_off() so the soft-off wakeup sources get armed.
 * The stock sleep path calls sys_poweroff() without arming them.
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/pm.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

static int sleep_soft_off_listener(const zmk_event_t *eh) {
    const struct zmk_activity_state_changed *ev = as_zmk_activity_state_changed(eh);

    if (ev != NULL && ev->state == ZMK_ACTIVITY_SLEEP) {
        LOG_INF("Idle sleep: entering soft-off with wakeup keys armed");
        int err = zmk_pm_soft_off(); /* does not return on success */
        LOG_ERR("zmk_pm_soft_off failed (%d)", err);
    }

    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(cheapino_sleep_soft_off, sleep_soft_off_listener);
ZMK_SUBSCRIPTION(cheapino_sleep_soft_off, zmk_activity_state_changed);
