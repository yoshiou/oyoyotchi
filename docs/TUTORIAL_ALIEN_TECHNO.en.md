# Composition tutorial: "Alien Techno"

**Goal**: build a techno-style song from scratch using only the unit's buttons, and make a robot voice sing

> われわれわ、うちゅうじんだ、ちきゅうじんわ、みんなどれいだ
> (*warewarewa, uchūjin da, chikyūjin wa, minna dorei da* — "We are aliens; Earthlings, you are all slaves")

The lyrics are entered in Japanese kana, because the singing voice sings Japanese syllables. You do not need to understand them: just follow the button steps.

- Time needed: 30–40 minutes (entering the lyrics takes the longest; there is a shortcut in 6.5).
- What you need: only the unit. The browser tool appears only at the end as a "shortcut".
- The notation of operations is the same as in [Manual Chapter 2](MANUAL.en.md). `U×3` means "press U three times", and `Y` on the EDIT page means "tap Y".
- The **"Check"** at the end of each step is a marker: if the screen looks like that, you have succeeded.

> **The steps of this tutorial are reproduced exactly by an automated test.**
> Starting from the state right after power-on, pressing the buttons exactly as written here has been verified to produce **exactly the same song** as the bundled `tools/tutorial/alien_techno.gbsong` (test `UI-10`). The song has also been actually played to confirm that the lyrics are sung in the correct order bar by bar, and return to the start when it loops.

---

## 0. Blueprint of the song

| Item | Content |
|---|---|
| Tempo | 130 BPM |
| Bars | 4-bar loop (one phrase per bar) |
| Chords | **Am – Am – F – G** (an A-minor feel) |
| Drums | Use the HOUSE style (four-on-the-floor kick) as it is |
| Bass / chords | ACID BASS / ORGAN chords |
| Lead | The melody the singing voice sings. The pitch is a monotone A3, and only the last note of each phrase goes higher |
| Voice | ROBOT |

The lyrics are 24 syllables, split into 4 phrases. The trick is to **make the number of LEAD notes equal to the number of lyric syllables** (Manual 11.2).

| Bar | Phrase | Syllables | LEAD pattern |
|---|---|---|---|
| 1 | われわれわ | 5 | A |
| 2 | うちゅうじんだ | 6 | B |
| 3 | ちきゅうじんわ | 6 | C |
| 4 | みんなどれいだ | 7 | D |

> The "は" in "われわれ**は**" is a particle, so it is read as **"わ"**. Enter "わ" in the lyrics as well.

---

## 1. Create a new song

When you enter the GROOVE BOX, the PLAY page appears. First create an empty song.

| Buttons | What happens |
|---|---|
| `R1×6` | To the SONG page (press R1 six times) |
| `U×7` | Seven items up the list. Choose **NEW (EMPTY)** |
| `A` | Create the new song ("NEW SONG") |

**Check**: you now have a **truly empty** 4-bar song (no notes in drums, bass, chord or lead; all chords are C; no style; tempo 120).

---

## 2. Foundation (style and voices)

| Buttons | What happens |
|---|---|
| `L1×3` | To the SOUND page (press L1 three times) |
| `U×3` | Three rows up → the **STYLE** row |
| `ZR×4` | Set STYLE to **HOUSE** (from ROCK, advance the genre four times with ZR; L/R steps through types within a genre) |
| `A` | Apply ("STYLE SET!") |

**Check**: the tempo becomes 124, the drums are the 909 kit, and the bass is ACID BASS.

Next, make the chord voice an organ.

| Buttons | What happens |
|---|---|
| `U×4` | Four rows up → the **CHRD** row |
| `R×2` | PIANO → E.PIANO → **ORGAN** |

> The STYLE (HOUSE) puts in "four-on-the-floor drums", "a pulsing bass" and "chord stabs" all at once. If you play it now it already sounds the part. Listen with `START` (press `START` again to stop).

---

## 3. Tempo

| Buttons | What happens |
|---|---|
| `PLUS×6` | 124 → **130 BPM** |

(Holding it also increases the value. It works on any page.)

---

## 4. Chord progression and the LEAD arrangement (ARR page)

