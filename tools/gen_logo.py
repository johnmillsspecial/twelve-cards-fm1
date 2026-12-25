#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The start screen: firmware/src/organ_logo.h (16 colours, runs: colour << 4 | run - 1) and docs/logo.png."""
from pathlib import Path
from PIL import Image, ImageDraw
ROOT = Path(__file__).resolve().parents[1]
RED, INK, DIM, LIT, MID, PAP = (239, 64, 35), (20, 10, 7), (51, 32, 26), (234, 255, 59), (145, 144, 43), (255, 244, 234)
FONT = {"T": "11111 00100 00100 00100 00100 00100 00100", "W": "10001 10001 10001 10101 10101 10101 01010", "E": "11111 10000 10000 11110 10000 10000 11111",
        "L": "10000 10000 10000 10000 10000 10000 11111", "V": "10001 10001 10001 10001 10001 01010 00100", "C": "01110 10001 10000 10000 10000 10001 01110",
        "A": "01110 10001 10001 11111 10001 10001 10001", "R": "11110 10001 10001 11110 10100 10010 10001", "D": "11110 10001 10001 10001 10001 10001 11110",
        "S": "01111 10000 10000 01110 00001 00001 11110"}
im = Image.new("RGB", (240, 240), RED); d = ImageDraw.Draw(im)
d.rectangle((0, 24, 239, 118), fill=INK)
chord = {4: 7, 7: 5, 11: 6, 2: 1}               # E G B, a stray D
for o in range(7):
    for c in range(12):
        on = c in chord and o < chord[c]
        d.rectangle((2 + 20 * c, 30 + 12 * o, 18 + 20 * c, 39 + 12 * o), fill=(LIT if o % 2 == c % 2 else MID) if on else DIM)
def word(t, y, s, c):
    x = (240 - (len(t) * 6 - 1) * s) // 2
    for ch in t:
        for r, row in enumerate(FONT[ch].split()):
            for i, b in enumerate(row):
                if b == "1": d.rectangle((x + i * s, y + r * s, x + i * s + s - 1, y + r * s + s - 1), fill=c)
        x += 6 * s
word("TWELVE", 130, 5, INK); word("CARDS", 172, 5, PAP)
im.save(ROOT / "docs/logo.png"); im.resize((480, 480), Image.NEAREST).save(ROOT / "docs/logo@2.png")
pal = [RED, INK, DIM, LIT, MID, PAP] + [INK] * 10
px = [pal.index(p) for p in im.getdata()]; out = []; i = 0
while i < len(px):
    n = 1
    while i + n < len(px) and px[i + n] == px[i] and n < 16: n += 1
    out.append(px[i] << 4 | n - 1); i += n
rgb = lambda c: (c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3
t = ["/* SPDX-License-Identifier: GPL-3.0-only */", "/* The start screen, 240 x 240 (tools/gen_logo.py: do not edit) */", "#define LOGO_W 240u", "#define LOGO_H 240u",
     "static const uint16_t LOGO_PAL[16] = {" + ", ".join("0x%04X" % rgb(c) for c in pal) + "};", "static const uint8_t LOGO_RLE[%d] = {" % len(out)]
t += ["    " + ", ".join(map(str, out[k:k + 24])) + "," for k in range(0, len(out), 24)] + ["};", ""]
(ROOT / "firmware/src/organ_logo.h").write_text("\n".join(t))
