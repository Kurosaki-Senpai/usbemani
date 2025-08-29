#include "usb/descriptors.h"
#include "usb/descriptors/keyboard.h"
#include "button.h"
#include "encoder.h"
#include "callbacks.h"
#include "config.h"
#include "usb/hid_keycodes.h"

// Fallback defaults so layouts aren't forced to define mapping macros
#ifndef KEYBOARD_MAP_BUTTONS
#define KEYBOARD_MAP_BUTTONS \
  HID_KEY_1, HID_KEY_2, HID_KEY_3, HID_KEY_4, \
  HID_KEY_5, HID_KEY_6, HID_KEY_7, HID_KEY_8, \
  HID_KEY_9, HID_KEY_0, HID_KEY_Q, HID_KEY_W, \
  HID_KEY_E, HID_KEY_R, HID_KEY_A, HID_KEY_S
#endif

#ifndef KEYBOARD_MAP_ENCODER_CCW
#define KEYBOARD_MAP_ENCODER_CCW HID_KEY_J
#endif
#ifndef KEYBOARD_MAP_ENCODER_CW
#define KEYBOARD_MAP_ENCODER_CW  HID_KEY_L
#endif

// Keycodes provided by usb/hid_keycodes.h

// Simple boot keyboard report descriptor
const USB_REPORT USB_ATTRIBUTES Keyboard_Report[] = {
  HID_RI_USAGE_PAGE(8, 0x01),        // Generic Desktop
  HID_RI_USAGE(8, 0x06),             // Keyboard
  HID_RI_COLLECTION(8, 0x01),        // Application
  HID_RI_REPORT_ID(8, ReportID_Input),
  // Modifiers
  HID_RI_USAGE_PAGE(8, 0x07),        // Keyboard/Keypad
  HID_RI_USAGE_MINIMUM(8, 0xE0),
  HID_RI_USAGE_MAXIMUM(8, 0xE7),
  HID_RI_LOGICAL_MINIMUM(8, 0x00),
  HID_RI_LOGICAL_MAXIMUM(8, 0x01),
  HID_RI_REPORT_SIZE(8, 1),
  HID_RI_REPORT_COUNT(8, 8),
  HID_RI_INPUT(8, HID_IOF_DATA | HID_IOF_VARIABLE | HID_IOF_ABSOLUTE),
  // Reserved
  HID_RI_REPORT_SIZE(8, 8),
  HID_RI_REPORT_COUNT(8, 1),
  HID_RI_INPUT(8, HID_IOF_CONSTANT),
  // Key array (6 keys)
  HID_RI_USAGE_PAGE(8, 0x07),
  HID_RI_USAGE_MINIMUM(8, 0x00),
  HID_RI_USAGE_MAXIMUM(8, 0x65),
  HID_RI_LOGICAL_MINIMUM(8, 0x00),
  HID_RI_LOGICAL_MAXIMUM(8, 0x65),
  HID_RI_REPORT_COUNT(8, 6),
  HID_RI_REPORT_SIZE(8, 8),
  HID_RI_INPUT(8, HID_IOF_DATA | HID_IOF_ARRAY | HID_IOF_ABSOLUTE),
#include "usb/descriptors/command.c"
  HID_RI_END_COLLECTION(0),
};

const USB_DEVICE USB_ATTRIBUTES Keyboard_Device = {
  .bLength          = sizeof(USB_DEVICE),
  .bDescriptorType  = USB_DEVICE_TYPE,
  .bcdUSB           = 0x200,
  .bDeviceClass     = 0,
  .bDeviceSubClass  = 0,
  .bDeviceProtocol  = 0,
  .bMaxPacketSize0  = USB_DEVICE_MAX_PACKET_SIZE,
  .idVendor         = 0x0ca3,
  .idProduct        = 0xEE01,
  .bcdDevice        = 0x0100,
  .iManufacturer    = StringID_Vendor_USBemani,
  .iProduct         = StringID_Product_USBemani,
  .iSerialNumber    = StringID_Serial,
  .bNumConfigurations = 1
};

