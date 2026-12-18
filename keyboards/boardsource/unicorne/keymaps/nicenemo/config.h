// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#define OLED_TIMEOUT 30000 // Shuts off the screen after 30 seconds of inactivity

// Tapping configuration limits
#define TAPPING_TERM 280

// Standard core QMK home row mod optimizations
#define PERMISSIVE_HOLD
#define TAPPING_FORCE_HOLD

// Static LED indication options
#define UNICORNE_HRM_LEDS_ENABLE
#define UNICORNE_LAYER_LEDS_ENABLE
#define UNICORNE_LOCK_LEDS_ENABLE
#define UNICORNE_CAPS_WORD_LED_ENABLE
#define UNICORNE_PC_LED_ENABLE

// Mirror active modifiers to both halves for split LED indication
#define SPLIT_TRANSPORT_MIRROR
#define SPLIT_MODS_ENABLE
#define SPLIT_LED_STATE_ENABLE

// PC-controlled underglow via a custom Raw HID usage page
#define RAW_USAGE_PAGE 0x0059
#define RAW_USAGE_ID 0x61
#define SPLIT_TRANSACTION_IDS_USER RPC_ID_USER_PC_LED_SYNC
#define RPC_M2S_BUFFER_SIZE 176
