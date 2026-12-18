// SPDX-License-Identifier: GPL-2.0-only
#include "oled_display.h"

#include "layers_config.h"
#include "oled_symbol_bitmaps.h"

typedef enum {
    ACTION_TAP,
    ACTION_HOLD,
} key_action_t;

typedef struct {
    uint8_t      layer;
    uint8_t      mods;
    uint8_t      locks;
    uint8_t      local_locks;
    uint16_t     keycode;
    key_action_t action;
    bool         caps_word_active;
    bool         initialized;
} display_state_t;

static display_state_t last_layer_screen;
static display_state_t last_status_screen;
static uint16_t        last_keycode;
static key_action_t    last_key_action = ACTION_TAP;
static uint32_t        splash_started_at;
static uint8_t         last_splash_frame = UINT8_MAX;
static bool            splash_timer_started;

#define GHOST_SPLASH_DURATION 1500
#define GHOST_SPLASH_FRAME_MS 250

static const uint8_t layer_icons[UNICORNE_LAYER_COUNT][8] PROGMEM = {
    {0x00, 0x66, 0x5A, 0x66, 0x00, 0x66, 0x5A, 0x66}, // base: key matrix
    {0x18, 0x3C, 0x7E, 0x18, 0x7E, 0x3C, 0x18, 0x00}, // alt: opposing arrows
    {0x14, 0x55, 0x7F, 0x55, 0x7F, 0x55, 0x14, 0x00}, // rgb: light rays
    {0x3C, 0x42, 0x20, 0x10, 0x10, 0x20, 0x42, 0x3C}, // sym: paired braces
    {0x18, 0x24, 0x42, 0x42, 0x42, 0x42, 0x24, 0x18}, // brkt: paired brackets
    {0x7E, 0x42, 0x5A, 0x42, 0x5A, 0x42, 0x7E, 0x00}, // num: keypad
    {0x18, 0x3C, 0x5A, 0x18, 0x18, 0x5A, 0x3C, 0x18}, // nav: directional pad
    {0x7E, 0x42, 0x42, 0x5A, 0x42, 0x18, 0x3C, 0x18}, // fnlo: down arrow key
    {0x18, 0x3C, 0x18, 0x42, 0x5A, 0x42, 0x42, 0x7E}, // fnhi: up arrow key
    {0x42, 0x66, 0x5A, 0x42, 0x5A, 0x66, 0x42, 0x00}, // media: play and pause
    {0x18, 0x3C, 0x3C, 0x7E, 0x7E, 0x5A, 0x5A, 0x18}, // mouse
    {0x18, 0x5A, 0x3C, 0x7E, 0x3C, 0x5A, 0x18, 0x00}, // system: gear
};

static const uint8_t num_lock_icon[8] PROGMEM    = {0x7E, 0x42, 0x5A, 0x42, 0x5A, 0x42, 0x7E, 0x00}; // custom; no ISO-tagged Num Lock glyph
static const uint8_t scroll_lock_icon[8] PROGMEM = {0x18, 0x3C, 0x18, 0x7E, 0x18, 0x3C, 0x18, 0x00}; // custom; no ISO-tagged Scroll Lock glyph

// Rasterized from assets/nachtgespenst_ghost.svg; see its MIT license.
static const uint8_t ghost_splash[32][4] PROGMEM = {
    {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x01, 0x80}, {0x00, 0x00, 0x03, 0x00}, {0x00, 0x03, 0x06, 0x00}, {0x00, 0x0F, 0xEE, 0x00}, {0x00, 0x1F, 0xF7, 0x00}, {0x00, 0x3F, 0xFF, 0x00}, {0x00, 0x3F, 0xFB, 0xF0}, {0x00, 0x33, 0x3B, 0xE0}, {0x00, 0x63, 0x1D, 0xC0}, {0x00, 0x63, 0x1C, 0x00}, {0x00, 0x33, 0x34, 0x00}, {0x00, 0x77, 0xB8, 0x00}, {0x00, 0xEF, 0xDC, 0x00}, {0x00, 0xEF, 0xDC, 0x00}, {0x00, 0xFC, 0xFC, 0x00}, {0x00, 0xDC, 0xEC, 0x00}, {0x00, 0x3C, 0xF4, 0x00}, {0x00, 0x3C, 0xFC, 0x00}, {0x00, 0x3C, 0xFC, 0x00}, {0x00, 0x7C, 0xFE, 0x00}, {0x00, 0x7C, 0xFE, 0x00}, {0x00, 0x7F, 0xFE, 0x00}, {0x00, 0x7F, 0xFE, 0x00}, {0x00, 0x1E, 0x78, 0x00}, {0x00, 0x0C, 0x30, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00},
};

static void draw_last_key(uint16_t keycode);

