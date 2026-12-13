#include QMK_KEYBOARD_H

// Modular Component Headers
#include "strings_config.h"
#include "layers_config.h"
#include "colors_config.h"

// Toets op de configuratielaag (laag 2); in keymap.json staat QK_USER_0
#define RIPPLE_TOGG QK_USER_0

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
#ifdef RGB_MATRIX_ENABLE
    if (keycode == RIPPLE_TOGG) {
        if (record->event.pressed) {
            // Het effect (niet een eigen vlag) is de schakelstand: QMK synct dat naar de andere helft
            bool off = rgb_matrix_get_mode() == RGB_MATRIX_SOLID_COLOR;
            rgb_matrix_enable_noeeprom();
            rgb_matrix_mode_noeeprom(off ? RGB_MATRIX_MULTISPLASH : RGB_MATRIX_SOLID_COLOR);
        }
        return false;
    }
#endif
    return true;
}

// ==========================================================================
// 1. Dynamic Text State Engine (Onveranderd)
// ==========================================================================
static const char* evaluate_modifier_text(void) {
    uint8_t mods = get_mods();
#ifdef ONE_SHOT_ENABLE
    mods |= get_oneshot_mods();
#endif

    if (mods == 0) return PSTR(STR_NO_MODS);

    if ((mods & MOD_BIT(KC_LSFT)) && (mods & MOD_BIT(KC_RSFT))) return PSTR(STR_BOTH_SHIFTS);
    if ((mods & MOD_BIT(KC_LCTL)) && (mods & MOD_BIT(KC_RCTL))) return PSTR(STR_BOTH_CONTROLS);
    if ((mods & MOD_BIT(KC_LALT)) && (mods & MOD_BIT(KC_RALT))) return PSTR(STR_BOTH_ALTS);
    if ((mods & MOD_BIT(KC_LGUI)) && (mods & MOD_BIT(KC_RGUI))) return PSTR(STR_BOTH_GUIS);

    uint8_t left_mask = (MOD_BIT(KC_LCTL) | MOD_BIT(KC_LSFT) | MOD_BIT(KC_LALT) | MOD_BIT(KC_LGUI));
    if ((mods & left_mask) == left_mask) return PSTR(STR_L_HYPER);

    uint8_t meh_mask = (MOD_BIT(KC_LCTL) | MOD_BIT(KC_LSFT) | MOD_BIT(KC_LALT));
    if ((mods & meh_mask) == meh_mask) return PSTR(STR_L_MEH);

    if (mods & MOD_MASK_SHIFT) return (mods & MOD_BIT(KC_RSFT)) ? PSTR(STR_R_SHIFT) : PSTR(STR_L_SHIFT);
    if (mods & MOD_MASK_CTRL)  return (mods & MOD_BIT(KC_RCTL)) ? PSTR(STR_R_CTRL) : PSTR(STR_L_CTRL);
    if (mods & MOD_MASK_ALT)   return (mods & MOD_BIT(KC_RALT)) ? PSTR(STR_R_ALT) : PSTR(STR_L_ALT);
    if (mods & MOD_MASK_GUI)   return (mods & MOD_BIT(KC_RGUI)) ? PSTR(STR_R_GUI) : PSTR(STR_L_GUI);

    return PSTR("MULTIPLE");
}

// ==========================================================================
// 2. Dual-Line OLED Update Logic (Onveranderd)
// ==========================================================================
#ifdef OLED_ENABLE
bool oled_task_user(void) {
    if (!is_keyboard_master()) {
        oled_write_ln(PSTR(STR_DEV_SECONDARY), false);
        return false;
    }

    static const char *const layer_names[] PROGMEM = {
        PSTR(STR_LNAME_BASE),     PSTR(STR_LNAME_ALT_BASE), PSTR(STR_LNAME_RGB_HW),   PSTR(STR_LNAME_SYM_CHRD),
        PSTR(STR_LNAME_BRACKETS), PSTR(STR_LNAME_NUMPAD),   PSTR(STR_LNAME_NAV_EDIT), PSTR(STR_LNAME_FN_LOW),
        PSTR(STR_LNAME_FN_HIGH),  PSTR(STR_LNAME_MEDIA),    PSTR(STR_LNAME_MOUSE),    PSTR(STR_LNAME_MEH_LOW),
        PSTR(STR_LNAME_MEH_HIGH), PSTR(STR_LNAME_HYPR_LOW), PSTR(STR_LNAME_HYPR_HI),  PSTR(STR_LNAME_SYSTEM)
    };

    oled_write_ln(PSTR(STR_DEV_PRIMARY), false);

    uint8_t current_layer = get_highest_layer(layer_state);
    oled_write(PSTR("L"), false);
    oled_write(get_u8_str(current_layer, ' '), false);
    oled_write(PSTR(": "), false);

    if (current_layer < 16) {
        oled_write_ln((const char *)pgm_read_ptr(&layer_names[current_layer]), false);
    } else {
        oled_write_ln(PSTR("UNKNOWN"), false);
    }

    oled_write(PSTR("> "), false);
    oled_write_ln(evaluate_modifier_text(), false);

    return false;
}
#endif

