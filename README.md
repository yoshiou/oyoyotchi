# Oyoyotchi the Groove Box

**Oyoyotchi** (およよっち) is a two-screen, button-driven groove box built around a Raspberry Pi **RP2040**.
It is a 4-track pattern sequencer (drums / bass / chords / lead) with live pads, a built-in singing voice, effects and a small band of animals that dance to your music on the yellow strip of the two OLEDs.
Everything can be done with the buttons on the unit itself; a browser tool (WebUSB / Web Serial) is an optional extra.

<p align="center"><img src="docs/images/prototype.png" width="560" alt="The prototype: the front in the center, with the top, left, right and bottom sides around it"></p>
<p align="center"><em>The prototype (hand-wired on a perfboard, in a translucent case). Center: the front. Around it: the top, left, right and bottom sides.</em></p>

> **Status: v0.1.0 (early release).** The firmware core (the Groove Box) has been used on the author's hand-wired prototype.
> The PCB layout is **not published** (only the schematic is). The manual and tutorial are available in **English** and **Japanese**.

## Features

- 4 tracks: DRUMS / BASS / CHORD / LEAD, pattern based (up to 16 bars), 108 pattern styles, 94 chord progressions, 105 lead phrases
- 63 synth voices, 20 drum kits, effects (distortion, bit-crusher, filter, delay, reverb), 8 live performance FX, arpeggiator, stereo pan
- Singing voice (Japanese kana lyrics) on the LEAD track
- Samples: banks of 8 (up to 255 sounds, stored in flash). `samples.h` contains 8 small synthesized default sounds
- 16 demo songs, 6 user song slots (EEPROM), undo/redo, MIDI input, WAV export through the browser tool
- Title screen with a BGM (a demo song or one of your saved songs) and the dancing animals

## Hardware

Reference design (schematic in `hardware/`, parts list in `hardware/BOM.csv`, pin map in `hardware/README.md`):

- Waveshare **RP2040-Zero** (or a compatible RP2040 board)
- 2 x 0.96" SSD1306 128x64 I2C OLED (yellow top 16 rows / blue below)
- PCM5102A I2S DAC module with a headphone jack
- 16 push buttons (12 tact switches + 2 side switches with 2 buttons each), LiPo charger (MCP73831) and a JST-PH battery connector

A hand-wired build works; a PCB is not provided.

## Build

1. Arduino IDE with the **Earle Philhower `arduino-pico`** core (the author used 6.4.0) and the libraries **Adafruit GFX** and **Adafruit SSD1306**.
2. Clone this repository into a folder named **`oyoyotchi`** (the sketch folder name must match `oyoyotchi.ino`), then open `oyoyotchi.ino`.
3. Board: RP2040-Zero / Raspberry Pi Pico class, flash 2 MB. **Tools -> Optimize = `-O3` is required** (with the default `-Os` the audio cannot keep up in heavy songs and you will hear crackling). The author tested CPU Speed 200 MHz.
4. Build and upload (UF2).

Your own samples: put WAV files in `samples/` and run `python3 tools/wav2h.py` to regenerate `samples.h` (see the comments at the top of `tools/wav2h.py`).
The 8 default sounds in `samples.h` were made with `python3 tools/make_demo_wavs.py` followed by `python3 tools/wav2h.py` (the WAV files themselves are not in the repository).

## Using it

Power on: a short blank, then the BGM starts and the animals walk in from the right; when they all arrive the logo appears with a sparkle sound.
Press **A** or **START** to enter the Groove Box (pressing once during the entrance skips to the logo).
Hold **L1 + R1** for about 0.8 s to return to the title screen. The full manual is `docs/MANUAL.en.md` (English) / `docs/MANUAL.md` (Japanese); a first-song tutorial is `docs/TUTORIAL_ALIEN_TECHNO.en.md` / `docs/TUTORIAL_ALIEN_TECHNO.md`. The browser tool's own interface is in Japanese.

## Contributing

Issues and pull requests are welcome. The English manual is a translation of the Japanese one (the Japanese manual is the reference).
Generated files (`presets.h`, `progs.h`, `leads.h`, `bassfigs.h`, `jpfont.h`, `samples.h`) must be regenerated with their scripts, not edited by hand.

## Authorship and AI disclosure

This project was made by **yoshiou** (the human author) together with an AI.
**Everything except the hardware design was created by Claude (Anthropic; most recently Claude Sonnet 5.5) at yoshiou's request and under yoshiou's direction**: the firmware, the browser tool, the build scripts and all documents (including this README and the English and Japanese manuals).
yoshiou specified the requirements, chose the design directions, and built and tested the result on real hardware (listening to the sound and judging it); the AI cannot hear sound, so anything about how it *sounds* was judged by the human author.
The **hardware design is yoshiou's**; the KiCad schematic file was produced with generation scripts written by Claude. Because the code is largely AI-written, how copyright applies to it may differ between countries; this is not legal advice.

## License

Released under the **MIT License** (see `LICENSE`): free to use, copy, modify, distribute and sell, including commercially. This covers the firmware, tools, schematic and documents.
Third-party components keep their own licenses (see `NOTICE.md`). Copyright (c) 2026 yoshiou.
The name "Oyoyotchi" is the name of this project.
