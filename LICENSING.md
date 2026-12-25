# Licensing

Dinghy is free software under the GNU General Public License, version 3 only (`GPL-3.0-only`, full text in
`LICENSE`). You may use, study, change and share it. If you give someone a firmware built from it, give them its
complete source under the same licence too.

## Who made what

| | |
| --- | --- |
| The platform: `firmware/hal/`, `firmware/loader/`, `crt0.S`, `app.ld`, `firmware/src/` (`usb.c`, `ota.c`, `recovery.c`, `lcd.c`, `gfx.c`, `libc.c`, `bootguard.h`, `uac_fir.h`), `tools/` | Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments ([Felucca](https://github.com/hugelton/Felucca)), with the changes of [SLOOP](https://github.com/isod89/sloop-fm1) (isod89) |
| The wiring `platform.c`, the host mode `tests/host.c` | zvenson, R-Jeb |

## Third-party material

| What | Licence | Where |
| --- | --- | --- |
| Terminus font 8x16 (ter-u16n), rendered into `firmware/gen/felucca_font.h` | SIL OFL 1.1 | `assets/fonts/Terminus-LICENSE.txt` |
| JieLi AC79 SDK: `uboot.boot`, `cfg_tool.bin`, `eq_cfg_hw.bin` are read from your SDK checkout at build time and placed in the package; no SDK files are in this tree | Apache-2.0 | <https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK> |

The site's installer uses Felucca's web update protocol unchanged: `docs/js/fm1ota.js` and `docs/js/fm1pkg.js` are Copyright (C) 2026 Leo Kuroshita, Hügelton Instruments, GPL-3.0-only (taken from Felucca through Clipper, isod89).

`firmware/src/midi_uart.c` and `firmware/hal/fm1_uart.h` (TRS MIDI IN) are Copyright (C) 2026 Leo Kuroshita, Hügelton Instruments, GPL-3.0, taken from Felucca; `tests/midi_uart_test.c` is a host test for it.

## Twelve cards

The organ (`firmware/src/cards_core.h`, `cards_tab.h`, `cards_song.h`, the app `dinghy.c`, `tools/gen_cards.mjs`, `tools/garage_fire.js`, `tools/gen_logo.py`, the start screen, the
install page) is new in this project, GPL-3.0-only. "Garage Fire" is an original tune. No setBfree code or data remains in this tree.

The project is a fork of [B3 ORGAN](https://github.com/R-Jeb/setBfree-fm1) by R-Jeb, whose platform changes, update screen, build and settings code it keeps.

## Trademarks

"Felucca" and "Hügelton Instruments" are names of Hügelton Instruments; "M-VAVE" and "FM-1" belong to their
owners. Dinghy is not made or endorsed by them.
