#!/usr/bin/env python3
"""Render the host test's screen captures (build/host/*.fb + *.dl) to PNG previews (docs/screenshots/).

What is exact: the card pixels (the plugin's own RGB565 writes into the panel buffer), every line's position and colour,
and where each Text object sits. What is approximate: the glyphs (Montserrat in place of the OP-1 stock font, scaled
to the stock font's cap height) and line anti-aliasing. These are SIMULATED captures, not photos of hardware.
"""
import glob, os, struct, sys
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONT = '/usr/share/fonts/truetype/google-fonts/ofl/montserrat/Montserrat[wght].ttf'
SS = 4


def render(base, rows):
    W, H = rows, rows // 2
    S = rows / 320
    raw = open(base + '.fb', 'rb').read()
    px = struct.unpack(f'<{W * H}H', raw[:W * H * 2])
    art = Image.new('RGB', (W, H))
    art.putdata([(((p >> 11) & 31) * 255 // 31, ((p >> 5) & 63) * 255 // 63, (p & 31) * 255 // 31) for p in px])
    hi = Image.new('RGBA', (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(hi)
    for line in open(base + '.dl'):
        k = line.rstrip('\n').split(' ', 8)
        if k[0] == 'L':
            x0, y0, x1, y1, w = (float(v) for v in k[1:6])
            c = tuple(int(v) for v in k[6:9])
            d.line([x0 * S * SS, y0 * S * SS, x1 * S * SS, y1 * S * SS], fill=c + (255,), width=max(1, round(w * SS)))
        elif k[0] == 'T':
            x, y, size = float(k[1]), int(k[2]), int(k[3])
            c = (int(k[4]), int(k[5]), int(k[6]))
            text = k[8] if len(k) > 8 else ''
            cap = 0.75 * size
            f = ImageFont.truetype(FONT, max(4, round(cap * S * SS / 0.70)))
            try: f.set_variation_by_name('Medium')
            except Exception: pass
            asc = f.getbbox('H')[1]
            d.text((x * S * SS, y * S * SS - asc), text.upper(), font=f, fill=c + (255,))
    ov = hi.resize((W, H), Image.LANCZOS)
    out = art.convert('RGBA')
    out.alpha_composite(ov)
    return out.convert('RGB')


def main():
    src = os.path.join(ROOT, 'build', 'host')
    dst = os.path.join(ROOT, 'docs', 'screenshots')
    os.makedirs(dst, exist_ok=True)
    for dl in sorted(glob.glob(os.path.join(src, '*.dl'))):
        base = dl[:-3]
        name = os.path.basename(base)
        rows = 376 if name.startswith('p376') else 320 if name.startswith('p320') else 400
        img = render(base, rows)
        z = 3 if rows == 400 else 3
        img.resize((img.width * z, img.height * z), Image.NEAREST).save(os.path.join(dst, name + '.png'))
    print('rendered', len(glob.glob(os.path.join(src, '*.dl'))), '->', dst)


if __name__ == '__main__':
    main()