static bool display_state_changed(display_state_t *previous, const display_state_t *current) {
    if (!previous->initialized || previous->layer != current->layer || previous->mods != current->mods || previous->locks != current->locks || previous->local_locks != current->local_locks || previous->keycode != current->keycode || previous->action != current->action || previous->caps_word_active != current->caps_word_active) {
        *previous             = *current;
        previous->initialized = true;
        return true;
    }

    return false;
}

static void draw_layer_number(uint8_t layer) {
    oled_set_cursor(0, 0);
    oled_write_char('l', false);
    if (layer < UNICORNE_LAYER_COUNT) {
        oled_write_char((char)('0' + layer / 10), false);
        oled_write_char((char)('0' + layer % 10), false);
    } else {
        oled_write(PSTR("??"), false);
    }
}

static void draw_bitmap_scaled(const uint8_t rows[8], uint8_t x, uint8_t y, uint8_t scale) {
    for (uint8_t row = 0; row < 8; row++) {
        uint8_t bits = pgm_read_byte(&rows[row]);
        for (uint8_t col = 0; col < 8; col++) {
            if (bits & (1U << (7 - col))) {
                for (uint8_t dy = 0; dy < scale; dy++) {
                    for (uint8_t dx = 0; dx < scale; dx++) {
                        oled_write_pixel(x + col * scale + dx, y + row * scale + dy, true);
                    }
                }
            }
        }
    }
}

static void draw_bitmap(const uint8_t rows[8], uint8_t x, uint8_t y) {
    draw_bitmap_scaled(rows, x, y, 2);
}

static void draw_symbol_bitmap(const uint32_t rows[16], uint8_t x, uint8_t y) {
    for (uint8_t row = 0; row < 16; row++) {
        uint32_t bits = pgm_read_dword(&rows[row]);
        for (uint8_t col = 0; col < 24; col++) {
            if (bits & (1UL << (23 - col))) {
                oled_write_pixel(x + col, y + row, true);
            }
        }
    }
}

static void draw_lock_indicator(uint8_t row, bool local) {
    static const uint8_t solid_dot[5] PROGMEM   = {0x0E, 0x1F, 0x1F, 0x1F, 0x0E};
    static const uint8_t hollow_ring[5] PROGMEM = {0x0E, 0x11, 0x11, 0x11, 0x0E};
    const uint8_t       *shape                  = local ? hollow_ring : solid_dot;

    for (uint8_t y = 0; y < 5; y++) {
        uint8_t bits = pgm_read_byte(&shape[y]);
        for (uint8_t x = 0; x < 5; x++) {
            if (bits & (1U << (4 - x))) {
                oled_write_pixel(26 + x, row * OLED_FONT_HEIGHT + 1 + y, true);
            }
        }
    }
}

static void draw_lock_status(uint8_t row, const uint8_t icon[8], bool active, bool local) {
    draw_bitmap_scaled(icon, 4, row * OLED_FONT_HEIGHT, 1);
    if (active) {
        draw_lock_indicator(row, local);
    }
}

static void draw_ghost_splash(uint8_t y) {
    for (uint8_t row = 0; row < 32; row++) {
        for (uint8_t byte = 0; byte < 4; byte++) {
            uint8_t bits = pgm_read_byte(&ghost_splash[row][byte]);
            for (uint8_t bit = 0; bit < 8; bit++) {
                if (bits & (0x80U >> bit)) {
                    oled_write_pixel(byte * 8 + bit, y + row, true);
                }
            }
        }
    }
}

static bool draw_startup_splash(void) {
    if (!splash_timer_started) {
        splash_started_at    = timer_read32();
        splash_timer_started = true;
    }

    uint32_t elapsed = timer_elapsed32(splash_started_at);
    if (elapsed >= GHOST_SPLASH_DURATION) {
        return false;
    }

    uint8_t frame = (elapsed / GHOST_SPLASH_FRAME_MS) % 2;
    if (frame != last_splash_frame) {
        oled_clear();
        draw_ghost_splash(44 + frame * 2);
        oled_set_cursor(0, 11);
        oled_write(PSTR("nacht"), false);
        last_splash_frame = frame;
    }
    return true;
}

static void draw_layer_screen(const display_state_t *state) {
    oled_clear();
    draw_layer_number(state->layer);

    if (state->layer < UNICORNE_LAYER_COUNT) {
        draw_bitmap_scaled(layer_icons[state->layer], 4, 16, 3);
    }

    oled_set_cursor(0, 5);
    oled_write(PSTR("last"), false);
    draw_last_key(state->keycode);

    oled_set_cursor(0, 8);
    oled_write(state->action == ACTION_HOLD ? PSTR("hold") : PSTR("tap"), false);
}

