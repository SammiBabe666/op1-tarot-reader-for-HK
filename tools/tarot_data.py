#!/usr/bin/env python3
"""Tarot Oracle interpretation database: parser and validator.

Source files: data/cards/*.txt (runtime text), data/waite_notes.txt (historical notes, docs only).

Card block format:

    ## <Official Name> | <arcana: major|wands|cups|swords|pentacles> | <rank>
    explain: plain-language explanation of the card
    symbol:  central symbolism of the image
    light:   positive expression
    shadow:  challenging expression
    +word / -word        one or two words for the synthesis line (upright / reversed)
    +theme / -theme      a noun phrase used by the synthesis sentence
    +tone / -tone        L (favourable), S (difficult), T (turning / ambiguous)
    +kw / -kw            Waite-based keywords (one line)
    +glance / -glance    depth 1: one short sentence
    +reflect / -reflect  depth 2: a deeper explanation of the traditional meaning
    +ask / -ask          depth 3: a meditation question
    +past / +present / +future (and -past ...)   the position sentences (the orange secret)

Text rules (the OP-1 stock font): lower/upper letters, digits, space and  , . ; : ? ! - " /
(no apostrophes or brackets: the stock font has no glyph for them).
"""
import os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CARD_FIELDS = ['explain', 'symbol', 'light', 'shadow']
ORI_FIELDS = ['word', 'theme', 'tone', 'kw', 'glance', 'reflect', 'ask', 'past', 'present', 'future']
LIMITS = {'explain': 120, 'symbol': 120, 'light': 110, 'shadow': 110, 'word': 14, 'theme': 26, 'tone': 1,
          'kw': 32, 'glance': 88, 'reflect': 170, 'ask': 88, 'past': 124, 'present': 124, 'future': 124}
ALLOWED = set('abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ,.;:?!-"/')
ARCANA = ['major', 'wands', 'cups', 'swords', 'pentacles']
RANKS = ['ace', 'two', 'three', 'four', 'five', 'six', 'seven', 'eight', 'nine', 'ten', 'page', 'knight', 'queen', 'king']


def parse(path):
    cards, cur = [], None
    for n, raw in enumerate(open(path, encoding='utf-8'), 1):
        line = raw.rstrip('\n')
        if not line.strip() or line.lstrip().startswith('#') and not line.startswith('## '):
            continue
        if line.startswith('## '):
            name, arc, rank = [p.strip() for p in line[3:].split('|')]
            cur = {'name': name, 'arcana': arc, 'rank': rank, 'up': {}, 'rev': {}, 'src': f'{path}:{n}'}
            cards.append(cur)
            continue
        m = re.match(r'([+-]?)(\w+):\s*(.*)$', line)
        if not m or cur is None:
            raise SystemExit(f'{path}:{n}: cannot parse: {line!r}')
        sign, key, val = m.groups()
        tgt = cur if not sign else cur['up' if sign == '+' else 'rev']
        if key in tgt:
            raise SystemExit(f'{path}:{n}: duplicate {sign}{key}')
        tgt[key] = val.strip()
    return cards


def load():
    d = os.path.join(ROOT, 'data', 'cards')
    cards = []
    for f in sorted(os.listdir(d)):
        if f.endswith('.txt'):
            cards += parse(os.path.join(d, f))
    order = {a: i for i, a in enumerate(ARCANA)}
    def key(c):
        r = int(c['rank']) if c['arcana'] == 'major' else RANKS.index(c['rank'])
        return (order[c['arcana']], r)
    cards.sort(key=key)
    return cards


def validate(cards, deck_dir=None):
    errs = []
    seen_text = {}
    if len(cards) != 78:
        errs.append(f'{len(cards)} cards, expected 78')
    names = [c['name'] for c in cards]
    if len(set(names)) != len(names):
        errs.append('duplicate card names')
    for c in cards:
        where = f"{c['name']} ({c['src']})"
        for k in CARD_FIELDS:
            v = c.get(k)
            if not v: errs.append(f'{where}: missing {k}'); continue
            check(errs, where, k, v, seen_text)
        for o in ('up', 'rev'):
            for k in ORI_FIELDS:
                v = c[o].get(k)
                if not v: errs.append(f'{where}: missing {o}.{k}'); continue
                if k == 'tone' and v not in 'LST': errs.append(f'{where}: bad tone {v}')
                check(errs, where, f'{o}.{k}', v, seen_text, unique=k not in ('tone', 'word', 'theme', 'kw'))
            if c[o].get('ask', '').rstrip()[-1:] != '?':
                errs.append(f'{where}: {o}.ask is not a question')
        if deck_dir and not os.path.exists(os.path.join(deck_dir, c['name'] + '.png')):
            errs.append(f'{where}: no artwork file "{c["name"]}.png"')
    return errs


def check(errs, where, k, v, seen, unique=True):
    base = k.split('.')[-1]
    if len(v) > LIMITS[base]:
        errs.append(f'{where}: {k} is {len(v)} chars (max {LIMITS[base]}): {v}')
    bad = set(v) - ALLOWED
    if bad:
        errs.append(f'{where}: {k} has characters the OP-1 font lacks {sorted(bad)}')
    if re.search(r'\b(todo|tbd|placeholder|lorem)\b', v, re.I):
        errs.append(f'{where}: {k} looks like a placeholder')
    if unique:
        low = v.lower()
        if low in seen:
            errs.append(f'{where}: {k} repeats text of {seen[low]}')
        seen[low] = f'{where} {k}'


if __name__ == '__main__':
    deck = sys.argv[1] if len(sys.argv) > 1 else None
    cards = load()
    errs = validate(cards, deck)
    for e in errs: print('ERROR', e)
    n_pos = sum(1 for c in cards for o in ('up', 'rev') for p in ('past', 'present', 'future') if c[o].get(p))
    print(f'{len(cards)} cards, {n_pos} position sentences, {len(errs)} problems')
    sys.exit(1 if errs else 0)
