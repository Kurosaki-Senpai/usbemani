#pragma once

#include <stdint.h>

// Minimal boot keyboard report per HID spec: 1 byte modifiers, 1 byte reserved, 6 keycodes
typedef struct __attribute__((packed)) {
  uint8_t modifiers;
  uint8_t reserved;
  uint8_t keycodes[6];
} USB_InputReport_Keyboard_t;