| Buttons | What happens |
|---|---|
| `L1` | To the ARR page |
| `Y×3` | Lower the root of bar 1's chord by 3 semitones (C → B → A♯ → **A**) |
| `A` | Advance the chord type by one (major → **m**). Bar 1 becomes **Am** |
| `R` | To bar 2 |
| `Y×3` `A` | Make bar 2 **Am** too (the same presses as bar 1) |
| `R` `X×5` | To bar 3. **Raise** the root by 5 semitones (C → … → **F**), staying major, so it becomes **F** |
| `R` `Y×5` | To bar 4. Lower the root by 5 semitones (C → B → A♯ → A → G♯ → **G**) so it becomes **G** |
| `L×3` | Back to bar 1 |

**Check**: the chords are now **Am → Am → F → G**.

Next, assign the LEAD pattern for each bar as A → B → C → D.

| Buttons | What happens |
|---|---|
| `U` | Move to the **LD** (LEAD) row |
| `R` `A` | Make bar 2 **B** |
| `R` `A×2` | Make bar 3 **C** |
| `R` `A×3` | Make bar 4 **D** |

In other words, press `U R A R A×2 R A×3` in a row.

**Check**: the LD row reads A / B / C / D from the left.

---

## 5. Enter the melody (EDIT page)

### 5.1 Preparation

| Buttons | What happens |
|---|---|
| `L1` | To the EDIT page |
| `SELECT×3` | Switch the track DRUMS → BASS → CHORD → **LEAD (T4)** |
| `D×2` | Set the pen (the note to place) to **A3**. Two notes down: C → B → A |

**Check**: the right screen shows "T4 LEAD", and the pen's note name is A3.

### 5.2 Pattern A "われわれわ" (5 syllables)

On LEAD, first fill the pattern with 8th notes using the **FILL** tool, delete the notes you do not need, and stretch with ties. This is faster than entering notes one by one and keeps the positions aligned.

**① Fill with FILL**

| Buttons | What happens |
|---|---|
| `Y` (tap) | The tools open |
| `U×4` | Choose **FILL** (going up from UNDO → PRESET → LANES → RANDOM → FILL, wrapping around) |
| `R` | Set it to **EVERY 2ND** (every other step) |
| `A` | Execute → eight A3 notes appear on steps 1, 3, 5 … 15 |
| `B` | Close the tools |

**② Delete the unneeded notes and stretch the last note**

| Buttons | What happens |
|---|---|
| `L×2` `B` | Move the cursor to step 15 → delete |
| `L×2` `B` | Delete step 13 |
| `L` `X` | Tie on step 12 |
| `L` `X` | Make step 11 a tie (note → tie) |
| `L` `X` | Tie on step 10 |

All in one go: `L×2 B L×2 B L X L X L X`

**Check**: there are **5 notes** on steps 1, 3, 5, 7 and 9 ("wa, re, wa, re, wa"), and the last note is held long by ties on steps 10–12.

### 5.3 Pattern B "うちゅうじんだ" (6 syllables)

Move to B with `ZR` (next pattern) and build it the same way. The tool still has its previous setting (FILL / EVERY 2ND), so `Y` → `A` → `B` alone fills it.

| Buttons | What happens |
|---|---|
| `ZR` | To pattern **B** |
| `Y` `A` `B` | Run FILL and close |
| `R×2` `X` | Tie on step 12 |
| `R` `X` | Make step 13 a tie |
| `R` `X` | Tie on step 14 |
| `R` `B` | Delete the note on step 15 |

All in one go: `ZR Y A B R×2 X R X R X R B`

**Check**: there are **6 notes** on steps 1, 3, 5, 7, 9 and 11, and the last note is held by ties on steps 12–14.

### 5.4 Pattern D "みんなどれいだ" (7 syllables)

C will be made later by copying B, so make D first.

| Buttons | What happens |
|---|---|
| `ZR×2` | To pattern **D** |
| `Y` `A` `B` | Run FILL and close |
| `B` | Delete the note on step 15 |
| `L` `X` | Tie on step 14 |
| `R` `X` | Tie on step 15 |
| `R` `X` | Tie on step 16 |

All in one go: `ZR×2 Y A B B L X R X R X`

**Check**: there are **7 notes** on steps 1, 3, 5, 7, 9, 11 and 13, and the last note is held by ties on steps 14–16.

#### A little practice: if you delete something by accident (UNDO)

The cursor is now on step 16 (on a tie). Press `B` on purpose to erase it. The tie disappears.

That is where **UNDO** comes in.

