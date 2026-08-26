/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/types.h>

/*
 * Define before zmk/hid.h so resolution_multipliers.h can see it when
 * CONFIG_ZMK_POINTING is not set.
 */
struct zmk_hid_mouse_resolution_feature_report_body {
    uint8_t wheel_res : 4;
    uint8_t hwheel_res : 4;
} __packed;

#include <zmk/keys.h>
#include <zmk/hid.h>
#include <zmk/endpoints_types.h>

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)

#include <zmk/hid-mou2nd/mouse.h>
#include <zmk/hid-mou2nd/resolution_multipliers.h>

struct zmk_hid_mou2nd_report_body {
    zmk_mouse_button_flags_t buttons;
    int16_t d_x;
    int16_t d_y;
    int16_t d_scroll_y;
    int16_t d_scroll_x;
} __packed;
struct zmk_hid_mou2nd_report {
    uint8_t report_id;
    struct zmk_hid_mou2nd_report_body body;
} __packed;
int zmk_hid_mou2nd_button_press(zmk_mouse_button_t button);
int zmk_hid_mou2nd_button_release(zmk_mouse_button_t button);
int zmk_hid_mou2nd_buttons_press(zmk_mouse_button_flags_t buttons);
int zmk_hid_mou2nd_buttons_release(zmk_mouse_button_flags_t buttons);
void zmk_hid_mou2nd_movement_set(int16_t x, int16_t y);
void zmk_hid_mou2nd_scroll_set(int16_t x, int16_t y);
void zmk_hid_mou2nd_movement_update(int16_t x, int16_t y);
void zmk_hid_mou2nd_scroll_update(int16_t x, int16_t y);
void zmk_hid_mou2nd_clear(void);
struct zmk_hid_mou2nd_report *zmk_hid_get_mou2nd_report();

#endif // IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
