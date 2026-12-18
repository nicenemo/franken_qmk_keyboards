# ADR 0001: Unicorne OLED iconography and status

- Status: Accepted
- Date: 2026-12-18

## Context

The Unicorne has two monochrome 128x32 OLEDs, rotated into portrait orientation. The current keymap has twelve layers, and abbreviated layer names consume scarce display space without identifying what each layer does. Special-key feedback should use recognizable symbols instead of short text aliases wherever a suitable keyboard symbol exists.

## Decisions

### Layer identity

- Show a distinct pictogram as the primary layer indicator. Do not print the layer name or an abbreviation on either OLED.
- Keep the layer index as a small `lNN` debug value in the corner only; it is not the primary display content.
- Use the same layer pictogram in the header of the right-hand status display.
- Preserve this pictogram vocabulary:

| Layer | Pictogram |
|---|---|
| Base | Key matrix |
| Alt base | Opposing arrows |
| RGB hardware | Light rays |
| Symbols/chords | Paired braces |
| Brackets | Paired brackets |
| Numpad | Keypad |
| Navigation/edit | Directional pad |
| Function low | Down-arrow key |
| Function high | Up-arrow key |
| Media | Play and pause |
| Mouse | Mouse |
| System | Gear |

### Key and modifier symbols

Render symbol bitmaps in the last-key area instead of spelling special-key names when a suitable symbol exists. The Unicode code points below identify the intended glyphs; OLED-sized bitmaps are stored in firmware because QMK's default OLED font does not render these Unicode characters.

| Key or action | Symbol | Unicode name / note |
|---|---|---|
| Delete forward | U+2326 | ERASE TO THE RIGHT; keyboard symbol |
| Backspace | U+232B | ERASE TO THE LEFT; keyboard symbol |
| Insert | U+2380 | INSERTION SYMBOL |
| Escape | U+238B | BROKEN CIRCLE WITH NORTHWEST ARROW |
| Enter | U+2386 | ENTER SYMBOL |
| Tab / Shift-Tab | U+21B9 | LEFTWARDS ARROW TO BAR OVER RIGHTWARDS ARROW TO BAR |
| Page Up / Page Down | U+2397 / U+2398 | PREVIOUS PAGE / NEXT PAGE |
| Print Screen | U+2399 | PRINT SCREEN SYMBOL |
| Pause | U+2389 | CIRCLED HORIZONTAL BAR WITH NOTCH |
| Undo | U+238C | UNDO SYMBOL |
| Keypad decimal | U+2396 | DECIMAL SEPARATOR KEY SYMBOL |
| Alternate Enter | U+2324 | UP ARROWHEAD BETWEEN TWO HORIZONTAL BARS |
| Control | U+2388 | HELM SYMBOL |
| Alt | U+2387 | ALTERNATIVE KEY SYMBOL |
| Option | U+2325 | OPTION KEY; keyboard symbol |
| Shift | U+21E7 | UPWARDS WHITE ARROW |
| GUI / Command | U+2318 | PLACE OF INTEREST SIGN |
| Caps Lock | U+21EA | UPWARDS WHITE ARROW FROM BAR |
| Group Select | U+21E8 | RIGHTWARDS WHITE ARROW |
| Interrupt / Break | U+238A | CIRCLED TRIANGLE DOWN |
| Fast cursor movement | U+2BEC-U+2BEF | Reserved for dedicated fast-cursor actions |

The coverage review identified U+2380, U+238B, U+2386, U+2397, U+2398, U+2399, U+2389, U+238C, U+2396, U+2388, U+2387, U+21E7, U+2318, U+21EA, U+2324, U+21E8, U+238A, and U+2BEC-U+2BEF as ISO/IEC 9995-7-associated symbols. Delete, Backspace, Tab, and Option use keyboard symbols without that ISO classification. Symbols without a matching key action remain documented candidates, not displayed speculatively. Num Lock and Scroll Lock retain distinct custom keypad/scroll pictograms because no corresponding ISO-tagged Unicode glyph was identified. Do not substitute the fast-cursor arrows U+2BEC-U+2BEF for ordinary arrow keys.

Modifier glyphs remain side-aware: left and right rows show Control, Shift, Alt, and GUI symbols. When the held modifiers form Meh or Hyper, show only the collapsed `meh` or `hyper` label rather than also lighting the component icons. Keep display text lowercase.

