/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stddef.h>
#include <stdint.h>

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
#include <zmk/hid-mou2nd/hid.h>
#include <zmk/hid-mou2nd/resolution_multipliers_mou.h>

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

struct zmk_hid_mou2nd_config {
    uint32_t reg;
    uint8_t hid_binding_num;
    uint8_t report_id;
    uint8_t usage;
    uint8_t button_count;
    uint8_t ble_report_queue_size;
    bool smooth_scrolling;
};

struct zmk_hid_mou2nd_data {
    struct zmk_hid_mou2nd_report report;
    uint8_t button_press_counts[ZMK_HID_MOU2ND_NUM_BUTTONS];
    zmk_mouse_button_flags_t explicit_buttons;
};

struct zmk_hid_mou2nd_instance {
    const struct zmk_hid_mou2nd_config *config;
    struct zmk_hid_mou2nd_data *data;
};

extern const struct zmk_hid_mou2nd_instance *const zmk_hid_mou2nd_instances[];
extern const size_t zmk_hid_mou2nd_instance_count;

const struct zmk_hid_mou2nd_instance *zmk_hid_mou2nd_instance_get(uint32_t reg);

int zmk_hid_mou2nd_button_press(const struct zmk_hid_mou2nd_instance *inst,
                                zmk_mouse_button_t button);
int zmk_hid_mou2nd_button_release(const struct zmk_hid_mou2nd_instance *inst,
                                  zmk_mouse_button_t button);
int zmk_hid_mou2nd_buttons_press(const struct zmk_hid_mou2nd_instance *inst,
                                 zmk_mouse_button_flags_t buttons);
int zmk_hid_mou2nd_buttons_release(const struct zmk_hid_mou2nd_instance *inst,
                                   zmk_mouse_button_flags_t buttons);
void zmk_hid_mou2nd_movement_set(const struct zmk_hid_mou2nd_instance *inst, int16_t x, int16_t y);
void zmk_hid_mou2nd_scroll_set(const struct zmk_hid_mou2nd_instance *inst, int16_t x, int16_t y);
void zmk_hid_mou2nd_movement_update(const struct zmk_hid_mou2nd_instance *inst, int16_t x,
                                    int16_t y);
void zmk_hid_mou2nd_scroll_update(const struct zmk_hid_mou2nd_instance *inst, int16_t x, int16_t y);
void zmk_hid_mou2nd_clear(const struct zmk_hid_mou2nd_instance *inst);
struct zmk_hid_mou2nd_report *zmk_hid_mou2nd_report_get(const struct zmk_hid_mou2nd_instance *inst);

#endif // IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
