/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/types.h>
#include <zmk/endpoints_types.h>

struct zmk_hid_mou2nd_resolution_feature_report_body {
    uint8_t wheel_res : 4;
    uint8_t hwheel_res : 4;
} __packed;

struct zmk_hid_mou2nd_resolution_feature_report {
    uint8_t report_id;
    struct zmk_hid_mou2nd_resolution_feature_report_body body;
} __packed;

struct zmk_hid_mou2nd_resolution_multipliers {
    uint8_t wheel;
    uint8_t hor_wheel;
};

struct zmk_hid_mou2nd_resolution_multipliers
zmk_hid_mou2nd_resolution_multipliers_get_current_profile(void);
struct zmk_hid_mou2nd_resolution_multipliers
zmk_hid_mou2nd_resolution_multipliers_get_profile(struct zmk_endpoint_instance endpoint);
void zmk_hid_mou2nd_resolution_multipliers_set_profile(
    struct zmk_hid_mou2nd_resolution_multipliers multipliers, struct zmk_endpoint_instance endpoint);

void zmk_hid_mou2nd_resolution_multipliers_process_report(
    struct zmk_hid_mou2nd_resolution_feature_report_body *report,
    struct zmk_endpoint_instance endpoint);
