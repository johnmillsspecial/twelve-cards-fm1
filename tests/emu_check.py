#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Boots the finished package in fm1-emu, plays a key, then Garage Fire: fails when it crashes or stays silent.
  python3 tests/emu_check.py FM1-EMU PACKAGE"""
import subprocess, sys, wave
from pathlib import Path
import numpy as np
from PIL import Image
emu, pkg = str(Path(sys.argv[1]).resolve()), str(Path(sys.argv[2]).resolve())
out = Path("build/emu").resolve(); bad = 0
MS = 12000
for chip in ("p25q80", "uc25hq80"):
    d = out / chip; (d / "work").mkdir(parents=True, exist_ok=True)
    r = subprocess.run([emu, "--fwsc", pkg, "--flash-chip", chip, "--ms", str(MS), "--steps", "100000000000", "--quiet", "--wav", str(d / "sound.wav"), "--snap", "900,2600,8000,11500",
                        "--keys", "100:pot:1023,1500-3000:n7,4500-4600:PLAY,10500-10600:GLO"], cwd=d, capture_output=True, text=True)
    print(chip, "exit", r.returncode); print((r.stdout + r.stderr)[-1500:])
    for b in sorted((d / "work").glob("lcd_*.bmp")): Image.open(b).convert("RGB").resize((480, 480), 0).save(d / (b.stem + ".png"))
    w = wave.open(str(d / "sound.wav")); sr, ch = w.getframerate(), w.getnchannels(); x = np.frombuffer(w.readframes(1 << 30), "<i2").reshape(-1, ch) / 32768
    lv = lambda a, b: 20 * np.log10(x[int(a * sr):int(b * sr)].std() + 1e-6)
    a, key, gap, song = lv(.8, 1.3), lv(2, 2.9), lv(3.6, 4.3), lv(6, 10)
    print(f"{chip}: {sr} Hz, {len(x)/sr:.1f} s, before {a:.0f} dB, key {key:.0f}, after {gap:.0f}, Garage Fire {song:.0f}")
    if r.returncode or key < -40 or song < -40 or a > -60 or gap > -60: bad = 1; print("  FAIL")
sys.exit(bad)
