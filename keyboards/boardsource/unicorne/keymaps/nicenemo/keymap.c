// SPDX-License-Identifier: GPL-2.0-only
#include QMK_KEYBOARD_H

// Modular Component Headers
#include "strings_config.h"
#include "layers_config.h"
#include "colors_config.h"
#include "raw_hid.h"
#include "transactions.h"
#ifdef OLED_ENABLE
#    include "oled_display.h"
#endif
#ifdef CAPS_WORD_ENABLE
#    include "caps_word.h"
#endif

typedef struct {
    bool     enabled;
    bool     caps_word_active;
    uint8_t  lock_state;
    uint8_t  local_lock_mask;
    uint8_t  ripple_mode;
    uint8_t  ripple_origin_x;
    uint8_t  ripple_origin_y;
    bool     ripple_active;
    uint32_t ripple_started_at;
    uint8_t  colors[54][3];
} pc_led_state_t;

STATIC_ASSERT(sizeof(pc_led_state_t) <= RPC_M2S_BUFFER_SIZE, "PC LED sync state exceeds split RPC buffer");

static pc_led_state_t pc_led_state;

enum {
    LOCK_CAPS_BIT   = 0x01,
    LOCK_NUM_BIT    = 0x02,
    LOCK_SCROLL_BIT = 0x04,
    LOCK_ALL_BITS   = LOCK_CAPS_BIT | LOCK_NUM_BIT | LOCK_SCROLL_BIT,
    LOCK_ECHO_MS    = 500,
};

enum {
    RIPPLE_MODE_OFF = 0,
    RIPPLE_MODE_ALL_KEYS,
    RIPPLE_MODE_MODIFIERS_ONLY,
    RIPPLE_MODE_COUNT,
};

#define RIPPLE_EEPROM_MAGIC 0x52500000UL

typedef struct {
    uint8_t  host_state;
    uint8_t  local_state;
    uint8_t  local_mask;
    uint8_t  pending_mask;
    uint8_t  pending_baseline;
    uint8_t  pending_target;
    uint32_t pending_since[3];
} lock_feedback_t;

static lock_feedback_t lock_feedback;

static void sync_pc_led_state(void) {
#ifdef SPLIT_KEYBOARD
    if (is_keyboard_master()) {
        transaction_rpc_send(RPC_ID_USER_PC_LED_SYNC, sizeof(pc_led_state), &pc_led_state);
    }
#endif
}

static uint8_t lock_state_from_host(led_t led_state) {
    return (led_state.caps_lock ? LOCK_CAPS_BIT : 0) | (led_state.num_lock ? LOCK_NUM_BIT : 0) | (led_state.scroll_lock ? LOCK_SCROLL_BIT : 0);
}

static void sync_lock_feedback_state(void) {
    pc_led_state.lock_state      = (lock_feedback.host_state & (uint8_t)~lock_feedback.local_mask) | (lock_feedback.local_state & lock_feedback.local_mask);
    pc_led_state.local_lock_mask = lock_feedback.local_mask;
    sync_pc_led_state();
}

static uint8_t lock_bit_for_keycode(uint16_t keycode) {
    switch (keycode) {
        case KC_CAPS_LOCK:
        case KC_LOCKING_CAPS_LOCK:
            return LOCK_CAPS_BIT;
        case KC_NUM_LOCK:
        case KC_LOCKING_NUM_LOCK:
            return LOCK_NUM_BIT;
        case KC_SCROLL_LOCK:
        case KC_LOCKING_SCROLL_LOCK:
            return LOCK_SCROLL_BIT;
        default:
            return 0;
    }
}

static uint8_t lock_index_for_bit(uint8_t bit) {
    return bit == LOCK_CAPS_BIT ? 0 : bit == LOCK_NUM_BIT ? 1 : 2;
}

