// SPDX-License-Identifier: MIT

#pragma once

#include <stdbool.h>
#include <zephyr/sys/util.h>

#if IS_ENABLED(CONFIG_OSK54_STATUS_LED)
int osk54_status_led_set(bool held);
#else
// Keep the Magic layer functional when the optional indicators are disabled.
static inline int osk54_status_led_set(bool held) {
    (void)held;
    return 0;
}
#endif
