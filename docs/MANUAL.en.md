# Oyoyotchi the Groove Box — User Manual

This is the complete operating guide for **Oyoyotchi the Groove Box**, an RP2040 music machine with a sequencer for drums / bass / chords / lead plus a singing voice.
If this is your first time, work through the **[composition tutorial](TUTORIAL_ALIEN_TECHNO.en.md)** once to get the overall flow.

> **Everything can be done on the unit itself.** The browser tool (Chapter 13) is a convenience; composing, saving and playing all work with the unit's buttons alone.
> This manual is a translation of the Japanese manual (`MANUAL.md`). The on-screen text of the unit is already English. The browser tool's own interface is in Japanese; the names of its controls are explained in Chapter 13.

---

## Contents

1. Basics
2. Screens and button names
3. Power-on and exit / common operations
4. PLAY page (playing and REC)
5. EDIT page (pattern editing)
6. EDIT tools (15, including UNDO / REDO)
7. ARR page (chord progression and song arrangement)
8. SOUND page (voices and styles)
9. MIX page (volume, tempo, key, number of bars)
10. FX / SMPL / ARP pages
11. VOICE page (singing voice and lyrics)
12. SONG page (loading and saving songs)
13. Browser tool
14. Appendix (quick reference, lists, troubleshooting)

---

## 1. Basics

### 1.1 How a song is built

A song is made of the following parts.

| Part | Description |
|---|---|
| **Bars** | 1–16 bars (BARS). The song **loops endlessly** over this number of bars. |
| **Steps** | 1 bar = 16 steps (16th notes). |
| **Patterns** | The notes of one bar. Drums / bass / chord stabs have four patterns, A–D; the lead has eight, A–H. |
| **Tracks** | Four tracks: T1 DRUMS / T2 BASS / T3 CHORD / T4 LEAD. |
| **Chord progression** | Each bar has one chord (root + type). BASS and CHORD play to follow this chord. |
| **Arrangement (ARR)** | For each bar you choose which pattern plays on which track. |

- **Drums** have 8 lanes (KICK / SNARE / HAT / OPEN HAT / TOM / CLAP / PERC / CRASH), and each step has a strength.
- **BASS** holds "intervals relative to the chord root (1–6)". When you change the chord, the bass follows.
- **CHORD** holds only "when to play the chord" (the pitches come from the chord progression).
- **LEAD** holds actual pitches (notes). **The singing voice (VOICE) sings this LEAD track.**

### 1.2 What a step can hold

| Track | What can be placed |
|---|---|
| DRUMS | OFF / normal / accent (strong) / ghost (weak) |
| BASS | pitch (1–6) / tie / empty |
| CHORD | hit / tie / empty |
| LEAD | pitch (note) / tie / empty |

A **tie** means "hold the previous note into the next step". A tie only has an effect **when there is a note right before it** (a tie placed after silence makes no sound).

---

## 2. Screens and button names

- There are two OLED screens (**left = Display1**, **right = Display2**). On each page the left screen shows pads or the score, and the right screen shows items and values.
- There are 16 buttons: **U / D / L / R** (D-pad), **A / B / X / Y**, **START**, **SELECT**, **MINUS**, **PLUS**, **L1**, **R1**, **ZL**, **ZR**.
- This manual uses the following notation.

| Notation | Meaning |
|---|---|
| `A` | Press A once |
| `U×3` | Press U three times (holding it also auto-repeats) |
| `Y` (EDIT page) | **Tap** Y (press and release quickly) |
| `ZL+MINUS` | Press MINUS while holding ZL |
| `SELECT hold` | Keep SELECT pressed for 0.5 s or more |

---

## 3. Power-on and exit / common operations

### 3.1 Power-on and exit

1. When you switch on, the **title screen** appears, BGM plays (a demo song or one of your saved user songs), and the little animals walk in from the right. When all of them have arrived, the logo appears with a sparkle sound. Press `A` or `START` to enter the **GROOVE BOX** (if you press during the entrance, the first press jumps straight to the logo with the sparkle, and the next press enters).
2. On entering, a demo song is loaded and you start on the **PLAY page** (the demo song last chosen on the SONG page; right after power-on it is song 1, NEON DRIVE).
3. To return to the title screen, **hold L1 and R1 together for about 0.8 s**.

> **Note**: a demo song is loaded every time you enter. **Songs you made are lost when you go back to the title screen unless you save them to a USER SLOT on the SONG page** (Chapter 12).

### 3.2 Operations available on every page

| Operation | Effect |
|---|---|
| **L1 / R1** | Previous / next page (cycles through 10 pages): PLAY → EDIT → ARR → SOUND → MIX → FX → SONG → SMPL → ARP → VOICE |
| **START** | Play / stop. On the **ARR page it starts from the bar under the cursor** (inside the LOOP range if one is set in MIX). **On the SONG page it previews the selected song** (Chapter 12). If REC is ON, a one-bar count-in comes first (4.3) |
| **MINUS / PLUS** | Tempo −1 / +1 BPM (50–200; holding repeats) |
| **ZL + MINUS / PLUS** | Lower / raise the **output volume** by one step (17 steps, 0–16; holding repeats; 3.3) |
| **ZR + MINUS / PLUS** | Lower / raise the volume of **the track of the current page / cursor** by one (0–8; 3.3) |

When you change page, the EDIT tool display, range selection and lyrics editor are closed.

**When ZL / ZR are pressed alone, their action happens on release, not on press** (EDIT pattern switching, ARR bar copy, SOUND genre switching, and so on). **When you use them together with MINUS / PLUS, as in `ZL + MINUS / PLUS`, no stand-alone action happens on release** (for example, `ZR + PLUS` on the ARR page does not copy the previous bar). If you press **a key other than MINUS / PLUS** while holding ZL / ZR, the ZL / ZR action fires at the moment you press that key (so pressing `ZR` then `Y` with overlapping fingers still behaves in the same order as before).

### 3.3 Volume controls

You can change the **output volume** (how loud you hear it) and the **track volumes** from any page.

| Operation | Effect |
|---|---|
| `ZL + MINUS / PLUS` | **Output volume** 0–16 (17 steps), on any page. The **MSTR** row of the MIX page (`L/R`) changes the same value |
| `ZR + MINUS / PLUS` | Volume 0–8 of **the track of that page** (table below) |
| `ZL` / `ZR` on the title screen | `ZL` = lower the output volume, `ZR` = raise it (hold to repeat) |

When you change a volume, the current value appears at the bottom of the screen for about 1 s, like `VOL 11 ▭▭▭▭`.

- **The output volume is applied after the FX.** However low you set it, the character of distortion (DIST) and reverb (REV) does not change. The lower steps are finer (about 2 dB per step near the middle).
- At power-on it is **11** (exactly half the loudness of the earlier default, −6 dB). **15 equals the earlier default loudness, and 16 the earlier maximum.** It returns to 11 when you power off (it is not remembered).
- It **does not affect WAV export** (lowering what you hear does not make an exported WAV quieter). It is not stored in saved songs either.
- The same output volume applies to everything the unit plays (GROOVE BOX and the title screen).

Tracks changed by `ZR + MINUS / PLUS`:

| Page | Target |
|---|---|
| PLAY / ARP | PAD |
| EDIT | The track being edited (DRUM / BASS / CHRD / LEAD) |
| ARR | The row under the cursor (CHRD for the chord row; otherwise DRUM / BASS / CHRD / LEAD) |
| SOUND | The instrument's track of the selected row (DRUM / BASS / CHRD / LEAD / PAD; STYLE, BANK and KEY rows have no target) |
| MIX | The row under the cursor (DRUM to PAD). The MSTR row is the output volume |
| VOICE | LEAD (the singing voice) |
| FX / SONG / SMPL | No target (the screen shows `NO TRACK` and nothing changes) |

Pressing MINUS / PLUS while holding `ZL` and `ZR` together changes nothing.

---

## 4. PLAY page (playing and REC)

The left screen shows the pads (the D-pad and ABXY, 8 in total). **Pressing a button plays a sound.**

### 4.1 Pad layout and pad types

The 8 pads are these buttons: **L, U, R, D** (D-pad) and **Y, X, A, B**.

Each **short press of SELECT** switches the pad type.