static void handle_lock_key_press(uint16_t keycode) {
#ifdef SPLIT_KEYBOARD
    if (!is_keyboard_master()) {
        return;
    }
#endif

    uint8_t bit = lock_bit_for_keycode(keycode);
    if (bit == 0) {
        return;
    }

    if (lock_feedback.local_mask & bit) {
        lock_feedback.local_state ^= bit;
        sync_lock_feedback_state();
        return;
    }

    uint8_t index = lock_index_for_bit(bit);
    if (!(lock_feedback.pending_mask & bit)) {
        lock_feedback.pending_baseline = (lock_feedback.pending_baseline & (uint8_t)~bit) | (lock_feedback.host_state & bit);
        lock_feedback.pending_target   = (lock_feedback.pending_target & (uint8_t)~bit) | (lock_feedback.host_state & bit);
    }
    lock_feedback.pending_target ^= bit;
    lock_feedback.pending_mask |= bit;
    lock_feedback.pending_since[index] = timer_read32();
}

bool led_update_user(led_t led_state) {
#ifdef SPLIT_KEYBOARD
    if (!is_keyboard_master()) {
        return true;
    }
#endif

    uint8_t new_host_state = lock_state_from_host(led_state);
    uint8_t changed        = (new_host_state ^ lock_feedback.host_state) & LOCK_ALL_BITS;
    for (uint8_t index = 0; index < 3; index++) {
        uint8_t bit = (uint8_t)(1U << index);
        if ((lock_feedback.pending_mask & bit) && ((new_host_state ^ lock_feedback.pending_baseline) & bit)) {
            lock_feedback.pending_mask &= (uint8_t)~bit;
        }
        if (changed & bit) {
            lock_feedback.local_mask &= (uint8_t)~bit;
            lock_feedback.local_state = (lock_feedback.local_state & (uint8_t)~bit) | (new_host_state & bit);
        }
    }

    lock_feedback.host_state = new_host_state;
    sync_lock_feedback_state();
    return true;
}

void matrix_scan_user(void) {
#ifdef SPLIT_KEYBOARD
    if (!is_keyboard_master()) {
        return;
    }
#endif

    bool changed = false;
    for (uint8_t index = 0; index < 3; index++) {
        uint8_t bit = (uint8_t)(1U << index);
        if ((lock_feedback.pending_mask & bit) && timer_elapsed32(lock_feedback.pending_since[index]) >= LOCK_ECHO_MS) {
            lock_feedback.local_state = (lock_feedback.local_state & (uint8_t)~bit) | (lock_feedback.pending_target & bit);
            lock_feedback.local_mask |= bit;
            lock_feedback.pending_mask &= (uint8_t)~bit;
            changed = true;
        }
    }

    if (changed) {
        sync_lock_feedback_state();
    }
}

void pc_led_sync_slave_handler(uint8_t initiator2target_buffer_size, const void *initiator2target_buffer, uint8_t target2initiator_buffer_size, void *target2initiator_buffer) {
    if (initiator2target_buffer_size == sizeof(pc_led_state)) {
        pc_led_state = *(const pc_led_state_t *)initiator2target_buffer;
    }
}

void caps_word_set_user(bool active) {
    pc_led_state.caps_word_active = active;
    sync_pc_led_state();
}

// Raw HID protocol (32-byte reports, usage page 0x0059):
//   [0]=0x01 set up to 10 consecutive LEDs: [1]=first index (0..53), [2..31]=RGB triplets
//   [0]=0x02 set one LED: [1]=LED index (0..53), [2..4]=RGB
//   [0]=0xFF clear the PC-driven baseline
void raw_hid_receive(uint8_t *data, uint8_t length) {
    if (length != 32) {
        return;
    }

    if (data[0] == 0x01 && data[1] < 54) {
        pc_led_state.enabled = true;
        for (uint8_t i = 0; i < 10 && data[1] + i < 54; i++) {
            pc_led_state.colors[data[1] + i][0] = data[2 + i * 3];
            pc_led_state.colors[data[1] + i][1] = data[3 + i * 3];
            pc_led_state.colors[data[1] + i][2] = data[4 + i * 3];
        }
        sync_pc_led_state();
    } else if (data[0] == 0x02 && data[1] < 54) {
        pc_led_state.enabled            = true;
        pc_led_state.colors[data[1]][0] = data[2];
        pc_led_state.colors[data[1]][1] = data[3];
        pc_led_state.colors[data[1]][2] = data[4];
        sync_pc_led_state();
    } else if (data[0] == 0xFF) {
        pc_led_state.enabled = false;
        sync_pc_led_state();
    }
}

