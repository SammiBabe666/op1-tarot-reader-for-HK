# Test checklist: Tarot Oracle test build 1

Build under test: `build/tarot-oracle-test1.knl`, 335,988 bytes,
SHA-256 `d5ee440ff2fb8a0175e4ed43ab5e344adc245af4018d0acff1f1ba05cb6d256d`.
Compiler: bfin-elf GCC 13.3.0 + binutils 2.38 (the shared toolchain in `~/Documents/op1-toolchain`). Packer and SDK:
Hundekraft 3.3.2 source (`hundekraft-3.3.2-source.tar.gz`, SHA-256 verified against the workshop's checksum file).

Three kinds of evidence, kept apart:

* **BUILD**: the real Blackfin compiler and Hundekraft's own packer and reference loader.
* **SIM**: host tests. The plugin's own C code runs on a computer with stand-in firmware calls
  (`test/host_plat.c`). Simulated screenshots come from the same run. **This is not the OP-1.**
* **HW**: on an original OP-1 with Hundekraft. **Nothing has been tested on hardware yet.**

## Results

| # | Check | BUILD | SIM | HW |
|---|---|---|---|---|
| 1 | Plugin file is valid (header, CRC, kind feature, claims, cold flag) | pass: `reloc.py` parses it; `cold_problem` none | n/a | not yet |
| 2 | Relocates at the cold-tier base, imports resolve | pass: 1 import (`_op1_screen_hash`, a core export); relocates at 0x02980000 with call stubs | n/a | not yet |
| 3 | Compiles cleanly | pass: no warnings with `-Wall -Wextra` | pass: no warnings (`-fsanitize=address,undefined`) | n/a |
| 4 | Plugin loads and starts without crashing | n/a | pass: init and update run under sanitizers | **not yet** |
| 5 | Three unique cards per reading | n/a | pass: 200,000 readings, never a duplicate | not yet |
| 6 | Readings are random and uniform | n/a | pass: chi-squared 217 on 231 degrees of freedom; reversed 50.0%; 0 repeated consecutive readings | not yet |
| 7 | Shift + T2 shortcut works | n/a | pass: draws on the Oracle; opens it with a new reading from elsewhere on the Help pages | **not yet** |
| 8 | Holding the shortcut does not repeat | n/a | pass: one reading per press; release required | **not yet** |
| 9 | Shortcut leaves other keys alone | n/a | pass: T2 alone, Shift+T1, Shift+Help, and Shift+T2 in every other mode untouched | not yet |
| 10 | Blue: new reading (with shuffle animation) | n/a | pass | not yet |
| 11 | Green: navigate Past / Present / Future / Whole, open and close | n/a | pass | not yet |
| 12 | White: depth changes text, never the cards | n/a | pass | not yet |
| 13 | Orange: secret for the selected card and position; facets; close | n/a | pass | not yet |
| 14 | Synthesis works for different card mixes | n/a | pass: 20,000 readings, all 27 tone patterns | not yet |
| 15 | Card images render | n/a | pass: the plugin's own pixel writes, see `docs/screenshots/` | **not yet** |
| 16 | Long names and texts do not overflow | n/a | pass for all 78 cards x 2 orientations x 3 positions x 3 depths x 5 facets (with a *width model* of the stock font) | **not yet**: the real font may be wider or narrower |
| 17 | Correct exit and cleanup | n/a | by design: nothing runs while the page is hidden; no allocation | not yet |
| 18 | Memory use is small | pass: file 336 KB in the cold tier; .bss 36 KB | n/a | not yet (workshop memory bar) |
| 19 | Other plugins and normal OP-1 use unaffected | claims `page:t2` and `key:clock:shift+t2` only | n/a | **not yet** |
| 20 | Interpretation database complete | pass: `tools/tarot_data.py`: 78 cards, 468 position sentences, no placeholders, all artwork present | n/a | n/a |
| 21 | Works offline, no external dependencies | pass: no network or AI service; one core import | n/a | n/a |

## On the OP-1: please check

Use the T2 page on the Help pages (press Help, then T2). Note what you see: a phone photo of the screen helps a lot.

1. The OP-1 boots normally after the update. HELP, then T2, shows the TAROT ORACLE start screen.
2. Blue push: the shuffle animation plays, then three cards appear. Do the images look right: sharp, correct
   colours, not mirrored, reversed cards upside down?
3. Text: is it readable? Does anything run off the right edge or into the bottom of the screen?
4. Green turn and push, white turn, orange push and turn: all as in the README.
5. Shift + T2 on the Oracle deals once; holding it does not deal again; Shift + T2 from another Help page (the clock, Oblique
   Strategies, T1, T3, T4) opens the Oracle with a fresh reading.
6. Shift + Help still opens Oblique Strategies; T1 still opens the resource monitor; synth Shift + T2 unchanged.
7. Leave and come back (another mode, then HELP, then T2): the reading is still there.
8. Play notes and record to tape with the Oracle open: no clicks, no slowdown.
9. Workshop memory bar: note the numbers before and after adding the plugin.

## Known limitations and risks

* **The stock font's real glyph widths are unknown here.** Line wrapping uses the firmware's own per-character
  positions on the device, so lines always break correctly. But the fit check used a model of the font. If the real
  font is wider, a REFLECTION text could need a seventh line, and the plugin would drop its end. Check item 3 above.
* Text sizes 8 and 9 are smaller than most stock pages (12). They should be readable on the OLED; please confirm.
* The "dim" treatment of unselected cards and the line widths were chosen for the 400 x 200 panel. The 376 and 320
  panels are covered in simulation (`docs/screenshots/p376_reading.png`, `p320_reading.png`) but not on hardware.
* Needs Hundekraft 3.3.2 (its own built-in features use the same cold area). On an older version it may not load.
