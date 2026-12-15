/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zmk/keys.h>
#include <zmk/hid.h>

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
#include <zmk/hid-mou2nd/hid_mou2nd.h>

int zmk_hog_send_mou2nd_report_to(const struct zmk_hid_mou2nd_instance *inst,
                                  struct zmk_hid_mou2nd_report_body *body);
#endif // IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