#ifdef OLED_ENABLE
oled_rotation_t oled_init_user(oled_rotation_t rotation) {
    return nicenemo_oled_rotation(rotation);
}

bool oled_task_user(void) {
    nicenemo_oled_render(pc_led_state.caps_word_active, pc_led_state.lock_state, pc_led_state.local_lock_mask);
    return false;
}
#endif

// ==========================================================================
// 3. Static Underglow Logic (6 LEDs per side - Black by Default)
// ==========================================================================
#ifdef RGB_MATRIX_ENABLE

enum {
    RIPPLE_DURATION_MS       = 1200,
    RIPPLE_SPEED_MS_PER_UNIT = 5,
    RIPPLE_BAND_WIDTH        = 16,
    RIPPLE_MAX_INTENSITY     = 180,
    RIPPLE_NO_LED            = 0xFF,
};

static bool ripple_modifier_leds[RGB_MATRIX_LED_COUNT];

static bool is_modifier_keycode(uint16_t keycode) {
    switch (keycode) {
        case KC_LCTL:
        case KC_LSFT:
        case KC_LALT:
        case KC_LGUI:
        case KC_RCTL:
        case KC_RSFT:
        case KC_RALT:
        case KC_RGUI:
        case KC_MEH:
        case KC_HYPR:
            return true;
        default:
            return keycode >= QK_MOD_TAP && keycode <= QK_MOD_TAP_MAX;
    }
}

static void initialize_ripple_modifier_leds(void) {
    for (uint8_t led = 0; led < RGB_MATRIX_LED_COUNT; led++) {
        ripple_modifier_leds[led] = false;
    }

    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            uint8_t led = g_led_config.matrix_co[row][col];
            if (led == RIPPLE_NO_LED || led >= RGB_MATRIX_LED_COUNT) {
                continue;
            }

            keypos_t key = {.row = row, .col = col};
            for (uint8_t layer = 0; layer < UNICORNE_LAYER_COUNT; layer++) {
                if (is_modifier_keycode(keymap_key_to_keycode(layer, key))) {
                    ripple_modifier_leds[led] = true;
                    break;
                }
            }
        }
    }
}

static void start_key_ripple(uint16_t keycode, keyrecord_t *record) {
    if (record->event.key.row >= MATRIX_ROWS || record->event.key.col >= MATRIX_COLS) {
        return;
    }

    uint8_t led = g_led_config.matrix_co[record->event.key.row][record->event.key.col];
    if (led == RIPPLE_NO_LED || led >= RGB_MATRIX_LED_COUNT) {
        return;
    }
    if (pc_led_state.ripple_mode == RIPPLE_MODE_OFF) {
        return;
    }
    if (pc_led_state.ripple_mode == RIPPLE_MODE_MODIFIERS_ONLY && !is_modifier_keycode(keycode)) {
        return;
    }

    pc_led_state.ripple_origin_x   = g_led_config.point[led].x;
    pc_led_state.ripple_origin_y   = g_led_config.point[led].y;
    pc_led_state.ripple_started_at = timer_read32();
    pc_led_state.ripple_active     = true;
    sync_pc_led_state();
}

static uint8_t ripple_channel(uint8_t baseline, uint8_t intensity) {
    uint16_t value = baseline + intensity;
    return value > UINT8_MAX ? UINT8_MAX : value;
}

