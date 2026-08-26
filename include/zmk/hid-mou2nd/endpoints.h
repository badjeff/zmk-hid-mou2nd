/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zmk/endpoints.h>

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
int zmk_endpoints_send_mou2nd_report();
#endif // IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
