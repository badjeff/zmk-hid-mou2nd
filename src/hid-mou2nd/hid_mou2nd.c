/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#define DT_DRV_COMPAT zmk_hid_mou2nd

#include <string.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(hid_mou2nd, CONFIG_ZMK_HID_MOU2ND_LOG_LEVEL);

#include <zmk/hid-mou2nd/hid_mou2nd.h>
#include <zmk/hid-mou2nd/hid.h>

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND_LEGACY_BINDING_NUM_SET)
#define ZMK_HID_MOU2ND_LEGACY_HID_BINDING_NUM CONFIG_ZMK_HID_MOU2ND_HID_BINDING_NUM
#else
#define ZMK_HID_MOU2ND_LEGACY_HID_BINDING_NUM 1
#endif

#define ZMK_HID_MOU2ND_EMPTY_REPORT(rid)                                                           \
    {                                                                                              \
        .report_id = (rid),                                                                        \
        .body = {.buttons = 0, .d_x = 0, .d_y = 0, .d_scroll_y = 0, .d_scroll_x = 0},              \
    }

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

#define DEFINE_DT_INSTANCE(n)                                                                      \
    static const struct zmk_hid_mou2nd_config zmk_hid_mou2nd_config_##n = {                        \
        .reg = DT_INST_REG_ADDR(n),                                                                \
        .hid_binding_num = DT_INST_PROP(n, hid_binding_num),                                       \
        .report_id = DT_INST_PROP(n, report_id),                                                   \
        .usage = DT_INST_PROP(n, usage),                                                           \
        .button_count = DT_INST_PROP(n, button_count),                                             \
        .ble_report_queue_size = DT_INST_PROP(n, ble_report_queue_size),                           \
        .smooth_scrolling = DT_INST_PROP(n, smooth_scrolling),                                     \
    };                                                                                             \
    static struct zmk_hid_mou2nd_data zmk_hid_mou2nd_data_##n = {                                  \
        .report = ZMK_HID_MOU2ND_EMPTY_REPORT(DT_INST_PROP(n, report_id)),                         \
    };                                                                                             \
    static const struct zmk_hid_mou2nd_instance zmk_hid_mou2nd_instance_##n = {                    \
        .config = &zmk_hid_mou2nd_config_##n,                                                      \
        .data = &zmk_hid_mou2nd_data_##n,                                                          \
    };

DT_INST_FOREACH_STATUS_OKAY(DEFINE_DT_INSTANCE)

#define REF_DT_INSTANCE(n) &zmk_hid_mou2nd_instance_##n,

const struct zmk_hid_mou2nd_instance *const zmk_hid_mou2nd_instances[] = {
    DT_INST_FOREACH_STATUS_OKAY(REF_DT_INSTANCE)};

#else /* Legacy single-instance mode */

static const struct zmk_hid_mou2nd_config zmk_hid_mou2nd_legacy_config = {
    .reg = 0,
    .hid_binding_num = ZMK_HID_MOU2ND_LEGACY_HID_BINDING_NUM,
    .report_id = ZMK_HID_REPORT_ID__MOU2ND,
    .usage = ZMK_HID_MOU2ND_USAGE_LEGACY,
    .button_count = ZMK_HID_MOU2ND_NUM_BUTTONS,
    .ble_report_queue_size = CONFIG_ZMK_HID_MOU2ND_BLE_MOUSE_REPORT_QUEUE_SIZE,
    .smooth_scrolling = IS_ENABLED(CONFIG_ZMK_HID_MOU2ND_SMOOTH_SCROLLING),
};

static struct zmk_hid_mou2nd_data zmk_hid_mou2nd_legacy_data = {
    .report = ZMK_HID_MOU2ND_EMPTY_REPORT(ZMK_HID_REPORT_ID__MOU2ND),
};

