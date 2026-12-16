/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#define DT_DRV_COMPAT zmk_input_processor_fwd_to_hid_mou2nd

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/sys/util.h>
#include <drivers/behavior.h>
#include <drivers/input_processor.h>
#include <zephyr/input/input.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/keymap.h>
#include <zmk/behavior.h>

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
#include <zmk/hid-mou2nd/endpoints.h>
#include <zmk/hid-mou2nd/hid.h>
#include <zmk/hid-mou2nd/hid_mou.h>
#endif
#include <zmk/hid-mou2nd/resolution_multipliers_mou.h>

// #if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

struct fwd_to_hid_mou2nd_config {
    uint32_t hid_reg;
    bool feed_forward;
};

enum fwd_to_hid_mou2nd_axes_mode {
    HID_MOUSE_DATA_MODE_NONE,
    HID_MOUSE_DATA_MODE_REL,
    HID_MOUSE_DATA_MODE_ABS,
};

struct fwd_to_hid_mou2nd_axes {
    enum fwd_to_hid_mou2nd_axes_mode mode;
    int16_t x, y;
    int16_t scroll_x, scroll_y;
};

struct fwd_to_hid_mou2nd_data {
    const struct device *dev;
#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
    const struct zmk_hid_mou2nd_instance *hid;
#endif
    struct {
        struct fwd_to_hid_mou2nd_axes data;
        uint32_t button_set;
        uint32_t button_clear;
        int16_t wheel_remainder;
        int16_t h_wheel_remainder;
    } state;
};

static void handle_rel_code(const struct fwd_to_hid_mou2nd_config *config,
                            struct fwd_to_hid_mou2nd_data *data, struct input_event *event) {
    ARG_UNUSED(config);
    switch (event->code) {
    case INPUT_REL_X:
        data->state.data.mode = HID_MOUSE_DATA_MODE_REL;
        data->state.data.x += event->value;
        break;
    case INPUT_REL_Y:
        data->state.data.mode = HID_MOUSE_DATA_MODE_REL;
        data->state.data.y += event->value;
        break;
    case INPUT_REL_WHEEL:
        data->state.data.mode = HID_MOUSE_DATA_MODE_REL;
        data->state.data.scroll_y += event->value;
        break;
    case INPUT_REL_HWHEEL:
        data->state.data.mode = HID_MOUSE_DATA_MODE_REL;
        data->state.data.scroll_x += event->value;
        break;
    default:
        break;
    }
}


static void handle_abs_code(const struct fwd_to_hid_mou2nd_config *config,
                            struct fwd_to_hid_mou2nd_data *data, struct input_event *event) {
    ARG_UNUSED(config);
    switch (event->code) {
    case INPUT_ABS_X:
        data->state.data.mode = HID_MOUSE_DATA_MODE_ABS;
        data->state.data.x = event->value;
        break;
    case INPUT_ABS_Y:
        data->state.data.mode = HID_MOUSE_DATA_MODE_ABS;
        data->state.data.y = event->value;
        break;
    case INPUT_ABS_WHEEL:
        data->state.data.mode = HID_MOUSE_DATA_MODE_ABS;
        data->state.data.scroll_y = event->value;
        break;
    default:
        break;
    }
}

static void handle_key_code(const struct fwd_to_hid_mou2nd_config *config,
                            struct fwd_to_hid_mou2nd_data *data, struct input_event *event) {
    ARG_UNUSED(config);
    int8_t btn;

    if (event->code == INPUT_BTN_TOUCH) {
        if (event->value > 0) {
            WRITE_BIT(data->state.button_set, 0, 1);
        } else {
            WRITE_BIT(data->state.button_clear, 0, 1);
        }
    }

    if (event->code >= INPUT_BTN_0 &&
        event->code - INPUT_BTN_0 < CONFIG_ZMK_HID_MOU2ND_NUM_BUTTONS) {
        btn = event->code - INPUT_BTN_0;
        if (event->value > 0) {
            WRITE_BIT(data->state.button_set, btn, 1);
        } else {
            WRITE_BIT(data->state.button_clear, btn, 1);
        }
    }
}

static void clear_movement_data(struct fwd_to_hid_mou2nd_axes *data) {
    data->x = data->y = data->scroll_x = data->scroll_y = 0;
    data->mode = HID_MOUSE_DATA_MODE_NONE;
}

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
static void apply_resolution_scaling(struct fwd_to_hid_mou2nd_data *data,
                                     struct input_event *event) {
    /* Scale only for instances that advertise the Resolution Multiplier. */
    if (data->hid == NULL || !data->hid->config->smooth_scrolling) {
        return;
    }

    int16_t *remainder;
    uint8_t div;

    switch (event->code) {
    case INPUT_REL_WHEEL:
        remainder = &data->state.wheel_remainder;
        div = MAX(1, 16 - zmk_hid_mou2nd_resolution_multipliers_get_current_profile().wheel);
        break;
    case INPUT_REL_HWHEEL:
        remainder = &data->state.h_wheel_remainder;
        div = MAX(1, 16 - zmk_hid_mou2nd_resolution_multipliers_get_current_profile().hor_wheel);
        break;
    default:
        return;
    }

    int16_t val = event->value + *remainder;
    int16_t scaled = val / (int16_t)div;
    *remainder = val - (scaled * (int16_t)div);
    event->value = val;
}
#endif // IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)

