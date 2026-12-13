#pragma once
#define OLED_TIMEOUT 30000 // Shuts off the screen after 30 seconds of inactivity

// Tapping configuration limits
#define TAPPING_TERM 280

// Standard core QMK home row mod optimizations
#define PERMISSIVE_HOLD
#define TAPPING_FORCE_HOLD

// Ripple effect on the per-key LEDs (RGB Matrix "splash"); both halves must see the key presses and modifiers
#define RGB_MATRIX_KEYPRESSES
#define ENABLE_RGB_MATRIX_SPLASH
#define ENABLE_RGB_MATRIX_MULTISPLASH
#define ENABLE_RGB_MATRIX_SOLID_SPLASH
#define ENABLE_RGB_MATRIX_SOLID_MULTISPLASH
#define SPLIT_TRANSPORT_MIRROR
#define SPLIT_MODS_ENABLE