static void render_key_ripple(uint8_t led_min, uint8_t led_max) {
    if (!pc_led_state.ripple_active || pc_led_state.ripple_mode == RIPPLE_MODE_OFF) {
        return;
    }

    uint32_t elapsed = timer_elapsed32(pc_led_state.ripple_started_at);
    if (elapsed >= RIPPLE_DURATION_MS) {
        pc_led_state.ripple_active = false;
        return;
    }

    uint16_t radius = elapsed / RIPPLE_SPEED_MS_PER_UNIT;
    for (uint8_t led = led_min; led < led_max; led++) {
        if (pc_led_state.ripple_mode == RIPPLE_MODE_MODIFIERS_ONLY && !ripple_modifier_leds[led]) {
            continue;
        }

        uint8_t  x        = g_led_config.point[led].x;
        uint8_t  y        = g_led_config.point[led].y;
        uint8_t  dx       = x > pc_led_state.ripple_origin_x ? x - pc_led_state.ripple_origin_x : pc_led_state.ripple_origin_x - x;
        uint8_t  dy       = y > pc_led_state.ripple_origin_y ? y - pc_led_state.ripple_origin_y : pc_led_state.ripple_origin_y - y;
        uint8_t  major    = dx > dy ? dx : dy;
        uint8_t  minor    = dx > dy ? dy : dx;
        uint16_t distance = major + minor / 2;
        uint16_t delta    = distance > radius ? distance - radius : radius - distance;
        if (delta >= RIPPLE_BAND_WIDTH) {
            continue;
        }

        uint8_t intensity = (RIPPLE_BAND_WIDTH - delta) * RIPPLE_MAX_INTENSITY / RIPPLE_BAND_WIDTH;
        uint8_t red       = pc_led_state.enabled ? pc_led_state.colors[led][0] : 0;
        uint8_t green     = pc_led_state.enabled ? pc_led_state.colors[led][1] : 0;
        uint8_t blue      = pc_led_state.enabled ? pc_led_state.colors[led][2] : 0;
        rgb_matrix_set_color(led, ripple_channel(red, intensity), ripple_channel(green, intensity), ripple_channel(blue, intensity));
    }
}

