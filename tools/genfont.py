#!/usr/bin/env python3
# b*.ino の文字列リテラルに使われている文字だけを 12x12 ビットマップ化して jpfont.h を生成する。
# 台詞を編集したら、このフォルダで `python3 tools/genfont.py` を実行して jpfont.h を作り直す。
# 必要: pip install pillow  /  日本語フォント (Noto Sans CJK JP など。パスは下の FONT を編集)
import re, sys, os
from PIL import Image, ImageDraw, ImageFont
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
FONT = '/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc'
import glob
src = ''.join(open(f, encoding='utf-8').read() for f in sorted(glob.glob(os.path.join(ROOT, 'b*.ino'))))
chars = set(chr(c) for c in range(0x20, 0x7F))
for lit in re.findall(r'"((?:[^"\\]|\\.)*)"', src):
    chars |= set(ch for ch in lit.replace('\\n', '') if ord(ch) >= 0x80)
chars = sorted(chars, key=ord)
f = ImageFont.truetype(FONT, 12, index=0)
out = ['// 自動生成: tools/genfont.py (Noto Sans CJK JP 12px)', '#pragma once', '#include <Arduino.h>', '#define JPN %d' % len(chars), 'const uint16_t JPCP[JPN] = {']
out.append(','.join('0x%04X' % ord(c) for c in chars)); out.append('};'); out.append('const uint8_t JPBM[JPN][24] PROGMEM = {')
for ch in chars:
    g = Image.new('L', (24, 24), 0); ImageDraw.Draw(g).text((0, -2), ch, font=f, fill=255)
    w = 6 if ord(ch) < 0x80 else 12
    im = g.crop((0, 0, 12, 12)).point(lambda v: 255 if v > 100 else 0)
    rows = []
    for y in range(12):
        v = 0
        for x in range(12):
            if x < w and im.getpixel((x, y)): v |= 1 << (15 - x)
        rows += [v >> 8, v & 255]
    out.append('{' + ','.join('0x%02X' % b for b in rows) + '}, // ' + (ch if ch not in '\\' else 'backslash'))
out.append('};')
open(os.path.join(ROOT, 'jpfont.h'), 'w', encoding='utf-8').write('\n'.join(out) + '\n')
print(len(chars), 'glyphs')