// ==========================================================================
// 3. Conditional Underglow Logic (6 LEDs per side - Black by Default)
// ==========================================================================
#ifdef RGB_MATRIX_ENABLE

// Start zonder effect (per-key leds uit), ook als in EEPROM een ander effect is bewaard
void keyboard_post_init_user(void) {
    rgb_matrix_enable_noeeprom();
    rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
}

static inline void assign_rgb_to_array(uint8_t target[3], uint8_t r, uint8_t g, uint8_t b) {
    target[0] = r;
    target[1] = g;
    target[2] = b;
}

bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    uint8_t current_layer = get_highest_layer(layer_state);
    uint8_t mods          = get_mods();
#ifdef ONE_SHOT_ENABLE
    mods |= get_oneshot_mods();
#endif

    // SOLID_COLOR betekent "ripple uit": per-key leds donker
    if (rgb_matrix_get_mode() == RGB_MATRIX_SOLID_COLOR) {
        for (uint8_t i = led_min; i < led_max; i++) {
            rgb_matrix_set_color(i, 0, 0, 0);
        }
    }

    // Lokale buffer voor uitsluitend de 6 underglow-leds van de actieve helft (standaard uit/zwart)
    uint8_t led_colors[6][3] = {{0, 0, 0}};
    bool render_underglow = false;

    // A. LAAG INDICATIE (Alleen actief vanaf L2 of hoger)
    if (current_layer >= 2) {
        render_underglow = true;
        uint8_t bg_r = 0, bg_g = 0, bg_b = 0;
        switch (current_layer) {
            case 2:  ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_TRUE_BLUE);       break; // Navigatie
            case 3:  ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_CYBER_YELLOW);    break; // Numpad
            case 4:  ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_DEEP_MAGENTA);    break; // Symbolen
            case 5:  ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_HYPER_CYAN);     break;
            case 6:  ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_SAFETY_ORANGE);   break;
            case 7:  ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_TOXIC_GREEN);    break;
            case 8:  ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_NEON_PURPLE);    break;
            case 9:  ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_HOT_PINK);       break;
            case 10: ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_MINT_ICE);       break;
            case 11: ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_SKY_BLUE);       break;
            case 12: ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_PALE_GOLD);      break;
            case 13: ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_WILD_ORCHID);    break;
            case 14: ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_PURE_WHITE);     break;
            case 15: ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_WARM_CORAL);     break; // Systeem
        }
        for (uint8_t i = 0; i < 6; i++) {
            assign_rgb_to_array(led_colors[i], bg_r, bg_g, bg_b);
        }
    }

    // B. MODIFIER EN COMBINATIE LOGICA
    if (mods != 0) {
        render_underglow = true;

        if (is_keyboard_left()) {
            uint8_t l_mods = mods & (MOD_BIT(KC_LCTL) | MOD_BIT(KC_LSFT) | MOD_BIT(KC_LALT) | MOD_BIT(KC_LGUI));
            uint8_t full_left_mask = (MOD_BIT(KC_LCTL) | MOD_BIT(KC_LSFT) | MOD_BIT(KC_LALT) | MOD_BIT(KC_LGUI));

            // Chords / Combinaties op links
            if ((l_mods & MOD_BIT(KC_LCTL)) && (l_mods & MOD_BIT(KC_LSFT))) {
                // Ctrl + Shift Combo -> Gesplitste zones
                assign_rgb_to_array(led_colors[0], 255, 128, 0); assign_rgb_to_array(led_colors[1], 255, 128, 0); assign_rgb_to_array(led_colors[2], 255, 128, 0); // Ctrl (Oranje)
                assign_rgb_to_array(led_colors[3], 255, 0, 255); assign_rgb_to_array(led_colors[4], 255, 0, 255); assign_rgb_to_array(led_colors[5], 255, 0, 255); // Shift (Magenta)
            }
            else if ((l_mods & MOD_BIT(KC_LALT)) && (l_mods & MOD_BIT(KC_LGUI))) {
                // Alt + GUI Combo
                assign_rgb_to_array(led_colors[0], 0, 255, 255); assign_rgb_to_array(led_colors[1], 0, 255, 255); assign_rgb_to_array(led_colors[2], 0, 255, 255); // GUI (Cyan)
                assign_rgb_to_array(led_colors[3], 0, 255, 0);   assign_rgb_to_array(led_colors[4], 0, 255, 0);   assign_rgb_to_array(led_colors[5], 0, 255, 0);   // Alt (Lime)
            }
            else if (l_mods == full_left_mask) {
                // Hyper (Alle linker mods) -> Volledig Wit
                for(uint8_t i = 0; i < 6; i++) assign_rgb_to_array(led_colors[i], 255, 255, 255);
            }
            // Enkele Modifiers op links
            else {
                if (mods & MOD_BIT(KC_LGUI)) { // GUI -> Buitenzone Cyan
                    assign_rgb_to_array(led_colors[0], 0, 255, 255); assign_rgb_to_array(led_colors[1], 0, 255, 255); assign_rgb_to_array(led_colors[2], 0, 255, 255);
                }
                if (mods & MOD_BIT(KC_LALT)) { // Alt -> Binnenzone Lime
                    assign_rgb_to_array(led_colors[3], 0, 255, 0);   assign_rgb_to_array(led_colors[4], 0, 255, 0);   assign_rgb_to_array(led_colors[5], 0, 255, 0);
                }
                if (mods & MOD_BIT(KC_LSFT)) { // Shift -> Alles Magenta
                    for(uint8_t i = 0; i < 6; i++) assign_rgb_to_array(led_colors[i], 255, 0, 255);
                }
                if (mods & MOD_BIT(KC_LCTL)) { // Ctrl -> Alles Oranje
                    for(uint8_t i = 0; i < 6; i++) assign_rgb_to_array(led_colors[i], 255, 128, 0);
                }
            }
        }
        else { // RECHTERKANT HARDWARE
            uint8_t r_mods = mods & (MOD_BIT(KC_RCTL) | MOD_BIT(KC_RSFT) | MOD_BIT(KC_RALT) | MOD_BIT(KC_RGUI));

            // Chords op rechts
            if ((r_mods & MOD_BIT(KC_RCTL)) && (r_mods & MOD_BIT(KC_RSFT))) {
                assign_rgb_to_array(led_colors[0], 255, 128, 0); assign_rgb_to_array(led_colors[1], 255, 128, 0); assign_rgb_to_array(led_colors[2], 255, 128, 0);
                assign_rgb_to_array(led_colors[3], 255, 0, 255); assign_rgb_to_array(led_colors[4], 255, 0, 255); assign_rgb_to_array(led_colors[5], 255, 0, 255);
            }
            else if ((r_mods & MOD_BIT(KC_RALT)) && (r_mods & MOD_BIT(KC_RGUI))) {
                assign_rgb_to_array(led_colors[0], 0, 255, 255); assign_rgb_to_array(led_colors[1], 0, 255, 255); assign_rgb_to_array(led_colors[2], 0, 255, 255);
                assign_rgb_to_array(led_colors[3], 0, 255, 0);   assign_rgb_to_array(led_colors[4], 0, 255, 0);   assign_rgb_to_array(led_colors[5], 0, 255, 0);
            }
            // Enkele Modifiers op rechts
            else {
                if (mods & MOD_BIT(KC_RGUI)) {
                    assign_rgb_to_array(led_colors[3], 128, 0, 255); assign_rgb_to_array(led_colors[4], 128, 0, 255); assign_rgb_to_array(led_colors[5], 128, 0, 255); // Deep Violet
                }
                if (mods & MOD_BIT(KC_RALT)) {
                    assign_rgb_to_array(led_colors[0], 255, 200, 0); assign_rgb_to_array(led_colors[1], 255, 200, 0); assign_rgb_to_array(led_colors[2], 255, 200, 0); // Cyber Yellow
                }
                if (mods & MOD_BIT(KC_RSFT)) {
                    for(uint8_t i = 0; i < 6; i++) assign_rgb_to_array(led_colors[i], 0, 255, 255); // Cyan
                }
                if (mods & MOD_BIT(KC_RCTL)) {
                    for(uint8_t i = 0; i < 6; i++) assign_rgb_to_array(led_colors[i], 200, 0, 0); // Crimson Red
                }
            }
        }
    }

    // De 6 underglow-leds van deze helft: links LED 0-5, rechts LED 27-32. De per-key leds blijven van het effect.
    uint8_t first = is_keyboard_left() ? 0 : 27;
    for (uint8_t i = 0; i < 6; i++) {
        uint8_t r = render_underglow ? led_colors[i][0] : 0;
        uint8_t g = render_underglow ? led_colors[i][1] : 0;
        uint8_t b = render_underglow ? led_colors[i][2] : 0;
        RGB_MATRIX_INDICATOR_SET_COLOR(first + i, r, g, b);
    }

    return false;
}
#endif

// ==========================================================================
// 4. Native Achordion / Bilateral Combinations Core Logic (Onveranderd)
// ==========================================================================
bool hold_optional_hands_user(uint16_t keycode, keyrecord_t *record, uint8_t row, uint8_t col) {
    if (keycode < QK_MOD_TAP || keycode > QK_MOD_TAP_MAX) return true;

#if defined(SPLIT_KEYBOARD)
    uint8_t highest_active_hand = (record->event.key.row < (MATRIX_ROWS / 2));
    uint8_t targeted_hand       = (row < (MATRIX_ROWS / 2));

    if (highest_active_hand != targeted_hand) return false;
#endif

    return true;
}