static const struct zmk_hid_mou2nd_instance zmk_hid_mou2nd_legacy_instance = {
    .config = &zmk_hid_mou2nd_legacy_config,
    .data = &zmk_hid_mou2nd_legacy_data,
};

const struct zmk_hid_mou2nd_instance *const zmk_hid_mou2nd_instances[] = {
    &zmk_hid_mou2nd_legacy_instance,
};

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */

const size_t zmk_hid_mou2nd_instance_count = ARRAY_SIZE(zmk_hid_mou2nd_instances);

/*
 * SYS_INIT return values are discarded by Zephyr, so validation cannot rely on
 * aborting startup. Keep the result here and make instance lookup fail closed;
 * USB and HOG setup call the lookup before registering anything.
 */
static bool zmk_hid_mou2nd_instances_valid;

static int zmk_hid_mou2nd_validate_instances(void) {
    zmk_hid_mou2nd_instances_valid = false;

    for (size_t i = 0; i < zmk_hid_mou2nd_instance_count; i++) {
        const struct zmk_hid_mou2nd_instance *a = zmk_hid_mou2nd_instances[i];
        if (a == NULL || a->config == NULL) {
            return -ENODEV;
        }

        if (a->config->hid_binding_num == 0) {
            LOG_ERR("Invalid mouse HID binding number 0; HID_0 is reserved");
            return -EINVAL;
        }

        for (size_t j = i + 1; j < zmk_hid_mou2nd_instance_count; j++) {
            const struct zmk_hid_mou2nd_instance *b = zmk_hid_mou2nd_instances[j];
            if (b == NULL || b->config == NULL) {
                return -ENODEV;
            }

            if (a->config->reg == b->config->reg) {
                LOG_ERR("Duplicate mouse reg %u", a->config->reg);
                return -EINVAL;
            }

            if (a->config->hid_binding_num == b->config->hid_binding_num) {
                LOG_ERR("Duplicate mouse HID_%u binding", a->config->hid_binding_num);
                return -EINVAL;
            }
        }
    }

    zmk_hid_mou2nd_instances_valid = true;
    return 0;
}

SYS_INIT(zmk_hid_mou2nd_validate_instances, PRE_KERNEL_1, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT);

const struct zmk_hid_mou2nd_instance *zmk_hid_mou2nd_instance_get(uint32_t reg) {
    if (!zmk_hid_mou2nd_instances_valid) {
        return NULL;
    }

    for (size_t i = 0; i < zmk_hid_mou2nd_instance_count; i++) {
        if (zmk_hid_mou2nd_instances[i]->config->reg == reg) {
            return zmk_hid_mou2nd_instances[i];
        }
    }

    return NULL;
}

static uint8_t mou2nd_button_count(const struct zmk_hid_mou2nd_instance *inst) {
    if (inst == NULL || inst->config == NULL) {
        return 0;
    }

    return MIN(inst->config->button_count, ZMK_HID_MOU2ND_NUM_BUTTONS);
}

int zmk_hid_mou2nd_button_press(const struct zmk_hid_mou2nd_instance *inst,
                                zmk_mouse_button_t button) {
    uint8_t button_count = mou2nd_button_count(inst);
    // LOG_DBG("");

    if (button >= button_count) {
        return -EINVAL;
    }

    struct zmk_hid_mou2nd_data *state = inst->data;
    state->button_press_counts[button]++;
    LOG_DBG("MOUSE reg %u button %d count %d", inst->config->reg, button,
            state->button_press_counts[button]);
    WRITE_BIT(state->explicit_buttons, button, true);
    state->report.body.buttons = state->explicit_buttons;
    return 0;
}

