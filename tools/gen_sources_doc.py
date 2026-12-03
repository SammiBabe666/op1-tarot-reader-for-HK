#!/usr/bin/env python3
"""docs/WAITE_SOURCES.md from data/waite_notes.txt (Waite's terms) and data/cards/*.txt (our writing)."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tarot_data as T

notes = {}
for line in open(os.path.join(T.ROOT, 'data', 'waite_notes.txt'), encoding='utf-8'):
    if line.strip() and not line.startswith('#'):
        name, up, rev = [p.strip() for p in line.split('|')]
        notes[name] = (up, rev)
cards = T.load()
missing = [c['name'] for c in cards if c['name'] not in notes]
if missing:
    sys.exit(f'no Waite notes for {missing}')
o = ['# Waite source reference\n',
     'Historical notes behind every interpretation in the Tarot Oracle. **Not loaded by the plugin**: the runtime text '
     'lives in `data/cards/` and is compiled into `src/tarot_data.c`.\n',
     '**Source:** Arthur Edward Waite, *The Pictorial Key to the Tarot* (London: William Rider & Son, 1910; plates dated 1911), '
     'Part III section 2 (the Lesser Arcana: the divinatory meanings after each plate) and section 3 (the Greater Arcana and '
     'their Divinatory Meanings). Public domain. Illustrations: Pamela Colman Smith (1909), public domain.\n',
     '**How to read this file.** "Waite (upright / reversed)" lists Waite\'s own divinatory terms, abridged, in his order. '
     'Everything under "Oracle" is new text based on those terms, written with Claude\'s help; none of it is a quotation of Waite. Where an '
     'Oracle text says "Waite gives ..." it is naming his terms, not quoting a sentence of his.\n',
     'Waite\'s reversals are followed card by card. They are often not the opposite of the upright meaning: for example '
     'the Four of Wands keeps its meaning reversed, the Wheel of Fortune reversed is *excess* rather than bad luck, the '
     'Sun reversed is the same in a lesser sense, and the Eight of Cups reversed is great joy and feasting.\n']
cur = None
for c in cards:
    if c['arcana'] != cur:
        cur = c['arcana']
        o.append(f'\n## {"Major Arcana" if cur == "major" else "Suit of " + cur.capitalize()}\n')
    up, rev = notes[c['name']]
    o.append(f'\n### {c["name"]}\n')
    o.append(f'- **Waite (upright):** {up}\n- **Waite (reversed):** {rev}\n')
    o.append(f'- **Oracle keywords:** upright *{c["up"]["kw"]}*; reversed *{c["rev"]["kw"]}*\n')
    o.append(f'- **Oracle glance:** upright "{c["up"]["glance"]}" / reversed "{c["rev"]["glance"]}"\n')
with open(os.path.join(T.ROOT, 'docs', 'WAITE_SOURCES.md'), 'w') as f:
    f.write(''.join(o))
print('docs/WAITE_SOURCES.md:', len(cards), 'cards')
