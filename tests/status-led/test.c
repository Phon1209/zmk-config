#include "common.h"
#include "../../src/status_led.c"
#include "../../src/behavior_status_led.c"

static void set_link(bool linked) {
    peripheral_connected = linked;
#if CONFIG_ZMK_SPLIT_ROLE_CENTRAL
    state = (struct zmk_split_transport_status){true, true, linked ? ZMK_SPLIT_TRANSPORT_CONNECTIONS_STATUS_ALL_CONNECTED : ZMK_SPLIT_TRANSPORT_CONNECTIONS_STATUS_DISCONNECTED};
#endif
}

static void check_output(bool red_on, bool green_on, bool blue_on) {
    assert(output[0] == red_on);
    assert(output[1] == green_on);
    assert(output[2] == (CONFIG_ZMK_SPLIT_ROLE_CENTRAL && blue_on));
}

int main(void) {
    struct zmk_behavior_binding binding = {0};
    struct zmk_behavior_binding_event event = {0};
    assert(status_led_driver_api.locality == BEHAVIOR_LOCALITY_GLOBAL);
    assert(status_led_driver_api.binding_pressed(&binding, event) == -ENODEV);
    assert(schedule_count == 0);
    usable = false;
    assert(status_led_init() < 0 && !ready);
    usable = true; fail_pin = 1;
    assert(status_led_init() < 0 && !ready);
    fail_pin = -1;
    assert(status_led_init() == 0 && ready);
    for (int linked = 0; linked <= 1; linked++) {
        for (int host = 0; host <= 1; host++) {
            set_link(linked); host_connected = host;
            activity = ZMK_ACTIVITY_ACTIVE; state_known = false;
            for (int tick = 0; tick < 40; tick++) {
                update_leds(NULL);
                check_output(!linked, tick < 5 && linked,
                             tick < 5 && host);
                assert(scheduled == 100);
                uptime += 100;
            }
            // Holding shows live status beyond the automatic flash duration.
            assert(status_led_driver_api.binding_pressed(&binding, event) == ZMK_BEHAVIOR_OPAQUE);
            assert(scheduled == 0);
            update_leds(NULL);
            check_output(!linked, linked, host);
            uptime += 2000; update_leds(NULL);
            check_output(!linked, linked, host);
            // Connection changes remain visible during the hold.
            set_link(!linked); host_connected = !host;
            update_leds(NULL);
            check_output(linked, !linked, !host);
            assert(status_led_driver_api.binding_released(&binding, event) == ZMK_BEHAVIOR_OPAQUE);
            assert(scheduled == 0);
            update_leds(NULL);
            check_output(linked, false, false);
            uptime += 1000; update_leds(NULL);
            check_output(linked, false, false);
            // A new hold must show the status again without a connection change.
            status_led_driver_api.binding_pressed(&binding, event);
            update_leds(NULL);
            check_output(linked, !linked, !host);
            status_led_driver_api.binding_released(&binding, event);
            update_leds(NULL);
            check_output(linked, false, false);
        }
    }
    // Losing the split clears the right hold but keeps its red warning on.
    set_link(true); host_connected = false; update_leds(NULL);
    status_led_driver_api.binding_pressed(&binding, event);
    update_leds(NULL);
    set_link(false); update_leds(NULL);
    uptime += 1000; update_leds(NULL);
    check_output(true, false, false);
    assert(atomic_get(&status_held) == CONFIG_ZMK_SPLIT_ROLE_CENTRAL);
    status_led_driver_api.binding_released(&binding, event);
    update_leds(NULL);
    check_output(true, false, false);
    set_link(true); update_leds(NULL);
    set_link(false); host_connected = false; update_leds(NULL);
    check_output(true, false, false);
    // A second change during the flash restarts its full 500 ms duration.
    uptime += 400;
    set_link(true); update_leds(NULL);
    check_output(false, true, false);
    uptime += 499; update_leds(NULL);
    check_output(false, true, false);
    uptime += 1; update_leds(NULL);
    check_output(false, false, false);
#if CONFIG_ZMK_SPLIT_ROLE_CENTRAL
    // Host transitions alone flash the state even after a long quiet period.
    host_connected = true; update_leds(NULL);
    check_output(false, true, true);
    uptime += 500; update_leds(NULL);
    check_output(false, false, false);
    host_connected = false; update_leds(NULL);
    check_output(false, true, false);
    uptime += 500; update_leds(NULL);
    check_output(false, false, false);
    state.available = false;
    assert(!split_connected());
    state.available = true; state.enabled = false;
    assert(!split_connected());
    state.enabled = true;
    state.connections = ZMK_SPLIT_TRANSPORT_CONNECTIONS_STATUS_SOME_CONNECTED;
    assert(!split_connected());
#endif
    set_link(false); update_leds(NULL);
    check_output(true, false, false);
    activity = ZMK_ACTIVITY_IDLE;
    activity_changed(NULL); update_leds(NULL);
    uptime += 500; update_leds(NULL);
    check_output(true, false, false);
    // Red stays on through idle and typing while the split is disconnected.
    activity = ZMK_ACTIVITY_ACTIVE;
    activity_changed(NULL); update_leds(NULL);
    check_output(true, false, false);
    set_link(true); update_leds(NULL);
    check_output(false, true, false);
    set_link(false); update_leds(NULL);
    check_output(true, false, false);
    activity = ZMK_ACTIVITY_SLEEP;
    int count = schedule_count;
    activity_changed(NULL);
    assert(cancel_count == 1 && schedule_count == count);
    check_output(false, false, false);
    // A request received while asleep must not light the LEDs or start polling.
    status_led_driver_api.binding_pressed(&binding, event);
    count = schedule_count;
    update_leds(NULL);
    assert(schedule_count == count && !state_known && !status_held);
    check_output(false, false, false);
    activity = ZMK_ACTIVITY_ACTIVE;
    activity_changed(NULL);
    assert(schedule_count == count + 1 && scheduled == 0);
    update_leds(NULL);
    check_output(true, false, false);
    uptime += 500; update_leds(NULL);
    check_output(true, false, false);
    set_link(true); update_leds(NULL);
    check_output(false, true, false);
    uptime += 500; update_leds(NULL);
    check_output(false, false, false);
    return 0;
}
