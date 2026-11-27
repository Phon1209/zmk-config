// SPDX-License-Identifier: MIT

#include <errno.h>
#include <stdbool.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/iterable_sections.h>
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
static unsigned int phase;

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
        phase = 0;
        return;
    }

    // Keep connected channels continuously on. Only disconnected red pulses:
    // 100 ms on, 1900 ms off. Polling updates connection changes within 100 ms.
    bool linked = split_connected();
    gpio_pin_set_dt(&green, linked);
    gpio_pin_set_dt(&red, !linked && phase == 0);
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    gpio_pin_set_dt(&blue, zmk_ble_active_profile_is_connected());
#else
    gpio_pin_set_dt(&blue, 0);
#endif
    phase = linked ? 0 : (phase + 1) % 20;
    k_work_reschedule(&led_work, K_MSEC(100));
}

static int activity_changed(const zmk_event_t *event) {
    ARG_UNUSED(event);
    if (ready) {
        // The worker turns LEDs off and stops scheduling when asleep.
        // An activity event restarts it on wake without changing sleep policy.
        k_work_reschedule(&led_work, K_NO_WAIT);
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