static uint8_t collapse_meh_hyper(uint8_t mods, const char **label) {
    bool has_ctrl  = (mods & MOD_MASK_CTRL) != 0;
    bool has_shift = (mods & MOD_MASK_SHIFT) != 0;
    bool has_alt   = (mods & MOD_MASK_ALT) != 0;
    bool has_gui   = (mods & MOD_MASK_GUI) != 0;

    if (has_ctrl && has_shift && has_alt && has_gui) {
        *label = PSTR("hyper");
        return 0;
    }
    if (has_ctrl && has_shift && has_alt) {
        *label = PSTR("meh");
        return 0;
    }

    *label = PSTR("-");
    return mods;
}

static void draw_modifier_row(uint8_t mods, uint8_t row, bool left) {
    static const uint8_t left_masks[] = {
        MOD_BIT(KC_LCTL),
        MOD_BIT(KC_LSFT),
        MOD_BIT(KC_LALT),
        MOD_BIT(KC_LGUI),
    };
    static const uint8_t right_masks[] = {
        MOD_BIT(KC_RCTL),
        MOD_BIT(KC_RSFT),
        MOD_BIT(KC_RALT),
        MOD_BIT(KC_RGUI),
    };
    const uint8_t *masks = left ? left_masks : right_masks;

    oled_set_cursor(0, row);
    oled_write_char(left ? 'l' : 'r', false);
    for (uint8_t i = 0; i < 4; i++) {
        bool           active = (mods & masks[i]) != 0;
        uint8_t        x      = 6 + i * 6;
        uint8_t        y      = row * OLED_FONT_HEIGHT;
        const uint8_t *icon;

        switch (i) {
            case 0:
                icon = modifier_control_icon;
                break;
            case 1:
                icon = modifier_shift_icon;
                break;
            case 2:
                icon = modifier_alt_icon;
                break;
            default:
                icon = modifier_command_icon;
                break;
        }

        for (uint8_t icon_row = 0; icon_row < 8; icon_row++) {
            uint8_t bits = pgm_read_byte(&icon[icon_row]);
            for (uint8_t col = 0; col < 6; col++) {
                if (active) {
                    oled_write_pixel(x + col, y + icon_row, true);
                }
                if (bits & (1U << (5 - col))) {
                    oled_write_pixel(x + col, y + icon_row, !active);
                }
            }
        }
    }
}

static void draw_status_screen(const display_state_t *state) {
    const char *combo_label;
    uint8_t     visible_mods = collapse_meh_hyper(state->mods, &combo_label);

    oled_clear();
    draw_layer_number(state->layer);
    if (state->layer < UNICORNE_LAYER_COUNT) {
        draw_bitmap_scaled(layer_icons[state->layer], 24, 0, 1);
    }

    draw_modifier_row(visible_mods, 2, true);
    draw_modifier_row(visible_mods, 3, false);

    if (state->mods != 0 && visible_mods == 0) {
        oled_set_cursor(0, 4);
        oled_write(combo_label, false);
    }
    draw_lock_status(6, caps_lock_icon, (state->locks & 0x01) != 0, (state->local_locks & 0x01) != 0);
    draw_lock_status(7, num_lock_icon, (state->locks & 0x02) != 0, (state->local_locks & 0x02) != 0);
    draw_lock_status(8, scroll_lock_icon, (state->locks & 0x04) != 0, (state->local_locks & 0x04) != 0);

    draw_bitmap_scaled(caps_lock_icon, 2, 9 * OLED_FONT_HEIGHT, 1);
    oled_set_cursor(2, 9);
    oled_write_char('w', state->caps_word_active);
    if (state->caps_word_active) {
        draw_lock_indicator(9, true);
    }
}

oled_rotation_t nicenemo_oled_rotation(oled_rotation_t rotation) {
#ifdef SPLIT_KEYBOARD
    return is_keyboard_left() ? OLED_ROTATION_270 : OLED_ROTATION_90;
#else
    return rotation;
#endif
}

void nicenemo_oled_record_key(uint16_t keycode, keyrecord_t *record) {
    bool is_dual_role = IS_QK_MOD_TAP(keycode) || IS_QK_LAYER_TAP(keycode);

    if (record->event.pressed) {
        last_keycode = keycode;
        if (IS_QK_MOD_TAP(keycode)) {
            last_keycode = QK_MOD_TAP_GET_TAP_KEYCODE(keycode);
        } else if (IS_QK_LAYER_TAP(keycode)) {
            last_keycode = QK_LAYER_TAP_GET_TAP_KEYCODE(keycode);
        }
        last_key_action = ACTION_TAP;
    } else if (is_dual_role) {
        last_key_action = record->tap.count == 0 ? ACTION_HOLD : ACTION_TAP;
    }
}

