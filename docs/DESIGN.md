# Design (approved 2026-12-02)

The approved mockups are in [`/mockups`](../mockups) (renderer: `mockups/src/`). Simulated captures of the built plugin
are in [`docs/screenshots`](screenshots).

## Decisions

| Topic | Decision | Why |
|---|---|---|
| Home | Help pages, **T2** (`page:t2`; Hundekraft calls this mode "clock" internally, and users reach it with the Help key) | Hundekraft keeps T2 free for a plugin (it shows a "coming soon" demo until one claims it). The Shift+Help view belongs to Oblique Strategies. |
| Shortcut | **Shift + T2** (on the Help pages) | Shift + Help + 1 collides with Oblique Strategies (Shift+Help) and the resource monitor (T1). No plugin claims a `key:clock:` combo. Edge-triggered: one reading per press. |
| Display | Colour, the firmware's encoder colours (blue 4D9EFF, green 00ED95, white, red-orange FF3A5D) | The original OP-1 has a colour OLED. Logical canvas 320 x 160; panels 400 x 200, 376 x 188 or 320 x 156; ink kept inside x 2..318, y 3..138 (Hundekraft's OLED safe area). |
| Art | 88 x 150 px per card, **8 colours** (per-card palette), DEFLATE, 244 KB total | The owner chose 8 colours for less data. Nearest-sampled to each panel's pixels; reversed cards are drawn rotated 180 degrees. |
| Text | OP-1 stock font (firmware Text objects); wrapped with the firmware's own glyph positions | Native look. The stock font has no apostrophes or brackets, so the writing avoids them. |
| Depth | GLANCE / REFLECTION / MEDITATION (white) | From the Waite brief. |
| Orange facets | SECRET (position sentence) / MEANING / SYMBOL / LIGHT / SHADOW | The database fields for each card. |
| Whole reading | 4th green stop; orange (or green) push shows the synthesis | Rule-based and offline. |
| Memory | Cold tier (`"cold": true`) | Hundekraft's separate 2.5 MB area for plugins with no audio-thread code (its plugin-format doc, "Cold tier"). Used instead of the main plugin arena unless the cold area is full. |
| Naming | Pentacles (not Spheres) | The owner's choice; it matches the deck. |

## Screens

1. **Start:** title, three face-down cards (lines only), "the deck is waiting", blue DRAW, `shift + t2`.
2. **Shuffle:** cutting, riffling, dealing (about 1.1 s); the cards turn over Past, then Present, then Future.
3. **Reading:** three cards; the selected one framed in green, the others dimmed; labels; the reversed mark; encoder hints.
4. **Card:** artwork; position; depth pips; name; upright or reversed with an arrow; Waite keywords; text at the chosen depth.
5. **Secret:** orange frame and eye; a small card; name, position and orientation; facet name and dots; up to 4 lines.
6. **Whole:** all three lit, with arrows Past, Present, Future; orange shows the synthesis: three small cards, the three
   words, the pattern note and the sentence.

## Data

* `data/cards/*.txt`: one block per card (format in `tools/tarot_data.py`). Fields: explain, symbol, light, shadow;
  and for upright (+) and reversed (-): word, theme, tone, kw, glance, reflect, ask, past, present, future.
* `data/synthesis.txt`: 54 templates (27 tone patterns x 2) and the pattern-note rules.
* `data/waite_notes.txt`: Waite's terms per card (docs only).
* `tools/build_assets.py` turns these, plus the art, into `src/tarot_data.c`, with each card's strings DEFLATE-compressed.
