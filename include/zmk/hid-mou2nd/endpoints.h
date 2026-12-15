/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zmk/endpoints.h>

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
#include <zmk/hid-mou2nd/hid_mou2nd.h>

int zmk_endpoints_send_mou2nd_report_to(const struct zmk_hid_mou2nd_instance *inst);
#endif // IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
