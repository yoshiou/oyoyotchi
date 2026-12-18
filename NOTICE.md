# Third-party notices

This project (firmware, tools, schematic, documents) is released under the MIT License (see `LICENSE`).
The following third-party components are **not** covered by that license; they keep their own licenses.

| Component | Used for | License |
|---|---|---|
| [arduino-pico](https://github.com/earlephilhower/arduino-pico) (Earle F. Philhower, III) | Arduino core for the RP2040. Linked into the firmware binary (I2S, EEPROM, Wire, USB serial) | LGPL-2.1 (with its own bundled components; see the core's repository) |
| [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library), [Adafruit SSD1306](https://github.com/adafruit/Adafruit_SSD1306) | Drawing on the OLEDs. Linked into the firmware binary | BSD (see the libraries' repositories) |
| [Noto Sans CJK JP](https://github.com/notofonts/noto-cjk) (Google / Adobe) | The 12x12 bitmap glyphs in `jpfont.h` were rendered from this font by `tools/genfont.py` | SIL Open Font License 1.1 |
| KiCad standard symbol / footprint libraries | The schematic refers to them **by name only** (no library files are included) | CC BY-SA 4.0 with an exception for use in designs (see KiCad's libraries) |

Not included in this repository: the PCB layout, the custom footprint library, and the author's personal sample set.
The 8 default sounds in `samples.h` were synthesized by `tools/make_demo_wavs.py` (converted by `tools/wav2h.py`).

## Authorship

All of the firmware, tools, scripts and documents were written by Claude (Anthropic) at the request and under the direction of yoshiou, who also designed the hardware and tested the unit. See `README.md`.
