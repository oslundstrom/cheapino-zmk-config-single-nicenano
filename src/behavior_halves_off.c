/*
 * &halves_off: turn off both halves of the dongle split, keep the dongle on.
 *
 * ZMK's &soft_off is global and also powers off the central; a dongle in
 * soft-off can only be woken by replugging it. This behavior has the same
 * global locality, so the dongle forwards it to every peripheral, but only
 * peripherals act on it. Peripherals turn off on press (like &soft_off's
 * split-peripheral-off-on-press) and wake via the configured soft-off wakers.
 *
 * SPDX-License-Identifier: MIT
 */

#define DT_DRV_COMPAT zmk_behavior_halves_off

#include <zephyr/device.h>
#include <drivers/behavior.h>
#include <zephyr/logging/log.h>

#include <zmk/behavior.h>
#include "cheapino_soft_off.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define IS_SPLIT_PERIPHERAL                                                                        \
    (IS_ENABLED(CONFIG_ZMK_SPLIT) && !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL))

static int on_keymap_binding_pressed(struct zmk_behavior_binding *binding,
                                     struct zmk_behavior_binding_event event) {
#if IS_SPLIT_PERIPHERAL && IS_ENABLED(CONFIG_ZMK_PM_SOFT_OFF)
    LOG_INF("halves_off: entering soft-off");
    cheapino_soft_off(); /* powers off, or reboots on failure */
#endif
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_keymap_binding_released(struct zmk_behavior_binding *binding,
                                      struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_halves_off_driver_api = {
    .binding_pressed = on_keymap_binding_pressed,
    .binding_released = on_keymap_binding_released,
    .locality = BEHAVIOR_LOCALITY_GLOBAL,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

#define BHO_INST(n)                                                                                \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, NULL, POST_KERNEL,                                \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &behavior_halves_off_driver_api);

DT_INST_FOREACH_STATUS_OKAY(BHO_INST)