// Start with the saved ripple setting while retaining the host color cache as the base.
void keyboard_post_init_user(void) {
#    ifdef SPLIT_KEYBOARD
    transaction_register_rpc(RPC_ID_USER_PC_LED_SYNC, pc_led_sync_slave_handler);
#    endif
    uint32_t user_config       = eeconfig_read_user();
    uint32_t saved_ripple_mode = user_config & 0xFF;
    if ((user_config & 0xFFFFFF00UL) != RIPPLE_EEPROM_MAGIC || saved_ripple_mode >= RIPPLE_MODE_COUNT) {
        saved_ripple_mode = RIPPLE_MODE_ALL_KEYS;
        eeconfig_update_user(RIPPLE_EEPROM_MAGIC | saved_ripple_mode);
    }
    pc_led_state.ripple_mode = saved_ripple_mode;
    initialize_ripple_modifier_leds();
    lock_feedback.host_state  = lock_state_from_host(host_keyboard_led_state());
    lock_feedback.local_state = lock_feedback.host_state;
    sync_lock_feedback_state();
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
#    ifdef ONE_SHOT_ENABLE
    mods |= get_oneshot_mods();
#    endif

    // Apply the PC-controlled baseline to all 54 LEDs, or keep the matrix dark when disabled.
    for (uint8_t i = led_min; i < led_max; i++) {
        if (pc_led_state.enabled) {
            rgb_matrix_set_color(i, pc_led_state.colors[i][0], pc_led_state.colors[i][1], pc_led_state.colors[i][2]);
        } else {
            rgb_matrix_set_color(i, 0, 0, 0);
        }
    }
    render_key_ripple(led_min, led_max);

    // Local indicator buffer for this half's six underglow LEDs.
    uint8_t led_colors[6][3] = {{0, 0, 0}};
    bool    render_underglow = false;

#    ifdef UNICORNE_PC_LED_ENABLE
    // Preserve the PC baseline here; local layer, HRM/modifier, lock, and Caps Word colors override it below.
    if (pc_led_state.enabled) {
        uint8_t base = is_keyboard_left() ? 0 : 27;
        for (uint8_t i = 0; i < 6; i++) {
            led_colors[i][0] = pc_led_state.colors[base + i][0];
            led_colors[i][1] = pc_led_state.colors[base + i][1];
            led_colors[i][2] = pc_led_state.colors[base + i][2];
        }
        render_underglow = true;
    }
#    endif

    // A. LAAG INDICATIE (Alleen actief vanaf L2 of hoger)
#    ifdef UNICORNE_LAYER_LEDS_ENABLE
    if (current_layer >= UNICORNE_LAYER_RGB_HW) {
        render_underglow = true;
        uint8_t bg_r = 0, bg_g = 0, bg_b = 0;
        switch (current_layer) {
            case UNICORNE_LAYER_RGB_HW:
                ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_TRUE_BLUE);
                break;
            case UNICORNE_LAYER_SYM_CHRD:
                ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_CYBER_YELLOW);
                break;
            case UNICORNE_LAYER_BRACKETS:
                ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_DEEP_MAGENTA);
                break;
            case UNICORNE_LAYER_NUMPAD:
                ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_HYPER_CYAN);
                break;
            case UNICORNE_LAYER_NAV_EDIT:
                ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_SAFETY_ORANGE);
                break;
            case UNICORNE_LAYER_FN_LOW:
                ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_TOXIC_GREEN);
                break;
            case UNICORNE_LAYER_FN_HIGH:
                ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_NEON_PURPLE);
                break;
            case UNICORNE_LAYER_MEDIA:
                ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_HOT_PINK);
                break;
            case UNICORNE_LAYER_MOUSE:
                ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_MINT_ICE);
                break;
            case UNICORNE_LAYER_SYSTEM:
                ASSIGN_RGB(bg_r, bg_g, bg_b, RGB_WARM_CORAL);
                break;
        }
        for (uint8_t i = 0; i < 6; i++) {
            assign_rgb_to_array(led_colors[i], bg_r, bg_g, bg_b);
        }
    }
#    endif

#    ifdef UNICORNE_HRM_LEDS_ENABLE
    // Static base-layer HRM guide: left-hand GUI/Alt/Shift/Ctrl, right-hand Ctrl/Shift/Alt/GUI/Meh/Hyper
    if (mods == 0 && (current_layer == UNICORNE_LAYER_BASE || current_layer == UNICORNE_LAYER_ALT_BASE)) {
        render_underglow = true;
        if (is_keyboard_left()) {
            assign_rgb_to_array(led_colors[0], 0, 160, 255); // GUI
            assign_rgb_to_array(led_colors[1], 0, 160, 255);
            assign_rgb_to_array(led_colors[2], 0, 255, 60); // Alt
            assign_rgb_to_array(led_colors[3], 0, 255, 60);
            assign_rgb_to_array(led_colors[4], 255, 0, 128); // Shift
            assign_rgb_to_array(led_colors[5], 255, 60, 0);  // Ctrl
        } else {
            assign_rgb_to_array(led_colors[0], 255, 0, 0);     // Ctrl
            assign_rgb_to_array(led_colors[1], 0, 255, 210);   // Shift
            assign_rgb_to_array(led_colors[2], 255, 230, 0);   // Alt
            assign_rgb_to_array(led_colors[3], 170, 0, 255);   // GUI
            assign_rgb_to_array(led_colors[4], 255, 255, 255); // Meh
            assign_rgb_to_array(led_colors[5], 255, 255, 255); // Hyper
        }
    }
