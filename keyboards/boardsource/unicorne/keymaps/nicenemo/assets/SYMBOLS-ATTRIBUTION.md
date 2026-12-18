# OLED symbol glyph attribution

The firmware contains static 1-bit raster glyphs in
`oled_symbol_bitmaps_dejavu.c` and `oled_symbol_bitmaps_ofl.c`; it does not
include the source font binaries. The glyph data remains under each source
font's license, separately from the GPL-2.0-only OLED renderer. The mapping is:

| Glyphs | Source | Copyright and license |
|---|---|---|
| U+2326, U+232B, U+2324, U+21B9, U+2387, U+21E7, U+2318, U+21EA | DejaVu Sans Bold | Copyright 2003 Bitstream, Inc.; DejaVu changes are public domain. See `DejaVu-LICENSE.txt`. |
| U+2380 | Adwaita Mono Bold, enlarged 1.6x | Copyright 2015-2026 Renzhi Li (aka Belleve Invis); SIL Open Font License 1.1. See `SIL-OFL-1.1.txt`. |
| U+238B, U+2386, U+2397, U+2398, U+2399, U+2389, U+238C, U+2396, U+2388 | Noto Sans Symbols Bold | Copyright 2022 The Noto Project Authors; SIL Open Font License 1.1. See `SIL-OFL-1.1.txt`. |

Font sources: [DejaVu Fonts](https://dejavu-fonts.github.io/),
[Adwaita Fonts](https://gitlab.gnome.org/GNOME/adwaita-fonts), and
[Noto Sans Symbols](https://github.com/notofonts/symbols). The source font
license texts are included in this directory for the distributed raster
glyphs.

The Num Lock and Scroll Lock bitmaps are original keymap artwork because no
corresponding ISO-tagged Unicode key symbol was identified. No Material Icons
glyphs are included.
