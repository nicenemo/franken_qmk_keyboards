#pragma once

// Color Defs: Baseline Layers
#define RGB_RUBY_RED        255,   0,   0  // Layer 0  (BASE)
#define RGB_ELECTRIC_LIME     0, 255,   0  // Layer 1  (ALT-BASE)
#define RGB_TRUE_BLUE         0,   0, 255  // Layer 2  (RGB-HW)
#define RGB_CYBER_YELLOW    255, 255,   0  // Layer 3  (SYM-CHRD)
#define RGB_DEEP_MAGENTA    255,   0, 255  // Layer 4  (BRACKETS)
#define RGB_HYPER_CYAN        0, 255, 255  // Layer 5  (NUMPAD)
#define RGB_SAFETY_ORANGE   255,  85,   0  // Layer 6  (NAV-EDIT)
#define RGB_TOXIC_GREEN      85, 255,   0  // Layer 7  (FN-LOW)
#define RGB_NEON_PURPLE     119,   0, 255  // Layer 8  (FN-HIGH)
#define RGB_HOT_PINK        255,   0, 127  // Layer 9  (MEDIA)
#define RGB_MINT_ICE          0, 255, 127  // Layer 10 (MOUSE)
#define RGB_SKY_BLUE          0, 127, 255  // Layer 11 (MEH-LOW)
#define RGB_PALE_GOLD       255, 170,   0  // Layer 12 (MEH-HIGH)
#define RGB_WILD_ORCHID     170,   0, 255  // Layer 13 (HYPR-LOW)
#define RGB_PURE_WHITE      255, 255, 255  // Layer 14 (HYPR-HI)
#define RGB_WARM_CORAL      255,  85,  85  // Layer 15 (SYSTEM)

// Dedicated 8-Spectrum Color Definitions for Modifiers
#define RGB_BLAZE_ORANGE    255,  60,   0  // Left Ctrl  (LED 0)
#define RGB_HOT_MAGENTA     255,   0, 128  // Left Shift (LED 1)
#define RGB_NEON_LIME         0, 255,  60  // Left Alt   (LED 2)
#define RGB_ELECTRIC_BLUE     0, 160, 255  // Left GUI   (LED 3)
#define RGB_DEEP_VIOLET     170,   0, 255  // Right GUI  (LED 4)
#define RGB_CYBER_YELLOW_M  255, 230,   0  // Right Alt  (LED 5)
#define RGB_VIVID_CYAN        0, 255, 210  // Right Shift (LED 6)
#define RGB_CRIMSON_RED     255,   0,   0  // Right Ctrl (LED 7)

// Color Assignment Matrix Helper Macros
#define ASSIGN_RGB(r_var, g_var, b_var, rgb_macro) do { \
    uint8_t _c[] = {rgb_macro}; \
    r_var = _c[0]; g_var = _c[1]; b_var = _c[2]; \
} while(0)

#define ASSIGN_RGB_ARR(arr, rgb_macro) do { \
    uint8_t _c[] = {rgb_macro}; \
    arr[0] = _c[0]; arr[1] = _c[1]; arr[2] = _c[2]; \
} while(0)
