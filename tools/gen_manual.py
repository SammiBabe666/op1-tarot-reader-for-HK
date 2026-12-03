#!/usr/bin/env python3
"""docs/manual.html from tools/manual_template.html, with the deck list taken from data/cards."""
import os, sys, html
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tarot_data as T
cards = T.load()
names = {'major': 'major arcana', 'wands': 'wands · fire', 'cups': 'cups · water', 'swords': 'swords · air', 'pentacles': 'pentacles · earth'}
out, cur = [], None
for c in cards:
    if c['arcana'] != cur:
        cur = c['arcana']; out.append(f'<b>{names[cur]}</b>')
    out.append(f'{html.escape(c["name"].lower())}<br>')
tpl = open(os.path.join(T.ROOT, 'tools', 'manual_template.html'), encoding='utf-8').read()
open(os.path.join(T.ROOT, 'docs', 'manual.html'), 'w', encoding='utf-8').write(tpl.replace('<!--CARDS-->', '\n'.join(out)))
print('docs/manual.html:', len(cards), 'cards')
