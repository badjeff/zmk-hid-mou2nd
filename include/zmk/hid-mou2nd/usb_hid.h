/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
int zmk_usb_hid_send_mou2nd_report(void);
#endif // IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
