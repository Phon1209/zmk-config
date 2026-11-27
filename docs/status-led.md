# OSK54 onboard connection LEDs

This repository includes onboard connection indicators for the OSK54 running
ZMK v0.3. They use each XIAO nRF52840's onboard RGB LED, so no soldering or PCB
changes are needed.

The RGB LED shows each connection independently:

| LED | Meaning |
| --- | --- |
| Solid green on both halves | The split link is connected |
| Pulsing red, 100 ms every two seconds | The split link is disconnected |
| Solid blue on the left half | The left half's active Bluetooth host profile is connected |

On the left half, green and blue combine into solid cyan when both connections
are active. When only the host is connected, blue remains on and the red pulses
briefly combine with it into magenta. The right half only indicates the split
connection. Connection state is refreshed every 100 ms without turning off the
connected channels between updates.

The left half is the central. Its split indicator reads ZMK's split transport
status, independently of the Bluetooth host profile. The right half reads
ZMK's peripheral connection state. These indicate connections, not proof that
key events are successfully delivered; disagreement between the two halves is
useful diagnostic information. The blue channel reports BLE even when USB is the
selected output, and its absence does not indicate a USB failure.

LEDs turn off during ZMK sleep and resume on wake. No light can also mean
no power or firmware without this feature. Solid LEDs consume more battery
power than the previous short connection pulses.

The GPIO mapping follows the existing shield overlays and Seeed's board
variant: red P0.26, green P0.30, blue P0.06, all active low. Explicit aliases
avoid the swapped green/blue labels in the older Zephyr board definition.

The implementation is in `src/status_led.c`, with root `Kconfig` and
`CMakeLists.txt` integration registered by `zephyr/module.yml`.
`config/osk54.conf` enables the feature, and both shield overlays define LED
aliases.
The existing GitHub Actions build detects the module automatically and builds
both halves. It does not require a new west dependency or a ZMK upgrade.

Build both normal firmware images and flash each to
its corresponding half. A settings-reset image is not needed for this change.
Hardware connection testing and flashing are deferred.

Validation: run `python3 tests/status-led/run.py` from the repository root
(requires Python 3 and a C compiler named `cc`). This compiles the actual indicator
source for both roles and checks independent split/host states, steady connected
channels, red pulse timing, connection transitions, unavailable transports, GPIO
initialization failures, and sleep/wake behavior using simulated Zephyr APIs. This is not a full ZMK firmware
build. No Zephyr toolchain is installed locally, and Docker access was denied;
the existing GitHub Actions firmware build remains necessary before flashing.

To disable the indicators, set `CONFIG_OSK54_STATUS_LED=n` in
`config/osk54.conf` and rebuild both halves.
