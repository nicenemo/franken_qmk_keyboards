# Franken Unicorne keymap

The Franken Unicorne is a 42-key QMK layout for the Boardsource Unicorne. It
adapts the author's Franken Planck layout to a split 3x6+3 keyboard and draws
additional ideas from the author's Franken Cornish-Zen configuration.

## Layout lineage and credits

The Franken Planck is the direct starting point for the Unicorne adaptation.
It does **not** use NGRAM. NGRAM comes from the author's Franken Cornish-Zen
configuration; it is a separate influence, not a feature inherited from the
Planck layout. The Unicorne combines these sources rather than claiming a new,
independent layout design.

The source projects document these earlier influences:

- [MacinPlanck](https://macintacos.github.io/macinplanck-configuration) by
  macintacos: Vim-style navigation-layer architecture.
- [Noah Frederick's Planck layout](https://noahfrederick.com/log/the-planck-keyboard):
  arrow-key placement.
- [Jan Lunge's Planck NEO2 layout](https://blog.heaper.de/planck-neo2-config/):
  the NEO2 mapping adapted in Franken Planck.
- The [Franken Cornish-Zen keymap](https://github.com/nicenemo/franken-cornish-zen/blob/master/config/corneish_zen.keymap)
  identifies its source configuration as copyright 2023 Darryl deHaan. This
  attribution is preserved here; it does not claim that Darryl authored the
  entire Cornish-Zen keymap or originated every NGRAM idea.

The [Franken Planck README](https://github.com/nicenemo/franken-planck/blob/main/README.md)
records its sources and references. The related personal projects are
[Franken Planck](https://github.com/nicenemo/franken-planck) and
[Franken Cornish-Zen](https://github.com/nicenemo/franken-cornish-zen).

## Layers

| Layer | Purpose |
|---|---|
| Base | NGRAM-oriented typing layout |
| Alt base | QWERTY alternative |
| RGB hardware | RGB Matrix controls |
| Symbols/chords | Symbols and modifier chords |
| Brackets | Paired brackets and related punctuation |
| Numpad | Numeric keypad |
| Navigation/edit | Cursor, document, and editing controls |
| Function low / high | Function keys |
| Media | Playback and audio controls |
| Mouse | Pointer controls |
| System | Settings and keymap controls |

The OLEDs use layer pictograms as the primary layer identity. A small layer
number is retained only as a debugging aid; the design rationale is in the
[OLED iconography ADR](../adr/0001-unicorne-oled-iconography.md).

## LED and OLED behavior

- The RGB ripple is enabled in all-key mode on a fresh setting. The System
  layer cycles between all-key ripple, modifier-only ripple, and off.
- Host-provided RGB colors are cached as the baseline. The ripple is temporary,
  and local layer, home-row modifier, lock, and Caps Word indicators take
  priority over it.
- OLED status includes layer and last-key symbols, side-aware modifier
  indicators, Caps/Num/Scroll Lock states, and a local-only Caps Word marker.
- Host-reported lock state takes priority. If the host does not echo a lock
  change within 500 ms, the keymap uses a local RAM-only fallback; it resets on
  reboot. A ring marks locally maintained lock state, while a filled marker
  indicates host-reported state.

See the [changelog](../../CHANGELOG.md) for the development history and
`keyboards/boardsource/unicorne/keymaps/nicenemo/assets/SYMBOLS-ATTRIBUTION.md`
for glyph and artwork licensing details.

## Building

From the QMK userspace root, compile with:

```sh
qmk compile -kb boardsource/unicorne -km nicenemo
```
