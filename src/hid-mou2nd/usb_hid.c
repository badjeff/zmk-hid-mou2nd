/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/device.h>
#include <zephyr/init.h>

#include <zephyr/usb/usb_device.h>
#include <zephyr/usb/class/usb_hid.h>

#include <zmk/usb.h>
#include <zmk/hid.h>
#include <zmk/keymap.h>
#include <zmk/event_manager.h>
#include <zmk/hid-mou2nd/resolution_multipliers.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(hid_mou2nd, CONFIG_ZMK_HID_MOU2ND_LOG_LEVEL);

#include <zmk/hid-mou2nd/hid.h>
#include <zmk/hid-mou2nd/usb_hid.h>

static const struct device *hid_dev;

static K_SEM_DEFINE(hid_sem, 1, 1);

static void in_ready_cb(const struct device *dev) { k_sem_give(&hid_sem); }

#define HID_GET_REPORT_TYPE_MASK 0xff00
#define HID_GET_REPORT_ID_MASK 0x00ff

#define HID_REPORT_TYPE_INPUT 0x100
#define HID_REPORT_TYPE_OUTPUT 0x200
#define HID_REPORT_TYPE_FEATURE 0x300

static int get_report_cb(const struct device *dev, struct usb_setup_packet *setup, int32_t *len,
                         uint8_t **data) {

    /*
     * 7.2.1 of the HID v1.11 spec is unclear about handling requests for reports that do not exist
     * For requested reports that aren't input reports, return -ENOTSUP like the Zephyr subsys does
     */
    if ((setup->wValue & HID_GET_REPORT_TYPE_MASK) != HID_REPORT_TYPE_INPUT &&
        (setup->wValue & HID_GET_REPORT_TYPE_MASK) != HID_REPORT_TYPE_FEATURE) {
        LOG_ERR("[# hid-mouse #] Get: Unsupported report type %d requested",
                (setup->wValue & HID_GET_REPORT_TYPE_MASK) << 8);
        return -ENOTSUP;
    }

    uint8_t report_id = setup->wValue & HID_GET_REPORT_ID_MASK;
    uint16_t report_type = setup->wValue & HID_GET_REPORT_TYPE_MASK;

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
    if (report_type == HID_REPORT_TYPE_FEATURE && report_id == ZMK_HID_REPORT_ID__MOU2ND) {
        static struct zmk_hid_mou2nd_resolution_feature_report res_feature_report;
        struct zmk_endpoint_instance endpoint = { .transport = ZMK_TRANSPORT_USB };

        *len = sizeof(struct zmk_hid_mou2nd_resolution_feature_report);
        struct zmk_hid_mou2nd_resolution_multipliers mult =
            zmk_hid_mou2nd_resolution_multipliers_get_profile(endpoint);

        res_feature_report.body.wheel_res = mult.wheel;
        res_feature_report.body.hwheel_res = mult.hor_wheel;
        *data = (uint8_t *)&res_feature_report;
        return 0;
    }

    if (report_type == HID_REPORT_TYPE_INPUT && report_id == ZMK_HID_REPORT_ID__MOU2ND) {
        struct zmk_hid_mou2nd_report *report = zmk_hid_get_mou2nd_report();
        *data = (uint8_t *)report;
        *len = sizeof(*report);
        return 0;
    }
#endif

    LOG_ERR("[# hid-mouse #] Invalid report ID %d requested", report_id);
    return -EINVAL;
}

static int set_report_cb(const struct device *dev, struct usb_setup_packet *setup, int32_t *len,
                          uint8_t **data) {
    switch (setup->wValue & HID_GET_REPORT_TYPE_MASK) {
    case HID_REPORT_TYPE_FEATURE:
        switch (setup->wValue & HID_GET_REPORT_ID_MASK) {
#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND_SMOOTH_SCROLLING)
        case ZMK_HID_REPORT_ID__MOU2ND:
            if (*len != sizeof(struct zmk_hid_mou2nd_resolution_feature_report)) {
                return -EINVAL;
            }

            struct zmk_hid_mou2nd_resolution_feature_report *report =
                (struct zmk_hid_mou2nd_resolution_feature_report *)*data;
            struct zmk_endpoint_instance endpoint = {
                .transport = ZMK_TRANSPORT_USB,
            };

            zmk_hid_mou2nd_resolution_multipliers_process_report(&report->body, endpoint);

            break;
#endif // IS_ENABLED(CONFIG_ZMK_HID_MOU2ND_SMOOTH_SCROLLING)
        default:
            return -ENOTSUP;
        }
        break;

    default:
        return -ENOTSUP;
    }

    return 0;
}

static const struct hid_ops ops = {
    .int_in_ready = in_ready_cb,
    .get_report = get_report_cb,
    .set_report = set_report_cb,
};

static int zmk_usb_hid_send_report_mou2nd(const uint8_t *report, size_t len) {
    switch (zmk_usb_get_status()) {
    case USB_DC_SUSPEND:
        return usb_wakeup_request();
    case USB_DC_ERROR:
    case USB_DC_RESET:
    case USB_DC_DISCONNECTED:
    case USB_DC_UNKNOWN:
        return -ENODEV;
    default:
        k_sem_take(&hid_sem, K_MSEC(30));
        // LOG_HEXDUMP_DBG(report, len, "[hid-mouse] HID report");
        int err = hid_int_ep_write(hid_dev, report, len, NULL);

        if (err) {
            k_sem_give(&hid_sem);
        }

        return err;
    }
}

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
int zmk_usb_hid_send_mou2nd_report() {
    struct zmk_hid_mou2nd_report *report = zmk_hid_get_mou2nd_report();
    return zmk_usb_hid_send_report_mou2nd((uint8_t *)report, sizeof(*report));
}
#endif // IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)

static int zmk_usb_hid_init_mou2nd(void) {
    hid_dev = device_get_binding("HID_" STRINGIFY(CONFIG_ZMK_HID_MOU2ND_HID_BINDING_NUM));
    if (hid_dev == NULL) {
        LOG_ERR("Unable to locate HID device");
        return -EINVAL;
    }

    usb_hid_register_device(hid_dev, zmk_hid_report_desc_mou2nd, sizeof(zmk_hid_report_desc_mou2nd), &ops);

    usb_hid_init(hid_dev);

    return 0;
}

SYS_INIT(zmk_usb_hid_init_mou2nd, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
