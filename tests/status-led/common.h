
#include <assert.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#define IS_ENABLED(x) (x)
#define CONFIG_OSK54_STATUS_LED 1
#define CONFIG_ZMK_LOG_LEVEL 0
#define CONFIG_APPLICATION_INIT_PRIORITY 90
#define CONFIG_ZMK_BEHAVIOR_METADATA 1
#define DT_HAS_COMPAT_STATUS_OKAY(x) 1
#define BEHAVIOR_DT_INST_DEFINE(...)
#define ZMK_BEHAVIOR_OPAQUE 0
#define DT_ALIAS(x) x
#define osk54_red_led 0
#define osk54_green_led 1
#define osk54_blue_led 2
#define GPIO_DT_SPEC_GET(node, prop) {.pin = node}
#define GPIO_OUTPUT_INACTIVE 0
#define LOG_MODULE_REGISTER(...)
#define LOG_ERR(...)
#define ARG_UNUSED(x) (void)(x)
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#define K_MSEC(x) (x)
#define K_NO_WAIT 0
#define ZMK_EV_EVENT_BUBBLE 0
#define ZMK_LISTENER(...)
#define ZMK_SUBSCRIPTION(...)
#define SYS_INIT(...)
typedef int zmk_event_t;
struct gpio_dt_spec { int pin; };
struct k_work { int dummy; };
struct k_work_delayable { int dummy; };
#define K_WORK_DELAYABLE_DEFINE(name, handler) struct k_work_delayable name
static int output[3], scheduled, schedule_count, cancel_count, fail_pin = -1;
static int64_t uptime;
static int64_t k_uptime_get(void) { return uptime; }
typedef int atomic_t;
static int atomic_get(const atomic_t *target) { return *target; }
static int atomic_set(atomic_t *target, int value) {
    int previous = *target;
    *target = value;
    return previous;
}
struct zmk_behavior_binding { int dummy; };
struct zmk_behavior_binding_event { int dummy; };
struct device { int dummy; };
struct behavior_parameter_metadata { size_t sets_len; };
static int zmk_behavior_get_empty_param_metadata(const struct device *dev,
                                                struct behavior_parameter_metadata *metadata) {
    (void)dev;
    metadata->sets_len = 0;
    return 0;
}
enum behavior_locality { BEHAVIOR_LOCALITY_CENTRAL, BEHAVIOR_LOCALITY_EVENT_SOURCE,
                         BEHAVIOR_LOCALITY_GLOBAL };
struct behavior_driver_api {
    int (*binding_pressed)(struct zmk_behavior_binding *, struct zmk_behavior_binding_event);
    int (*binding_released)(struct zmk_behavior_binding *, struct zmk_behavior_binding_event);
    enum behavior_locality locality;
    int (*get_parameter_metadata)(const struct device *, struct behavior_parameter_metadata *);
};
static bool usable = true, peripheral_connected, host_connected;
static int gpio_is_ready_dt(const struct gpio_dt_spec *p) { (void)p; return usable; }
static int gpio_pin_set_dt(const struct gpio_dt_spec *p, int on) { output[p->pin] = on; return 0; }
static int gpio_pin_configure_dt(const struct gpio_dt_spec *p, int flags) { (void)flags; return p->pin == fail_pin ? -5 : 0; }
static int k_work_reschedule(struct k_work_delayable *w, int delay) { (void)w; scheduled = delay; schedule_count++; return 0; }
static int k_work_cancel_delayable(struct k_work_delayable *w) { (void)w; cancel_count++; return 0; }
enum zmk_activity_state { ZMK_ACTIVITY_ACTIVE, ZMK_ACTIVITY_IDLE, ZMK_ACTIVITY_SLEEP };
static enum zmk_activity_state activity;
static enum zmk_activity_state zmk_activity_get_state(void) { return activity; }
#if CONFIG_ZMK_SPLIT_ROLE_CENTRAL
static bool zmk_ble_active_profile_is_connected(void) { return host_connected; }
enum zmk_split_transport_connections_status { ZMK_SPLIT_TRANSPORT_CONNECTIONS_STATUS_DISCONNECTED, ZMK_SPLIT_TRANSPORT_CONNECTIONS_STATUS_SOME_CONNECTED, ZMK_SPLIT_TRANSPORT_CONNECTIONS_STATUS_ALL_CONNECTED };
struct zmk_split_transport_status { bool available, enabled; enum zmk_split_transport_connections_status connections; };
static struct zmk_split_transport_status state;
static struct zmk_split_transport_status get_status(void) { return state; }
struct zmk_split_transport_central_api { struct zmk_split_transport_status (*get_status)(void); };
struct zmk_split_transport_central { const struct zmk_split_transport_central_api *api; };
static const struct zmk_split_transport_central_api api = {get_status};
static struct zmk_split_transport_central transports[] = {{&api}};
#define STRUCT_SECTION_FOREACH(type, name) for (struct type *name = transports; name < transports + 1; name++)
#else
static bool zmk_split_bt_peripheral_is_connected(void) { return peripheral_connected; }
#endif
