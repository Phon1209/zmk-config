// SPDX-License-Identifier: MIT

#define DT_DRV_COMPAT osk54_behavior_status_led

#include <drivers/behavior.h>
#include <errno.h>
#include <stdbool.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/iterable_sections.h>
#include <zephyr/sys/atomic.h>
#include <zmk/activity.h>
#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <zmk/ble.h>
#include <zmk/split/transport/central.h>
#else
#include <zmk/split/bluetooth/peripheral.h>
#endif

LOG_MODULE_REGISTER(osk54_status_led, CONFIG_ZMK_LOG_LEVEL);

static const struct gpio_dt_spec red = GPIO_DT_SPEC_GET(DT_ALIAS(osk54_red_led), gpios);
static const struct gpio_dt_spec green = GPIO_DT_SPEC_GET(DT_ALIAS(osk54_green_led), gpios);
static const struct gpio_dt_spec blue = GPIO_DT_SPEC_GET(DT_ALIAS(osk54_blue_led), gpios);
static bool ready;
static bool state_known;
static bool previous_split;
static bool previous_host;
static int64_t flash_until;
static atomic_t status_held;

static bool split_connected(void) {
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    // Read ZMK's transport status without replacing its internal callback.
    STRUCT_SECTION_FOREACH(zmk_split_transport_central, transport) {
        if (!transport->api->get_status) {
            continue;
        }
        struct zmk_split_transport_status status = transport->api->get_status();
        if (status.available && status.enabled &&
            status.connections == ZMK_SPLIT_TRANSPORT_CONNECTIONS_STATUS_ALL_CONNECTED) {
            return true;
        }
    }
    return false;
#else
    return zmk_split_bt_peripheral_is_connected();
#endif
}

static void all_off(void) {
    gpio_pin_set_dt(&red, 0);
    gpio_pin_set_dt(&green, 0);
    gpio_pin_set_dt(&blue, 0);
}

static void update_leds(struct k_work *work);
K_WORK_DELAYABLE_DEFINE(led_work, update_leds);

static void update_leds(struct k_work *work) {
    ARG_UNUSED(work);
    if (zmk_activity_get_state() == ZMK_ACTIVITY_SLEEP) {
        all_off();
        state_known = false;
        atomic_set(&status_held, 0);
        return;
    }

    // Flash the current state for 500 ms at startup and on connection changes.
    // Continue polling silently so transitions are detected within 100 ms.
    bool linked = split_connected();
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    bool host = zmk_ble_active_profile_is_connected();
#else
    bool host = false;
    bool lost_link = state_known && previous_split && !linked;
#endif
    int64_t now = k_uptime_get();
    if (!state_known || linked != previous_split || host != previous_host) {
        state_known = true;
        previous_split = linked;
        previous_host = host;
        flash_until = now + 500;
    }
    bool held = atomic_get(&status_held);
    // Holding shows live status continuously; releasing ends that display.
    if (held) {
        flash_until = now;
    }
    bool flashing = held || now < flash_until;
    gpio_pin_set_dt(&green, flashing && linked);
    gpio_pin_set_dt(&red, flashing && !linked);
    gpio_pin_set_dt(&blue, flashing && host);
#if !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    if (lost_link) {
        // The central cannot send a release over a disconnected split link.
        atomic_set(&status_held, 0);
    }
#endif
    k_work_reschedule(&led_work, K_MSEC(100));
}

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)
static int status_led_pressed(struct zmk_behavior_binding *binding,
                              struct zmk_behavior_binding_event event) {
    ARG_UNUSED(binding);
    ARG_UNUSED(event);
    if (!ready) {
        return -ENODEV;
    }
    // Let the worker own the connection snapshot and flash deadline.
    atomic_set(&status_held, 1);
    k_work_reschedule(&led_work, K_NO_WAIT);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int status_led_released(struct zmk_behavior_binding *binding,
                               struct zmk_behavior_binding_event event) {
    ARG_UNUSED(binding);
    ARG_UNUSED(event);
    atomic_set(&status_held, 0);
    if (ready) {
        k_work_reschedule(&led_work, K_NO_WAIT);
    }
    return ZMK_BEHAVIOR_OPAQUE;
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

static int activity_changed(const zmk_event_t *event) {
    ARG_UNUSED(event);
    if (ready) {
        if (zmk_activity_get_state() == ZMK_ACTIVITY_SLEEP) {
            // ZMK may power off before queued work can run.
            k_work_cancel_delayable(&led_work);
            all_off();
            state_known = false;
            atomic_set(&status_held, 0);
        } else {
            k_work_reschedule(&led_work, K_NO_WAIT);
        }
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(osk54_status_led, activity_changed);
ZMK_SUBSCRIPTION(osk54_status_led, zmk_activity_state_changed);

static int status_led_init(void) {
    const struct gpio_dt_spec *leds[] = {&red, &green, &blue};
    for (size_t i = 0; i < ARRAY_SIZE(leds); i++) {
        if (!gpio_is_ready_dt(leds[i])) {
            LOG_ERR("Onboard LED GPIO is not ready");
            return -ENODEV;
        }
        int err = gpio_pin_configure_dt(leds[i], GPIO_OUTPUT_INACTIVE);
        if (err < 0) {
            LOG_ERR("Cannot configure onboard LED (%d)", err);
            return err;
        }
    }
    ready = true;
    k_work_reschedule(&led_work, K_NO_WAIT);
    return 0;
}

SYS_INIT(status_led_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
