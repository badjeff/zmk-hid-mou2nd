zephyr_library()

if ((NOT CONFIG_ZMK_SPLIT) OR CONFIG_ZMK_SPLIT_ROLE_CENTRAL)

  zephyr_library_sources_ifdef(CONFIG_ZMK_BEHAVIOR_HID_MOU2ND_KEY_PRESS src/behaviors/behavior_hid_mou_key_press.c)
  zephyr_library_sources_ifdef(CONFIG_ZMK_INPUT_PROCESSOR_FWD_TO_HID_MOU2ND src/behaviors/input_processor_fwd_to_hid_mou.c)

  zephyr_library_sources_ifdef(CONFIG_ZMK_HID_MOU2ND src/hid-mou2nd/endpoints_mou.c)
  zephyr_library_sources_ifdef(CONFIG_ZMK_HID_MOU2ND src/hid-mou2nd/hid_mou.c)
  zephyr_library_sources_ifdef(CONFIG_ZMK_HID_MOU2ND src/hid-mou2nd/resolution_multipliers_mou.c)
  
  if (CONFIG_ZMK_USB)
    zephyr_library_sources_ifdef(CONFIG_ZMK_HID_MOU2ND src/hid-mou2nd/usb_hid_mou.c)
  endif()

  if (CONFIG_ZMK_BLE)
    zephyr_library_sources_ifdef(CONFIG_ZMK_HID_MOU2ND src/hid-mou2nd/hog_mou.c)
  endif()

  zephyr_include_directories(include)
  zephyr_include_directories(${APPLICATION_SOURCE_DIR}/include)

endif()