| Type | What the pads do |
|---|---|
| **DRUMS** | 8 drum sounds. D=KICK, L=SNARE, U=HAT, R=OPEN HAT, Y=CLAP, X=CRASH, A=PERC, B=TOM. The sounds come from PKIT on SOUND. |
| **KEYS** | The 8 pads are the notes of the scale (do re mi ...). The sound comes from PKEY on SOUND. |
| **SPLIT** | D-pad side = 4 drum sounds, ABXY side = 4 scale notes (the 1st, 3rd, 5th and 8th degrees). |
| **SAMPLES** | 8 one-shot built-in samples (S1–S8 in the bank). |
| **SMP KEYS** | Plays the sample chosen with SKEY on SOUND as a keyboard. (This is about the unit's pads. For sounds played by a MIDI keyboard or the browser's keyboard, choose KEYS / SMP KEYS separately with "keyboard" in the browser tool's control panel.) |

### 4.2 PLAY page button list

| Operation | Effect |
|---|---|
| `SELECT` (short) | Switch pad type |
| `SELECT hold` | **REC on/off** (the metronome also turns on/off). **If you turn it on while stopped, playback starts after a one-bar count-in** (4.3) |
| `ZL + pad` | **Live FX** (only while held): L=DLY, U=FLT, R=REV, D=DST, Y=CRS, X=DUB, A=−DR (mute drums), B=−BS (mute bass) |
| `ZL` (tap alone) | **Next scale** for the pads (cycles through 19; built like ZR alone changing the octave). The scale does not change if you used ZL together with a pad (FX), SELECT (ARP) or MINUS/PLUS (volume) |
| `ZL + MINUS / PLUS`, `ZR + MINUS / PLUS` | Output volume / PAD volume (3.3) |
| `ZL + SELECT` | **Arpeggiator** on/off |
| `ZR + L/U/R/D` | **Mute** a track (L=DRUMS, U=BASS, R=CHORD, D=LEAD) |
| `ZR + Y/X/A/B` | **Solo** a track (Y=DRUMS, X=BASS, A=CHORD, B=LEAD) |
| `ZR` (tap alone) | Switch octave (0 → +1 → −1 → 0) |
| `ZR + SELECT` | Switch the REC target (T2 BASS → T3 CHORD → T4 LEAD) |

### 4.3 REC (real-time recording)

1. **Hold SELECT** to turn REC on (the metronome sounds). **If stopped, a one-bar "count-in" (4 clicks, the first one higher) sounds and then playback starts from the top of the song.** If already playing, recording starts immediately.
   - If you stopped with REC still on, the next **START** also begins with the count-in (with START on the ARR page, the count-in is followed by playback from the cursor bar). Pads you play during the count-in are not recorded.
2. When you play the pads, the notes are recorded at the **nearest step**.
   - Drum pads in DRUMS / SPLIT → recorded into the drum pattern of the current bar at "normal" strength.
   - Pitched pads → recorded into the track chosen with `ZR+SELECT` (LEAD by default). When recording to BASS, the pitch is automatically converted to "degree from the chord root", and for CHORD only "hit" is recorded.
   - Even if the bar has a transposition (`ZL+D-pad` on ARR), the recording is corrected so that **the note you played sounds as played**.
3. **Hold SELECT** again to turn REC off.

> REC records **only while playing**. If you make a mistake, undo it with UNDO of the EDIT tools (Chapter 6). During REC, **each loop pass counts as one UNDO step**.

### 4.4 Arpeggiator (ARP)

Turn it on with `ZL+SELECT`, and holding pad notes (KEYS / SPLIT etc.) plays an arpeggio automatically. While ARP is on, REC records the notes the arpeggiator played. Detailed settings are on the ARP page (10.3).

---

## 5. EDIT page (pattern editing)

You build patterns by step entry. The left screen shows the 16-step score; the right screen shows the current track, voice and step number.

### 5.1 Common operations

| Operation | Effect |
|---|---|
| `SELECT` (short press) | Switch track (DRUMS → BASS → CHORD → LEAD → …). It switches **on release** |
| `SELECT` (hold 0.5 s) | **Preview the selected pattern** (5.3) |
| `ZL` / `ZR` | Previous / next pattern (A–D for DRUMS, BASS and CHORD; A–H for LEAD) |
| `L` / `R` | Move the step cursor left / right (cycles through the 16 steps) |
| `Y` (tap) | **Open / close the tools** (Chapter 6) |
| `Y + L/R` | Select a range (the tools then act only on that range) |
| `Y + B` | Clear the range selection |

> You can **edit while playing with START**. When you edit the pattern of the bar that is playing, you hear the change immediately.

### 5.2 Input for each track

**T1 DRUMS**

| Operation | Effect |
|---|---|
| `U` / `D` | Move the lane (KICK to CRASH) up / down |
| `A` | Cycle the cursor cell **OFF → normal → accent → ghost → OFF** |
| `B` | Clear that cell |
| `X` | Audition the sound of that lane |

**T2 BASS**

| Operation | Effect |
|---|---|
| `U` / `D` | Move the pen (the pitch to place, 1–6) up / down. **If there is a note under the cursor, that note changes too** |
| `A` | Place the pen's note (pressing again on the same note removes it) |
| `X` | Place / remove a tie |
| `B` | Clear |

**T3 CHORD**

| Operation | Effect |
|---|---|
| `A` | Cycle **empty → hit → tie → empty** |
| `X` | Place / remove a tie |
| `B` | Clear |

**T4 LEAD**

| Operation | Effect |
|---|---|
| `U` / `D` | Move the pen (the note to place) up / down by **one scale note**. **If there is a note under the cursor, that note moves with it** |
| `A` | Place the pen's note (pressing again on the same note removes it) |
| `X` | Place / remove a tie (a tie on a step with no note becomes an "empty tie" and is silent. Place it **right after a note**) |
| `B` | Clear |

> **Tip (LEAD)**: the pen (the note to place) is remembered across all patterns. Enter notes by repeating "choose the pitch → place with `A`". To correct the pitch of a note you placed, put the cursor on it and use `U/D`.

---

### 5.3 Pattern preview (SELECT hold)

**Holding SELECT** plays one bar of the selected track's pattern **in a loop** (hold again to stop). It works the same on the ARR page (7.3).

- If you press it while the song (START) is playing, **the song stops** and the preview takes over (so the song and preview do not overlap). To play again afterwards, press START to play from the top.
- By default **only the selected track** plays (SOLO). While a tool is open, pressing **X** switches to BAND, which plays **the other tracks of the same bar** too (handy to hear whether a fill fits the groove).
- If you use ZL/ZR (pattern), a short SELECT (track) or edit during the preview, **what you hear changes on the spot**. You can move between EDIT and ARR. Moving to any other page stops it.
- BASS / CHORD / LEAD need a bar to borrow the chord and transposition from. On EDIT it is **the first bar that uses that pattern**; on ARR it is the chord of the bar under the cursor.
- On LEAD, if VOICE is ON it sings (the lyrics start from the beginning each time).

---

## 6. EDIT tools (15, including UNDO / REDO)

**Tap Y** on the EDIT page to open the tools (the score on the left stays as it is; the tools appear on the right screen).

| Operation | Effect |
|---|---|
| `U` / `D` | Choose a tool |
| `L` / `R` | Change the tool's value |
| `A` | **Execute** |
| `B` | Close (cells are not erased by this) |
| `X` | Switch the preview mode SOLO ⇔ BAND (5.3) |

The target is "the selected range (chosen with `Y+L/R`)", or the whole pattern if nothing is selected.

### 6.1 Tool list

| # | Tool | Effect |
|---|---|---|
| 1 | **UNDO** | Go back to the previous state (32 levels; 6.2) |
| 2 | **REDO** | Redo an operation you undid |
| 3 | **CLEAR** | Clear the range. On DRUMS, switch between "ALL LANES" and "THIS LANE ONLY" with the LANES tool |
| 4 | **COPY** | Copy the range (the whole pattern if nothing is selected) to the clipboard |
| 5 | **PASTE** | Paste the clipboard from the start of the selected range (from the cursor if nothing is selected; from the start if the whole pattern was copied). A copy from another track cannot be pasted (OTHER TRACK) |
| 6 | **DUPLICATE TO** | Duplicate this whole pattern to another pattern (`L/R` chooses the destination; the next pattern by default) |
| 7 | **SEMITONES** | Shift pitches up/down in semitones (−12 to +12). **LEAD only** |
| 8 | **PITCH STEP** | DRUMS = move lanes up/down / BASS = move degrees up/down / LEAD = move by a number of scale notes. Not usable on CHORD |
| 9 | **SPEED** | Double (DOUBLE) / halve (HALF) the speed (switch with `L/R`) |
| 10 | **SHIFT** | Shift the steps left/right (−8 to +8; the ends wrap around) |
| 11 | **REVERSE** | Reverse the range |
| 12 | **REFIT FIGURE** | **Rewrite the last confirmed LEAD figure to fit the current chords** (6.4.1; same as `ZL + A` on ARR). Works whichever track is selected |
| 13 | **FILL** | Fill the pen's note at fixed intervals: EVERY STEP / EVERY 2ND / EVERY 4TH / EVERY 8TH / OFFBEAT 8THS / BACKBEAT. On DRUMS it goes only into "the current lane" |
| 14 | **RANDOM** | Place notes at random (DENSITY 20 / 35 / 50 / 70 %; the range is cleared first) |
| 15 | **LANES** | Switch the DRUMS tools' target between "all lanes" / "the current lane only" |
| 16 | **PRESET** | Choose a preset pattern (INTRO / MAIN / VAR / FILL1 / FILL2 / BREAK / END) and load it into the current pattern (6.3). DRUMS / BASS / CHORD. On BASS, `X` switches to **BASS figures** (6.3.1). On LEAD it is the phrase / figure library (6.4) |

After a tool runs, the result such as "CLEARED" or "FILLED" is shown briefly.

### 6.3 PRESET (library of preset patterns)

For each STYLE (Chapter 8) there are patterns for **7 sections**: **INTRO** / **MAIN** (normal) / **VAR** (variation) / **FILL1** / **FILL2** (fills) / **BREAK** / **END** (ending). Each section is one bar, available for each of DRUMS, BASS and CHORD.

1. On EDIT, choose the track and pattern (A–D) you want to replace, then `Y` → choose `PRESET` and press `A`.
2. The selection screen opens, and **the candidate is tentatively loaded into the current pattern and auto-previewed in a loop**. It also appears on the score (left screen).

| Operation | Effect |
|---|---|
| `L` / `R` | Choose the section (INTRO → MAIN → VAR → FILL1 → FILL2 → BREAK → END) |
| `U` / `D` | Choose the style (listed grouped by genre) |
| `ZL` / `ZR` | Previous / next genre |
| **`A`** | **Confirm** (can be undone one step with UNDO) |
| `B` | Cancel (the original pattern is fully restored) |
| `X` | (**BASS only**) switch between the style library ⇄ **BASS figures** (6.3.1) |

- Only **one pattern of the selected track** is loaded (the rest of the song and other tracks do not change).
- After loading you can of course **edit it to your taste** on EDIT.
- On LEAD, the **phrase / figure library** (6.4) opens instead.

#### 6.3.1 BASS figures

On the BASS track, open PRESET and press **`X`**: instead of styles you can choose **BASS figures (36 types, 13 categories; 14.11)**. Use this to **swap only the bass for a different pattern** while keeping the drums.

- Operation: `U`/`D` = figure, `ZL`/`ZR` = category, `A` = confirm, `B` = cancel, `X` = back to the style library. The chosen figure is written immediately into **the one selected BASS pattern** and previewed in a loop (confirming can be undone one step with UNDO).
- The BASS track **already follows the chord** (its notes are chord-relative: "root / 3rd / 5th / octave / top note / low root"). So no transposition tricks like FIGURE are needed, and **it follows automatically even if you change the chords later**.
- Only those 6 kinds of note are used, with no passing notes (a walking bass follows root, 3rd, 5th and 7th).
- The next time it opens in the mode you used last (style / figure).
- Changing page (L1/R1) while choosing cancels.
- Among the sections, **MAIN, VAR, INTRO, FILL2 and END are hand-written for every style**. **BREAK** (a quiet bar with only hats and the like) and **FILL1** (MAIN with a snare-and-tom fill added to the last four steps) are generated automatically from MAIN and VAR.

### 6.2 Multi-level UNDO / REDO (32 levels)

**If you make a mistake, on the EDIT page press `Y` → choose UNDO with `U/D` → `A`.** You can go back as many times as you like (up to 32). If you went back too far, move forward with REDO.

**What UNDO covers (all the "notes and arrangement" of the song)**

- Edits on any page are covered: single-step edits and tools on EDIT; chords, pattern assignments and transposition on ARR; REC recordings; KEY (transposition) and BARS (number of bars) on MIX; MIDI input recordings.
- What is stored: number of bars, key, chord progression, per-bar pattern assignments and transpositions, and all patterns of drums / bass / chord stabs / lead.
- **Not covered**: tempo, swing, volume, scale, voices, FX, singing voice settings, lyrics, sample assignments.
  (Example: applying a STYLE on SOUND lets you undo the patterns and so on, but not the voices or tempo.)

**How one step is counted**

- Placing, clearing, tying, or running a tool once = **one step each**.
- Consecutive operations that change a value on the same cell from "a note → a note" (changing pitch with `U/D`, cycling a drum strength, repeatedly hitting a chord, etc.) are **merged into one step** if within 1.5 s.
- REC is **one step per loop pass** (what remains when you stop REC is also one step).
- The redo side (REDO) is discarded if you make a new edit after UNDO.
- The screen shows **how many more times you can go back**, like "UNDO 5 LEFT". The tool list also shows "5 STEPS BACK".

**When the history becomes empty**: loading a song, loading a demo song, NEW SONG, loading a USER SLOT, loading a song from the browser tool. (**Saving** a song does not clear the history.)

> It uses about 15 KB of RAM. The history is lost when you power off / leave GROOVE BOX.

### 6.4 LEAD phrases / figures (PRESET on LEAD)

On the LEAD track, opening the **PRESET** tool opens the phrase library (14.9). **`X` switches to "FIGURE (chord-following patterns)"** (6.4.1); `X` again returns to PHRASE.

| Operation | Effect |
|---|---|
| `U` / `D` | Choose a phrase |
| `ZL` / `ZR` | Previous / next category (HOOK / ARPEGGIO / SCALE / ROCK / DANCE / BLUES / JAZZ / LATIN / BAROQUE / CLASSICAL / ROMANTIC / MODERN / FILM / GAME / WORLD / MELODY) |
| `L` / `R` | Octave down / up (−2 to +2) |
| **`A`** | **Confirm** (can be undone one step with UNDO) |
| `B` | Cancel (fully restored) |
| `X` | Switch **PHRASE ⇄ FIGURE** (it opens in the one you used last next time) |

- Phrases are **written in scale degrees**, so the actual notes follow the song's key and scale. If you pick a phrase in a major song and then change to minor, the 3rd, 6th and 7th automatically become the minor notes (5- and 6-note scales are treated as major / minor). The screen shows the current key and scale.
- A **one-bar phrase** is written into the one LEAD pattern you are editing, and you can hear it in the **preview loop**. **2- and 4-bar melodies** are written into consecutive LEAD patterns (A, B, …), the bar assignments are set automatically (repeated for the song's number of bars), and they play **as a song**.
- Phrases do not follow chord changes. To fit the chords, use **FIGURE** (6.4.1), or adjust with the per-bar transposition on ARR (7.3).
- **When it opens, it starts from a phrase that suits the current style** (a `*` is shown at the start of the screen).
- Changing page (L1/R1) while choosing cancels.

#### 6.4.1 FIGURE (LEAD patterns that follow the chords)

**A FIGURE decides its notes not as "do, mi, so" but as "the chord's root, 3rd, 5th and top note"** (Alberti bass, broken chords, trance arpeggios, Bach-style preludes and so on: **46 types, 14.10**, of which **34 are one-bar patterns and 12 are two-bar patterns**). The moment you choose one, it is written into LEAD to match **the chord of each bar in the ARR chord row**. In an Am bar it plays A, C, E; in a G7 bar it plays G, B, D, F.

- How to use: on the LEAD track open PRESET → **`X`** for FIGURE → choose a figure with `U`/`D` (`ZL`/`ZR` for category) → `L`/`R` for octave → **`A`** to confirm.
- The trick is to **decide the chord progression first (for example with the ARR chord progression presets) and then choose a FIGURE**. A FIGURE is written to match the chords at the moment you choose it, so **if you change the chords later, choose the FIGURE again and press `A`** to update (it does not follow automatically).
- How it works: **one LEAD pattern is used per chord type (major / minor / 7th / m7 / M7 / sus4 / dim / power)**, and differences in root are expressed with the **per-bar transposition on ARR** (7.3). There are at most 8 types, so it always fits. The number of patterns used is shown on screen (for example `2 TYPES 4 BARS`).
- **What gets rewritten**: the LEAD patterns (starting from the currently selected pattern, as many as needed; packed after it if there are not enough) and the LEAD **per-bar assignments and transpositions**. Other tracks are untouched. Transpositions you had set on LEAD bars are replaced by the FIGURE's root transpositions.
- The top note is the 7th for 7th-type chords, and the octave above the root for triads (major / minor / sus4 / dim). A power chord becomes root, 5th, octave and 12th.
- A **two-bar figure** uses its first bar for the song's odd bars (bars 1, 3, 5 …) and its second bar for the even bars (question and answer, a change every two bars, and so on). The number of patterns used is the number of "chord type × first/second half" combinations (for example 3 for Am F C G). **If it does not fit in 8** (a progression with many chord types), it becomes a form that **repeats only the first bar**, and the screen shows `2BAR>1ST BAR ONLY`.
- Confirming can be undone one step with UNDO. While choosing, it plays as a song (so you can hear the chord changes).
- **Rewriting after changing chords (REFIT)**: the last confirmed figure (including its octave) is remembered, and you can rewrite it to fit the current chords with **`ZL` + `A` on the ARR page** (on any row), or with the **REFIT FIGURE** EDIT tool (6.1) (one UNDO step). It is remembered only while the unit is powered on, and is forgotten when you **load a song / NEW SONG / confirm a different phrase on LEAD** (the screen shows `NO FIGURE YET`). REFIT overwrites the LEAD patterns, so a LEAD you edited by hand after the figure goes back to the original pattern with REFIT.
- When VOICE (singing voice) is ON, FIGURE notes are sung too. If you want the arpeggio played by an instrument, turn VOICE OFF.

---

## 7. ARR page (chord progression and song arrangement)

Here you decide the chord of each bar and which pattern plays.

The screen has 5 rows. **Choose a row with U / D and a bar with L / R.**

| Row | Content |
|---|---|
| **CD** | Chord (root and type) |
| **DR** | Drum pattern (A–D) |
| **BS** | Bass pattern (A–D) |
| **CR** | Chord-stab pattern (A–D) |
| **LD** | Lead pattern (A–H) |

### 7.1 CD row (chords)

| Operation | Effect |
|---|---|
| `X` / `Y` | Root up / down by a semitone |
| `A` / `B` | Next / previous chord type (major, m, 7, m7, M7, sus4, dim, 5) |

Each time you change the chord, its notes are played as an audition.

### 7.1b Chord progression presets (short SELECT on the chord row)

When the cursor is on the CD row (chords), a **short press of SELECT** opens the chord progression library (14.8).

| Operation | Effect |
|---|---|
| `U` / `D` | Choose a progression |
| `ZL` / `ZR` | Previous / next category (POP / ROCK / J-POP/ANIME / DANCE / SOUL / BLUES / JAZZ / LATIN / MINOR / BAROQUE / CLASSICAL / ROMANTIC / MODERN / FILM / GAME / WORLD) |
| `X` | Change the scale to the progression's recommended scale (KEEP ⇔ SET; **not covered by UNDO**) |
| `Y` | Match the number of bars to the progression (MATCH) ⇔ leave as is (KEEP) |
| **`A`** | **Confirm** (can be undone one step with UNDO) |
| `B` | Cancel (the song is fully restored) |

- The progression is **transposed and written** to match the song's key (KEY on MIX). Each time you choose one, the written chords (C G Am F and so on) appear on screen.
- If the song has more bars than the progression, it repeats. If the progression is longer (a 12-bar blues, for example), by default (MATCH) the number of bars is extended to the length of the progression, and the added bars repeat the current arrangement (each track's pattern assignments). With KEEP, the number of bars stays and only the first part of the progression is used.
- While you choose, **the song plays automatically** (if it was stopped). You can compare progressions over the current drums, bass, chords and lead. It stops automatically when you close. If the song was already playing, it keeps playing.
- **When it opens, it starts from a progression suited to the current style** (a `*` is shown at the start of the screen; every style, including the composer styles, has a recommendation).
- Changing page (L1/R1) while choosing cancels.

### 7.2 DR / BS / CR / LD rows (pattern assignment)

| Operation | Effect |
|---|---|
| `A` or `X` | Next pattern |
| `B` or `Y` | Previous pattern |
| `SELECT` (short) | **Jump to EDIT for the pattern** of the selected track and bar (pressing R1 on EDIT returns to ARR at that track's row and a bar that uses that pattern). **On the CD row (chords), it opens the chord progression library** (7.1b) |
| `SELECT` (hold) | **Preview** the pattern of the selected track and bar (5.3). The preview follows when you move the cursor |

### 7.3 Other operations

| Operation | Effect |
|---|---|
| `ZR` | **Copy the previous bar into this bar** (chord and all pattern assignments) |
| `ZL` (tap) | Audition this bar's chord |
| `ZL + U/D` | Transpose this bar's BS / CR / LD by **semitones** (not possible on DR and CD rows) |
| `ZL + L/R` | The same by **one octave** (range ±12) |
| `ZL + A` | **REFIT**: rewrite the last confirmed LEAD figure to fit the current chords (6.4.1; works on any row) |
| `START` | Play **from the bar under the cursor** (inside the range if MIX has a LOOP). START on other pages begins from bar 1 |

---

## 8. SOUND page (voices and styles)

**Choose a row with U / D and change the value with L / R.** Each change plays an audition.

| Row | Content |
|---|---|
| DRUM | Drum kit (20). `L/R` steps through them one at a time in display order; **`ZL/ZR` jump by category** (ELECTRONIC / ACOUSTIC / RETRO / WORLD) |
| BASS / CHRD / LEAD | The voice of each track (63). `L/R` steps one at a time **in category order**; **`ZL/ZR` jump by category** (BASS / KEYS / PAD / SYNTH / PLUCK / WIND/BOW). The top line of the screen shows the category and its typical use (genre) (14.3). **Only the CHRD row lets you switch the play mode with A**: MONO (root note only) / CHORD (3-note chord; for 7th-type chords the third voice is the 7th) / ARP (the chord's 4 notes in turn, one per step). The `M` `C` `A` at the right end of the row shows the current mode. **The audition when you press A also plays in that mode** (a single note for MONO, a chord for CHORD, in turn for ARP). BASS and LEAD have no play mode (A only auditions; it used to switch but made no difference to the sound) |
| PKIT | Kit for the drum pads on the PLAY page |
| PKEY | Voice for the keyboard pads on the PLAY page |
| **STYLE** | `L/R` = the **type** within the same genre, `ZL/ZR` = choose the **genre**, **A to apply** (14.4) |
| SBANK / SKEY | Sample bank / the sample used for the sample keyboard |

**Applying a STYLE** **overwrites** the tempo, swing, drum / bass / chord voices, the drum / bass / chord-stab patterns, and their per-bar assignments (pattern A = MAIN, B = VAR, C = BREAK, D = FILL1; INTRO / FILL2 / END can be put into any pattern you like with PRESET in 6.3). The LEAD melody and the chord progression do not change. STYLE is for "building the foundation of a song in one go", so **check that you have no important edits before pressing it** (you can undo the patterns after applying, but not the tempo or voices).

---

## 9. MIX page (volume, tempo, key, number of bars)

**Row with U / D, value with L / R.** There are 15 rows.

| Row | Content |
|---|---|
| DRUM / BASS / CHRD / LEAD | Volume 0–8. Also **A = mute**, **X = solo**, **hold Y and press L / R = pan** (left-right position; see "Pan" below) |
| PAD | Volume of the pads on the PLAY page. **Hold Y and press L / R = pan** (the pad drums use the same position) |
| MSTR | **Output volume** (0–16, `L/R`; also changeable on any page with `ZL + MINUS / PLUS`. 3.3) |
| TEMPO | Tempo 50–200. **Tapping A is "tap tempo"** (the average of the last 4 intervals; restarts after a 2 s gap; shown on screen like `TAP 120`) |
| SWING | Swing 0–3 |
| **KEY** | **Transpose the whole song** (the chord progression and lead notes move together, and the key changes). Can be undone with UNDO |
| SCALE | Scale (19: MAJOR / MINOR / DORIAN / MIXOLYD / PENT MAJ / PENT MIN / BLUES / HARM MIN / MIYAKO JP / YO JP / IN JP / RYUKYU JP / PELOG BALI / HIJAZ ARAB / BHAIRAV IN / WHOLE TONE / HUNGARIAN / LYDIAN / PHRYGIAN). It changes how `U/D` moves on LEAD |
| BARS | Number of bars in the song, 1–16. **Increasing it copies the last bar** |
| PADSC | The pad scale (same as a tap of `ZL` alone on PLAY) |
| **CLICK** | **Sound the metronome throughout playback** (OFF / ON; `A` also toggles). Separate from the older metronome that sounds during REC |
| **LOOP A** | **First bar of the loop** (1 to the song's last bar). It reacts even if you change it during playback |
| **LOOP B** | **Last bar of the loop** (A to the song's last bar). If A is 1 and B is the last bar, there is "no loop" (the whole song). While a range is set, the LOOP A row shows `ON` |

- **Pan (left-right position)**: on the DRUM / BASS / CHRD / LEAD / PAD rows, **hold Y and press L / R** to change where that track's sound sits left to right (the volume does not change). There are 5 steps: **L2 (full left) / L1 / center / R1 / R2 (full right)**. Only when it is not center, the row shows `L2` `L1` `R1` `R2`. L1 / R1 only make the opposite side about 8 dB quieter; L2 / R2 silence the opposite side completely. **If you leave it at center, the sound is exactly the same as before (identical left and right).**
  - The singing voice follows the **LEAD pan**. Sound effects (such as the title screen's sparkle) and the click are always center.
  - Moving it during playback shifts the sound smoothly (no clicks). Pan is saved with the song (old songs load at center).
  - On non-track rows such as MSTR / TEMPO, pressing Y changes nothing (L / R work as before).
  - You can hear the left-right difference only on **stereo earphones / speakers**. With a one-sided speaker the panned sound becomes quieter (return it to center to restore it).
- **LOOP** (loop range) is for repeating, for example, only bars 4–5 while you refine them. START begins from the first bar of the loop (from the bar under the ARR cursor if the cursor is inside the loop). Each time the loop returns to its start, the singing lyrics are realigned to **the lyrics sung in that bar** (they do not restart from the lyrics of bar 1).
- LOOP and CLICK are **not saved** (loading a song clears LOOP; CLICK returns to OFF when you power on again). They do not affect export (WAV / MIDI).

---

## 10. FX / SMPL / ARP pages

### 10.1 FX page

**Row with U / D, value with L / R.** These are effects applied to the whole song (saved with the song). There are 7 rows.

- DIST / CRSH / FILT act on the left and right sounds separately (a sound panned left is distorted on the left only).
- DLY / REV receive **the average of left and right** of the stereo sound, and their returns come out on both sides. So the echo and reverb of a sound panned to one extreme are slightly more modest than for a centered sound, and are heard from both sides.

| Row | Content | Range |
|---|---|---|
| DIST | Distortion | 0–3 |
| CRSH | Crush (roughens the sound) | 0–3 |
| FILT | Low-pass filter. **8 = fully open, 0 = almost fully closed** (0 is not "off"; most high sounds disappear). The lower it goes, the more the highs are cut and the sound becomes muffled (consonants of the singing voice, such as the s, k, t and p rows, also become hard to hear) | 0–8 |
| DLY | Delay | 0–4 |
| D.TM | Delay time | 1/16, 1/8, 1/8., 1/4 |
| REV | Reverb | 0–4 |
| **WIDE** | **Stereo spread of the effects**: **OFF** (same as before; delay and reverb are identical left and right) / **DLY** (ping-pong delay: the echo alternates right, left, right …) / **DLY+REV** (ping-pong delay + the reverb is also spread differently left and right) | OFF / DLY / DLY+REV |

### 10.2 SMPL page (sample assignment)

Replace each drum lane, and the sounds of BASS / CHORD / LEAD, with a **sample** (the standard set is the 8 built-in ones; you can grow it to 255 sounds with your own WAVs, 14.12). There are 11 rows (8 lanes + 3 tracks).

| Operation | Effect |
|---|---|
| `U` / `D` | Choose a row |
| `L` / `R` | Previous / next sample (0 = no replacement = KIT / SYNTH) |
| `ZL` / `ZR` | Back / forward by 8 |
| `A` | Audition |
| `B` or `X` | Clear the assignment |

### 10.3 ARP page (arpeggiator)

**Row with U / D, change with L / R (A too), B turns ARP OFF.** The settings are **not saved** (they return to their initial values when you power on again).

| Row | Content |
|---|---|
| ARP | ON / OFF (same as `ZL+SELECT` on PLAY) |
| MODE | UP / DOWN / UP-DN / ORDER (order pressed) / RANDOM |
| RATE | 1/4, 1/4T, 1/8, 1/8T, 1/16, 1/16T, 1/32, 1/32T |
| OCTAVES | 1–4 |
| GATE | Note length (20 / 40 / 60 / 80 / 100 %) |
| LATCH | Keep sounding after you release your fingers |

---

## 11. VOICE page (singing voice and lyrics)

**The notes of the LEAD track are sung with lyrics** (a vocoder-style synthesized voice). The lyrics are entered in **Japanese kana** (hiragana); the voice sings Japanese syllables.

### 11.1 Settings

**Row with U / D, value with L / R** (changing a value plays a short sung audition).

| Row | Content |
|---|---|
| **VOICE** | Singing voice ON / OFF (`A` or `L/R`) |
| **PRESET** | Voice type: POP GIRL / SWEET / BOY / MAN / DEEP / ROBOT / WHISPER / CHOIR. Changing it sets the values below to that type's values. After you change a value by hand, a `*` is added to the name |
| **LYRICS** | `A` opens the lyrics editor (11.2). Shows "how many characters / max 136". **`L/R` switches the singing style (SING)** (below) |
| GENDER | Low voice ↔ high voice |
| BRIGHT | Soft ↔ sharp |
| BREATH | Clear ↔ breathy |
| VIBRATO / VIB RATE | Vibrato depth / speed |
| GLIDE | Slide between notes |
| ATTACK / RELEASE | Length of the onset / of the tail |
| CONSNT | Strength of consonants |
| ROUGH | Smooth ↔ rough |
| OCTAVE | Shift the singing pitch (the middle value, 2, is ±0) |
| VOLUME | Volume of the singing voice |

**Singing style (SING)** — `L/R` on the LYRICS row:

| SING | How it sings |
|---|---|
| **LYRICS** | Sings the lyrics you entered (standard) |
| **LA** | Sings every note on "la" (ra) instead of the lyrics |
| **AH** | Every note "ah" (no consonants; smooth) |
| **HUM** | Every note "n" (a closed-mouth, hummed feel) |

When it is not LYRICS, the row is shown like `SING  LA`. **The lyrics are not erased**, so going back to LYRICS sings them again (you can open the lyrics editor with `A` at any time). The singing style is saved with the song. HUM uses a nasal synthesized voice, so its texture differs from real humming.

### 11.2 Lyrics rules

- **One syllable of lyrics per note.** Only LEAD "notes" are counted; **ties (continuations) and rests are not counted**.
- The lyrics are applied **in order from the first note** of the song, and **when the song loops, the lyrics return to the start too**.
- If the lyrics run out first, the remaining notes are not sung. When the lyrics are empty, it sings "ra".
- So if you match **the number of lyric syllables = the number of LEAD notes in the loop**, it loops cleanly.
- To hold a note longer, lengthen the note with a **tie** (do not add lyrics).
- To have **2–3 characters sung on one note**, put the **joint mark "・"** between the characters (for example, in "あ・いゆえに" the "あ・い" is one note). See 11.4.
- The lyrics have at most **136 slots** (the joint mark "・" also takes 1 slot). They are saved with the song (per USER SLOT).

### 11.3 Lyrics editor operations

Pressing `A` on the LYRICS row of the VOICE page shows the **kana chart (gojūon table)** on the left screen (hiragana, voiced / semi-voiced sounds, and contracted sounds such as "きゃ" and "ちゅ").

| Operation | Effect |
|---|---|
| `U` / `D` / `L` / `R` | Move the cursor in the chart (empty cells are skipped automatically; U/D wrap between the top and bottom edges) |
| `A` | **Enter** the character under the cursor (and audition it) |
| `B` | **Delete the character before** the input position |
| `X` | Enter **"ー"** (extend the previous vowel on a new note) |
| `Y` | Enter **"、"** (a rest: uses one note but silent) |
| Choose **"・"** on the bottom row of the chart and press `A` | Enter the **joint mark** (11.4; joins the previous character and the next one into a single note) |
| `ZL` / `ZR` | Move the input position left / right |
| `SELECT` | Close the editor |

**Entry tips**

- To have "は" read as the particle **"わ"**, enter "わ" ("われわれは" → "われわれわ").
- "を" is sung with the same sound as "お".
- "ん" has its own sound (a nasal). It is in the **wa row** of the kana chart.
- Moving around the chart takes a while, so you can **paste hiragana into the browser tool's lyrics field (13.5) and "send to the unit"** to enter it all at once.

### 11.4 Several characters on one note (the joint mark "・")

**Putting "・" between kana, as in "あ・い", joins the characters before and after it into a single note.** It keeps the same pitch and **divides the note's length equally** by the number of characters, singing them in turn (2 characters get half each, 3 get a third each; vowel-only characters glide smoothly such as "あ→い").

- Example: the lyrics `あ・いゆえに` → 4 notes ("あい", "ゆ", "え", "に"). It uses 6 lyric slots (the "・" also takes 1).
- The **note length** is the length of that step plus the following ties. A longer note (stretched with ties) gives each character more time. **Two characters in one step (a 16th note)** at tempo 130 is about 58 ms per character, which is very fast (vowel-only characters such as "あ・い" and "う・え" sound natural; if you put a consonant character second the consonant tends to get squashed, so put it in a longer note).
- What can be joined is **kana (including contracted sounds like "きゃ") and "ん"**, with **at most 3 characters per note**. "ー", "っ" and "、" cannot be joined.
- How to enter it (on the unit): enter a character → choose **"・"** on the bottom row of the chart ("ー 、 っ ・") and press `A` → enter the next character. When the "・" position is not allowed (at the start, repeated "・", after "ー", or a 4th character), the screen shows `AFTER A KANA` / `ALREADY JOINED` / `MAX 3 PER NOTE` and nothing is entered.
- If you delete the character right after a joint mark with `B`, **the joint mark is deleted with it**. To delete only the "・", press `B` right after the "・".
- While singing, all the joined characters are highlighted together.
- The browser tool's lyrics field uses the same notation (`あ・いゆえに`). "‿", "＋" and "+" are also read as "・". A "・" in a position that cannot be joined is ignored, and the number is shown in the send log.
- When the singing style is LA / AH / HUM, "・" is ignored and every note is sung one syllable at a time (the lyrics stay as they are).
- A song that does not use "・" sings exactly as before.

---

## 12. SONG page (loading, saving and previewing songs)

Choose from the list with **U / D**, load with **A**, save with **X**. You can **preview with START**, so you can listen to a song before loading it.

| Item | Content |
|---|---|
| 16 demo songs | NEON DRIVE / LOFI RAIN / FUNK-A-LOT / ROCK STAR / BOSSA SUN / CHIP QUEST / HOUSE PARTY / ISLAND DUB / SAKURA / SILK ROAD / RAGA SUNRISE / SAMBA BRASIL / AFRO KALIMBA / BAROQUE CAFE / CELTIC JIG / GAMELAN |
| **NEW (EMPTY)** | **A truly empty song.** All drum, bass, chord and lead patterns are empty, all chords are C, no style, 4 bars, tempo 120 (voices and FX at basic values). Create it with `A`. **Nothing sounds until you choose a style (SOUND page) or enter patterns** |
| **USER SLOT 1–6** | Where your songs are saved (kept when you power off) |

| Operation | Effect |
|---|---|
| `START` | **Preview** the selected song (press again to stop) |
| `U` / `D` | Choose a song. **If you move during a preview, it switches to that song** |
| `A` | **Load** the selected song (the song you are editing is overwritten; if previewing, the preview is stopped first) |
| `X` (while a USER SLOT is selected) | **Save** the current **song being edited** into that slot ("SAVED!"; if previewing, the preview is stopped first and the **song being edited** is saved) |
| `B` | Stop the preview |
| `L` / `R` | Choose the **play mode** (12.3) |
| `ZL` / `ZR` | **Number of repeats** of a song (x1 / x2 / x4; 12.3) |

- What is saved: the whole song (patterns, chord progression, voices, FX, singing voice settings and lyrics, sample assignments).
- What is not saved (= returns to its initial value when you power on again): ARP settings, the REC target, the pad type, the UNDO history, and **the play mode and the number of repeats**.
- Loading an empty slot shows "EMPTY SLOT".
- After loading or NEW SONG, the UNDO history is empty.

### 12.1 Right screen: what is inside the selected song

Before loading, the right screen shows what the song contains (without touching the song you are editing).

| Line | Content |
|---|---|
| 1 | **Number of bars, tempo, key** (for example `8BAR 120BPM KEY C`) |
| 2 | **Style name** (for songs made from the style library) / **genre** (demo songs) / `NO STYLE` |
| 3 | **`LY:` and the start of the lyrics** (first 9 slots) if there are lyrics; otherwise **the first 4 chords of the progression** (for example `C Am F G`) |

- An empty slot shows `EMPTY SLOT` / `NOTHING SAVED YET`. NEW (EMPTY) shows `EMPTY: NO STYLE`.
- **About style names**: a song records the number of the style chosen in the style library. Songs made from a demo song or NEW (EMPTY) have "no style" (`NO STYLE`). **Songs saved up to v26 that were made from a demo song or NEW may be shown as the first style (`ROCK 8BEAT`)** (this is not their real style).

### 12.2 Preview (START)

- **START** plays the selected song. The mechanism is: the song you are editing is **temporarily set aside**, the selected song plays, and when you stop it is **restored bit for bit**. **Unsaved edits and the UNDO history stay as they were.**
- During a preview, mute / solo / REC are temporarily released and restored when you stop. The overall volume (MSTR) stays at its current value.
- A preview **stops automatically and returns to the song you are editing** when: `START` / `B`, when you move to another page (`L1` / `R1`), when you load with `A`, when you save with `X`, or **when the browser tool touches the unit** (the song being edited, not the previewed one, is what gets sent).
- NEW (EMPTY) (which makes no sound) shows `NOTHING TO HEAR`, and an empty slot shows `EMPTY SLOT`; neither is previewed.

### 12.3 Playlist (L/R = play mode, ZL/ZR = repeats)

As a continuation of preview, you can play songs **automatically one after another**. You can listen to **all or some of the songs, including the demo songs, in order or at random**.

| Mode (`L`/`R`) | Songs played |
|---|---|
| ONE LOOP (initial setting) | Repeats only the selected song |
| ALL SEQ / ALL SHUF | The 16 demo songs + the saved USER SLOTs (empty ones skipped), **in order** / **at random** |
| DEMO SEQ / DEMO SHUF | Only the 16 demo songs |
| USER SEQ / USER SHUF | Only the saved USER SLOTs |

- **Number of repeats** (`ZL`/`ZR`): how many times a song plays through (start to end counts as one) before moving on. x1 / x2 / x4.
- **The next song is joined seamlessly at the end of the song (the loop point).** Tempo, voices, FX and lyrics switch per song. The next song is prepared in advance, so it does not stop at the join.
- **SEQ**: in number order (starting from the selected song and returning to the first after the last). If the selected song is not in the range, it starts from the first song of the range.
- **SHUF**: plays each song of the range **once** per round in random order. **The selected song comes first.** The first song of the next round is never the same as the last song of the previous round.
- While playing, **the selection in the left list follows the song that is playing**, and the bottom line of the right screen shows the state, like `>USER SEQ x2`. Choosing another song with `U`/`D` restarts playback from that song. Changing `L`/`R` or `ZL`/`ZR` while playing takes effect from the next time.
- By lining up your 6 saved songs with `USER SEQ`, you can listen to **a long song of nearly 100 bars as if it were one song** (one song is at most 16 bars; it does not switch songs bar by bar, but joins at the end of each song).
- The playlist works **only while the SONG page is open** (moving to another page stops it and returns to the song you are editing).

---

## 13. Browser tool (`tools/groovebox_tool.html`)

A helper tool opened in Chrome and similar browsers on a PC or Android. You connect it to the unit with a USB cable. **Everything can be done on the unit alone without it.**

> **The tool's interface is in Japanese.** In this manual the Japanese labels of the controls are written in 「」 with their English meaning in parentheses.

### 13.1 Connecting

- Press **接続** (Connect; Web Serial) or **接続 (WebUSB)** (for Android and similar) in the top bar. If it does not connect, look at the "接続のヒント" (connection hints) in the **ログ** (Log) tab.
- When connected it shows "接続OK: GBX 6" (Connected OK: GBX 6) (with older firmware it is GBX 5 or below; the control panel of the Perform tab needs GBX 6 or later).
- **The screen is tabbed** (you switch within the same page; the connection to the unit is single, so it is not split into separate pages).

| Tab | Content |
|---|---|
| **演奏** (Perform) | Play with the on-screen keyboard and pads (13.5). This is the tab at startup. It fills the screen |
| **曲** (Song) | Save / load songs, export to a MIDI file, backup / restore |
| **歌詞・歌** (Lyrics / Singing) | The lyrics field (load from / send to the unit), singing WAV → song data (13.4) |
| **書き出し** (Export) | WAV export |
| **ログ** (Log) | Activity log, connection hints, environment diagnostics |

The result of an operation (such as an error) is shown at the bottom of the screen for a few seconds on any tab, and also remains in the Log tab.

### 13.2 What it can do

| Button / item | Effect |
|---|---|
| **曲を保存 (.gbsong)** (Save song) | Save the song currently playing on the unit as a file on the PC |
| **曲を機器へ読み込み…** (Load song to unit…) | Send a `.gbsong` to the unit (the unit's song being edited is replaced). The bundled `tools/tutorial/alien_techno.gbsong` can also be read this way |
| **バックアップを保存 (.gbx)** / **バックアップから復元…** (Save backup / Restore from backup…) | Save / restore the unit's whole storage area (6 USER SLOT songs, lyrics, and so on) |
| **WAV に書き出し (.wav)** (Export to WAV) | Render the song to an audio file (1–8 repeats, 0.5–4 s tail, maximize volume). While exporting, the unit does not accept performance input. **中止** (Cancel) stops it. **A song that uses pan or WIDE becomes a stereo (2-channel) WAV** (songs that do not use them remain mono as before) |
| **歌のWAV → 曲データ** (Singing WAV → song data) | Extract a melody from a WAV of a person singing and create a singing-voice song (.gbsong) (13.4) |
| **MIDI ファイルに書き出し (.mid)** (Export to MIDI file) | Export the song as a standard MIDI file (transpose ±2 octaves; the lyrics also become MIDI lyric events; **for tracks whose pan is not center, the pan (CC10) is written at the start of the song**; PAD has no MIDI track and is not included) |
| **MIDI 入力を開始** (Start MIDI input) | Play a MIDI keyboard through the unit / record it with REC (inside **設定** (Settings) of the Perform tab) |
| **演奏** (Perform) tab | Play the unit with the on-screen keyboard and pads. **The number of keys, rows and the pad position are chosen automatically to fit the screen** (13.5) |
| **Lyrics field** (load from the unit / send to the unit) | Send lyrics written in hiragana to the unit / import them from the unit. If you tick 「送ったら歌声を ON にする」 (turn the singing voice ON after sending), VOICE becomes ON at the moment of sending |

### 13.4 Singing WAV → song data (experimental)

From a WAV of a person singing, this creates a song (.gbsong) in which **the melody and rhythm are extracted into LEAD notes and sung by the singing voice (vocoder-style)**. The conversion is done inside the browser on your PC, and the audio is not sent anywhere. **Operation of the unit does not change** (this is an optional convenience).

**Suitable audio**: **a single voice** with no accompaniment (a cappella), sung clearly in a quiet room. Besides WAV, formats the browser can read (mp3, m4a and so on) also work.

**How to make one**

1. In the browser tool, open the **「歌のWAV → 曲データ」** box (you can convert without connecting to the unit).
2. (Recommended) First decide the **tempo** (テンポ), press **「クリック音を作る」** (Make a click track), and sing while playing the generated WAV and record yourself. The rhythm will line up.
3. Choose the WAV you recorded.
4. Enter the **tempo**. If you do not know it, press **「推定」** (Estimate) (it is only a guide; enter it again if it is wrong).
5. Paste the **lyrics** in hiragana (one syllable per note; "は" is written "わ" if it is read "wa", and so on — the same rules as the lyrics editor). If you leave it empty it sings "ra".
6. Press **「変換」** (Convert). The result box shows the number of notes, tempo, number of bars, rhythm deviation and the notes of each bar (a table such as `C4 . ~`).
7. Save with **「曲を保存 (.gbsong)」** (Save song), or, if connected to the unit, load it into the unit with **「機器へ送る」** (Send to the unit) (the unit's song being edited is replaced).

**Tips for writing lyrics**

- **Put a space or a line break at each breath (phrase break).** Example: `われわれわ うちゅうじんだ ちきゅうじんわ みんなどれいだ` (any lyrics will do). Because lyrics are assigned phrase by phrase to the breaths (long silences) in the recording, **a mistake at one break does not propagate to the lyrics after it.**
- **"ー" (lengthen) and "っ" (geminate) are not counted as notes.** In singing they only extend the previous sound or stop, and do not become separate notes. The lyrics therefore have fewer notes (the result shows "ー・っ n"). A sound followed by "ー" is also used as a hint that it should be long. If the singer sang "ー" and "っ" as separate notes too, tick 「「ー」「っ」も音符として数える」 (count "ー" and "っ" as notes too).

**How the conversion works and its limits**

| Item | Content |
|---|---|
| Pitch | Rounded to semitones. It automatically fits another voice range (range = auto; a low voice becomes MAN and a high voice POP GIRL; you can change it by hand) |
| Rhythm | Fitted to 16th notes. If the singing tempo differs from the tempo you entered, the deviation grows toward the end. A short sound cannot be made shorter than one step |
| Note boundaries | Decided from pitch changes, breaths, dips in volume and changes in timbre. **When you enter lyrics, it splits the notes to match exactly that number of syllables** (more accurate than without lyrics). When the same pitch and the same vowel continue, it may not split |
| Lyrics matching | **If one boundary is missed, the lyrics after it shift by one syllable.** Check the result's "lyrics n syllables were assigned to the notes" and the lyrics on the unit's VOICE page; if they are shifted, either sing again with clearer separations or fix it on the EDIT page |
| Length | **Up to 8 distinct bars** (because LEAD patterns are the 8 patterns A–H). A repeat of the same bar is not counted. As a guide, about 20 s at 100 BPM and about 24 s at 80 BPM. Anything over is cut off and you are told |
| Accompaniment | None is added. You can add it with **STYLE** on the unit's SOUND page (**applying a STYLE changes the tempo**, so correct the tempo; the LEAD melody does not change) |
| Voice character | The singing manner, breathiness and timbre cannot be reproduced. It sings with the voice of the singing-voice engine |

**Recording tips**

- **Singing along to the click track** makes the rhythm match. When the result's "average rhythm deviation" is **close to 25%**, the recording hardly rides the beat (that is the same value as random positions). The tempo cannot be estimated either, and the fit to 16th notes is only a guide.
- Use a recording that has **not had its low frequencies cut**. If everything below 700 Hz has been cut for the small speakers of a phone, the voice's fundamental pitch is missing from the recording (it is estimated from the spacing of the harmonics, so long notes can be picked up but fast syllables are difficult).
- Fast words and quiet syllables may not get a definite pitch (the result shows "guess").
- Places where short syllables line up just before a long held note are where the note count tends to shift. **Split the phrase into short pieces** (record each breath separately or divide by the import range (seconds)) and convert.

**When it does not work**

- "No singing voice was found" → there is accompaniment, the sound is too quiet, or there is too much noise. Use a voice without accompaniment and with little noise.
- The number of notes differs from the number of lyric syllables → review the lyrics at easier break points / separate the sounds clearly in the recording / convert only a part with the import range (seconds).
- The rhythm does not match → enter the tempo again (the estimate is a guide) / shift everything later with 「最初の音の位置」 (position of the first note) (in step units).
- Quiet sounds, or sounds about as loud as the noise, may not be detected.

> This feature is checked with automated tests using audio sung by the actual singing-voice engine (almost all pitches and more than 90 % of the rhythm return to the original song). **Accuracy with a human voice depends on the recording.** If you have a recording that did not work, it is material for tuning.

### 13.3 Lyrics field tips

- You can write plain hiragana. For the particle "は", write the reading you want sung (**わ**).
- After sending, check on the unit's VOICE page that the number of lyric syllables (`n/136`) is what you expected.

### 13.5 Perform tab (playing with the on-screen keyboard and pads)

With **GROOVE BOX open on the unit**, touch the screen (or use the mouse and keyboard on a PC) to play. The sound comes out of the unit. If the unit is in REC, your performance is recorded into the song as it is.

**Automatic layout that fills the screen**

- The Perform tab arranges the keyboard and pads to fill the browser's display area. **No zooming or scrolling is needed.** It rearranges when you rotate the screen or resize the window.
- **Keyboard**: in the default "auto" it chooses the number of keys so that a white key is about 44 px wide or more. The keyboard is **in units of octaves starting from C**. If there is vertical room, it **stacks several rows** to widen the range (**the row above continues the row below**; in auto, up to 7 octaves in total). **If you want to decide the key width yourself, specify "octaves per row" in the settings.**
- **Pads** (the 8 drum lanes): on a landscape screen they go in the **left column** (2×4), on a portrait screen in the **top band** (4×2). When the screen is narrow, the pads are dropped in favour of the keyboard.
- Rough guide (the screen size is the performance area, after subtracting tabs and buttons):

| Screen | Pads | Keyboard |
|---|---|---|
| Phone, portrait (about 360×540) | top | 3 rows × 7 keys (3 octaves) |
| Phone, landscape (about 780×290) | left | 2 rows × 14 keys (4 octaves) |
| Tablet, portrait (about 800×900) | top | 3 rows × 14 keys (6 octaves) |
| Tablet, landscape (about 1280×640) | left | 2 rows × 21 keys (6 octaves) |
| PC (about 1440×700) | left | 2 rows × 21 keys (6 octaves) |

**How to play**

- **The height at which you press a key / pad** becomes the velocity (top = soft, bottom = hard). In **設定** (Settings) you can also make it 「固定」 (fixed, velocity 100). Several fingers can play at once. Black keys are tested before white keys.
- **Range**: the **◀ ▶** in the top bar move it by one octave. Dragging along the **thin range bar** (the current window within the whole range) moves to that position (in octaves).
- **全OFF** (All OFF): stops every sound that is stuck on. Notes you are holding are also stopped automatically when you switch tabs or the page is hidden.
- **全画面** (Full screen): hides the top bar to maximize the performance area (press again / 「全画面を終わる」 (end full screen) to return). While the Perform tab is open it keeps **the screen from turning off** (only in browsers that support it).

**設定** (Settings) (a button; the contents are remembered automatically; 「初期設定に戻す」 (reset to defaults) restores them)

| Item | Content |
|---|---|
| **1段のオクターブ数** (Octaves per row) | auto / 1 / 2 / 3 / 4 / 5 / 6 / 7 / 8. **Decide directly how many octaves go in one row** (with one row = 7×n white keys; fewer octaves make keys wider, more make them narrower). **With only one row, one extra C is added at the right end** (for example 2 octaves = 15 white keys). With several rows, each row is exactly in octave units. A setting that would make white keys narrower than about 28 px is reduced to the number that fits, and the guide above shows "adjusted to fit the screen". If rows × octaves exceeds 9 (C0–C8), the number of rows is reduced |
| 段数 (Rows) | auto / 1 / 2 / 3. Auto is the number of rows that gives the widest range while keeping the key height at 120 px or more. A setting that makes keys too short is reduced and shows "adjusted" |
| パッドの位置 (Pad position) | auto / left / right / top / bottom / none |
| ライブFX (Live FX) | auto (mouse = toggle / touch = while held) / while held / toggle. Linked with the "FX:…" button of the panel |
| 操作パネル (Control panel) | auto / right / bottom / none. It appears **only when connected to a GBX 6 unit** (see "Control panel" below) |
| パッドの動き (Pad behaviour) | **same as the unit** (standard; GBX 6 only) / fixed drums. With "same as the unit", the pads sound like the unit's physical pads (following pad type, scale, ARP and REC) |
| 指をすべらせる (Slide fingers) | If set to **on**, moving a pressed finger to the next key re-triggers the sound (glissando). Pads are not included |
| 強弱 (Dynamics) | pressed position / fixed |
| PC のキーボード (PC keyboard) | use / do not use |
| MIDI コントローラー (MIDI controller) | "Start MIDI input" in 13.2 |

**Playing with the PC keyboard** (judged by physical key position, so it is the same on any layout)

- **Bottom row**: `Z S X D C V G B H N J M ,` go up by semitones starting from **the C at the left end of the bottom row on the screen** (`S D G H J` are the black keys). It continues with `L . ; /`.
- **Top row**: `Q 2 W 3 E R 5 T 6 Y 7 U I` are **one octave above** that (`2 3 5 6 7` are the black keys). It continues with `9 O 0 P`.
- **← →** move the range by one octave. The velocity is fixed (100).
- It does not sound while typing text such as in the lyrics field, in combination with Ctrl / Alt / Cmd, or on tabs other than Perform.

**If you want a width close to a real piano**: a real piano's white key is about 23.5 mm wide. On your screen, set **pads to top / bottom or "none", rows to 3, and octaves per row to 2** (14 white keys per row); with a 14-inch (1960×1200) tablet held landscape, one key becomes about 21 mm. Use 1 for wider keys, or 3 for narrower keys (a wider range).

**Control panel (when connected to a GBX 6 unit)**

The Perform tab shows a panel that gathers the operations of the unit's PLAY page. It calls **the same processing as the unit's buttons**, so the result is the same as operating the unit. Changes made on the unit are reflected in the panel in about 0.25 s (the top line of the panel shows the unit's page, bar and key). When GROOVE BOX is not open on the unit, or during export, the panel is dimmed and cannot be operated.

| Section | Content |
|---|---|
| ▶ Play / ● REC / ARP | Play / stop (when it shows "stop", pressing it stops). REC is the same as holding SELECT on the unit (if stopped, it starts with a one-bar count-in) |
| REC target | BASS / CHRD / LEAD (same as `ZR+SELECT` on the unit) |
| Pads | **Two types: DRUMS / SAMPLES** (the unit's pad types 0 and 3). When the unit's SELECT has chosen KEYS, SPLIT or SMP KEYS, neither button lights, and a small note such as "unit: KEYS" appears beside them |
| Keyboard | **KEYS / SMP KEYS.** Chooses the sound played by the on-screen keyboard and a MIDI keyboard. KEYS = the PKEY voice of SOUND; SMP KEYS = the sample chosen in the SAMPLE slot, pitched according to the key (C4 is the original pitch). This is separate from the pad type and is not saved on the unit (it returns to KEYS when the unit is powered on again) |
| Pad scale / OCT | Choose the pad scale from the list of 19 (separate from the song's scale). OCT−/＋ is the unit's octave (−1 to +1) |
| Song | Items of the right screen of the unit's MIX page. **Swing** (0–3), **key** (−/＋ in semitones; the notes and chords of the whole song move; the same as the unit's KEY and can be undone), **song scale** (19; the song's scale, separate from the pad scale), **click** (ON/OFF), **loop A / B** (first / last bar; with −/＋; if you put A after B or B before A it is corrected by the same rule as on the unit; with A = 1 and B = the last bar there is no loop). TEMPO and output volume are in "Tempo / volume" below, and the PAD scale is above. **The number of bars (BARS) and applying a STYLE cannot be done from the tool** (do them on the unit) |
| Mute / solo | DRUM / BASS / CHRD / LEAD. A lit button is the active state |
| Live FX | DLY / FLT / REV / DST / CRS / DUB / -DR / -BS (the same effect as `ZL+pad` on the unit). **With "FX: auto", the mouse toggles on/off by clicking, and touch / pen act only while pressed.** The small "FX:…" button fixes the mode in the order auto → while held → toggle (linked with "Live FX" in the settings), and 「FX切」 (FX off) stops everything |
| Mixer | For each of DRUM / BASS / CHRD / LEAD / PAD, sliders for volume (0–8) and pan (L2 L1 C R1 R2) (same as the unit's MIX page) |
| Effects | Knobs for DIST / CRSH / FILT / DLY / D.TM (delay length 1/16 1/8 1/8. 1/4) / REV (same ranges as the unit's FX page), and WIDE (OFF / DLY / DLY+REV) |
| Tempo / volume | BPM −10 / −1 / +1 / +10 (50–200). VOL −/＋ is the unit's output volume (0–16; the unit also shows VOL) |
| Voices | Choose a slot (DRUM / BASS / CHRD / LEAD / PKIT / PKEY / SAMPLE) and then a voice from a category tab. **When you choose, the unit automatically plays a short audition** (the same sound as choosing on the unit's SOUND page). The lit one is the voice currently chosen on the unit. The slot buttons and the list colours follow the colour of that track. Below the section is **CHRD play mode** (MONO / CHORD / ARP; the same as A on the unit's SOUND page; BASS and LEAD have no play mode, so this row is only for CHRD). **The three levels look different**: slot = a larger button, category = underlined tabs above the divider, voice = inside a slightly darker frame (with a vertical line in the track colour at the left end) |

- **Pads** behave **the same as the unit** by default. Pressing a pad plays the same sound as pressing the unit's physical pad (following the pad type, scale, octave and ARP, and recorded if REC is on). The pad labels become the unit's pad names (lane names for DRUMS, note names for KEYS, sample names for SAMPLES) and are rewritten when you change the pad type or the scale. **If you set "Pad behaviour" in the settings to "fixed drums", they are the fixed 8 drum lanes as before.**
- **Rows that fit on one line**: mute, solo, REC target, tempo, volume, OCT, WIDE and each mixer track do not wrap even when the panel width changes (the text size varies between 12 and 14 px with the width; the width of the right panel is 280–340 px).
- **Placement**: on a landscape screen (width 900 px or more, and width at least 1.25 times the height) the panel is **permanently on the right** (stacked in one column). Otherwise (phones and so on) it is a drawer opened and closed with the **「操作」 (Controls) button** in the top bar (the keyboard layout does not change). You can also choose right / bottom / none with "Control panel" in the settings (if it does not fit it becomes a drawer). **In "bottom", the sections for Perform / Song / Mix / Mixer / Effects / Voices are arranged side by side, and the panel height follows the content** (up to 45 % of the screen; beyond that it scrolls inside the panel).
- **Colours**: a lit (ON) button is filled solid with bold text in the colour of its track. The colour families are: DRUM = orange, BASS = blue, CHRD = green, LEAD = pink, the keyboard-related pad items (PKIT, PKEY, KEYS, ARP, OCT) = cyan, SAMPLE (including the SAMPLES pad type and SMP KEYS of the keyboard) = yellow, live FX and effects = purple, REC = red, play / tempo / volume = grey. **Buttons related to a track use that track's colour**: the DRUMS pad type = orange, live FX -DR (drop the drums) = orange, -BS (drop the bass) = blue, and likewise mute, solo, REC target, mixer, and the voice slots and lists (in an earlier build there was a bug where buttons stayed grey; it is fixed).
- **Automatic release**: pads and live FX are held by the unit only while you press them. If the connection is cut for 1.5 s or more (the browser was closed, the cable was pulled out and so on), when you leave GROOVE BOX on the unit, or when an export starts, the unit releases them automatically. They are also released when you move from the Perform tab to another tab.
- **Samples**: the number and names of the samples are **read automatically from the connected unit** (you do not need to change the tool even if you regenerate `samples.h`). Up to 8 sounds show just a list; **with 9 or more sounds (for example 32), tabs for banks of 8 (1-8 / 9-16 / 17-24 / 25-32) appear.** When connected to old firmware (a unit that does not answer with sample names), the names built into the tool (the standard 8 sounds) are used. Pressing a tab makes that bank the unit's sample pads (the S1–S8 arrangement), and pressing a sample makes it the key of SMP KEYS and plays it.
- **Choosing voices**: DRUM and PKIT are chosen from kit categories (ELECTRONIC / ACOUSTIC / RETRO / WORLD); BASS, CHRD, LEAD and PKEY from voice categories (BASS / KEYS / PAD / SYNTH / PLUCK / WIND/BOW). Pressing a slot button opens the category of the voice currently chosen in that slot. SAMPLE is chosen from the 8 samples (pressing one plays it). The chosen voice is **saved in the song data** (the same as choosing on the unit's SOUND page).
- While a WAV export or song read/write is in progress, the panel and pads do not accept input.

**What it cannot do / notes**

- **iPhone / iPad cannot be used** (their browsers do not support Web Serial / WebUSB). Use Android (Chrome) or a PC.
- The control panel can do: **play, REC, pad type (DRUMS/SAMPLES), keyboard voice (KEYS/SMP KEYS), pad scale, octave, ARP, mute/solo, live FX, tempo, volume, song settings (swing, key, song scale, click, loop), and the CHRD play mode.** **Editing patterns, changing the number of bars (BARS) and applying a STYLE cannot be done from the tool** (do them on the unit; pattern editing is planned for the future). For the sound of the keyboard, choose KEYS (the PKEY voice of PLAY) or SMP KEYS in the panel's "Keyboard". When the unit is **GBX 5 or older**, the control panel does not appear, and the pads are the fixed 8 drum lanes (KICK SNARE HAT OPEN TOM CLAP PERC CRASH).
- While the unit does not have GROOVE BOX open, or during writing or export, the keyboard does not respond (the screen is dimmed).
- The response is over USB, so it is normally fast enough that you will not notice. If it feels slow, close other tabs and other apps.

---

## 14. Appendix

### 14.1 Button quick reference

**Common to all pages**: `L1`/`R1` = change page, `START` = play/stop (ARR = from the cursor bar, SONG = preview), `MINUS`/`PLUS` = tempo, `ZL`+`MINUS`/`PLUS` = output volume, `ZR`+`MINUS`/`PLUS` = volume of that page's track (3.3). **ZL/ZR alone act on release** (3.2). On the title screen `ZL` = volume down / `ZR` = volume up.

| Page | U / D | L / R | A | B | X | Y | ZL | ZR | SELECT |
|---|---|---|---|---|---|---|---|---|---|
| PLAY | (pad) | (pad) | (pad) | (pad) | (pad) | (pad) | +pad = FX | alone = octave / +pad = mute / solo | short = pad type / hold = REC |
| EDIT | lane / pitch | move step | place (cycle) | clear | tie (drums: audition) | tap = tools / +L/R = range | previous pattern | next pattern | short = switch track / hold = preview |
| ARR | row / (during ZL) transpose | bar / (during ZL) transpose | next (chord: type +) | previous (chord: type −) | next (chord: root +) | previous (chord: root −) | tap = audition / hold = transpose | copy previous bar | short = go to EDIT (CD row: progression library) / hold = preview |
| SOUND | row | value (STYLE row = type) | switch mode / apply STYLE | — | — | — | (STYLE row) previous genre | (STYLE row) next genre | — |
| MIX | row | value (**hold Y = pan**) | mute | — | solo | **hold + L/R = pan** (track rows) | — | — | — |
| FX | row (7 rows; the last is WIDE) | value | — | — | — | — | — | — | — |
| SONG | choose song | — | load | — | save | — | — | — | — |
| SMPL | row | sample | audition | clear | clear | — | −8 | +8 | — |
| ARP | row | value | value+ | ARP OFF | — | — | — | — | — |
| VOICE | row | value (LYRICS row = singing style) | editor on LYRICS | — | — | — | — | — | — |

### 14.2 Drum kits (20)

**ELECTRONIC**: 808 / 909 / 707 / TRAP / ELECTRO / BREAKS
**ACOUSTIC**: ACOUSTIC / ROCK / BRUSH / ORCHESTRA (timpani, orchestral snare, triangle, cymbals)
**RETRO**: LO-FI / 8-BIT / LINN (80s drum machine style) / GATED (big snare in the style of gated reverb)
**WORLD**: LATIN / TAIKO / TABLA / AFRO / SAMBA / CAJON

### 14.3 Voices (63)

On the SOUND page they are arranged in the following category order (`L/R` one at a time, `ZL/ZR` by category).

**BASS** (10): SUB BASS / SYNTH BASS / ACID BASS / FUNK BASS / ACOUS BASS / SLAP BASS / REESE BASS / WOBBLE / PULSE BASS / FRETLESS
**KEYS** (9): PIANO / E.PIANO / ORGAN / HARPSICHRD / CELESTA / CLAV / VIBES / CHURCH ORG / HONKY PNO
**PAD** (6): STRINGS / WARM PAD / SYNTH STR / CHOIR / GLASS PAD / SAW PAD
**SYNTH** (7): SAW LEAD / CHIP LEAD / NES TRI / SQUARE LD / MONO LEAD / SUPERSAW / WHISTLE
**PLUCK** (17, plucked and struck): PLUCK / MUSIC BOX / GUITAR / SITAR / KOTO / SHAMISEN / OUD / STEEL DRUM / KALIMBA / GAMELAN / HARP / GLOCKEN / TUBE BELL / NYLON GTR / BANJO / MUTED GTR / PIZZICATO
**WIND/BOW** (14, winds and bowed strings): FLUTE / BRASS / ERHU / ACCORDION / BAGPIPE / VIOLIN / CELLO / CLARINET / OBOE / FR.HORN / TRUMPET / SAX / BANDONEON / SHAKUHACHI

(Any voice can be used on any track. They are two-oscillator synthesis, so winds, strings and bells are "plausible approximations". The volume of the new voices has been matched to the median of the existing voices.)

### 14.4 STYLE (108 / 35 genres)

One STYLE is "one type within a genre" (on the SOUND page choose the type with `L/R` and the genre with `ZL/ZR`; **every genre has 2–4 types**. The table is in order of addition; on screen the order within a genre starts from its first style). Each STYLE has 7 sections (INTRO / MAIN / VAR / FILL1 / FILL2 / BREAK / END) (6.3).

| STYLE | Genre | Tempo |
|---|---|---|
| ROCK 8BEAT | ROCK/PUNK | 128 |
| ROCK 16BEAT | ROCK/PUNK | 120 |
| ROCK HARD | ROCK/PUNK | 150 |
| POP 16BEAT | POP | 112 |
| DISCO | DISCO/FUNK | 120 |
| FUNK | FUNK/SOUL | 100 |
| **HOUSE** | HOUSE/EDM | 124 |
| HIPHOP | HIPHOP/TRAP | 90 |
| LOFI CHILL | LOFI/CHILL | 78 |
| REGGAE | REGGAE/DUB | 76 |
| BOSSA NOVA | LATIN/BOSSA | 124 |
| SAMBA | BRAZIL | 104 |
| BLUES SHUFFLE | BLUES/JAZZ | 100 |
| BALLAD | POPS/BALLAD | 72 |
| MATSURI | JAPAN/TAIKO | 120 |
| AFROBEAT | AFRICA/AFROBEAT | 112 |
| TECHNO 4ON | TECHNO | 130 |
| TECHNO ACID | TECHNO | 136 |
| TECHNO MINIMAL | TECHNO | 126 |
| DNB LIQUID | DRUM&BASS | 172 |
| DNB JUMP UP | DRUM&BASS | 174 |
| JAZZ SWING | JAZZ SWING | 140 |
| JAZZ BRUSH | JAZZ SWING | 84 |
| CITY POP 16BEAT | CITY POP | 108 |
| CITY POP MELLOW | CITY POP | 92 |
| CITY POP DISCO | CITY POP | 118 |
| METAL THRASH | METAL | 190 |
| METAL DOUBLE | METAL | 165 |
| METAL DOOM | METAL | 66 |
| SALSA SON | SALSA/LATIN | 104 |
| SALSA MAMBO | SALSA/LATIN | 116 |
| TRANCE UPLIFT | TRANCE | 138 |
| TRANCE PSY | TRANCE | 145 |
| TRANCE PROG | TRANCE | 130 |
| SYNTHWAVE DRIVE | SYNTHWAVE | 100 |
| SYNTHWAVE CHILL | SYNTHWAVE | 84 |
| SYNTHWAVE ARP | SYNTHWAVE | 118 |
| REGGAETON | REGGAETON | 94 |
| REGGAETON PERREO | REGGAETON | 98 |
| J-ROCK 8BEAT | J-ROCK/ANISON | 160 |
| J-ROCK BALLAD | J-ROCK/ANISON | 76 |
| ANISON FAST | J-ROCK/ANISON | 178 |
| SKA 2TONE | SKA | 158 |
| SKA PUNK | SKA | 190 |
| SKA ROCKSTEADY | SKA | 76 |
| CHIP ARCADE | CHIPTUNE | 150 |
| CHIP BOSS | CHIPTUNE | 172 |
| CHIP TOWN | CHIPTUNE | 112 |
| FUTURE BASS | FUTURE BASS | 150 |
| FBASS KAWAII | FUTURE BASS | 160 |
| ENKA KOTO | ENKA/KAYO | 66 |
| ENKA SHAMISEN | ENKA/KAYO | 76 |
| KAYOKYOKU | ENKA/KAYO | 96 |
| COUNTRY 2STEP | COUNTRY | 120 |
| COUNTRY TRAIN | COUNTRY | 140 |
| COUNTRY BALLAD | COUNTRY | 74 |
| POP 8BEAT | POP | 118 |
| POP DANCE | POP | 126 |
| POP ACOUSTIC | POP | 100 |
| FUNK SLAP | FUNK/SOUL | 108 |
| FUNK SOUL | FUNK/SOUL | 88 |
| DEEP HOUSE | HOUSE/EDM | 120 |
| ELECTRO HOUSE | HOUSE/EDM | 128 |
| PIANO HOUSE | HOUSE/EDM | 126 |
| DISCO STRINGS | DISCO/FUNK | 116 |
| DISCO FUNK | DISCO/FUNK | 112 |
| TRAP | HIPHOP/TRAP | 140 |
| BOOM BAP | HIPHOP/TRAP | 92 |
| LOFI JAZZ | LOFI/CHILL | 84 |
| LOFI SLEEP | LOFI/CHILL | 66 |
| REGGAE STEPPERS | REGGAE/DUB | 138 |
| DUB | REGGAE/DUB | 70 |
| BOSSA JAZZ | LATIN/BOSSA | 132 |
| BOSSA GUITAR | LATIN/BOSSA | 116 |
| SAMBA ROCK | BRAZIL | 96 |
| BATUCADA | BRAZIL | 128 |
| BLUES SLOW | BLUES/JAZZ | 64 |
| BLUES ROCK | BLUES/JAZZ | 116 |
| BALLAD STRINGS | POPS/BALLAD | 70 |
| BALLAD POWER | POPS/BALLAD | 80 |
| MATSURI BON | JAPAN/TAIKO | 108 |
| MATSURI WADAIKO | JAPAN/TAIKO | 150 |
| AFRO HIGHLIFE | AFRICA/AFROBEAT | 120 |
| AMAPIANO | AFRICA/AFROBEAT | 112 |
| BACH | BAROQUE | 92 |
| VIVALDI | BAROQUE | 132 |
| HANDEL | BAROQUE | 84 |
| PACHELBEL | BAROQUE | 60 |
| MOZART | CLASSICAL | 120 |
| HAYDN | CLASSICAL | 126 |
| BEETHOVEN | CLASSICAL | 108 |
| SCHUBERT | CLASSICAL | 96 |
| CHOPIN | ROMANTIC | 66 |
| SCHUMANN | ROMANTIC | 100 |
| TCHAIKOVSKY | ROMANTIC | 84 |
| BRAHMS | ROMANTIC | 72 |
| DEBUSSY | MODERN | 70 |
| SATIE | MODERN | 60 |
| RAVEL | MODERN | 72 |
| JOPLIN | MODERN | 100 |
| J.WILLIAMS | FILM/GAME | 112 |
| HISAISHI | FILM/GAME | 84 |
| MORRICONE | FILM/GAME | 90 |
| ZIMMER | FILM/GAME | 120 |
| SAKAMOTO | FILM/GAME | 76 |
| PIAZZOLLA | TANGO/WORLD | 120 |
| VILLA-LOBOS | TANGO/WORLD | 96 |
| SHANKAR | TANGO/WORLD | 80 |

#### Composer styles (6 genres, 24 composers)

**BAROQUE** (BACH / VIVALDI / HANDEL / PACHELBEL), **CLASSICAL** (MOZART / HAYDN / BEETHOVEN / SCHUBERT), **ROMANTIC** (CHOPIN / SCHUMANN / TCHAIKOVSKY / BRAHMS), **MODERN** (DEBUSSY / SATIE / RAVEL / JOPLIN), **FILM/GAME** (J.WILLIAMS / HISAISHI / MORRICONE / ZIMMER / SAKAMOTO), **TANGO/WORLD** (PIAZZOLLA / VILLA-LOBOS / SHANKAR).

Each style captures the composer's "**manner**" (instrumentation, accompaniment patterns, rhythm, tempo and harmonic tendencies). **It does not reproduce the melodies of existing pieces.** Only 4/4 time is supported, so waltzes and triplets are approximations.

| Style | Manner | Progression / phrase shown first |
|---|---|---|
| BACH | Harpsichord 16th-note broken chords (prelude style), cello continuo, timpani | CIRCLE OF 5TH / INVENTION |
| VIVALDI | Strong string pulses (8ths and 16ths), driving 8th-note bass | MINOR CIRCLE / FIGURATION |
| HANDEL | Majestic brass, dotted rhythms, timpani | FANFARE / HORN CALL |
| PACHELBEL | Continuo moving in quarter notes, string broken chords (very slow) | CANON / CHORALE |
| MOZART | Piano broken chords (Alberti-bass style), pizzicato bass | CLASSIC 8 / ANTECEDENT |
| HAYDN | Staccato strings, light and humorous patterns | HALF CADENCE / CLASSIC TURN |
| BEETHOVEN | Strong 8th-note bass, accents on timpani and snare (minor) | MINOR PERIOD / SIGH 2 |
| SCHUBERT | Song-like piano broken chords, slight swing | ROMANTIC 1 / ANSWER |
| CHOPIN | Slow, wide left-hand broken chords (nocturne style) | CHROMATIC / NOCTURNE |
| SCHUMANN | Syncopated piano | SECONDARY DOM / RUBATO |
| TCHAIKOVSKY | Thick strings and big timpani, dramatic swells | MINOR ROMANTIC / ROMANTIC LEAP |
| BRAHMS | Hemiola (3+3+2) strings, warm bass | ROMANTIC 1 / SIXTHS DOWN |
| DEBUSSY | Harp broken chords, floating chords (impressionist) | ADD COLOR / IMPRESSION |
| SATIE | A low note on beat 1 and two soft chords (Gymnopédie style) | SATIE LIKE / SATIE LINE |
| RAVEL | Snare ostinato (Boléro style), clarinet chords | PLANING / FIFTHS SEQ |
| JOPLIN | Ragtime (oom-pah), honky-tonk piano, swing | RAGTIME / SYNCOPATED |
| J.WILLIAMS | Heroic horn fanfare, timpani | ADVENTURE / HORN CALL |
| HISAISHI | Minimal piano broken chords, quiet percussion | ROYAL ROAD / MINIMAL SHIFT |
| MORRICONE | Western-style guitar, hoof-beat percussion (minor) | MINOR TANGO / TRESILLO |
| ZIMMER | Drums and strings in an 8th-note ostinato, heavy sub bass (minor) | EPIC MINOR / OSTINATO 8 |
| SAKAMOTO | Piano and a quiet 808, chords with plenty of space | PLANING / PENTA FOLK |
| PIAZZOLLA | Bandoneon tango (kick 3-3-2), marcato | TANGO NUEVO / TANGO MARCATO |
| VILLA-LOBOS | Brazilian samba kit, nylon guitar | BOSSA DIM / BOSSA LINE |
| SHANKAR | Sitar broken chords and tabla, drone bass | MYSTERY / RAGA LINE |

**Progressions and phrases are chosen separately** (short SELECT on the chord row / PRESET on LEAD in EDIT). However, **for every style, the library starts from the progression or phrase that suits that style** (the items with a `*` at the start of the screen). When you reopen it for the same style it continues from your last choice; if you change to another style it starts from that style's recommendation.

### 14.5 Chord types

Major (no label) / m / 7 / m7 / M7 / sus4 / dim / 5

### 14.6 Specifications

| Item | Value |
|---|---|
| Bars | 1–16 (1 bar = 16 steps) |
| Tempo | 50–200 BPM |
| Patterns | DRUMS / BASS / CHORD: 4 each (A–D), LEAD: 8 (A–H) |
| Songs that can be saved | 6 USER SLOTs |
| Lyrics | Up to 136 syllables |
| Output | Stereo 32 kHz (if pan and WIDE are all center / OFF, left and right are identical = same as mono) |
| Pan | 5 steps (L2 L1 C R1 R2) × 5 tracks (DRUM BASS CHRD LEAD PAD; the singing voice follows LEAD). WIDE is OFF / DLY / DLY+REV |
| Output volume | 17 steps (0 = silence, −36 / −30 / −26 / −23 / −20 / −17.5 / −15 / −12.5 / −10 / −8 / **−6 (11, at power-on)** / −4.5 / −3 / −1.5 / 0 (15, the earlier default) / +2.5 dB (16, the earlier maximum)). Applied after FX. Does not affect WAV export |
| Track volume | 0–8 each (ZR+MINUS/PLUS or the MIX page) |
| UNDO | Up to 32 steps (about 15 KB of RAM) |
| Chord progression presets | 94 in 16 categories (14.8) |
| LEAD phrases | 105 in 16 categories (14.9; 1, 2 and 4 bars) |
| LEAD figures (chord-following) | 46 in 10 categories (14.10; 34 one-bar + 12 two-bar) |
| BASS figures | 36 in 13 categories (14.11; 1 bar) |

### 14.7 Troubleshooting

| Symptom | Cause and remedy |
|---|---|
| The song I made disappeared | A demo song is loaded each time you enter the GROOVE BOX. **Save** with `X` to a USER SLOT on the SONG page before leaving. |
| I placed a tie but the sound is not held | A tie works only **when there is a note right before it**. Place it on the step right after a note. |
| The lyrics stop partway / are left over | The number of lyric syllables differs from the number of LEAD notes. Match `n/136` on VOICE with the number of notes (ties and rests are not counted). |
| The same lyrics shift in the middle of a bar | The number of notes in the loop differs between patterns, so it no longer lines up with the lyric breaks. One set of lyrics uses **the notes of the whole loop in order from the start.** |
| Some settings do not come back with UNDO | Tempo, volume, voices, FX, singing voice settings and lyrics are not covered by UNDO (6.2). |
| UNDO shows "NOTHING TO UNDO" | Right after loading a song the history is empty. You can go back from edits made after loading. |
| The browser tool does not connect | Check the cable (it must carry data), that it is not open in another browser tab, and the "connection hints" in the tool. |
| Consonants of the singing voice (s, k, t rows and so on) cannot be heard / are muffled | Check that **FILT** on the FX page is not lowered (8 is fully open). Too much DLY / REV also buries consonants. |
| The sound distorts | Lower the track volumes (each MIX row, `ZR + MINUS/PLUS`), or return DIST / CRSH of FX to 0. Output volume 16 (+2.5 dB) may distort in loud songs (use 15 or below). |
| The on-screen keys are too small / too large / not the right number | In the browser tool's **Perform** tab open **Settings** and change **octaves per row** (this sets the key width; fewer octaves means wider keys), rows and pad position (13.5). |
| The sound is too loud / too quiet | Change the output volume with `ZL + MINUS / PLUS` (`ZL` / `ZR` on the title screen) (3.3). At power-on it is 11 (half the earlier default). |
| Nothing happens immediately when I press ZL / ZR | ZL / ZR alone act **on release**, not on press (3.2). |
| Crackling noise during playback / the tempo slows down | The unit cannot keep up. It happens most readily **when you turn the singing voice (VOICE ON) on, play all tracks, and set the CHRD play mode to CHORD / ARP** (more sounds at once). **Rebuild with "Optimize" set to `-O3` in the Arduino IDE** (the default `-Os` is slow). If it still happens: raise CPU Speed (200 MHz → 250 / 300 MHz; this exceeds the rating, at your own risk), set CHRD to MONO, turn VOICE OFF, or reduce the number of samples (a smaller flash use is more stable). |
| It sounds from only one earphone / speaker, or the sound is quiet | On the MIX page look at the DRUM to PAD rows; if `L2` `R2` and so on are shown, the pan is swung. **Hold Y and press L / R** on that row to return it to center. Setting WIDE on the FX page to OFF also returns the effect tails to identical left and right. |

### 14.8 Chord progression presets (94)

Roman numerals are degrees from the tonic (the song's key). Uppercase = major, lowercase = minor, `b` lowers the root by a semitone, and `7` / `M7` / `dim` / `sus4` / `5` are the chord types.

| Category | Name | Recommended scale | Chords |
|---|---|---|---|
| POP | 4 CHORDS | MAJOR | I V vi IV |
| POP | 50S | MAJOR | I vi IV V |
| POP | ROYAL ROAD | MAJOR | IVM7 V7 iii7 vi7 |
| POP | VI-IV-I-V | MAJOR | vi IV I V |
| POP | I-IV-V | MAJOR | I IV V I |
| POP | I-V-IV | MAJOR | I V IV IV |
| POP | FOLK POP | MAJOR | I IV I V |
| POP | SUNNY | MAJOR | IM7 IVM7 iii7 vi7 |
| POP | POP BALLAD 8 | MAJOR | I V vi iii IV I ii V |
| ROCK | POWER 3 | MAJOR | I5 IV5 V5 IV5 |
| ROCK | CLASSIC ROCK | MAJOR | I IV bVII IV |
| ROCK | ROCK BALLAD | MAJOR | I IV vi V |
| ROCK | PUNK | MAJOR | I5 V5 vi5 IV5 |
| ROCK | HARD ROCK | MINOR | i5 bVII5 bVI5 bVII5 |
| ROCK | GRUNGE | MINOR | i iv bVI bVII |
| J-POP/ANIME | ROYAL ROAD 2 | MAJOR | IV V iii vi |
| J-POP/ANIME | J-POP 6451 | MAJOR | vi IV V I |
| J-POP/ANIME | ANIME RISE | MAJOR | IV V vi V |
| J-POP/ANIME | CITY POP | MAJOR | IVM7 iii7 ii7 IM7 |
| DANCE | TRANCE LIFT | MINOR | i bIII bVII bVI |
| DANCE | HOUSE PIANO | MAJOR | IM7 iii7 IVM7 V |
| DANCE | DISCO LOOP | MAJOR | vi7 ii7 V7 IM7 |
| DANCE | SYNTHWAVE | MINOR | i bVI iv bVII |
| SOUL | MOTOWN | MAJOR | I vi ii V |
| SOUL | GOSPEL | MAJOR | I I7 IV iv |
| SOUL | NEO SOUL | MAJOR | ii7 iii7 IVM7 V7 |
| SOUL | FUNK VAMP | DORIAN | i7 IV7 i7 IV7 |
| SOUL | SOUL BALLAD | MAJOR | I iii vi IV |
| BLUES | 12 BAR BLUES | MAJOR | I7 I7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7 V7 |
| BLUES | QUICK CHANGE | MAJOR | I7 IV7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7 V7 |
| BLUES | MINOR BLUES | MINOR | i7 i7 i7 i7 iv7 iv7 i7 i7 bVI7 V7 i7 V7 |
| BLUES | 8 BAR BLUES | MAJOR | I7 V7 IV7 IV7 I7 V7 I7 V7 |
| BLUES | JAZZ BLUES | MAJOR | I7 IV7 I7 I7 IV7 |
| BLUES | BLUES TURN | MAJOR | I7 IV7 I7 V7 |
| BLUES | SLOW BLUES | MAJOR | I7 IV7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7 I7 |
| JAZZ | II-V-I | MAJOR | ii7 V7 IM7 IM7 |
| JAZZ | TURNAROUND | MAJOR | IM7 vi7 ii7 V7 |
| JAZZ | RHYTHM CHANGE | MAJOR | IM7 vi7 ii7 V7 iii7 VI7 ii7 V7 |
| JAZZ | MINOR II-V-I | MINOR | iidim V7 i7 i7 |
| JAZZ | TRITONE SUB | MAJOR | ii7 bII7 IM7 IM7 |
| JAZZ | MODAL DORIAN | DORIAN | i7 i7 i7 i7 bii7 bii7 i7 i7 |
| JAZZ | JAZZ CIRCLE | MAJOR | iii7 VI7 ii7 V7 IM7 IM7 |
| JAZZ | RAGTIME | MAJOR | I VI7 II7 V7 |
| LATIN | BOSSA II-V | MAJOR | ii7 V7 IM7 vi7 |
| LATIN | BOSSA DIM | MAJOR | IM7 bIIIdim ii7 V7 |
| LATIN | MINOR TANGO | MINOR | i iv V7 i |
| LATIN | TANGO TURN | MINOR | i bVI iidim V7 |
| LATIN | SALSA | MAJOR | I IV V IV |
| LATIN | REGGAETON | MINOR | i iv bVII bIII |
| MINOR | ANDALUSIAN | MINOR | i bVII bVI V |
| MINOR | EPIC MINOR | MINOR | i bVI bIII bVII |
| MINOR | AEOLIAN | MINOR | i bVII bVI bVII |
| MINOR | MINOR 50S | MINOR | i bVI iv V |
| MINOR | MINOR PLAGAL | MINOR | i iv i V |
| MINOR | MINOR DESCENT | MINOR | i bVII bVI iv |
| MINOR | MINOR CADENCE | HARM MIN | i iidim V7 i |
| BAROQUE | CANON | MAJOR | I V vi iii IV I IV V |
| BAROQUE | CIRCLE OF 5TH | MAJOR | I IV viidim iii vi ii V I |
| BAROQUE | ROMANESCA | MINOR | bIII bVII i V bIII bVII i V |
| BAROQUE | FOLIA | MINOR | i V i bVII bIII bVII i V |
| BAROQUE | MINOR CIRCLE | MINOR | i iv bVII bIII bVI iidim V7 i |
| BAROQUE | PRELUDE LIKE | MAJOR | I ii7 V7 I vi ii7 V7 I |
| CLASSICAL | CLASSIC CAD | MAJOR | I IV V7 I |
| CLASSICAL | AUTHENTIC | MAJOR | I V7 I I |
| CLASSICAL | HALF CADENCE | MAJOR | I IV V V |
| CLASSICAL | CLASSIC 8 | MAJOR | I I V V I IV V7 I |
| CLASSICAL | MINOR PERIOD | MINOR | i i V V i iv V7 i |
| ROMANTIC | ROMANTIC 1 | MAJOR | I vi ii V7 |
| ROMANTIC | CHROMATIC | MAJOR | I |
| ROMANTIC | MINOR ROMANTIC | MINOR | i bVI iv V7 |
| ROMANTIC | SECONDARY DOM | MAJOR | I VI7 ii7 V7 |
| ROMANTIC | PICARDY | MINOR | i iv V7 I |
| ROMANTIC | NOCTURNE | MAJOR | I IV I V7 |
| MODERN | SATIE LIKE | MAJOR | IM7 VM7 IM7 VM7 |
| MODERN | PLANING | MAJOR | IM7 bIIIM7 IVM7 bVIIM7 |
| MODERN | ADD COLOR | LYDIAN | IM7 IIM7 iii7 IVM7 |
| MODERN | WHOLE TONE | MAJOR | I II III |
| FILM | HEROIC | MAJOR | I bVII IV I |
| FILM | LYDIAN GLOW | LYDIAN | I II I II |
| FILM | MYSTERY | PHRYGIAN | i bII i bII |
| FILM | HOPE | MAJOR | IV I V vi |
| FILM | DARK EPIC | MINOR | i bVI bVII i |
| FILM | FANFARE | MAJOR | I IV V7 V7 |
| FILM | TENDER | MAJOR | IM7 iii7 vi7 IVM7 |
| FILM | TRIUMPH | MAJOR | I bVI bVII I |
| FILM | ADVENTURE | MAJOR | I V bVII IV |
| GAME | LEVEL UP | MIXOLYD | I bVII bVI bVII |
| GAME | TOWN | MAJOR | I iii IV V |
| GAME | DUNGEON | MINOR | i iv bII V7 |
| GAME | CASTLE | MINOR | i bVI bII V7 |
| WORLD | ENKA | MINOR | i iv bVII i |
| WORLD | MUSETTE | MAJOR | I V7 I IV |
| WORLD | KLEZMER | MINOR | i V7 i iv |
| WORLD | TANGO NUEVO | MINOR | i iv V7 bVI |

### 14.9 LEAD phrases (105)

Notation for degrees: `1`–`7` = scale degrees (middle octave), `a`–`g` = one octave up, `A`–`G` = one octave down, `-` = tie, `.` = rest. One line of 16 characters = one bar. All of them are note shapes, rhythms and movements common to their style, not melodies of existing pieces.

| Category | Name | Bars |
|---|---|---|
| HOOK | RISING 135 | 1 |
| HOOK | STEP DOWN | 1 |
| HOOK | SYNCOPATED | 1 |
| HOOK | CALL | 1 |
| HOOK | TURN | 1 |
| HOOK | LEAP AND FALL | 1 |
| HOOK | REPEATED NOTE | 1 |
| HOOK | ANSWER | 1 |
| HOOK | PICKUP | 1 |
| HOOK | SING-ALONG | 1 |
| HOOK | BRIGHT | 1 |
| ARPEGGIO | UP 1-3-5 | 1 |
| ARPEGGIO | UP AND DOWN | 1 |
| ARPEGGIO | 16TH ARP | 1 |
| ARPEGGIO | ALBERTI | 1 |
| ARPEGGIO | BROKEN CHORD | 1 |
| ARPEGGIO | ARP DOWN | 1 |
| ARPEGGIO | ARP 8THS | 1 |
| ARPEGGIO | TRIPLE-ISH | 1 |
| ARPEGGIO | WIDE ARP | 1 |
| SCALE | SCALE UP | 1 |
| SCALE | SCALE DOWN | 1 |
| SCALE | RUN 16TH | 1 |
| SCALE | THIRDS UP | 1 |
| SCALE | TURN RUN | 1 |
| SCALE | PENTA UP | 1 |
| SCALE | PENTA DOWN | 1 |
| ROCK | POWER RIFF | 1 |
| ROCK | PENTA RIFF | 1 |
| ROCK | ROCK HOOK | 1 |
| ROCK | OCTAVE JUMP | 1 |
| ROCK | STOMP | 1 |
| DANCE | TRANCE PLUCK | 1 |
| DANCE | SUPERSAW HOOK | 1 |
| DANCE | ACID LINE | 1 |
| DANCE | HOUSE STAB | 1 |
| DANCE | PLUCK ARP 16 | 1 |
| DANCE | DROP HOOK | 1 |
| BLUES | BLUES LICK | 1 |
| BLUES | BLUES RIFF | 1 |
| BLUES | BLUES TURN | 1 |
| BLUES | SHUFFLE LICK | 1 |
| BLUES | CALL BLUES | 1 |
| JAZZ | BEBOP LINE | 1 |
| JAZZ | SWING 8THS | 1 |
| JAZZ | JAZZ LICK | 1 |
| JAZZ | ENCLOSURE | 1 |
| JAZZ | BLUE NOTE | 1 |
| LATIN | TRESILLO | 1 |
| LATIN | HABANERA | 1 |
| LATIN | MONTUNO | 1 |
| LATIN | BOSSA LINE | 1 |
| LATIN | TANGO MARCATO | 1 |
| LATIN | MAMBO HIT | 1 |
| BAROQUE | SEQUENCE | 1 |
| BAROQUE | TRILL | 1 |
| BAROQUE | SIGHING | 1 |
| BAROQUE | FIGURATION | 1 |
| BAROQUE | SARABANDE | 1 |
| BAROQUE | COURANTE | 1 |
| BAROQUE | INVENTION | 1 |
| BAROQUE | PEDAL POINT | 1 |
| BAROQUE | CHORALE | 1 |
| BAROQUE | TRILL CAD | 1 |
| CLASSICAL | ANTECEDENT | 1 |
| CLASSICAL | CONSEQUENT | 1 |
| CLASSICAL | MINUET 3 | 1 |
| CLASSICAL | RONDO | 1 |
| CLASSICAL | CLASSIC TURN | 1 |
| CLASSICAL | SIGH 2 | 1 |
| ROMANTIC | NOCTURNE | 1 |
| ROMANTIC | ARP SWELL | 1 |
| ROMANTIC | ROMANTIC LEAP | 1 |
| ROMANTIC | RUBATO | 1 |
| ROMANTIC | SIXTHS DOWN | 1 |
| MODERN | FIFTHS SEQ | 1 |
| MODERN | MINIMAL SHIFT | 1 |
| MODERN | OSTINATO 5 | 1 |
| MODERN | IMPRESSION | 1 |
| MODERN | SATIE LINE | 1 |
| FILM | SWELL | 1 |
| FILM | HEROIC | 1 |
| FILM | MYSTERY | 1 |
| FILM | HORN CALL | 1 |
| FILM | LONGING | 1 |
| FILM | OSTINATO 8 | 1 |
| FILM | TRIUMPH 5 | 1 |
| GAME | CHIP ARP | 1 |
| GAME | VICTORY | 1 |
| GAME | SIDE SCROLL | 1 |
| GAME | BOSS THEME | 1 |
| GAME | ITEM GET | 1 |
| WORLD | PENTA FOLK | 1 |
| WORLD | JAPANESE PENTA | 1 |
| WORLD | CELTIC REEL | 1 |
| WORLD | MUSETTE | 1 |
| WORLD | RAGA LINE | 1 |
| WORLD | FLAMENCO | 1 |
| MELODY | 2BAR ASK/ANS | 2 |
| MELODY | 2BAR SIGH | 2 |
| MELODY | 4BAR POP | 4 |
| MELODY | 4BAR ARCH | 4 |
| MELODY | 4BAR FOLK | 4 |
| MELODY | 4BAR MINOR | 4 |
| MELODY | 4BAR DANCE | 4 |

### 14.10 LEAD figures (46, following the chords)

Notation: `1` `3` `5` `7` = the chord's root / 3rd / 5th / top note (middle octave, around C4), `a` `c` `e` `g` = one octave up, `A` `C` `E` `G` = one octave down, `-` = tie, `.` = rest. One bar = 16 characters. **Two-bar patterns are written as two** (first bar / second bar). They are note shapes common to their style, not melodies of existing pieces.

| Category | Name | Bars | Pattern |
|---|---|---|---|
| ARPEGGIO | UP 8TH | 1 | `1.3.5.7.1.3.5.7.` |
| ARPEGGIO | DOWN 8TH | 1 | `7.5.3.1.7.5.3.1.` |
| ARPEGGIO | UP AND DOWN | 1 | `1.3.5.7.5.3.1.3.` |
| ARPEGGIO | 16TH UP | 1 | `1357135713571357` |
| ARPEGGIO | 16TH DOWN | 1 | `7531753175317531` |
| ARPEGGIO | 16TH WAVE | 1 | `1357531313575313` |
| ARPEGGIO | WIDE UP | 1 | `1.5.a.e.a.5.1.5.` |
| ARPEGGIO | RISE AND FALL | 2 | `1.3.5.7.a.c.e.g.` / `g.e.c.a.7.5.3.1.` |
| BAROQUE | ALBERTI | 1 | `1535153515351535` |
| BAROQUE | PRELUDE | 1 | `1.3.5.a.c.5.a.c.` |
| BAROQUE | BAROQUE RUN | 1 | `135a5313135a5313` |
| BAROQUE | PRELUDE VARIED | 2 | `1.3.5.a.c.5.a.c.` / `1.3.5.7.c.5.7.c.` |
| BAROQUE | ALBERTI VARIED | 2 | `1535153515351535` / `1535153715351537` |
| CLASSICAL | ALBERTI 8TH | 1 | `1.5.3.5.1.5.3.5.` |
| CLASSICAL | BROKEN 1-3-5 | 1 | `1.3.5.3.1.3.5.3.` |
| CLASSICAL | CLASSIC SKIP | 1 | `1..5.3.51..5.3.5` |
| CLASSICAL | QUESTION ANSWER | 2 | `1.3.5.3.1.3.5...` / `5.3.1.3.5.3.1---` |
| ROMANTIC | ETUDE WAVE | 1 | `135aceca5313531-` |
| ROMANTIC | NOCTURNE | 1 | `1-5-a-c-a-5-1-5-` |
| ROMANTIC | ROLLING | 1 | `1.35.35a.35.35a.` |
| ROMANTIC | LONG WAVE | 2 | `135acecaceca531-` / `531A135aceca531-` |
| ROCK | 5TH CHUG | 1 | `1.5.1.5.1.5.1.5.` |
| ROCK | POWER 8TH | 1 | `1.1.1.1.5.5.5.5.` |
| ROCK | GALLOP | 1 | `1.11.1.11.1.1.1.` |
| ROCK | CHUG AND FILL | 2 | `1.5.1.5.1.5.1.5.` / `1.5.1.5.1.5.7.a.` |
| DANCE | OFFBEAT ARP | 1 | `.1.3.5.a.5.3.1.3` |
| DANCE | TRANCE 16TH | 1 | `1a1a3c3c5e5e3c3c` |
| DANCE | HOUSE STAB | 1 | `1..1..1.3..3..5.` |
| DANCE | OCTAVE PULSE | 1 | `1.a.1.a.1.a.1.a.` |
| DANCE | BUILD ARP | 2 | `.1.3.5.a.5.3.1.3` / `.1.3.5.a.c.a.5.3` |
| DANCE | STAB BUILD | 2 | `1..1..1.3..3..5.` / `1..1..1.5..5..a.` |
| GAME | CHIP UP | 1 | `135a135a135a135a` |
| GAME | CHIP DOWN | 1 | `a531a531a531a531` |
| GAME | CHIP BOUNCE | 1 | `1a5a1a5a3c5c3c5c` |
| GAME | CHIP CLIMB | 2 | `135a135a135a135a` / `35ac35ac35ac35ac` |
| JAZZ | GUIDE TONES | 1 | `3---7---3---7---` |
| JAZZ | JAZZ ARP | 1 | `5.7.a.c.a.7.5.3.` |
| JAZZ | 7TH LICK | 1 | `1.3.5.7.c.7.5.3.` |
| JAZZ | GUIDE LINE | 2 | `3---7---3---7---` / `7---3---5---1---` |
| LATIN | BOSSA ARP | 1 | `1..5..a..5..3.5.` |
| LATIN | MONTUNO | 1 | `1.5..a5.1.5..a5.` |
| LATIN | SAMBA | 1 | `1..1.5.a..1.5.a.` |
| LATIN | MONTUNO VARIED | 2 | `1.5..a5.1.5..a5.` / `1.5..a5.3.5..c5.` |
| FOLK | TRAVIS PICK | 1 | `1-5.3.5-1.5.3.5.` |
| FOLK | LULLABY | 1 | `1-3-5-3-1-3-5-3-` |
| FOLK | TRAVIS VARIED | 2 | `1-5.3.5-1.5.3.5.` / `1-5.3.5-3.5.1.5.` |

### 14.11 BASS figures (36, following the chords)

Notation: `1` = root, `3` = 3rd, `5` = 5th, `8` = the root one octave up, `7` = top note (the 7th for 7th-type chords, the octave of the root for triads), `L` = the root one octave down, `-` = tie, `.` = rest. One bar = 16 characters.

| Category | Name | Pattern |
|---|---|---|
| ROOT | WHOLE NOTE | `1---------------` |
| ROOT | HALF NOTES | `1-------1-------` |
| ROOT | QUARTERS | `1---1---1---1---` |
| ROOT | 8THS | `1-1-1-1-1-1-1-1-` |
| ROOT | 16THS | `1111111111111111` |
| ROOT | STACCATO 8THS | `1.1.1.1.1.1.1.1.` |
| ROCK | ROOT FIFTH | `1-------5-------` |
| ROCK | ROCK DRIVE | `1-1-1-1-1-1-1-5-` |
| ROCK | OCTAVE DRIVE | `1-1-8-1-1-1-8-1-` |
| ROCK | GALLOP | `1-11-1-11-1-1-1-` |
| DISCO | DISCO OCTAVES | `1-8-1-8-1-8-1-8-` |
| DISCO | DISCO 16TH | `1.81.81.81.81.8.` |
| FUNK | FUNK SYNC | `1..1..1.1..5..1.` |
| FUNK | SLAP POP | `1.L.1.8.1.L.1.5.` |
| SOUL | MOTOWN | `1-1-1-3-5-5-3-1-` |
| SOUL | SOUL STEP | `1--1-1-3--5-3-1-` |
| REGGAE | ONE DROP | `1-.1-.5-.1-.3-..` |
| REGGAE | DUB ROOT | `..1-----..5-----` |
| LATIN | BOSSA | `1--.5--.1--.5--.` |
| LATIN | TUMBAO | `..1-5---..1-5-1.` |
| LATIN | SAMBA | `1-.1-.5-1-.1-.5-` |
| JAZZ | WALK UP | `1---3---5---8---` |
| JAZZ | WALK ARCH | `1---5---3---7---` |
| JAZZ | WALK DOWN | `8---7---5---3---` |
| BLUES | SHUFFLE | `1-1-3-3-5-5-3-3-` |
| DANCE | OFFBEAT | `.1.1.1.1.1.1.1.1` |
| DANCE | ROLLING 16TH | `.111.111.111.111` |
| DANCE | SUB LONG | `L---------------` |
| DANCE | SUB PUMP | `L-------L---5---` |
| DANCE | ACID OCTAVE | `1.18.1.81.18.1.8` |
| GAME | CHIP ARP | `1.3.5.8.1.3.5.8.` |
| GAME | CHIP OCTAVE | `1.8.1.8.5.8.5.8.` |
| CLASSICAL | ALBERTI | `1.5.3.5.1.5.3.5.` |
| CLASSICAL | OOM PAH | `1---5---1---5---` |
| COUNTRY | TRAIN BEAT | `1-1-5-5-1-1-5-5-` |
| COUNTRY | BOOM CHICK | `1-------5---1---` |

### 14.12 Adding or replacing samples (`tools/wav2h.py`)

This is how to put your own WAVs into the unit as samples (you work on the PC and rebuild the sketch).

**Steps**

1. Put the WAVs in the `samples/` folder (mono or stereo; 8/16/24/32-bit integer PCM; floating-point WAV is not supported).
2. Run `python3 tools/wav2h.py --report` to check only the list and the size estimate (`samples.h` is not rewritten).
3. If there is no problem, run `python3 tools/wav2h.py` to create `samples.h`.
4. In the Arduino IDE set **Tools → Optimize to `-O3`**, build and upload.
5. After adding samples, listen once with a worst-case song (VOICE ON, CHRD set to CHORD) to check that there is no noise (adding samples changes the flash layout, which can change how the load shows up).

**File name rules**: `[NN_]name[_nNOTE][_rRATE].wav`

| Part | Meaning | Example |
|---|---|---|
| `NN_` (a 2-digit number at the start + `_` `-` or a space) | A **number for ordering**. It does not appear in the name. The files become S1, S2, … in file-name order, and **every 8 form one bank of pads** | `01_KICK.wav` → name `KICK` |
| (a number of 3 or more digits) | Stays as part of the name | `808_TOM.wav` → `808 TOM` |
| `_n48` | The **reference pitch** of that sound (MIDI note 0–127; if omitted, 60 = C4). On SMP KEYS and on BASS/CHORD/LEAD, the pitch changes relative to this note | `BASS_n36.wav` |
| `_r22` | Change the **rate** for that sound only. Short forms (kHz): 8 / 11 / 12 / 16 / 22 / 24 / 32 = 8000 / 11025 / 12000 / 16000 / 22050 / 24000 / 32000 Hz. A value of 1000 or more is taken as Hz as is (`_r11025`). The upper limit is 32000 (because the unit's output is 32 kHz). If omitted, 16000 | `RIDE_r22.wav` |

The name is tidied to at most 10 upper-case alphanumeric characters (`_` and `-` become spaces). `_n` and `_r` can come in either order (for example `BASS_n36_r11.wav`).

**How to think about size**: the size of one sound = length (s) × rate × 2 bytes. At 16 kHz one second is 32 KB, at 22 kHz 44 KB, at 11 kHz 22 KB. If you use **`_r22` for hi-hats and cymbals and `_r11` for low sounds**, you can keep the quality while saving size. At the end of the estimate table you get the total, the percentage of the budget and the upper limit. **The default budget is 1400 KB** (change it with `--budget-kb`). If it is exceeded, it stops without writing `samples.h` (`--force` writes it anyway; but it will not write when the flash limit is exceeded).

**Main options**: `--rate` (default rate) / `--max-sec` (maximum length of one sound; default 3 s; anything longer is cut) / `--fade-ms` (fade-out at the end; default 3 ms; prevents clicks; 0 disables) / `--no-aa` (do not use anti-aliasing when lowering the rate; the old behaviour) / `--keep-order-prefix` (do not remove the number from the name).

**Recording tips**: record dry (no reverb), mono, with little noise. Cutting silence and tails you can no longer hear saves size. For cymbals, a gentle fade-out at the end sounds natural (the tool also automatically tapers the last 3 ms). Peaks are normalized automatically. Pay attention to the rights of what you record (using sounds you recorded yourself, for yourself, is fine; when you publish or distribute them, you need permission from the owner of the original sound).

**Limit**: up to 255 sounds (because the unit holds the number in one byte).