int zmk_hid_mou2nd_button_release(const struct zmk_hid_mou2nd_instance *inst,
                                  zmk_mouse_button_t button) {
    uint8_t button_count = mou2nd_button_count(inst);
    // LOG_DBG("");

    if (button >= button_count) {
        return -EINVAL;
    }

    struct zmk_hid_mou2nd_data *state = inst->data;
    if (state->button_press_counts[button] <= 0) {
        LOG_ERR("Tried to release MOUSE reg %u button %d too often", inst->config->reg, button);
        return -EINVAL;
    }

    state->button_press_counts[button]--;
    LOG_DBG("MOUSE reg %u button %d count: %d", inst->config->reg, button,
            state->button_press_counts[button]);
    if (state->button_press_counts[button] == 0) {
        LOG_DBG("MOUSE reg %u button %d released", inst->config->reg, button);
        WRITE_BIT(state->explicit_buttons, button, false);
    }
    state->report.body.buttons = state->explicit_buttons;
    return 0;
}

int zmk_hid_mou2nd_buttons_press(const struct zmk_hid_mou2nd_instance *inst,
                                 zmk_mouse_button_flags_t buttons) {
    uint8_t button_count = mou2nd_button_count(inst);

    for (zmk_mouse_button_t i = 0; i < button_count; i++) {
        if ((buttons & BIT(i)) != 0) {
            int err = zmk_hid_mou2nd_button_press(inst, i);
            if (err) {
                return err;
            }
        }
    }

    return 0;
}

int zmk_hid_mou2nd_buttons_release(const struct zmk_hid_mou2nd_instance *inst,
                                   zmk_mouse_button_flags_t buttons) {
    uint8_t button_count = mou2nd_button_count(inst);

    for (zmk_mouse_button_t i = 0; i < button_count; i++) {
        if ((buttons & BIT(i)) != 0) {
            int err = zmk_hid_mou2nd_button_release(inst, i);
            if (err) {
                return err;
            }
        }
    }

    return 0;
}

void zmk_hid_mou2nd_movement_set(const struct zmk_hid_mou2nd_instance *inst, int16_t x, int16_t y) {
    if (inst == NULL || inst->data == NULL) {
        return;
    }
    
    // LOG_DBG("");
    struct zmk_hid_mou2nd_report_body *body = &inst->data->report.body;
    body->d_x = x;
    body->d_y = y;
}

void zmk_hid_mou2nd_scroll_set(const struct zmk_hid_mou2nd_instance *inst, int16_t x, int16_t y) {
    if (inst == NULL || inst->data == NULL) {
        return;
    }

    // LOG_DBG("");
    struct zmk_hid_mou2nd_report_body *body = &inst->data->report.body;
    body->d_scroll_y = y;
    body->d_scroll_x = x;
}

void zmk_hid_mou2nd_movement_update(const struct zmk_hid_mou2nd_instance *inst, int16_t x,
                                    int16_t y) {
    if (inst == NULL || inst->data == NULL) {
        return;
    }

    struct zmk_hid_mou2nd_report_body *body = &inst->data->report.body;
    body->d_x += x;
    body->d_y += y;
}

void zmk_hid_mou2nd_scroll_update(const struct zmk_hid_mou2nd_instance *inst, int16_t x,
                                  int16_t y) {
    if (inst == NULL || inst->data == NULL) {
        return;
    }

    struct zmk_hid_mou2nd_report_body *body = &inst->data->report.body;
    body->d_scroll_y += y;
    body->d_scroll_x += x;
}

void zmk_hid_mou2nd_clear(const struct zmk_hid_mou2nd_instance *inst) {
    if (inst == NULL || inst->data == NULL) {
        return;
    }

    struct zmk_hid_mou2nd_data *state = inst->data;
    state->explicit_buttons = 0;
    memset(state->button_press_counts, 0, sizeof(state->button_press_counts));
    memset(&state->report.body, 0, sizeof(state->report.body));
}

struct zmk_hid_mou2nd_report *
zmk_hid_mou2nd_report_get(const struct zmk_hid_mou2nd_instance *inst) {
    if (inst == NULL || inst->data == NULL) {
        return NULL;
    }

    return &inst->data->report;
}

#endif // IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