The displayed symbol bitmaps are rendered from DejaVu Sans Bold where its subset contains the glyph, Adwaita Mono Bold for U+2380 (scaled 1.6x), and Noto Sans Symbols Bold for U+238B and reviewed key symbols missing from DejaVu. Keep the font binaries out of firmware; retain source, copyright, and license details in `keyboards/boardsource/unicorne/keymaps/nicenemo/assets/SYMBOLS-ATTRIBUTION.md`. Do not substitute Material Icons for these Unicode symbols.

For icons without a suitable Unicode keyboard symbol, use the keymap's own custom bitmap or draw a new original icon. If adopting another icon set, verify GPL-2.0 compatibility, preserve its attribution and license, and avoid importing Apache-2.0 Material Icons into the firmware.

### Lock and Caps Word status

- Show Caps, Num, and Scroll as separate icon rows. An unmarked row is off.
- A host-reported active lock uses a filled marker. A locally maintained active lock uses a hollow ring, following Nachtgespenst's lock-tile and top-bar distinction. The local ring is not a fourth lock state; it identifies the source of the active state.
- Prefer host state per lock. After a lock key press, if that lock's host LED bit does not change within 500 ms, maintain that lock locally while continuing to send the key to the host. A later changed host report takes ownership of that lock again.
- Use the Caps Lock ISO symbol, a custom keypad icon for Num Lock, and a custom scroll icon for Scroll Lock; do not label these rows with words. Caps Word reuses the Caps Lock icon with a lowercase `w` and a hollow local-state marker.
- Caps Word is a separate local-only status and must not be inferred from Caps Lock.
- Local lock fallback state is RAM-only and resets on reboot; it is not persisted to EEPROM.

The ring treatment follows Nachtgespenst's `LockEcho` and status-bar design: [LockEcho](https://github.com/nicenemo/nachtgespenst-original/blob/HEAD/include/LockEcho.h), [LED status bar](https://github.com/nicenemo/nachtgespenst-original/blob/HEAD/docs/plans/led-status-bar.md), and [UI strip](https://github.com/nicenemo/nachtgespenst-original/blob/HEAD/src/ui.cpp).

### RGB ripple and priority

- On a fresh/uninitialized setting, start with a key-centered ripple enabled for all keys. Persist the user's selected mode in user EEPROM.
- The first unused key on the System/settings layer (`QK_USER_0`) cycles through all-key ripple, modifier-only ripple, and off. Modifier-only mode triggers only on modifier or mod-tap presses and limits the wave to LEDs belonging to modifier keys in the keymap.
- Keep the latest host-provided RGB values as the baseline. Add a temporary white ripple to that cached color and let the next frame restore the baseline naturally; do not replace the host's colors with a persistent QMK animation mode.
- Apply the ripple before local underglow indicators. Layer, modifier/HRM, lock, and Caps Word indicators take priority over the ripple wherever they share LEDs.
- Store ripple state and the host baseline in static memory and synchronize it to the other split half; do not allocate dynamic buffers.

### Layout and implementation

- Keep the left OLED focused on the active layer pictogram and last-key feedback; keep the right OLED focused on modifier, lock, and Caps Word status.
- Render both OLEDs in portrait orientation and show them side by side in design previews.
- Use lowercase labels only where text is clearer than a glyph; avoid all-caps display words. The right-screen lock rows are icon-only; `lNN` remains the small debug-only layer identifier.
- Store icons and animation frames in static/PROGMEM data. Do not allocate display buffers or artwork dynamically.
- Keep the existing Nachtgespenst ghost startup splash: two bobbing frames for 1.5 seconds, then the live displays. The SVG is reused from the user's Nachtgespenst project under MIT; keep `assets/NACHTGESPENST_MIT_LICENSE.txt` with it.
- Use QMK's bundled OLED text font and static raster symbol bitmaps; do not add font binaries or Material Icons to this GPL-2.0-only keymap. Preserve the glyph-source attribution and license references in the keymap assets. MIT licensing of separately authored keymap files is possible when their rights are clear, but does not change QMK's GPL obligations.

## Consequences

- Adding or reordering a layer requires updating the pictogram table and this ADR; a layer alias is not a substitute.
- Symbols that have no matching key action in the keymap are documented as candidates, not displayed speculatively. The Unicode symbol inventory is a glyph review, not a claim that the full ISO/IEC 9995-7 text was independently verified.
- Physical readability and rotation still require a hardware check after flashing.
