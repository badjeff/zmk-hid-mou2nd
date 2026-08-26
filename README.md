# Secondary HID Mouse for ZMK

This module add a Pointer HID Usage Page for ZMK.

## What it does

It adds a new isolated secondary pointer hid usage page to ZMK.
- Up to 32 mouse button support (uses 32bit button state mask, zmk default with 8bit)
- Built for sandbox test of custom HID descriptor (without modding zmk branch)

## Installation

Include this project on your ZMK's west manifest in `config/west.yml`:

```yaml
manifest:
  ...
  projects:
    ...
    - name: zmk-hid-mou2nd
      remote: badjeff
      revision: main
    ...
```

Now enable the config in your `<shield>.config` file (read the Kconfig file to find out all possible options):

```conf
# Zephyr Config
CONFIG_USB_DEVICE_HID=y

# Add one more USB_HID_DEVICE. 
# Hence, zmk default uses 1 HID, HID_0 for keyboard, 
# we use HID_1 for this mou2nd module.
CONFIG_USB_HID_DEVICE_COUNT=2
CONFIG_ZMK_HID_MOU2ND_HID_BINDING_NUM=1

# Module Config
CONFIG_ZMK_HID_MOU2ND=y

# Num of Mouse Buttons (default 5)
CONFIG_ZMK_HID_MOU2ND_NUM_BUTTONS=5

# Enable logging
CONFIG_ZMK_HID_MOU2ND_LOG_LEVEL_DBG=y
```

While module is enabling, a new HID interface shall available. The actual value of usage page could be modified in `include/zmk/hid-mou2nd/hid.h`.


## How it actually works

This module is only convert input events form input subsystem into hid input reports.
See below config to explain how it cooperates with other input driver modules to setup a mouse hid device.

```keymap
/ {
        /* Setup input-processor to intecept input and forward to new usage page  */
        zip_fwd_to_hid_mou2nd: zip_forward_fwd_to_hid_mou2nd {
                compatible = "zmk,input-processor-fwd-to-hid-mou2nd";
                #input-processor-cells = <0>;
        };

        /* input listener config for mouse move mode */
        trackpoint_il {
                compatible = "zmk,input-listener";
                device = <&trackpoint>;
                input-processors = <&xy_scaler 3 7>
                                , <&zip_fwd_to_hid_mou2nd>;
        };

        /* Setup mouse key press behavior and listener */
        /* listerer shall forward to MOU2ND usage page */
        mokp: hid_mou2nd_key_press {
                compatible = "zmk,behavior-hid-mou2nd-key-press";
                #binding-cells = <1>;
        };
        mokp_il {
                compatible = "zmk,input-listener";
                device = <&mokp>;
                input-processors = <&zip_fwd_to_hid_mou2nd>;
        };

        keymap {
                compatible = "zmk,keymap";
                MOU_layer {
                        bindings = < .... 
                        
                        &mokp 0 /* M1 button */
                        &mokp 1 /* M2 button */

                        ... >;
                };
       };

};
```
