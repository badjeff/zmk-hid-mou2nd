/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#define DT_DRV_COMPAT zmk_hid_mou2nd

#include <stdio.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>

#include <zephyr/usb/usb_device.h>
#include <zephyr/usb/class/usb_hid.h>

#include <zmk/usb.h>
#include <zmk/hid.h>
#include <zmk/keymap.h>
#include <zmk/event_manager.h>
#include <zmk/hid-mou2nd/resolution_multipliers_mou.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(hid_mou2nd, CONFIG_ZMK_HID_MOU2ND_LOG_LEVEL);

#include <zmk/hid-mou2nd/hid.h>
#include <zmk/hid-mou2nd/hid_mou.h>
#include <zmk/hid-mou2nd/usb_hid.h>

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)

#define HID_GET_REPORT_TYPE_MASK 0xff00
#define HID_GET_REPORT_ID_MASK 0x00ff

#define HID_REPORT_TYPE_INPUT 0x100
#define HID_REPORT_TYPE_FEATURE 0x300

struct zmk_usb_hid_mou2nd_state {
    const struct device *hid_dev;
    struct k_sem sem;
    const struct zmk_hid_mou2nd_instance *inst;
};

static int get_report(struct zmk_usb_hid_mou2nd_state *state, struct usb_setup_packet *setup,
                      int32_t *len, uint8_t **data) {
    /*
     * 7.2.1 of the HID v1.11 spec is unclear about handling requests for reports that do not exist.
     * For requested reports that aren't input reports, return -ENOTSUP like the Zephyr subsys does.
     */
    if ((setup->wValue & HID_GET_REPORT_TYPE_MASK) != HID_REPORT_TYPE_INPUT &&
        (setup->wValue & HID_GET_REPORT_TYPE_MASK) != HID_REPORT_TYPE_FEATURE) {
        LOG_ERR("[# hid-mouse #] Get: Unsupported report type %d requested",
                (setup->wValue & HID_GET_REPORT_TYPE_MASK) << 8);
        return -ENOTSUP;
    }

    if (state->inst == NULL) {
        return -ENODEV;
    }

    uint8_t report_id = setup->wValue & HID_GET_REPORT_ID_MASK;
    uint16_t report_type = setup->wValue & HID_GET_REPORT_TYPE_MASK;

    if (report_type == HID_REPORT_TYPE_FEATURE && report_id == state->inst->config->report_id) {
        static struct zmk_hid_mou2nd_resolution_feature_report res_feature_report;
        struct zmk_endpoint_instance endpoint = {.transport = ZMK_TRANSPORT_USB};

        *len = sizeof(struct zmk_hid_mou2nd_resolution_feature_report);
        struct zmk_hid_mou2nd_resolution_multipliers mult =
            zmk_hid_mou2nd_resolution_multipliers_get_profile(endpoint);

        res_feature_report.body.wheel_res = mult.wheel;
        res_feature_report.body.hwheel_res = mult.hor_wheel;
        *data = (uint8_t *)&res_feature_report;
        return 0;
    }

    if (report_type == HID_REPORT_TYPE_INPUT && report_id == state->inst->config->report_id) {
        struct zmk_hid_mou2nd_report *report = zmk_hid_mou2nd_report_get(state->inst);
        if (report == NULL) {
            return -ENODEV;
        }
        *data = (uint8_t *)report;
        *len = sizeof(*report);
        return 0;
    }

    LOG_ERR("[# hid-mouse #] Invalid report ID %d requested", report_id);
    return -EINVAL;
}

static int set_report(struct zmk_usb_hid_mou2nd_state *state, struct usb_setup_packet *setup,
                      int32_t *len, uint8_t **data) {
    /* The Resolution Multiplier feature belongs only to instances that
     * advertise it in their descriptor. */
    if ((setup->wValue & HID_GET_REPORT_TYPE_MASK) != HID_REPORT_TYPE_FEATURE || state == NULL ||
        state->inst == NULL || !state->inst->config->smooth_scrolling ||
        (setup->wValue & HID_GET_REPORT_ID_MASK) != state->inst->config->report_id) {
        return -ENOTSUP;
    }

    if (*len != sizeof(struct zmk_hid_mou2nd_resolution_feature_report)) {
        return -EINVAL;
    }

    struct zmk_hid_mou2nd_resolution_feature_report *report =
        (struct zmk_hid_mou2nd_resolution_feature_report *)*data;
    struct zmk_endpoint_instance endpoint = {
        .transport = ZMK_TRANSPORT_USB,
    };

    zmk_hid_mou2nd_resolution_multipliers_process_report(&report->body, endpoint);

    return 0;
}

static void in_ready_cb(const struct device *dev, struct zmk_usb_hid_mou2nd_state *state) {
    ARG_UNUSED(dev);
    k_sem_give(&state->sem);
}

static int send_report(struct zmk_usb_hid_mou2nd_state *state) {
    struct zmk_hid_mou2nd_report *report =
        state->inst == NULL ? NULL : zmk_hid_mou2nd_report_get(state->inst);

    if (report == NULL || state->hid_dev == NULL) {
        return -ENODEV;
    }

    switch (zmk_usb_get_status()) {
    case USB_DC_SUSPEND:
        return usb_wakeup_request();
    case USB_DC_ERROR:
    case USB_DC_RESET:
    case USB_DC_DISCONNECTED:
    case USB_DC_UNKNOWN:
        return -ENODEV;
    default:
        k_sem_take(&state->sem, K_MSEC(30));
        int err = hid_int_ep_write(state->hid_dev, (uint8_t *)report, sizeof(*report), NULL);

        if (err) {
            k_sem_give(&state->sem);
        }

        return err;
    }
}