#    endif

    // B. MODIFIER EN COMBINATIE LOGICA
    if (mods != 0) {
        render_underglow = true;

        if (is_keyboard_left()) {
            uint8_t l_mods         = mods & (MOD_BIT(KC_LCTL) | MOD_BIT(KC_LSFT) | MOD_BIT(KC_LALT) | MOD_BIT(KC_LGUI));
            uint8_t full_left_mask = (MOD_BIT(KC_LCTL) | MOD_BIT(KC_LSFT) | MOD_BIT(KC_LALT) | MOD_BIT(KC_LGUI));

            // Chords / Combinaties op links
            if ((l_mods & MOD_BIT(KC_LCTL)) && (l_mods & MOD_BIT(KC_LSFT))) {
                // Ctrl + Shift Combo -> Gesplitste zones
                assign_rgb_to_array(led_colors[0], 255, 128, 0);
                assign_rgb_to_array(led_colors[1], 255, 128, 0);
                assign_rgb_to_array(led_colors[2], 255, 128, 0); // Ctrl (Oranje)
                assign_rgb_to_array(led_colors[3], 255, 0, 255);
                assign_rgb_to_array(led_colors[4], 255, 0, 255);
                assign_rgb_to_array(led_colors[5], 255, 0, 255); // Shift (Magenta)
            } else if ((l_mods & MOD_BIT(KC_LALT)) && (l_mods & MOD_BIT(KC_LGUI))) {
                // Alt + GUI Combo
                assign_rgb_to_array(led_colors[0], 0, 255, 255);
                assign_rgb_to_array(led_colors[1], 0, 255, 255);
                assign_rgb_to_array(led_colors[2], 0, 255, 255); // GUI (Cyan)
                assign_rgb_to_array(led_colors[3], 0, 255, 0);
                assign_rgb_to_array(led_colors[4], 0, 255, 0);
                assign_rgb_to_array(led_colors[5], 0, 255, 0); // Alt (Lime)
            } else if (l_mods == full_left_mask) {
                // Hyper (Alle linker mods) -> Volledig Wit
                for (uint8_t i = 0; i < 6; i++)
                    assign_rgb_to_array(led_colors[i], 255, 255, 255);
            }
            // Enkele Modifiers op links
            else {
                if (mods & MOD_BIT(KC_LGUI)) { // GUI -> Buitenzone Cyan
                    assign_rgb_to_array(led_colors[0], 0, 255, 255);
                    assign_rgb_to_array(led_colors[1], 0, 255, 255);
                    assign_rgb_to_array(led_colors[2], 0, 255, 255);
                }
                if (mods & MOD_BIT(KC_LALT)) { // Alt -> Binnenzone Lime
                    assign_rgb_to_array(led_colors[3], 0, 255, 0);
                    assign_rgb_to_array(led_colors[4], 0, 255, 0);
                    assign_rgb_to_array(led_colors[5], 0, 255, 0);
                }
                if (mods & MOD_BIT(KC_LSFT)) { // Shift -> Alles Magenta
                    for (uint8_t i = 0; i < 6; i++)
                        assign_rgb_to_array(led_colors[i], 255, 0, 255);
                }
                if (mods & MOD_BIT(KC_LCTL)) { // Ctrl -> Alles Oranje
                    for (uint8_t i = 0; i < 6; i++)
                        assign_rgb_to_array(led_colors[i], 255, 128, 0);
                }
            }
        } else { // RECHTERKANT HARDWARE
            uint8_t r_mods = mods & (MOD_BIT(KC_RCTL) | MOD_BIT(KC_RSFT) | MOD_BIT(KC_RALT) | MOD_BIT(KC_RGUI));

            // Chords op rechts
            if ((r_mods & MOD_BIT(KC_RCTL)) && (r_mods & MOD_BIT(KC_RSFT))) {
                assign_rgb_to_array(led_colors[0], 255, 128, 0);
                assign_rgb_to_array(led_colors[1], 255, 128, 0);
                assign_rgb_to_array(led_colors[2], 255, 128, 0);
                assign_rgb_to_array(led_colors[3], 255, 0, 255);
                assign_rgb_to_array(led_colors[4], 255, 0, 255);
                assign_rgb_to_array(led_colors[5], 255, 0, 255);
            } else if ((r_mods & MOD_BIT(KC_RALT)) && (r_mods & MOD_BIT(KC_RGUI))) {
                assign_rgb_to_array(led_colors[0], 0, 255, 255);
                assign_rgb_to_array(led_colors[1], 0, 255, 255);
                assign_rgb_to_array(led_colors[2], 0, 255, 255);
                assign_rgb_to_array(led_colors[3], 0, 255, 0);
                assign_rgb_to_array(led_colors[4], 0, 255, 0);
                assign_rgb_to_array(led_colors[5], 0, 255, 0);
            }
            // Enkele Modifiers op rechts
            else {
                if (mods & MOD_BIT(KC_RGUI)) {
                    assign_rgb_to_array(led_colors[3], 128, 0, 255);
                    assign_rgb_to_array(led_colors[4], 128, 0, 255);
                    assign_rgb_to_array(led_colors[5], 128, 0, 255); // Deep Violet
                }
                if (mods & MOD_BIT(KC_RALT)) {
                    assign_rgb_to_array(led_colors[0], 255, 200, 0);
                    assign_rgb_to_array(led_colors[1], 255, 200, 0);
                    assign_rgb_to_array(led_colors[2], 255, 200, 0); // Cyber Yellow
                }
                if (mods & MOD_BIT(KC_RSFT)) {
                    for (uint8_t i = 0; i < 6; i++)
                        assign_rgb_to_array(led_colors[i], 0, 255, 255); // Cyan
                }
                if (mods & MOD_BIT(KC_RCTL)) {
                    for (uint8_t i = 0; i < 6; i++)
                        assign_rgb_to_array(led_colors[i], 200, 0, 0); // Crimson Red
                }
            }
        }
    }