const USB_CONFIG USB_ATTRIBUTES Keyboard_Configuration = {
  .Config = {
    .bLength                = sizeof(USB_CONFIG_HEADER),
    .bDescriptorType        = USB_CONFIG_HEADER_TYPE,
    .wTotalLength           = sizeof(USB_CONFIG),
    .bNumInterfaces         = 1,
    .bConfigurationValue    = 1,
    .iConfiguration         = StringID_None,
    .bmAttributes           = USB_CONFIG_HEADER_ATTRS,
    .bMaxPower              = USB_CONFIG_HEADER_MAX_POWER,
  },

  .HID_Interface = {
    .bLength                = sizeof(USB_INTERFACE),
    .bDescriptorType        = USB_INTERFACE_TYPE,
    .bInterfaceNumber       = 0,
    .bAlternateSetting      = 0,
    .bNumEndpoints          = 2,
    .bInterfaceClass        = USB_INTERFACE_CLASS,
    .bInterfaceSubClass     = 0,
    .bInterfaceProtocol     = 1, // Keyboard
    .iInterface             = StringID_None,
  },

  .HID_Report = {
    .bLength                = sizeof(USB_HID_DESCRIPTOR),
    .bDescriptorType        = USB_HID_DESCRIPTOR_TYPE,
    .bcdHID                 = 0x0111,
    .bCountryCode           = 0x00,
    .bNumDescriptors        = 1,
    .bDescriptorType2       = USB_HID_DESCRIPTOR_REPORT_TYPE,
    .wDescriptorLength      = sizeof(Keyboard_Report),
  },

  .HID_ReportINEndpoint = {
    .bLength                = sizeof(USB_ENDPOINT),
    .bDescriptorType        = USB_ENDPOINT_TYPE,
    .bEndpointAddress       = USB_ENDPOINT_ADDR_IN,
    .wMaxPacketSize         = USB_ENDPOINT_SIZE,
    .bInterval              = 0x01,
    .bmAttributes           = USB_ENDPOINT_ATTRS_IN,
  },

  .HID_ReportOUTEndpoint = {
    .bLength                = sizeof(USB_ENDPOINT),
    .bDescriptorType        = USB_ENDPOINT_TYPE,
    .bEndpointAddress       = USB_ENDPOINT_ADDR_OUT,
    .wMaxPacketSize         = USB_ENDPOINT_SIZE,
    .bInterval              = 0x01,
    .bmAttributes           = USB_ENDPOINT_ATTRS_OUT,
  },
};

