#define DT_DRV_COMPAT go60_behavior_battery_color

#include <zephyr/device.h>
#include <zephyr/sys/util.h>

#include <drivers/behavior.h>
#include <zmk/battery.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/underglow_color_changed.h>

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static int battery_color_pressed(struct zmk_behavior_binding *binding,
                                 struct zmk_behavior_binding_event event) {
    ARG_UNUSED(binding);
    ARG_UNUSED(event);

    int level = CLAMP(zmk_battery_state_of_charge(), 0, 100);
    int red = level <= 50 ? 255 : (100 - level) * 255 / 50;
    int green = level >= 50 ? 255 : level * 255 / 50;

    return (red << 16) | (green << 8);
}

static const struct behavior_driver_api battery_color_driver_api = {
    .binding_pressed = battery_color_pressed,
    .locality = BEHAVIOR_LOCALITY_GLOBAL,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

static int battery_color_listener(const zmk_event_t *event) {
    ARG_UNUSED(event);

    raise_zmk_underglow_color_changed(
        (struct zmk_underglow_color_changed){.layers = UINT32_MAX, .wakeup = false});

    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(battery_color, battery_color_listener);
ZMK_SUBSCRIPTION(battery_color, zmk_battery_state_changed);

#define BATTERY_COLOR_INST(n)                                                                      \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, NULL, POST_KERNEL,                                \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &battery_color_driver_api);

DT_INST_FOREACH_STATUS_OKAY(BATTERY_COLOR_INST)

#endif
