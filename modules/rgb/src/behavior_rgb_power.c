#define DT_DRV_COMPAT go60_behavior_rgb_power

#include <zephyr/device.h>
#include <zephyr/kernel.h>

#include <drivers/behavior.h>
#include <zmk/activity.h>
#include <zmk/battery.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/events/underglow_color_changed.h>
#include <zmk/rgb_underglow.h>

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

struct rgb_power_state {
    enum zmk_activity_state activity_state;
    bool suspended;
    bool restore;
};

static int apply_rgb_power(struct rgb_power_state *state,
                           enum zmk_activity_state activity_state) {
    state->activity_state = activity_state;
    bool active = activity_state == ZMK_ACTIVITY_ACTIVE ||
                  (activity_state == ZMK_ACTIVITY_IDLE &&
                   zmk_battery_state_of_charge() > 90);

    if (active) {
        if (!state->suspended) {
            return 0;
        }

        state->suspended = false;
        if (!state->restore) {
            return 0;
        }

        int error = zmk_rgb_underglow_transient_on();
        if (error) {
            return error;
        }

        raise_zmk_underglow_color_changed(
            (struct zmk_underglow_color_changed){.layers = UINT32_MAX, .wakeup = true});
        return 0;
    }

    if (state->suspended) {
        return 0;
    }

    int error = zmk_rgb_underglow_get_state(&state->restore);
    if (error) {
        return error;
    }

    state->suspended = true;
    return state->restore ? zmk_rgb_underglow_transient_off() : 0;
}

static int rgb_power_pressed(struct zmk_behavior_binding *binding,
                             struct zmk_behavior_binding_event event) {
    ARG_UNUSED(event);

    const struct device *device = zmk_behavior_get_binding(binding->behavior_dev);
    return apply_rgb_power(device->data, (enum zmk_activity_state)binding->param1);
}

static const struct behavior_driver_api rgb_power_driver_api = {
    .binding_pressed = rgb_power_pressed,
    .locality = BEHAVIOR_LOCALITY_GLOBAL,
};

static struct rgb_power_state rgb_power_state = {
    .activity_state = ZMK_ACTIVITY_ACTIVE,
};

#define RGB_POWER_INST(n)                                                                          \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, &rgb_power_state, NULL, POST_KERNEL,                    \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &rgb_power_driver_api);

DT_INST_FOREACH_STATUS_OKAY(RGB_POWER_INST)

static int rgb_battery_listener(const zmk_event_t *event) {
    ARG_UNUSED(event);

    apply_rgb_power(&rgb_power_state, rgb_power_state.activity_state);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(rgb_battery, rgb_battery_listener);
ZMK_SUBSCRIPTION(rgb_battery, zmk_battery_state_changed);

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)

static int apply_rgb_power_policy(void) {
    static const struct zmk_behavior_binding binding = {
        .behavior_dev = DEVICE_DT_NAME(DT_DRV_INST(0)),
    };
    struct zmk_behavior_binding resolved = binding;
    resolved.param1 = zmk_activity_get_state();

    return zmk_behavior_invoke_binding(
        &resolved,
        (struct zmk_behavior_binding_event){.timestamp = k_uptime_get()},
        true);
}

static int rgb_power_listener(const zmk_event_t *event) {
    const struct zmk_split_peripheral_status_changed *peripheral =
        as_zmk_split_peripheral_status_changed(event);
    if (peripheral && !peripheral->connected) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    apply_rgb_power_policy();
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(rgb_power, rgb_power_listener);
ZMK_SUBSCRIPTION(rgb_power, zmk_activity_state_changed);
ZMK_SUBSCRIPTION(rgb_power, zmk_split_peripheral_status_changed);

#endif

#endif