| Buttons | What happens |
|---|---|
| `Y` | Open the tools |
| `D×4` | Choose UNDO (FILL → RANDOM → LANES → PRESET → UNDO) |
| `A` | Execute → "UNDO … LEFT" appears and the tie comes back |
| `B` | Close |

All in one go: `B` → `Y D×3 A B`. **UNDO goes back up to 32 times** (Manual 6.2). If you go back too far, move forward with REDO (the item after UNDO).

### 5.5 Pattern C is a copy of B

| Buttons | What happens |
|---|---|
| `ZL×2` | To pattern **B** (D → C → B) |
| `Y` | Open the tools |
| `D×5` | Choose **DUPLICATE TO** (five down from UNDO) |
| `A` | Execute → B is copied to **C** (the destination is the next pattern by default) |
| `B` | Close |

All in one go: `ZL×2 Y D×5 A B`

### 5.6 Raise the last note of each phrase

On LEAD, **if you put the cursor on a note and press `U/D`, that note moves** (the pen moves with it). Raise only the last note of each phrase to add expression.

| Buttons | What happens |
|---|---|
| `ZL` `L×7` `U×2` | Raise the last note of pattern **A** (step 9) from A3 → **C4** |
| `ZR` `R×2` `U×2` | The last note of pattern **B** (step 11) → **E4** |
| `ZR` `D×2` | The last note of pattern **C** (step 11) → **C4** |
| `ZR` `R×2` `U×5` | The last note of pattern **D** (step 13) → **A4** |

(The pen moves from wherever it was each time, so the numbers of `U`/`D` differ as shown above.)

**Check**: the LEAD so far is as follows (the numbers are MIDI note numbers: 57 = A3, 60 = C4, 64 = E4, 69 = A4, 128 = tie, 0 = empty).

```
A: 57 0 57 0 57 0 57 0 60 128 128 128 0 0 0 0
B: 57 0 57 0 57 0 57 0 57 0 64 128 128 128 0 0
C: 57 0 57 0 57 0 57 0 57 0 60 128 128 128 0 0
D: 57 0 57 0 57 0 57 0 57 0 57 0 69 128 128 128
```

Listen with `START`. The melody still sounds as an ordinary synth voice.

---

## 6. Make it sing (VOICE page)

### 6.1 Turn the singing voice ON and choose the ROBOT voice

| Buttons | What happens |
|---|---|
| `L1×2` | To the VOICE page (EDIT → PLAY → VOICE) |
| `A` | **VOICE ON** |
| `D` | To the **PRESET** row |
| `R×5` | POP GIRL → SWEET → BOY → MAN → DEEP → **ROBOT** |

### 6.2 Open the lyrics editor

| Buttons | What happens |
|---|---|
| `D` | To the **LYRICS** row |
| `A` | The lyrics editor opens (the kana chart appears; the cursor is on "あ" at the top left) |

### 6.3 How to move around the kana chart

- Move the cursor in the chart with `U/D/L/R` and enter with `A`.
- Empty cells are skipped automatically. U/D wrap between the top and bottom edges (so U takes you to the lower part).
- "ん" is in the **wa row**. "ちゅ" and "きゅ" are in the contracted-sound rows.

### 6.4 Enter the 24 syllables

Starting right after opening the editor (at "あ" at the top left), press **the rows below in order, exactly as they are**. Each row means "move the cursor to that character, then `A`".

| # | Character (reading) | Buttons |
|---|---|---|
| 1 | わ (wa) | `D×9` `A` |
| 2 | れ (re) | `U` `R×3` `A` |
| 3 | わ (wa) | `D` `A` |
| 4 | れ (re) | `U` `R×3` `A` |
| 5 | わ (wa) | `D` `A` |
| 6 | う (u) | `U×2` `R` `U×7` `A` |
| 7 | ちゅ (chu) | `U×8` `A` |
| 8 | う (u) | `D×8` `A` |
| 9 | じ (ji) | `D×11` `L` `A` |
| 10 | ん (n) | `U×2` `R` `A` |
| 11 | だ (da) | `D×3` `L×2` `A` |
| 12 | ち (chi) | `U×9` `R` `A` |
| 13 | きゅ (kyu) | `D×12` `A` |
| 14 | う (u) | `D×12` `A` |
| 15 | じ (ji) | `D×11` `L` `A` |
| 16 | ん (n) | `U×2` `R` `A` |
| 17 | わ (wa) | `L×2` `A` |
| 18 | み (mi) | `U×3` `R` `A` |
| 19 | ん (n) | `D×3` `A` |
| 20 | な (na) | `U×2` `L` `U×3` `A` |
| 21 | ど (do) | `D×3` `R` `D×5` `R×2` `A` |
| 22 | れ (re) | `U×4` `R×3` `A` |
| 23 | い (i) | `U` `L` `U×7` `L` `A` |
| 24 | だ (da) | `D×8` `R` `D×4` `A` |

