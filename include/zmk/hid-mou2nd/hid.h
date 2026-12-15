/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/usb/usb_device.h>
#include <zephyr/usb/class/usb_hid.h>
#include <zephyr/sys/util.h>
#include <zephyr/toolchain.h>

#include <zmk/keys.h>
#include <zmk/hid.h>
#include <zmk/endpoints_types.h>

#if IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)
#define ZMK_HID_MOU2ND_NUM_BUTTONS CONFIG_ZMK_HID_MOU2ND_NUM_BUTTONS
#define ZMK_HID_REPORT_ID__MOU2ND CONFIG_ZMK_HID_MOU2ND_REPORT_ID
#define ZMK_HID_MOU2ND_USAGE_LEGACY HID_USAGE_GD_MOUSE

/* A per-instance button count is clamped to the compiled-in report body size. */
#define ZMK_HID_MOU2ND_BUTTON_COUNT(count) MIN(count, ZMK_HID_MOU2ND_NUM_BUTTONS)
#define ZMK_HID_MOU2ND_PAD_BITS(count) ((8 - (ZMK_HID_MOU2ND_BUTTON_COUNT(count) % 8)) % 8)
/* A zero pad emits no bits; use size 8 with count 0 in that case. */
#define ZMK_HID_MOU2ND_SAFE_PAD_BITS(count)                                                        \
    (ZMK_HID_MOU2ND_PAD_BITS(count) ? ZMK_HID_MOU2ND_PAD_BITS(count) : 8)

#include <zmk/hid-mou2nd/mouse.h>
#include <zmk/hid-mou2nd/hid_mou2nd.h>
#endif // IS_ENABLED(CONFIG_ZMK_HID_MOU2ND)

#include <dt-bindings/zmk/hid_usage.h>
#include <dt-bindings/zmk/hid_usage_pages.h>

// See https://www.usb.org/sites/default/files/hid1_11.pdf section 6.2.2.4 Main Items

#ifndef HID_USAGE_PAGE16
#define HID_USAGE_PAGE16(page, page2)                                                              \
    HID_ITEM(HID_ITEM_TAG_USAGE_PAGE, HID_ITEM_TYPE_GLOBAL, 2), page, page2
#endif

#define HID_USAGE16(a, b) HID_ITEM(HID_ITEM_TAG_USAGE, HID_ITEM_TYPE_LOCAL, 2), a, b

#define HID_USAGE16_SINGLE(a) HID_USAGE16((a & 0xFF), ((a >> 8) & 0xFF))

// clang-format off
/*
 * Smooth-scrolling feature items, selected by the descriptor's smooth_scrolling
 * argument (0 or 1). The CAT2 indirection expands the argument first so callers
 * can pass a DT smooth-scrolling property or, for legacy,
 * IS_ENABLED(CONFIG_ZMK_HID_MOU2ND_SMOOTH_SCROLLING) directly.
 */
#define ZMK_HID_MOU2ND_RES_PUSH_0
#define ZMK_HID_MOU2ND_RES_PUSH_1                                                                  \
    HID_USAGE(HID_USAGE_GD_RESOLUTION_MULTIPLIER),                                                 \
    HID_LOGICAL_MIN8(0x00),                                                                        \
    HID_LOGICAL_MAX8(0x0F),                                                                        \
    HID_PHYSICAL_MIN8(0x01),                                                                       \
    HID_PHYSICAL_MAX8(0x10),                                                                       \
    HID_REPORT_SIZE(0x04),                                                                         \
    HID_REPORT_COUNT(0x01),                                                                        \
    HID_PUSH,                                                                                      \
    HID_FEATURE(ZMK_HID_MAIN_VAL_DATA | ZMK_HID_MAIN_VAL_VAR | ZMK_HID_MAIN_VAL_ABS),
#define ZMK_HID_MOU2ND_RES_POP_0
#define ZMK_HID_MOU2ND_RES_POP_1                                                                   \
    HID_USAGE(HID_USAGE_GD_RESOLUTION_MULTIPLIER),                                                 \
    HID_POP,                                                                                       \
    HID_FEATURE(ZMK_HID_MAIN_VAL_DATA | ZMK_HID_MAIN_VAL_VAR | ZMK_HID_MAIN_VAL_ABS),

#define ZMK_HID_MOU2ND_CAT(a, b) a##b
#define ZMK_HID_MOU2ND_CAT2(a, b) ZMK_HID_MOU2ND_CAT(a, b)
#define ZMK_HID_MOU2ND_RES_PUSH(smooth) ZMK_HID_MOU2ND_CAT2(ZMK_HID_MOU2ND_RES_PUSH_, smooth)
#define ZMK_HID_MOU2ND_RES_POP(smooth) ZMK_HID_MOU2ND_CAT2(ZMK_HID_MOU2ND_RES_POP_, smooth)

