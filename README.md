# TAROT ORACLE: a tiny tarot oracle hidden inside the OP-1

A three-card tarot reading (Past, Present, Future) for the **original OP-1 running Hundekraft**. It's a small
kennel feature plugin (`.knl`) that lives in the **Help views**, after Oblique Strategies. It contains the whole 78-card Rider-Waite-Smith deck,
interpreted in the spirit of A. E. Waite's *The Pictorial Key to the Tarot* (1910).

The cards are the wisdom. The OP-1 is the vessel. The interpretation is the voice.

**Website, demo video and full manual:** https://sammibabe666.github.io/op1-tarot-reader-for-HK/

![reading](docs/screenshots/03_reading.png)

> **Status: test build, not yet hardware-verified.** `build/tarot.knl` is a real kennel plugin file,
> compiled with the Blackfin toolchain (GCC 13.3.0, the compiler Hundekraft is built with) and checked with
> Hundekraft's reference loader. It has **not been run on an OP-1 yet**. See [docs/TEST_CHECKLIST.md](docs/TEST_CHECKLIST.md).

## Controls

Open it: press **Shift + Help** until the Oracle shows (clock, Oblique Strategies, Oracle). Press another mode key to leave.

| Control | What it does |
|---|---|
| **Blue** push | Shuffle and deal a new reading (three different cards, each upright or reversed) |
| **Green** turn | Move between PAST, PRESENT, FUTURE and **WHOLE** (the reading as a whole) |
| **Green** push | Open the selected card (artwork, name, position, orientation, keywords, text). Push again to go back. On WHOLE: the synthesis |
| **White** turn | Depth: **GLANCE** (one line), **REFLECTION** (Waite's meaning, deeper), **MEDITATION** (a question). The cards never change |
| **Orange** push | Reveal the card's secret, written for this card, this orientation and this position. Push again to close. On WHOLE: one sentence linking Past, Present and Future |
| **Orange** turn | While a secret is open: SECRET, MEANING, SYMBOL, LIGHT, SHADOW |

A small turned triangle next to a position label marks a **reversed** card, and reversed cards are drawn upside down.

## Install (original OP-1 with Hundekraft)

1. Open the Hundekraft workshop: <https://hundekraft.github.io/op1-workshop/>.
2. Under **Your plugins**, drop `build/tarot.knl`.
3. Press **Review changes** and send the update to the OP-1 over USB, as the workshop guides you.
4. On the OP-1: press **Shift + Help** until the Oracle shows (clock, Oblique Strategies, Oracle).

* **Requires** Hundekraft 3.4. On 3.3.2 there is room for only one Help view and Oblique Strategies takes it, so the
  Oracle won't show there.
* **A Help view:** the Oracle claims `view:tarot` and sits after Oblique Strategies in the Shift + Help cycle. It leaves
  the T pages alone, so Hundekraft's own T2 page stays as it is.
* **Recovery:** if the OP-1 ever fails to start after adding a plugin, switch it off and on again; Hundekraft starts
  once without plugin files. **Remove** the plugin in the workshop and confirm on the OP-1 with T1.

## A good neighbour

* **Memory ("cold tier"):** Hundekraft sets aside a separate 2.5 MB area for plugins with no sound code; its
  documentation calls it the cold tier, and its own Oblique Strategies and resource monitor are built to load there. The Oracle has
  no sound code, so its 335 KB file loads into that area rather than the main plugin memory that synths and effects
  use, unless the area is already full (then Hundekraft puts it in the main memory instead). Code 17.4 KB; art and
  text 307 KB; 36 KB of working memory.
* No audio processing, no background work, no file writes, no settings rows, no allocation. When the view isn't on
  screen, it does nothing at all.
* Only three cards are ever decompressed, each about 6.6 KB of pixels.
* It touches no firmware and no other plugin.

## How it works

* **Artwork:** your deck, 78 PNGs, is the only imagery. Each card is reduced to 88 x 150 px with its own
  8-colour palette, compressed with DEFLATE, and drawn as native panel pixels, scaled to whichever OP-1 panel is
  fitted (400 x 200, 376 x 188 or 320 x 156). Everything else is lines and the OP-1's own font.
* **Interpretations:** 78 cards x 2 orientations: keywords, three depths, and a separate sentence for each position
  (468 position sentences), plus explanation, symbolism, light and shadow for every card. It's all new text, written with
  Claude's help, grounded in Waite's upright and reversed meanings. See [data/cards/](data/cards/) and
  [docs/WAITE_SOURCES.md](docs/WAITE_SOURCES.md).
* **Synthesis:** rule-based and offline. Each card orientation carries a tone (favourable, difficult or turning). The
  three tones pick one of 54 templates, filled with the cards' themes. A pattern note adds any shared suit, Major
  Arcana weight or reversals. [data/synthesis.txt](data/synthesis.txt).
* **Shuffle:** a Fisher-Yates draw of three cards without replacement, from xorshift randomness stirred with the
  Blackfin cycle counter on every call.

## Build

```sh
# 1. data: card index, art, text -> src/tarot_data.c (Python 3 + Pillow)
python3 tools/tarot_data.py assets/cards/original     # validate the database (78 cards, fit, charset)
python3 tools/build_assets.py

# 2. the plugin: Hundekraft 3.4's packer (ext/kennel). The folder must be named after the plugin and the file
#    <name>.knl, so pack a copy of src called tarot
. ~/Documents/op1-toolchain/env.sh                     # the shared bfin-elf GCC 13.3.0 toolchain
cp -r src tarot
python3 <kennel>/tools/kennel/pack.py tarot -o build/tarot.knl

# 3. host tests and simulated screenshots
make -C test && python3 tools/render_host.py
```

## Repository

| Path | What |
|---|---|
| `src/` | plugin source (`tarot_feature.c` feature, `tarot_screen.c` view, `tarot_core.c` logic, `inflate.c`), `plugin.json`, generated `tarot_data.c` |
| `data/` | interpretation database (`cards/`), synthesis rules, Waite source notes |
| `assets/cards/original/` | the deck as supplied; `assets/cards/op1/` the 8-colour versions the plugin carries |
| `build/` | `tarot.knl`, the functional test build |
| `test/` | host test harness (the plugin's own code with stand-in firmware calls) |
| `tools/` | validator, asset generator, screenshot renderer, docs and manual generators |
| `docs/` | the website (`index.html`, `manual.html`, `site/`), design, test checklist, Waite sources, simulated screenshots |
| `mockups/` | the approved design mockups |

## Credits and licence

* Assisted by Claude.
* Code: Nola Drift, GPL-3.0-or-later with the OP-1 firmware permission of Hundekraft / op1r-src (see `LICENSE`, `NOTICE`).
  It builds against Hundekraft's kennel SDK.
* Card art: Pamela Colman Smith (1909), from the deck supplied with this project. Public domain.
* Interpretations: written with Claude's help, grounded in A. E. Waite, *The Pictorial Key to the Tarot* (1910), public domain.
* The OP-1 and its firmware are Teenage Engineering's; none of the firmware is in this repository.

## Compliance

Self-audited for intellectual property, licensing and trademark issues on 14 December 2026: see [COMPLIANCE_AUDIT.md](COMPLIANCE_AUDIT.md).

*Independent community-developed project. Not affiliated with, endorsed by, sponsored by, or officially connected to Teenage Engineering AB. Teenage Engineering and its product names are trademarks of their respective owners. Product names are referenced solely to identify compatibility and intended use.*