static int fwd_to_hid_mou2nd_handle_event(const struct device *dev, struct input_event *event,
                                          uint32_t param1, uint32_t param2,
                                          struct zmk_input_processor_state *state) {

    struct fwd_to_hid_mou2nd_data *data = (struct fwd_to_hid_mou2nd_data *)dev->data;
    const struct fwd_to_hid_mou2nd_config *config = dev->config;

    ARG_UNUSED(param1);
    ARG_UNUSED(param2);
    ARG_UNUSED(state);


#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
    apply_resolution_scaling(data, event);
#endif

    if (event->code == INPUT_REL_Z || event->code == INPUT_ABS_Z) {
        return ZMK_INPUT_PROC_CONTINUE;
    }
#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
    if (data->hid != NULL) {
        switch (event->type) {
        case INPUT_EV_REL:
            handle_rel_code(config, data, event);
            break;
        case INPUT_EV_ABS:
            handle_abs_code(config, data, event);
            break;
        case INPUT_EV_KEY:
            handle_key_code(config, data, event);
            break;
        }
    }
#endif

    if (event->sync) {

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
        if (data->hid != NULL) {
            if (data->state.data.mode == HID_MOUSE_DATA_MODE_REL) {
                zmk_hid_mou2nd_movement_set(data->hid, data->state.data.x, data->state.data.y);
                zmk_hid_mou2nd_scroll_set(data->hid, data->state.data.scroll_x,
                                          data->state.data.scroll_y);
            }
            if (data->state.data.mode == HID_MOUSE_DATA_MODE_ABS) {
                zmk_hid_mou2nd_movement_set(data->hid, data->state.data.x, data->state.data.y);
                zmk_hid_mou2nd_scroll_set(data->hid, data->state.data.scroll_x,
                                          data->state.data.scroll_y);
            }
            if (data->state.button_set != 0) {
                for (int i = 0; i < CONFIG_ZMK_HID_MOU2ND_NUM_BUTTONS; i++) {
                    if ((data->state.button_set & BIT(i)) != 0) {
                        zmk_hid_mou2nd_button_press(data->hid, i);
                    }
                }
            }
            if (data->state.button_clear != 0) {
                for (int i = 0; i < CONFIG_ZMK_HID_MOU2ND_NUM_BUTTONS; i++) {
                    if ((data->state.button_clear & BIT(i)) != 0) {
                        zmk_hid_mou2nd_button_release(data->hid, i);
                    }
                }
            }
            zmk_endpoints_send_mou2nd_report_to(data->hid);
            zmk_hid_mou2nd_movement_set(data->hid, 0, 0);
            zmk_hid_mou2nd_scroll_set(data->hid, 0, 0);
        }
#endif

        clear_movement_data(&data->state.data);

        data->state.button_set = data->state.button_clear = 0;
    }

    /*
     * By default stop the chain so mouse input does not leak into other
     * listeners. feed-forward hands the unmodified event to the next processor.
     */
    return config->feed_forward ? ZMK_INPUT_PROC_CONTINUE : ZMK_INPUT_PROC_STOP;
}

static struct zmk_input_processor_driver_api fwd_to_hid_mou2nd_driver_api = {
    .handle_event = fwd_to_hid_mou2nd_handle_event,
};

static int fwd_to_hid_mou2nd_init(const struct device *dev) {
    struct fwd_to_hid_mou2nd_data *data = dev->data;
    const struct fwd_to_hid_mou2nd_config *config = dev->config;

    data->dev = dev;
#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
    data->hid = zmk_hid_mou2nd_instance_get(config->hid_reg);
    if (data->hid == NULL) {
        LOG_ERR("No HID mouse instance for hid-reg %u", config->hid_reg);
        return -ENODEV;
    }
#endif
    return 0;
};

#define KP_INST(n)                                                                                 \
    static struct fwd_to_hid_mou2nd_data fwd_to_hid_mou2nd_data_##n = {};                          \
    static const struct fwd_to_hid_mou2nd_config fwd_to_hid_mou2nd_config_##n = {                  \
        .hid_reg = DT_INST_PROP(n, hid_reg),                                                       \
        .feed_forward = DT_INST_PROP(n, feed_forward),                                             \
    };                                                                                             \
    DEVICE_DT_INST_DEFINE(n, fwd_to_hid_mou2nd_init, NULL, &fwd_to_hid_mou2nd_data_##n,            \
                          &fwd_to_hid_mou2nd_config_##n, POST_KERNEL,                              \
                          CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &fwd_to_hid_mou2nd_driver_api);

DT_INST_FOREACH_STATUS_OKAY(KP_INST)

// #endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