void nicenemo_oled_render(bool caps_word_active, uint8_t locks, uint8_t local_locks) {
    if (draw_startup_splash()) {
        return;
    }

    uint8_t         layer = get_highest_layer(layer_state);
    uint8_t         mods  = get_mods();
    display_state_t state = {
        .layer            = layer,
        .mods             = mods,
        .locks            = locks,
        .local_locks      = local_locks,
        .keycode          = last_keycode,
        .action           = last_key_action,
        .caps_word_active = caps_word_active,
    };

#ifdef ONE_SHOT_ENABLE
    state.mods |= get_oneshot_mods();
#endif

    if (is_keyboard_left()) {
        state.mods             = 0;
        state.locks            = 0;
        state.local_locks      = 0;
        state.caps_word_active = false;
        if (display_state_changed(&last_layer_screen, &state)) {
            draw_layer_screen(&state);
        }
    } else {
        state.keycode = KC_NO;
        state.action  = ACTION_TAP;
        if (display_state_changed(&last_status_screen, &state)) {
            draw_status_screen(&state);
        }
    }
}

static char keycode_character(uint16_t keycode) {
    if (keycode >= KC_A && keycode <= KC_Z) {
        return (char)('a' + keycode - KC_A);
    }
    if (keycode >= KC_1 && keycode <= KC_9) {
        return (char)('1' + keycode - KC_1);
    }
    if (keycode == KC_0) {
        return '0';
    }

    switch (keycode) {
        case KC_MINS:
            return '-';
        case KC_EQL:
            return '=';
        case KC_LBRC:
            return '[';
        case KC_RBRC:
            return ']';
        case KC_BSLS:
            return '\\';
        case KC_SCLN:
            return ';';
        case KC_QUOT:
            return '\'';
        case KC_GRV:
            return '`';
        case KC_COMM:
            return ',';
        case KC_DOT:
            return '.';
        case KC_SLSH:
            return '/';
        default:
            return '\0';
    }
}

static void draw_last_key(uint16_t keycode) {
    const uint32_t *icon       = NULL;
    const uint8_t  *small_icon = NULL;

    switch (keycode) {
        case KC_DEL:
            icon = delete_icon;
            break;
        case KC_BSPC:
            icon = backspace_icon;
            break;
        case KC_INS:
            icon = insert_icon;
            break;
        case KC_ENT:
            icon = enter_icon;
            break;
        case KC_TAB:
            icon = tab_icon;
            break;
        case KC_ESC:
            icon = escape_icon;
            break;
        case KC_PGUP:
            icon = previous_page_icon;
            break;
        case KC_PGDN:
            icon = next_page_icon;
            break;
        case KC_PSCR:
            icon = print_screen_icon;
            break;
        case KC_PAUS:
            icon = pause_icon;
            break;
        case KC_UNDO:
            icon = undo_icon;
            break;
        case KC_CAPS:
        case KC_LOCKING_CAPS_LOCK:
            icon = caps_lock_key_icon;
            break;
        case KC_NUM:
        case KC_LOCKING_NUM_LOCK:
            small_icon = num_lock_icon;
            break;
        case KC_SCRL:
        case KC_LOCKING_SCROLL_LOCK:
            small_icon = scroll_lock_icon;
            break;
        case KC_KP_DOT:
            icon = decimal_icon;
            break;
        case KC_KP_ENTER:
            icon = alt_enter_icon;
            break;
        case KC_LCTL:
        case KC_RCTL:
            icon = control_icon;
            break;
        case KC_LSFT:
        case KC_RSFT:
            icon = shift_icon;
            break;
        case KC_LALT:
        case KC_RALT:
            icon = alt_icon;
            break;
        case KC_LGUI:
        case KC_RGUI:
            icon = command_icon;
            break;
        default:
            break;
    }

    if (icon != NULL) {
        draw_symbol_bitmap(icon, 4, 48);
        return;
    }
    if (small_icon != NULL) {
        draw_bitmap(small_icon, 8, 48);
        return;
    }

    char character = keycode_character(keycode);
    if (character != '\0') {
        oled_set_cursor(2, 6);
        oled_write_char(character, false);
        return;
    }

    oled_set_cursor(1, 6);
    switch (keycode) {
        case KC_ESC:
            oled_write(PSTR("esc"), false);
            break;
        case KC_SPC:
            oled_write(PSTR("spc"), false);
            break;
        case KC_LEFT:
            oled_write(PSTR("left"), false);
            break;
        case KC_RIGHT:
            oled_write(PSTR("rght"), false);
            break;
        case KC_UP:
            oled_write(PSTR("up"), false);
            break;
        case KC_DOWN:
            oled_write(PSTR("down"), false);
            break;
        default:
            oled_write(PSTR("-"), false);
            break;
    }
}
