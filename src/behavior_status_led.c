// SPDX-License-Identifier: MIT

#define DT_DRV_COMPAT osk54_behavior_status_led

#include <drivers/behavior.h>
#include "status_led.h"

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)
static int status_led_pressed(struct zmk_behavior_binding *binding,
                              struct zmk_behavior_binding_event event) {
    ARG_UNUSED(binding);
    ARG_UNUSED(event);
    return osk54_status_led_set(true);
}

static int status_led_released(struct zmk_behavior_binding *binding,
                               struct zmk_behavior_binding_event event) {
    ARG_UNUSED(binding);
    ARG_UNUSED(event);
    return osk54_status_led_set(false);
}

static const struct behavior_driver_api status_led_driver_api = {
    .binding_pressed = status_led_pressed,
    .binding_released = status_led_released,
    .locality = BEHAVIOR_LOCALITY_GLOBAL,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &status_led_driver_api);
#endif