That is 194 button presses in total (an automated test confirms that pressing them in this order produces "われわれわうちゅうじんだちきゅうじんわみんなどれいだ").

> **If you make a mistake**: `B` deletes the previous character. You can move the input position with `ZL` / `ZR`. You can see which characters are in the lyrics on the lyrics line of the screen.
>
> **If the "Buttons" in the table above go out of step**: if the chart cursor is not where the table assumes, everything after that drifts. First check that you are at "あ" (top left); if you have drifted, close the editor with `SELECT` and reopen it with `A` to start again from the top left (the lyrics already entered stay).

### 6.5 Shortcut: enter everything at once with the browser tool

Moving around the chart is laborious, so in the **lyrics field** of the browser tool on a PC / phone (Manual Chapter 13) write in hiragana

```
われわれわうちゅうじんだちきゅうじんわみんなどれいだ
```

and press **「機器へ送る」** (Send to the unit); all 24 syllables go in at once (if you tick 「送ったら歌声を ON にする」 (turn the singing voice ON after sending), the `A` of 6.1 is also unnecessary).

### 6.6 Close the lyrics

| Buttons | What happens |
|---|---|
| `SELECT` | Close the lyrics editor |

**Check**: the LYRICS row shows **24/136**.

---

## 7. Mix and finishing touches

### 7.1 Bring the voice forward (MIX page)

| Buttons | What happens |
|---|---|
| `R1×5` | To the MIX page (VOICE → PLAY → EDIT → ARR → SOUND → MIX) |
| `D×3` | To the **LEAD** row |
| `R×2` | Raise the LEAD volume from 6 → **8** |

### 7.2 Delay and reverb (FX page)

Give the robot voice just a little spaciousness.

| Buttons | What happens |
|---|---|
| `R1` | To the FX page |
| `D×3` | To the **DLY** row |
| `R` | Delay 1 → **2** |
| `D×2` | To the **REV** row |
| `R×2` | Reverb 1 → **3** |

---

## 8. Play it and save it

| Buttons | What happens |
|---|---|
| `START` | Play! (press `START` again to stop) |

The 4 bars loop, and **"われわれわ、うちゅうじんだ、ちきゅうじんわ、みんなどれいだ"** repeats.

**Be sure to save.** The song you are editing is lost when you leave the GROOVE BOX.

| Buttons | What happens |
|---|---|
| `R1` | To the SONG page |
| `D` | Choose **USER SLOT 1** |
| `X` | Save ("SAVED!") |

The next time you enter the GROOVE BOX, choose USER SLOT 1 on the SONG page and press `A` to recall it.

---

## 9. Play more (things to try)

From here it is free play. See the relevant chapter of the manual for how to do each.

- **Change the voice**: set PRESET on the VOICE page to CHOIR or DEEP. Moving GENDER / ROUGH / VIBRATO makes a completely different "alien" (Chapter 11).
- **Shake it up live**: during playback, `ZL + pad` on the PLAY page. You can apply the filter or delay (DLY) only while you hold it (4.2).
- **Build the song's development**: on the ARR page, give bar 1's drums a different pattern, or transpose the bass bar by bar with `ZL+U/D` (Chapter 7).
- **Add drums**: on EDIT with DRUMS, add CLAP or OPEN HAT. You can layer your own patterns over the HOUSE style (Chapter 5).
- **Change the key**: KEY on the MIX page transposes the whole song (chords and melody) at once. UNDO brings it back (Chapter 9).
- **Export a WAV**: with "WAV に書き出し" (Export to WAV) in the browser tool, you can turn the song into an audio file (Chapter 13).

---

## Appendix: the finished song file

The finished song is in `tools/tutorial/alien_techno.gbsong`. If you send it to the unit with **「曲を機器へ読み込み…」** (Load song to unit…) in the browser tool, you can skip the tutorial and check the finished form (the song being edited on the unit is replaced). It is also useful to **check your answer** if something did not work.