#    ifdef UNICORNE_LOCK_LEDS_ENABLE
    if (pc_led_state.lock_state & LOCK_CAPS_BIT) {
        assign_rgb_to_array(led_colors[0], 255, 255, 255);
        assign_rgb_to_array(led_colors[1], 255, 255, 255);
    }
    if (pc_led_state.lock_state & LOCK_NUM_BIT) {
        assign_rgb_to_array(led_colors[2], 255, 255, 0);
        assign_rgb_to_array(led_colors[3], 255, 255, 0);
    }
    if (pc_led_state.lock_state & LOCK_SCROLL_BIT) {
        assign_rgb_to_array(led_colors[4], 0, 255, 255);
        assign_rgb_to_array(led_colors[5], 0, 255, 255);
    }
    if (pc_led_state.lock_state & LOCK_ALL_BITS) {
        render_underglow = true;
    }
#    endif

#    ifdef UNICORNE_CAPS_WORD_LED_ENABLE
    // Local-only: Caps Word only colors underglow on the primary half.
    if (is_caps_word_on() && is_keyboard_master()) {
        assign_rgb_to_array(led_colors[0], 255, 0, 255);
        render_underglow = true;
    }
#    endif

    // Local status indicators override PC colors on the six underglow LEDs per half.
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

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (record->event.pressed) {
        handle_lock_key_press(keycode);
    }
#ifdef RGB_MATRIX_ENABLE
    if (keycode == QK_USER_0) {
        if (record->event.pressed) {
#    ifdef SPLIT_KEYBOARD
            if (is_keyboard_master()) {
#    endif
                pc_led_state.ripple_mode   = (pc_led_state.ripple_mode + 1) % RIPPLE_MODE_COUNT;
                pc_led_state.ripple_active = false;
                eeconfig_update_user(RIPPLE_EEPROM_MAGIC | pc_led_state.ripple_mode);
                sync_pc_led_state();
#    ifdef SPLIT_KEYBOARD
            }
#    endif
        }
        return false;
    }
    if (record->event.pressed) {
        start_key_ripple(keycode, record);
    }
#endif
#ifdef OLED_ENABLE
    nicenemo_oled_record_key(keycode, record);
#endif
    return true;
}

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