/*
 * Build a mouse report descriptor. usage is the Generic Desktop usage on the
 * application collection (Mouse by default), report_id and button_count are
 * per-instance, and smooth_scrolling selects the Resolution Multiplier feature.
 */
#define ZMK_HID_MOU2ND_REPORT_DESC(usage, report_id, button_count, smooth_scrolling)                \
    {                                                                                              \
        HID_USAGE_PAGE(HID_USAGE_GD),                                                              \
        HID_USAGE(usage),                                                                          \
        HID_COLLECTION(HID_COLLECTION_APPLICATION),                                                \
        HID_REPORT_ID(report_id),                                                                  \
        HID_USAGE(HID_USAGE_GD_POINTER),                                                           \
        HID_COLLECTION(HID_COLLECTION_PHYSICAL),                                                   \
        HID_USAGE_PAGE(HID_USAGE_BUTTON),                                                          \
        HID_USAGE_MIN8(0x1),                                                                       \
        HID_USAGE_MAX8(ZMK_HID_MOU2ND_BUTTON_COUNT(button_count)),                                 \
        HID_LOGICAL_MIN8(0x00),                                                                    \
        HID_LOGICAL_MAX8(0x01),                                                                    \
        HID_REPORT_SIZE(0x01),                                                                     \
        HID_REPORT_COUNT(ZMK_HID_MOU2ND_BUTTON_COUNT(button_count)),                               \
        HID_INPUT(ZMK_HID_MAIN_VAL_DATA | ZMK_HID_MAIN_VAL_VAR | ZMK_HID_MAIN_VAL_ABS),            \
        /* Constant padding to align X/Y to a byte boundary. */                                   \
        HID_REPORT_SIZE(ZMK_HID_MOU2ND_SAFE_PAD_BITS(button_count)),                               \
        HID_REPORT_COUNT(ZMK_HID_MOU2ND_PAD_BITS(button_count) ? 1 : 0),                           \
        HID_INPUT(ZMK_HID_MAIN_VAL_CONST | ZMK_HID_MAIN_VAL_VAR | ZMK_HID_MAIN_VAL_ABS),           \
        /* Some OSes ignore pointer devices without X/Y data. */                                  \
        HID_USAGE_PAGE(HID_USAGE_GEN_DESKTOP),                                                     \
        HID_USAGE(HID_USAGE_GD_X),                                                                 \
        HID_USAGE(HID_USAGE_GD_Y),                                                                 \
        HID_LOGICAL_MIN16(0x00, 0x80),                                                             \
        HID_LOGICAL_MAX16(0xFF, 0x7F),                                                             \
        HID_REPORT_SIZE(0x10),                                                                     \
        HID_REPORT_COUNT(0x02),                                                                    \
        HID_INPUT(ZMK_HID_MAIN_VAL_DATA | ZMK_HID_MAIN_VAL_VAR | ZMK_HID_MAIN_VAL_REL),            \
        HID_COLLECTION(HID_COLLECTION_LOGICAL),                                                    \
        ZMK_HID_MOU2ND_RES_PUSH(smooth_scrolling)                                                  \
        HID_USAGE(HID_USAGE_GD_WHEEL),                                                             \
        HID_LOGICAL_MIN16(0x00, 0x80),                                                             \
        HID_LOGICAL_MAX16(0xFF, 0x7F),                                                             \
        HID_PHYSICAL_MIN8(0x00),                                                                   \
        HID_PHYSICAL_MAX8(0x00),                                                                   \
        HID_REPORT_SIZE(0x10),                                                                     \
        HID_REPORT_COUNT(0x01),                                                                    \
        HID_INPUT(ZMK_HID_MAIN_VAL_DATA | ZMK_HID_MAIN_VAL_VAR | ZMK_HID_MAIN_VAL_REL),            \
        HID_END_COLLECTION,                                                                        \
        HID_COLLECTION(HID_COLLECTION_LOGICAL),                                                    \
        ZMK_HID_MOU2ND_RES_POP(smooth_scrolling)                                                   \
        HID_USAGE_PAGE(HID_USAGE_CONSUMER),                                                        \
        HID_USAGE16_SINGLE(HID_USAGE_CONSUMER_AC_PAN),                                             \
        HID_LOGICAL_MIN16(0x00, 0x80),                                                             \
        HID_LOGICAL_MAX16(0xFF, 0x7F),                                                             \
        HID_PHYSICAL_MIN8(0x00),                                                                   \
        HID_PHYSICAL_MAX8(0x00),                                                                   \
        HID_REPORT_SIZE(0x10),                                                                     \
        HID_REPORT_COUNT(0x01),                                                                    \
        HID_INPUT(ZMK_HID_MAIN_VAL_DATA | ZMK_HID_MAIN_VAL_VAR | ZMK_HID_MAIN_VAL_REL),            \
        HID_END_COLLECTION,                                                                        \
        HID_END_COLLECTION,                                                                        \
        HID_END_COLLECTION,                                                                        \
    }
// clang-format on
