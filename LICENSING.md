# Shorelines licensing

Shorelines is free software. As a whole it is distributed under the **GNU General Public License, version 3 only**
(`GPL-3.0-only`, full text in `LICENSE`).

It is a fork of AMB-1 by Charles Vestal, which is under the **Mozilla Public License 2.0** (`MPL-2.0`, full text in
`LICENSE-MPL-2.0`), file by file. The files that came from AMB-1 keep their MPL-2.0 notices, including the ones Shorelines
changes (`app/app.c`, `app/ui.c`, `app/project.c`, `app/host.c`, `app/dsp/amb.c` and `amb.h`, the tests); the MPL
allows them to be part of a larger work under the GPL. The files Shorelines adds are GPL-3.0-only:

| What | Author | Licence |
| --- | --- | --- |
| `app/dsp/curlew.h` (the curlews; the syrinx after the WHSTL model of [JIANT FM](https://github.com/juanjiant-bit/JIANT) by Juan Jiant, written anew), `sea.h` (the waves), `wind.h`, `pools.h` (the drips and the stream), `app/site/` | Alan Raw | GPL-3.0-only |

## Where the code comes from

| What | Origin | Licence |
| --- | --- | --- |
| The platform: `base/` (boot, USB and USB audio, the TRS jack, storage, the update path, screen, panel, the screen reader, the host simulator and the browser emulator, build and install tools) | [fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp), from [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (@kurogedelic), Hügelton Instruments, under MPL-2.0 with his permission ([felucca-bsp#4](https://github.com/hugelton/felucca-bsp/issues/4)) | MPL-2.0 |
| `app/` (`app.c`, `app.h`, `ui.c`, `project.c`, `host.c`, `dsp/amb.c` with its Dattorro plate from FoMni-1), `web/app/`, `tests/`, `tools/` | AMB-1, Charles Vestal | MPL-2.0 |
| The idea of a browser emulator for FM-1 firmware (fm1-base's emulator) | [Groove OS](https://www.groove-os.com/) by Peter Gombos, whose site runs its firmware in the browser; no code from it | credit only |

## Third-party material

| What | Licence | Where |
| --- | --- | --- |
| Fonts: Barlow Semi Condensed (The Barlow Project Authors), Terminus (Dimitar Toshkov Zhekov) | SIL OFL 1.1 | `base/assets/fonts/` |
| JieLi AC79 SDK: `uboot.boot`, `cfg_tool.bin`, `eq_cfg_hw.bin` are read from your SDK checkout at build time and placed in the package; no SDK files are in this tree | Apache-2.0 | <https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK> |

## Trademarks

"Felucca" and "Hügelton Instruments" are names of Hügelton Instruments. "M-VAVE" and "FM-1" are trademarks of their
respective owners, used here only to say what hardware Shorelines runs on. Shorelines is independent firmware; it is not
affiliated with, endorsed by or supported by any of them.

## Radio

Shorelines never enables the Bluetooth / Wi-Fi radio of the hardware.