static int init_state(struct zmk_usb_hid_mou2nd_state *state, const uint8_t *desc, size_t desc_len,
                      const struct hid_ops *ops) {
    char hid_name[sizeof("HID_255")];

    if (state->inst == NULL) {
        return -ENODEV;
    }

    k_sem_init(&state->sem, 1, 1);

    snprintf(hid_name, sizeof(hid_name), "HID_%u", state->inst->config->hid_binding_num);
    state->hid_dev = device_get_binding(hid_name);
    if (state->hid_dev == NULL) {
        LOG_ERR("Unable to locate HID device %s", hid_name);
        return -EINVAL;
    }

    usb_hid_register_device(state->hid_dev, desc, desc_len, ops);
    usb_hid_init(state->hid_dev);

    return 0;
}

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

#define DEFINE_USB_INST(n)                                                                         \
    static const uint8_t hid_report_desc_##n[] = ZMK_HID_MOU2ND_REPORT_DESC(                       \
        DT_INST_PROP(n, usage), DT_INST_PROP(n, report_id), DT_INST_PROP(n, button_count),         \
        DT_INST_PROP(n, smooth_scrolling));                                                        \
    static struct zmk_usb_hid_mou2nd_state usb_state_##n;                                          \
    static int get_report_##n(const struct device *dev, struct usb_setup_packet *setup,            \
                              int32_t *len, uint8_t **data) {                                      \
        ARG_UNUSED(dev);                                                                           \
        return get_report(&usb_state_##n, setup, len, data);                                       \
    }                                                                                              \
    static int set_report_##n(const struct device *dev, struct usb_setup_packet *setup,            \
                              int32_t *len, uint8_t **data) {                                      \
        ARG_UNUSED(dev);                                                                           \
        return set_report(&usb_state_##n, setup, len, data);                                       \
    }                                                                                              \
    static void in_ready_##n(const struct device *dev) { in_ready_cb(dev, &usb_state_##n); }       \
    static const struct hid_ops usb_ops_##n = {                                                    \
        .int_in_ready = in_ready_##n,                                                              \
        .get_report = get_report_##n,                                                              \
        .set_report = set_report_##n,                                                              \
    };                                                                                             \
    static int send_##n(void) { return send_report(&usb_state_##n); }                              \
    static int init_##n(void) {                                                                    \
        usb_state_##n.inst = zmk_hid_mou2nd_instance_get(DT_INST_REG_ADDR(n));                     \
        return init_state(&usb_state_##n, hid_report_desc_##n, sizeof(hid_report_desc_##n),        \
                          &usb_ops_##n);                                                           \
    }

DT_INST_FOREACH_STATUS_OKAY(DEFINE_USB_INST)

#define INIT_USB_INST(n)                                                                           \
    do {                                                                                           \
        int err = init_##n();                                                                      \
        if (err) {                                                                                 \
            return err;                                                                            \
        }                                                                                          \
    } while (0);

#define SEND_USB_INST(n)                                                                           \
    if (inst == zmk_hid_mou2nd_instance_get(DT_INST_REG_ADDR(n))) {                                \
        return send_##n();                                                                         \
    }

static int zmk_usb_hid_init_mou2nd(void) {
    DT_INST_FOREACH_STATUS_OKAY(INIT_USB_INST)
    return 0;
}

int zmk_usb_hid_send_mou2nd_report_to(const struct zmk_hid_mou2nd_instance *inst) {
    if (inst == NULL) {
        return -EINVAL;
    }

    DT_INST_FOREACH_STATUS_OKAY(SEND_USB_INST)
    return -ENODEV;
}

#else /* Legacy single-instance mode */

static const uint8_t hid_report_desc_legacy[] = ZMK_HID_MOU2ND_REPORT_DESC(
    ZMK_HID_MOU2ND_USAGE_LEGACY, ZMK_HID_REPORT_ID__MOU2ND, ZMK_HID_MOU2ND_NUM_BUTTONS,
    IS_ENABLED(CONFIG_ZMK_HID_MOU2ND_SMOOTH_SCROLLING));

static struct zmk_usb_hid_mou2nd_state usb_state_legacy;

static int get_report_legacy(const struct device *dev, struct usb_setup_packet *setup, int32_t *len,
                             uint8_t **data) {
    ARG_UNUSED(dev);
    return get_report(&usb_state_legacy, setup, len, data);
}

static int set_report_legacy(const struct device *dev, struct usb_setup_packet *setup, int32_t *len,
                             uint8_t **data) {
    ARG_UNUSED(dev);
    return set_report(&usb_state_legacy, setup, len, data);
}

static void in_ready_legacy(const struct device *dev) { in_ready_cb(dev, &usb_state_legacy); }

static const struct hid_ops usb_ops_legacy = {
    .int_in_ready = in_ready_legacy,
    .get_report = get_report_legacy,
    .set_report = set_report_legacy,
};

static int zmk_usb_hid_init_mou2nd(void) {
    usb_state_legacy.inst = zmk_hid_mou2nd_instance_get(0);
    return init_state(&usb_state_legacy, hid_report_desc_legacy, sizeof(hid_report_desc_legacy),
                      &usb_ops_legacy);
}

int zmk_usb_hid_send_mou2nd_report_to(const struct zmk_hid_mou2nd_instance *inst) {
    if (inst == NULL || inst != zmk_hid_mou2nd_instance_get(0)) {
        return -EINVAL;
    }

    return send_report(&usb_state_legacy);
}

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */

SYS_INIT(zmk_usb_hid_init_mou2nd, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);

#endif // IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