// Default mapping: buttons -> 1..0 then QWERASDF etc; encoder CW/CCW -> J/L
WEAK void CALLBACK_OnKeyboardInputRequest(USB_InputReport_Keyboard_t *input) {
  // Build a simple 6KRO array from buttons and encoder events using layout macros
  input->modifiers = 0;
  input->reserved  = 0;
  for (uint8_t i = 0; i < 6; i++) input->keycodes[i] = HID_KEY_NONE;

  uint8_t idx = 0;
  const uint16_t buttons = Button_GetAll();

  // Button mapping (0..15) — defaults provided at top if not defined by layout
  const uint8_t keymap_buttons[16] = { KEYBOARD_MAP_BUTTONS };
  for (uint8_t b = 0; b < 16 && idx < 6; b++) {
    if ((buttons & (1u << b)) && keymap_buttons[b] != HID_KEY_NONE) {
      input->keycodes[idx++] = keymap_buttons[b];
    }
  }

  // Encoders (up to 5) direction mapping
#if defined(KEYBOARD_MAP_ENCODERS_CCW) && defined(KEYBOARD_MAP_ENCODERS_CW)
  {
    const uint8_t enc_ccw[] = { KEYBOARD_MAP_ENCODERS_CCW };
    const uint8_t enc_cw[]  = { KEYBOARD_MAP_ENCODERS_CW };
    const uint8_t enc_max   = (sizeof(enc_ccw) < sizeof(enc_cw)) ? (uint8_t)(sizeof(enc_ccw)) : (uint8_t)(sizeof(enc_cw));
    const uint8_t enc_cnt   = (ENCODERS_ACTIVE < enc_max) ? ENCODERS_ACTIVE : enc_max;
    for (uint8_t e = 0; e < enc_cnt && idx < 6; e++) {
      ENCODER_EMIT d = Encoder_Direction(e);
      if (d == ENCODER_CW)       input->keycodes[idx++] = enc_cw[e];
      else if (d == ENCODER_CCW) input->keycodes[idx++] = enc_ccw[e];
    }
  }
#else
  {
    const uint8_t enc_cnt = (ENCODERS_ACTIVE > 5) ? 5 : ENCODERS_ACTIVE;
    for (uint8_t e = 0; e < enc_cnt && idx < 6; e++) {
      uint8_t key_cw = HID_KEY_NONE, key_ccw = HID_KEY_NONE;
      if (e == 0) {
#ifdef KEYBOARD_MAP_ENCODER0_CW
  key_cw = KEYBOARD_MAP_ENCODER0_CW; key_ccw = KEYBOARD_MAP_ENCODER0_CCW;
#elif defined(KEYBOARD_MAP_ENCODER_CW)
  key_cw = KEYBOARD_MAP_ENCODER_CW;  key_ccw = KEYBOARD_MAP_ENCODER_CCW;
#endif
      } else if (e == 1) {
#ifdef KEYBOARD_MAP_ENCODER1_CW
  key_cw = KEYBOARD_MAP_ENCODER1_CW; key_ccw = KEYBOARD_MAP_ENCODER1_CCW;
#elif defined(KEYBOARD_MAP_ENCODER_CW)
  key_cw = KEYBOARD_MAP_ENCODER_CW;  key_ccw = KEYBOARD_MAP_ENCODER_CCW;
#endif
      } else if (e == 2) {
#ifdef KEYBOARD_MAP_ENCODER2_CW
  key_cw = KEYBOARD_MAP_ENCODER2_CW; key_ccw = KEYBOARD_MAP_ENCODER2_CCW;
#elif defined(KEYBOARD_MAP_ENCODER_CW)
  key_cw = KEYBOARD_MAP_ENCODER_CW;  key_ccw = KEYBOARD_MAP_ENCODER_CCW;
#endif
      } else if (e == 3) {
#ifdef KEYBOARD_MAP_ENCODER3_CW
  key_cw = KEYBOARD_MAP_ENCODER3_CW; key_ccw = KEYBOARD_MAP_ENCODER3_CCW;
#elif defined(KEYBOARD_MAP_ENCODER_CW)
  key_cw = KEYBOARD_MAP_ENCODER_CW;  key_ccw = KEYBOARD_MAP_ENCODER_CCW;
#endif
      } else if (e == 4) {
#ifdef KEYBOARD_MAP_ENCODER4_CW
  key_cw = KEYBOARD_MAP_ENCODER4_CW; key_ccw = KEYBOARD_MAP_ENCODER4_CCW;
#elif defined(KEYBOARD_MAP_ENCODER_CW)
  key_cw = KEYBOARD_MAP_ENCODER_CW;  key_ccw = KEYBOARD_MAP_ENCODER_CCW;
#endif
      }

      if (key_cw != HID_KEY_NONE || key_ccw != HID_KEY_NONE) {
  ENCODER_EMIT d = Encoder_Direction(e);
  if (d == ENCODER_CW && key_cw != HID_KEY_NONE)       input->keycodes[idx++] = key_cw;
  else if (d == ENCODER_CCW && key_ccw != HID_KEY_NONE) input->keycodes[idx++] = key_ccw;
      }
    }
  }
#endif
}
