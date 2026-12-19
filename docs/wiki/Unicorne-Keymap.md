# Franken Unicorne keymap

The Franken Unicorne is a 42-key QMK layout by Hans Kruse for the Boardsource
Unicorne. It adapts his Franken Planck layout to a split 3x6+3 keyboard and uses
the NGRAM mapping from his Franken Cornish-Zen configuration.

## Layout lineage and credits

Hans Kruse authored the Franken Unicorne layout. The Franken Planck is its
direct structural starting point, but it does **not** use NGRAM. The NGRAM
mapping comes from Hans's Franken Cornish-Zen keymap. Most of that
keymap/configuration carries forward his own Franken Planck layout. Separately,
its NGRAM alpha preserves the spirit of Suraj N. Kurapati's (`sunaku`)
[Glorious Engrammer alpha layout](https://sunaku.github.io/moergo-glove80-keyboard.html)
for the MoErgo Glove80; only the symbol mappings were adapted across two layers
to fit the 42-key board. Engrammer is a programmer-friendly variant of
[Arno Klein's Engram](https://github.com/binarybottle/engram-2021). This is an
inspiration and adaptation, not a direct keymap copy: Hans authored the
resulting layout and configuration.

The source projects document these earlier influences:

- [MacinPlanck](https://macintacos.github.io/macinplanck-configuration) by
  macintacos: Vim-style navigation-layer architecture.
- [Noah Frederick's Planck layout](https://noahfrederick.com/log/the-planck-keyboard):
  arrow-key placement.
- [Jan Lunge's Planck NEO2 layout](https://blog.heaper.de/planck-neo2-config/):
  the NEO2 mapping adapted in Franken Planck.
- The [Franken Cornish-Zen keymap](https://github.com/nicenemo/franken-cornish-zen/blob/master/config/corneish_zen.keymap)
  is Hans Kruse's layout. Darryl deHaan designed the Corne-ish Zen hardware;
  that hardware credit is separate from layout authorship.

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
