// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include "quantum.h"
#include "oled_driver.h"

oled_rotation_t nicenemo_oled_rotation(oled_rotation_t rotation);
void            nicenemo_oled_record_key(uint16_t keycode, keyrecord_t *record);
void            nicenemo_oled_render(bool caps_word_active, uint8_t locks, uint8_t local_locks);
