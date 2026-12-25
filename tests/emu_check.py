#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Boots the finished package in fm1-emu, plays a key, then Garage Fire: fails when it crashes or stays silent.
  python3 tests/emu_check.py FM1-EMU PACKAGE"""
import base64, io, os, subprocess, sys, wave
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
def show(f, name):                              # into the log: a picture can be read without the artifact
    b = io.BytesIO(); Image.open(f).convert("RGB").quantize(16).save(b, "PNG", optimize=True)
    print(f"PNG {name} {base64.b64encode(b.getvalue()).decode()}")
def bands(x, sr):
    X = np.abs(np.fft.rfft(x[:, 0] * np.hanning(len(x)))) ** 2; f = np.fft.rfftfreq(len(x), 1 / sr); e = [30, 80, 160, 320, 640, 1250, 2500, 5000, 10000, 20000]
    return np.array([10 * np.log10(X[(f >= a) & (f < b)].sum() / X.sum() + 1e-9) for a, b in zip(e, e[1:])])
for b in sorted((out / "p25q80/work").glob("lcd_*.bmp")): show(b, "run-" + b.stem)
# the same song in the desktop simulator: the balance has to agree
Path("build/song.txt").write_text("4500 btn 12\n10000 end\n")
subprocess.run(["build/host/dinghy", "build/song", "build/song.txt"], check=True, capture_output=True)
rd = lambda f: (lambda w: (np.frombuffer(w.readframes(1 << 30), "<i2").reshape(-1, 2) / 32768, w.getframerate()))(wave.open(str(f)))
(x, sr), (y, s2) = rd(out / "p25q80/sound.wav"), rd("build/song.wav")
d = bands(x[int(5.5 * sr):int(9.5 * sr)], sr) - bands(y[int(5.5 * s2):int(9.5 * s2)], s2)
print("song, emulator against simulator, dB per octave:", " ".join(f"{v:+.1f}" for v in d))
# at the chip's own speed: the numbers on the test page
d = out / "strict"; (d / "work").mkdir(parents=True, exist_ok=True)
r = subprocess.run([emu, "--fwsc", pkg, "--ms", "7600", "--steps", "100000000000", "--quiet", "--wav", str(d / "sound.wav"), "--snap", "7400",
                    "--keys", "100:pot:1023,1500-1600:PLAY,2000-2100:GLO,2200-2300:LFO"], cwd=d, capture_output=True, text=True, env={**os.environ, "FM1_STRICT": "1"})
print("strict exit", r.returncode, (r.stdout + r.stderr)[-400:])
for b in sorted((d / "work").glob("lcd_*.bmp")): show(b, "strict-" + b.stem)
sys.exit(bad)
