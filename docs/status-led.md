# OSK54 onboard connection LEDs

This repository includes onboard connection indicators for the OSK54 running
ZMK v0.3. They use each XIAO nRF52840's onboard RGB LED, so no soldering or PCB
changes are needed.

The red LED stays on whenever the split link is disconnected while the keyboard
is awake. Green and blue flash for 500 ms at startup and whenever the split or
active Bluetooth host connection changes, then turn off:

| LED | Meaning |
| --- | --- |
| Green flash on both halves | The split link is connected |
| Solid red | The split link is disconnected |
| Blue flash on the left half | The left half's active Bluetooth host profile is connected |

On the left half, green and blue combine into a cyan flash when both connections
are active. When only the host is connected, red and blue combine into magenta
during the blue flash or a Magic hold; red remains on afterward.
If the host disconnects while the split remains connected, the left flashes
green. The right half only indicates the split connection. Connection state is
checked every 100 ms. A change during a flash restarts its 500 ms duration.
There are no recurring pulses while the connection state stays unchanged;
typing or returning from idle does not trigger another flash.

To check the status on demand, hold the right Enter/Magic thumb key. Once its
hold activates the Magic layer, both halves show their current status for as
long as you hold it, updating if a connection changes. Releasing it turns the
green and blue display off; red stays on if the split is disconnected.
Tapping the key still sends Enter, with the same hold/tap timing.
No second keypress is needed. The reusable `&status_led` behavior takes no
parameters and appears as "Show connection status" in ZMK Studio.

The status hold runs on both halves through the split connection. If the split
is disconnected, the right key cannot reach the central to activate the Magic
layer or status display. Each disconnected half shows solid red automatically.

The left half is the central. Its split indicator reads ZMK's split transport
status, independently of the Bluetooth host profile. The right half reads
ZMK's peripheral connection state. These indicate connections, not proof that
key events are successfully delivered; disagreement between the two halves is
useful diagnostic information. The blue channel reports BLE even when USB is the
selected output, and its absence does not indicate a USB failure.

LEDs turn off immediately on a ZMK sleep event and show the current state again
on wake. Normally, no light while awake means the split is connected and the
last flash has finished; it can also mean no power or firmware without this
feature. Red remains lit during idle while disconnected.

The GPIO mapping follows the existing shield overlays and Seeed's board
variant: red P0.26, green P0.30, blue P0.06, all active low. Explicit aliases
avoid the swapped green/blue labels in the older Zephyr board definition.

The implementation is in `src/status_led.c` and `src/behavior_status_led.c`, with root `Kconfig` and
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
source for both roles and checks independent split/host states, persistent
disconnected red, reconnection, flash timing,
quiet unchanged connections, transitions during a flash, unavailable transports,
GPIO initialization failures, and idle/sleep/wake behavior using simulated
Zephyr APIs. It also checks status holds beyond 500 ms, live connection changes
during a hold, repeated holds, key release, and requests while asleep or before
GPIO initialization. This is not a full ZMK firmware
build. No Zephyr toolchain is installed locally, and Docker access was denied;
the existing GitHub Actions firmware build remains necessary before flashing.

To disable the indicators, set `CONFIG_OSK54_STATUS_LED=n` in
`config/osk54.conf` and rebuild both halves.
The status behavior remains registered when indicators are disabled, so holding
Magic still activates the layer. The keymap declares the behavior unconditionally:
Zephyr processes devicetree before Kconfig settings are available, so guarding
keymap bindings with `CONFIG_OSK54_STATUS_LED` would silently remove the action.
The local checks also preprocess the keymap without Kconfig macros to verify
that the Magic hold retains its status binding.
