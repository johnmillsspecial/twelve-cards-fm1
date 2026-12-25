# Twelve cards for the M-VAVE FM-1

A 1960s style transistor combo organ, modelled as a circuit and played through a blown amp. Twelve note cards run all the time, dividers halve them down the octaves, and a key only
closes seven contacts on tones that are already there. Everything goes through one amp together, so chords grind.

**Test build. It has run in a simulator and an emulator, not yet on a real FM-1.** Install it at your own risk. Hold OCT- while switching on for the USB rescue.

## Controls

| Control | What it does |
| --- | --- |
| SELECT, ALGORITHM | Choose a drawbar (16', 8', 4', IV, ~ flute, M reed), pull it 0 to 8 |
| PRESETS | Sixteen registrations |
| KNOB 1, 2 | Vibrato speed, depth |
| KNOB 3, 4 | Tremolo speed, depth |
| FX | Vibrato on, off |
| LFO | Rotary off, slow, fast |
| SEL | Amp off, amp, blown |
| PLAY | Garage Fire, round and round, until pressed again |
| REC | Hold: keys latch, a second press lets go |
| ARP | Everything off |
| OCT-, OCT+ | Octave |
| GLO | Test values: how hard the chip is working |

## MIDI

Notes on any channel, over USB or the TRS MIDI jack. Pitch bend is two semitones. Program change 1 to 16 picks a registration.

| CC | |
| --- | --- |
| 1, 77 | Vibrato depth |
| 7, 11 | Volume |
| 64 | Sustain |
| 70 to 75 | Drawbars 16', 8', 4', IV, ~, M |
| 76, 78 | Vibrato speed, on at 64 and up |
| 80 | Rotary: off, slow, fast |
| 81 | Amp: off, amp, blown |
| 92, 93 | Tremolo depth, speed |
| 102 | Garage Fire on at 64 and up |
| 120, 123 | All notes off |

## Build

GitHub Actions builds and tests every change (`.github/workflows/build.yml`). By hand, on Linux: `tools/get_toolchain.sh`, the JieLi AC79 SDK in `~/fw-AC79_AIoT_SDK`, then `./build.sh`.
`node tools/gen_cards.mjs` writes the waves and the song. `tests/run_host.sh tests/scripts/cards.txt` runs the app on a computer. `docs/RULES.md` has the chip's rules.

## Credits

Built on [B3 ORGAN](https://github.com/R-Jeb/setBfree-fm1) by R-Jeb, [Dinghy](https://github.com/zvenson/dinghy) by zvenson, [SLOOP](https://github.com/isod89/sloop-fm1) by isod89 and
[Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita, Hugelton Instruments. GPL-3.0-only: see `LICENSING.md`. Not affiliated with M-VAVE or with any maker of organs.
