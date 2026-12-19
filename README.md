# Franken QMK Keyboards

This repository is a personal QMK userspace for custom keyboard layouts. Its
configured build target is the **Boardsource Unicorne**, keymap `nicenemo`.

Hans Kruse authored the Franken Unicorne keymap. It adapts his Franken Planck
layout to a split 3x6+3 keyboard and uses the NGRAM mapping from his Franken
Cornish-Zen configuration. Franken Planck does not use NGRAM. Most of the
Cornish-Zen configuration carries forward Hans's Franken Planck; separately,
its NGRAM alpha preserves the spirit of Suraj N. Kurapati's
[Glorious Engrammer alpha layout](https://sunaku.github.io/moergo-glove80-keyboard.html)
for the Glove80. Only the symbol mappings were adapted across two layers to fit
the 42-key Unicorne. Engrammer is a programmer-friendly variant of
[Arno Klein's Engram](https://github.com/binarybottle/engram-2021). This is
inspiration, not a direct keymap copy. Darryl deHaan designed the Corne-ish Zen
hardware; layout authorship is separate.

## The Unicorne keymap

- 42-key split layout with an NGRAM-oriented base and a QWERTY alternative.
- Twelve functional layers, home-row modifiers, and dedicated navigation,
  symbols, brackets, numpad, function, media, mouse, RGB, and system layers.
- Configurable RGB ripple modes, with layer, modifier, lock, and Caps Word
  indicators taking priority.
- Dual OLED status displays with layer pictograms, key symbols, modifier
  status, and lock indicators.

The [project homepage](https://hanskruse.eu/franken_qmk_keyboards/)
provides an overview. The detailed
[keymap guide](docs/wiki/Unicorne-Keymap.md) remains in this repository while
the enabled GitHub Wiki awaits its first page.

## Build

Install the QMK CLI and set up `qmk_firmware` using the
[QMK setup guide](https://docs.qmk.fm/#/newbs). From this repository's root,
point QMK at the userspace and compile the configured target:

```sh
qmk config user.overlay_dir="$(pwd)"
qmk compile -kb boardsource/unicorne -km nicenemo
```

GitHub Actions runs QMK's userspace build on pushes and manual dispatches. It
does not publish firmware releases; build outputs are retained as workflow
artifacts.

## Documentation

- [Keymap guide and layout credits](docs/wiki/Unicorne-Keymap.md)
- [Changelog](CHANGELOG.md)
- [OLED iconography design record](docs/adr/0001-unicorne-oled-iconography.md)
- [Glyph and artwork attribution](keyboards/boardsource/unicorne/keymaps/nicenemo/assets/SYMBOLS-ATTRIBUTION.md)

The repository is licensed under GPL-2.0-only. Separate glyph and artwork
licenses and notices are kept alongside the assets.
