# TAROT ORACLE: a tiny tarot oracle hidden inside the OP-1

A three-card tarot reading (Past, Present, Future) for the **original OP-1 running Hundekraft**. It's a small
kennel feature plugin (`.knl`) that lives on the **Help pages, T2** (press Help, then T2). It contains the whole 78-card Rider-Waite-Smith deck,
interpreted in the spirit of A. E. Waite's *The Pictorial Key to the Tarot* (1910).

The cards are the wisdom. The OP-1 is the vessel. The interpretation is the voice.

**Website, demo video and full manual:** https://sammibabe666.github.io/op1-tarot-reader-for-HK/

![reading](docs/screenshots/03_reading.png)

> **Status: test build, not yet hardware-verified.** `build/tarot-oracle-test1.knl` is a real kennel plugin file,
> compiled with the Blackfin toolchain (GCC 13.3.0, the compiler Hundekraft is built with) and checked with
> Hundekraft's reference loader. It has **not been run on an OP-1 yet**. See [docs/TEST_CHECKLIST.md](docs/TEST_CHECKLIST.md).

## Controls

Open it: press **HELP, then T2.** Press T2 again (or another mode key) to leave.

| Control | What it does |
|---|---|
| **Blue** push | Shuffle and deal a new reading (three different cards, each upright or reversed) |
| **Green** turn | Move between PAST, PRESENT, FUTURE and **WHOLE** (the reading as a whole) |
| **Green** push | Open the selected card (artwork, name, position, orientation, keywords, text). Push again to go back. On WHOLE: the synthesis |
| **White** turn | Depth: **GLANCE** (one line), **REFLECTION** (Waite's meaning, deeper), **MEDITATION** (a question). The cards never change |
| **Orange** push | Reveal the card's secret, written for this card, this orientation and this position. Push again to close. On WHOLE: one sentence linking Past, Present and Future |
| **Orange** turn | While a secret is open: SECRET, MEANING, SYMBOL, LIGHT, SHADOW |
| **Shift + T2** | Shortcut for a new reading. With the Oracle on screen it deals at once. Anywhere else on the Help pages (the clock, Oblique Strategies, another T page), it opens the Oracle with a fresh reading. One reading per press; release T2 before it fires again |

A small turned triangle next to a position label marks a **reversed** card, and reversed cards are drawn upside down.

### Why Shift + T2
The original request was Shift + Help + 1, but those keys are already taken: **Shift + Help** opens Oblique
Strategies, and **T1** opens the resource monitor. No plugin claims a `key:clock:...` combination, and the Help pages do
nothing with Shift + T2, so the Oracle takes that one. It declares it as a claim (`key:clock:shift+t2`; "clock" is
Hundekraft's internal name for the Help pages) so the workshop can warn about any clash. Away from the Help pages,
Shift + T2 is never touched (synth mode keeps its own Shift + T2).

## Install (original OP-1 with Hundekraft)

1. Open the Hundekraft workshop: <https://hundekraft.github.io/op1-workshop/>.
2. Under **Your plugins**, drop `build/tarot-oracle-test1.knl`.
3. Press **Review changes** and send the update to the OP-1 over USB, as the workshop guides you.
4. On the OP-1: press **HELP, then T2.**

* **Requires** Hundekraft 3.3.2. Its own built-in features (Oblique Strategies, the resource monitor) load the
  same way the Oracle does; on an older version it may not load.
* **Help T2:** the Oracle claims `page:t2`, replacing Hundekraft's "coming soon" demo there. If another installed plugin
  also claims T2, kennel keeps one of them and shows a toast.
* **Recovery:** if the OP-1 ever fails to start after adding a plugin, switch it off and on again; Hundekraft starts
  once without plugin files. **Remove** the plugin in the workshop and confirm on the OP-1 with T1.

## A good neighbour

* **Memory ("cold tier"):** Hundekraft sets aside a separate 2.5 MB area for plugins with no sound code; its
  documentation calls it the cold tier, and its own Oblique Strategies and resource monitor are built to load there. The Oracle has
  no sound code, so its 336 KB file loads into that area rather than the main plugin memory that synths and effects
  use, unless the area is already full (then Hundekraft puts it in the main memory instead). Code 17.8 KB; art and
  text 307 KB; 36 KB of working memory.
* No audio processing, no background work, no file writes, no settings rows, no allocation. When the page isn't on
  screen, the only thing it does is a quick check of each key press for Shift + T2.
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

# 2. the plugin: Hundekraft's packer from the matching SDK (hundekraft-3.3.2-source, ext/kennel)
. ~/Documents/op1-toolchain/env.sh                     # the shared bfin-elf GCC 13.3.0 toolchain
python3 <kennel>/tools/kennel/pack.py src -o build/tarot-oracle.knl

# 3. host tests and simulated screenshots
make -C test && python3 tools/render_host.py
```

## Repository

| Path | What |
|---|---|
| `src/` | plugin source (`tarot_feature.c` feature, `tarot_screen.c` page, `tarot_core.c` logic, `inflate.c`), `plugin.json`, generated `tarot_data.c` |
| `data/` | interpretation database (`cards/`), synthesis rules, Waite source notes |
| `assets/cards/original/` | the deck as supplied; `assets/cards/op1/` the 8-colour versions the plugin carries |
| `build/` | `tarot-oracle-test1.knl`, the functional test build |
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
