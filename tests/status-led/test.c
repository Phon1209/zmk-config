#include "common.h"
#include "../../src/status_led.c"

static void set_link(bool linked) {
    peripheral_connected = linked;
#if CONFIG_ZMK_SPLIT_ROLE_CENTRAL
    state = (struct zmk_split_transport_status){true, true, linked ? ZMK_SPLIT_TRANSPORT_CONNECTIONS_STATUS_ALL_CONNECTED : ZMK_SPLIT_TRANSPORT_CONNECTIONS_STATUS_DISCONNECTED};
#endif
}
int main(void) {
    usable = false;
    assert(status_led_init() < 0 && !ready);
    usable = true; fail_pin = 1;
    assert(status_led_init() < 0 && !ready);
    fail_pin = -1;
    assert(status_led_init() == 0 && ready);
    for (int linked = 0; linked <= 1; linked++) {
        for (int host = 0; host <= 1; host++) {
            set_link(linked); host_connected = host;
            activity = ZMK_ACTIVITY_ACTIVE; phase = 0;
            for (int tick = 0; tick < 40; tick++) {
                update_leds(NULL);
                assert(output[0] == (!linked && tick % 20 == 0));
                assert(output[1] == linked);
                assert(output[2] == (CONFIG_ZMK_SPLIT_ROLE_CENTRAL && host));
                assert(scheduled == 100);
            }
        }
    }
    set_link(true); update_leds(NULL);
    set_link(false); update_leds(NULL);
    assert(output[0] && !output[1]);
    set_link(true); update_leds(NULL);
    assert(!output[0] && output[1]);
    host_connected = false; update_leds(NULL);
    assert(!output[2] && output[1]);
#if CONFIG_ZMK_SPLIT_ROLE_CENTRAL
    state.available = false;
    assert(!split_connected());
    state.available = true; state.enabled = false;
    assert(!split_connected());
    state.enabled = true;
    state.connections = ZMK_SPLIT_TRANSPORT_CONNECTIONS_STATUS_SOME_CONNECTED;
    assert(!split_connected());
#endif
    activity = ZMK_ACTIVITY_IDLE; update_leds(NULL);
    activity = ZMK_ACTIVITY_SLEEP;
    int count = schedule_count;
    update_leds(NULL);
    assert(schedule_count == count && phase == 0);
    assert(!output[0] && !output[1] && !output[2]);
    activity = ZMK_ACTIVITY_ACTIVE;
    activity_changed(NULL);
    assert(schedule_count == count + 1 && scheduled == 0);
    return 0;
}
