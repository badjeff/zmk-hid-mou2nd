/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/__assert.h>
#include <zephyr/sys/util.h>
#include <string.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(hid_mou2nd, CONFIG_ZMK_HID_MOU2ND_LOG_LEVEL);

#include <zmk/hid-mou2nd/hid_mou2nd.h>
#include <zmk/hid-mou2nd/hid.h>

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)

// Keep track of how often a button was pressed.
// Only release the button if the count is 0.
static int explicit_button_counts[ZMK_HID_MOU2ND_NUM_BUTTONS] = {0};
static zmk_mouse_button_flags_t explicit_buttons = 0;

static struct zmk_hid_mou2nd_report mou2nd_report = {
    .report_id = ZMK_HID_REPORT_ID__MOU2ND,
    .body = {
        .buttons = 0,
        .d_x = 0,
        .d_y = 0,
        .d_scroll_y = 0,
        .d_scroll_x = 0,
    },
};

int zmk_hid_mou2nd_button_press(zmk_mouse_button_t button) {
    __ASSERT(button < ZMK_HID_MOU2ND_NUM_BUTTONS, "Invalid button");
    explicit_button_counts[button]++;
    LOG_DBG("Button %d count %d", button, explicit_button_counts[button]);
    WRITE_BIT(explicit_buttons, button, true);
    mou2nd_report.body.buttons = explicit_buttons;
    return 0;
}

int zmk_hid_mou2nd_button_release(zmk_mouse_button_t button) {
    __ASSERT(button < ZMK_HID_MOU2ND_NUM_BUTTONS, "Invalid button");
    if (explicit_button_counts[button] <= 0) {
        LOG_ERR("Tried to release button %d too often", button);
        return -EINVAL;
    }
    explicit_button_counts[button]--;
    LOG_DBG("Button %d count: %d", button, explicit_button_counts[button]);
    if (explicit_button_counts[button] == 0) {
        LOG_DBG("Button %d released", button);
        WRITE_BIT(explicit_buttons, button, false);
    }
    mou2nd_report.body.buttons = explicit_buttons;
    return 0;
}

int zmk_hid_mou2nd_buttons_press(zmk_mouse_button_flags_t buttons) {
    for (zmk_mouse_button_t i = 0; i < ZMK_HID_MOU2ND_NUM_BUTTONS; i++) {
        if (buttons & BIT(i)) {
            zmk_hid_mou2nd_button_press(i);
        }
    }
    return 0;
}

int zmk_hid_mou2nd_buttons_release(zmk_mouse_button_flags_t buttons) {
    for (zmk_mouse_button_t i = 0; i < ZMK_HID_MOU2ND_NUM_BUTTONS; i++) {
        if (buttons & BIT(i)) {
            zmk_hid_mou2nd_button_release(i);
        }
    }
    return 0;
}

void zmk_hid_mou2nd_movement_set(int16_t x, int16_t y) {
    mou2nd_report.body.d_x = x;
    mou2nd_report.body.d_y = y;
}

void zmk_hid_mou2nd_scroll_set(int16_t x, int16_t y) {
    mou2nd_report.body.d_scroll_y = y;
    mou2nd_report.body.d_scroll_x = x;
}

void zmk_hid_mou2nd_movement_update(int16_t x, int16_t y) {
    mou2nd_report.body.d_x += x;
    mou2nd_report.body.d_y += y;
}

void zmk_hid_mou2nd_scroll_update(int16_t x, int16_t y) {
    mou2nd_report.body.d_scroll_y += y;
    mou2nd_report.body.d_scroll_x += x;
}

void zmk_hid_mou2nd_clear(void) {
    explicit_buttons = 0;
    memset(explicit_button_counts, 0, sizeof(explicit_button_counts));
    mou2nd_report.body.buttons = 0;
    mou2nd_report.body.d_x = 0;
    mou2nd_report.body.d_y = 0;
    mou2nd_report.body.d_scroll_y = 0;
    mou2nd_report.body.d_scroll_x = 0;
}

struct zmk_hid_mou2nd_report *zmk_hid_get_mou2nd_report() {
    return &mou2nd_report;
}

#endif // IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
