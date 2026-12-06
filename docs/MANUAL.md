# X0X

X0X turns your M-VAVE FM-1 into a groovebox. It has a 909, an 808, two 303s and a breakbeat
player, and they all play at once, in stereo. You write patterns, switch between them as you play,
and put them in order to make a song.

New to X0X? Start with [Getting started](#s2). If you want to do one particular thing, look it up
in [How do I…](#how-do-i).

To see what changed in this version, read [What's
new](https://charlesvestal.github.io/fm1-x0x/new/).

This manual is also in Japanese: [日本語版](https://charlesvestal.github.io/fm1-x0x/manual-ja/).

![A drawing of the FM-1 running X0X. On the left the knobs MASTER (volume), SELECT (page), PRESETS (pattern) and ALGORITHM (part), with OCT- and OCT+ below them (16 steps back and forward); the screen in the middle; on the right KNOB1 to KNOB4 (the page's four values) above two rows of buttons: FX (effects), SEL (list all), ENV (hold: accent), LFO (mixer), EDIT (sound), GLO (settings), then HOME (pattern, song), SAVE (save; hold: copy), ARP (TB-3PO), SEQ (steps), PLAY/STOP and REC (record). Below, the black keys (drum tracks, break slices, part mutes, mixer channels) and the white keys (steps; on HOME, patterns). Section 3 lists each control.](img/fm1-panel.svg "The FM-1 (a drawing), running X0X, each control labeled")

---

## Contents

1. Install
2. Getting started
3. Controls
4. The screen
5. 909 and 808
6. 303A and 303B
7. TB-3PO
8. Break
9. Patterns
10. Song
11. Recording
12. Knob motion, p-locks and probability
13. Effects
14. Mix and master
15. Settings and saving
16. MIDI and USB audio
17. Troubleshooting
18. Parameters
19. Credits

---

## 1. Install

To try X0X before you install it, open the [X0X
emulator](https://charlesvestal.github.io/fm1-x0x/emu/). It runs the same code in your browser,
with sound. You can play it with a mouse, a touch screen or the computer's keyboard.

To install X0X on your FM-1:

1. Open the [web installer](https://charlesvestal.github.io/fm1-x0x/install/) in Chrome or Edge.
2. Connect the FM-1 to your computer with a USB data cable.
3. Press Install, and leave the cable in until it finishes. The FM-1 then restarts into X0X.

To update X0X, do the same again. Your patterns, sounds, song and settings stay as they are.

If you install a different firmware, you lose your X0X project, because the other firmware uses
the same memory. To keep the project, save it to a file first (see [Back up your
project](#back-up-your-project)).

> Installing other firmware is at your own risk. If your FM-1 ever won't start, see [Recovering an
> FM-1 that won't start](#recovering-an-fm-1-that-won-t-start).

### Go back to M-VAVE's firmware

1. Open the same [web installer](https://charlesvestal.github.io/fm1-x0x/install/) and go to "Back
   to the stock firmware" at the bottom of the page.
2. Download the FM-1 file from the link there.
3. Choose the file and press the button. If the FM-1 doesn't take it, use the V15 file from the
   second link.

You can also use M-VAVE's own updater, M-UPGRADE. M-UPGRADE 3.11 finds this version of X0X, but
not older ones. If it says "A USB MIDI device is present but did not answer", use the web
installer instead.

<details><summary>Install from the command line</summary>

Download the firmware file (for example `x0x-1.0.fwsc`) from the [releases
page](https://github.com/charlesvestal/fm1-x0x/releases) and get the X0X source from GitHub.
Install Python 3 and run `pip3 install mido python-rtmidi`. Then run:

```
python3 tools/fm1_install.py x0x-1.0.fwsc
```

The web installer on hugelton.github.io installs Felucca, not X0X.

</details>

---

## 2. Getting started

This tour takes about ten minutes. You'll make a beat, add a 303 line, make a second pattern and
put the two in a song. When X0X starts, the screen shows the 909 and every pattern is empty.

Count the white keys 1 to 16 from the left, and the black keys 1 to 11.

1. **Add a kick.** Press black key 1 to choose the bass drum. You hear it. Then press white keys
   1, 5, 9 and 13.
2. **Press PLAY.** The kick plays on every beat.
3. **Add a clap.** Press black key 7, then white keys 5 and 13. You don't hear a drum when you
   choose it while the pattern plays, so you can't add a stray hit by accident.
4. **Add open hats.** Press black key 9, then white keys 3, 7, 11 and 15.
5. **Add a 303 line.** Turn ALGORITHM two clicks clockwise to 303A and press ARP. Press OCT+ to
   write a new line. Keep pressing it until you hear one you like.
6. **Shape the 303's sound.** Press EDIT. Turn KNOB 1 to open and close the filter, and KNOB 2 to
   set the resonance.
7. **Add the break.** Turn ALGORITHM two more clicks to BREAK and press all 16 white keys. The
   break now plays through the whole bar.
8. **Mute a part.** Press HOME, then press black key 5 to mute the break. Press it again to bring
   the break back.
9. **Record a filter sweep.** Turn ALGORITHM back to 303A and press EDIT. Press REC, turn KNOB 1
   slowly for a bar or two, then press REC again. The sweep now plays every time the pattern
   repeats.
10. **Make a second pattern.** Press HOME. The boxes at the top are your patterns, one for each
    white key. Hold SAVE and press white key 2 to copy pattern 1 to pattern 2. Let go of SAVE and
    press white key 2 to switch to the copy. It starts at the next bar.
11. **Change the second pattern.** Turn ALGORITHM back to 909 and press EDIT. Press black key 2
    for the snare, then white keys 14, 15 and 16 for a fill. Pattern 1 stays as it was.
12. **Put them in a song.** Press PLAY to stop. Press HOME twice to open the SONG screen. Press
    white keys 1, 1, 1 and 2. That writes three bars of pattern 1 and one bar of pattern 2. Press
    PLAY to hear the song.
13. **Save.** Press PLAY to stop, then press SAVE. Your work is still there when you switch the
    FM-1 off and on again.

To learn more about switching and copying patterns, read [Patterns](#s9). To learn more about
arranging them, read [Song](#s10). If you're not sure what a button does, hold it for a second and
the screen tells you.

### The words

- A **part** is one of X0X's five instruments: 909, 808, 303A, 303B and BREAK.
- A **track** is one sound of a drum machine, such as the 909's kick.
- A **step** is one box of the grid, and it's usually a 16th note. A bar has 16 steps, and each
  white key is one step.
- A **pattern** (P1 to P32) holds the steps of all five parts. It repeats until you choose
  another.
- A **chain** plays a row of patterns one after another, a bar each.
- A **song** is a list of bars. You choose the pattern for each bar.
- **Knob motion** is a knob movement that you record into a pattern.
- A **p-lock** (parameter lock) gives one step its own knob setting.
- The **probability** of a step is the chance that it plays.

### How do I…

"Hold HOME and press…" means keep HOME down while you press the next control.

| How do I… | Do this |
|---|---|
| choose a part | Turn ALGORITHM. |
| write a beat | On the 909 or 808, press a black key to choose a drum, then press white keys to place it. |
| take a hit off | Tap its white key again. |
| add an accent | Hold ENV and press the step's white key. |
| write a 303 line for me | Choose a 303, press ARP and press OCT+. |
| write a 303 note by hand | Choose a 303 and press SEQ. Hold a step's white key and turn KNOB 1 to set the note. |
| play the 303 from the keys | Choose a 303 and press REC. What you play is written into the pattern. To play without writing, use [free play](#play-the-303-without-recording). |
| make a 303 note longer | On SEQ, hold its step and press a later step. |
| make a pattern longer | Choose a drum machine or a 303, press SEQ and turn LENGTH up, to 64 steps at most. Each part has its own LENGTH. Press OCT+ to see the next 16 steps. |
| start a second pattern | Press HOME and press white key 2. It's empty until you write in it. |
| copy a pattern | Hold SAVE and press the white key of the pattern to copy to. |
| switch patterns | Hold HOME and press a white key. This works on any screen. |
| switch one part's pattern | Go to the part's own screen and turn PRESETS. The other parts keep theirs. |
| play several patterns in a row | On HOME, hold the first pattern's white key and press the last one's. |
| play patterns in my own order | Press HOME until you see SONG. Press a white key for each bar, then press PLAY. |
| clear one part | Go to the part's screen, hold SAVE and press REC. X0X asks first. This clears only the pattern the part is playing. |
| clear a whole pattern | Press GLO and choose CLEAR PATTERN. |
| undo | Hold HOME and press REC. To redo, hold HOME and press PLAY. |
| mute a part | On HOME, press black keys 1 to 5. |
| mute one drum | On the 909 or 808, hold HOME and press the drum's black key. |
| change the tempo | Hold HOME and turn SELECT. To tap it in, hold HOME and tap SEQ in time. |
| add swing | Press HOME and turn KNOB 2. |
| change a part's volume | Press LFO until you see PARTS. Press black key 1 to 5 for the part and turn KNOB 1. |
| add reverb or delay | Press LFO until you see PARTS. Press black key 1 to 5 for the part. Turn KNOB 3 for reverb or KNOB 4 for delay. |
| record a knob | Press REC, press PLAY and turn the knob. To clear it, hold SAVE and turn the knob. |
| give one step its own sound | On EDIT, hold the step and turn a knob. |
| make a step play sometimes | Hold the step and turn SELECT. |
| put a knob back to its default | Hold ENV and turn the knob. |
| load my own drum loops | Use the [break loops page](https://charlesvestal.github.io/fm1-x0x/breaks/) in Chrome or Edge. |
| save | Press SAVE. X0X also saves by itself a few seconds after you stop. |
| keep more than one project | Save each one to your computer with the [backup page](https://charlesvestal.github.io/fm1-x0x/backup/). |

---

## 3. Controls

The drawing at the top of the manual names every control, and this table says what each one does.

Each screen has its own button. Press the button again, or turn SELECT, for that screen's next
page. X0X remembers the page, so a button takes you back to the one you used last. SEQ, EDIT and
ARP show the part you chose with ALGORITHM.

| Control | What it does |
|---|---|
| MASTER | Sets the volume. |
| SELECT | Goes to the next or previous page. In a list, it moves up and down. Hold a step and turn it to set the chance that the step plays (see [Probability](#probability)). |
| PRESETS | Goes to the next or previous pattern. On a part's screen, only that part changes. On HOME, all five change. |
| ALGORITHM | Chooses the part: 909, 808, 303A, 303B or BREAK. In a list, it changes the value. |
| OCT-, OCT+ | Show the previous or next 16 steps. On HOME and SONG, they switch between patterns 1–16 and 17–32. When the keys play a 303, they change the octave. On TB-3PO, OCT+ writes a new line and OCT- changes the one you have. |
| KNOB 1–4 | Set the four values at the bottom of the screen. Turn slowly to go one step at a time, or spin a knob to go faster. Hold ENV and turn a knob to put it back to its default. |
| FX | Opens the reverb and the delay. |
| SEL | Shows everything on this screen as a list, with some extra settings (see [Lists](#lists)). When X0X asks a question, SEL means yes. |
| ENV | Hold it and press a step to add an accent. Hold it and turn a knob to put the knob back to its default. |
| LFO | Opens the mixer and the master. Hold it and press a key to add a slide on a 303. |
| EDIT | Opens the part's sound. The keys still write steps. |
| GLO | Opens the settings. Press it again to close them. |
| HOME | Opens the pattern screen, with all five parts, their patterns and their mutes. Press it again for the song, and again to come back. In a list, it goes back. When X0X asks a question, HOME means no. |
| SAVE | Saves everything. If X0X is playing, it saves when you stop. Hold it and press a white key to copy the pattern there. |
| ARP | Opens TB-3PO, which writes 303 lines for you. It works on a 303. |
| SEQ | Opens the part's steps. The drum machines and the 303s have LENGTH and RATE here, and the 303s also have DIRECTION and TRANSPOSE. The break has its [generator](#choose-how-much-it-jumps-around). |
| PLAY | Starts and stops. |
| REC | Turns recording on and off. You can record drum hits, 303 notes and knob moves, and on the SONG screen, the song. While it's on, the keys play the 303 like a keyboard. |
| White keys | Choose steps. On HOME, they choose patterns. On MASTER and FX, they do nothing. |
| Black keys | Choose drum tracks, or play the break's slices. On HOME, they mute parts. On the mixer, they choose a channel. |

HOME also works as a shift key:

- Hold HOME and press REC to undo, or press PLAY to redo.
- Hold HOME and press a white key to switch patterns from any screen.
- Hold HOME and turn SELECT to set the tempo.
- Hold HOME and tap SEQ in time to tap the tempo.
- Hold HOME and press a black key to mute a drum track (on the 909 or 808 screen) or a channel (on
  the mixer).

![The keys: white keys 1 to 16 are steps 1 to 16 (on HOME, patterns). Black keys 1 to 11 are the 909's tracks BD, SD, LT, MT, HT, RS, CP, CH, OH, CR and RD (the 808's on the 808, the break's slices on BREAK, part mutes on HOME).](img/fm1-keys.svg "What the keys do")

On an FM-1 running Felucca, the SEL button is called SCL.

> **Not sure what a button does?** Hold it on its own for a second. A card tells you what it does
> on this screen, and what it does together with other controls. Nothing happens when you let go.

### Lists

Press SEL to see everything on the current screen as a list. The knobs from its pages come first,
in groups. On the 909, for example, the groups are BD: THIS TRACK and 909: ALL TRACKS. After them
comes **MORE**, with settings you need less often and won't find on any page. A drum track's DRIVE
and DIST are there, and so are the compressor's details.

- Turn SELECT to move through the list.
- Turn ALGORITHM to change the highlighted value.
- Press SEL on a row with a return arrow to run it. These rows are actions, such as CLEAR PATTERN.
- Press HOME to go back.

X0X always asks before it does anything that would lose notes. Press SEL for yes or HOME for no.

![The MIX screen as a list: LEVEL -5 dB (highlighted), PAN C, REV 0%, DLY 0%, 909 SD LEVEL 58, 909 SD PAN C. At the bottom: SELECT: MOVE, ALGO: CHANGE, HOME: BACK.](img/screen-list.png "A list")
![A question in a box over the screen: FACTORY RESET? SOUND, PATTERNS, SONG, with SEL YES and HOME NO.](img/screen-ask.png "A question")

### Undo

Hold HOME and press REC to undo your last change. The screen says what it undid, for example UNDO
909 P1. Hold HOME and press PLAY to redo it.

You can undo up to 32 changes, or fewer if some of them were very big. Things you do quickly one
after another count as one change. That can be a few steps tapped in a row, one turn of a knob or
a whole recording.

Undo works on the sounds, the patterns, the song and the knob motion, even after CLEAR PATTERN or
FACTORY RESET. It doesn't work on the tempo or the settings. X0X forgets the history when you
switch off.

<details><summary>What the key lights show</summary>

A bright light means something is on or chosen. A dim light means something is there for you to
choose.

| Screen | Bright | Dim |
|---|---|---|
| HOME | the pattern that's playing (the next one blinks); the parts that are playing | patterns with notes; muted parts |
| SONG | the bar's pattern; the bar's parts | patterns with notes; the bar's muted parts |
| 909 / 808 | the track's hits; the track | the other tracks with hits |
| 303 | notes | ties |
| 303 with REC on | the keys you hold | every C, to help you find your place |
| BREAK | the steps it plays | slices 1–8 |
| Mixer (PARTS, 909 MIX, 808 MIX) | the channel the knobs set (it blinks while muted) | the other channels |

</details>

---

## 4. The screen

![The 909 screen, pattern P1 at 125 BPM, playing: a grid of 16 steps for the tracks BD to RD and the accents (AC), SD selected. The SD knobs: TUNE 64, TONE 68, SNAPPY 64, DECAY 41.](img/screen-909.png "The 909")

The **top line** shows, from left to right:

- The part, in its color: 909 orange, 808 red, 303A green, 303B blue, BREAK violet. If you're not
  on the part's sound, the name of the screen comes next: SEQ, TB-3PO, or KEYS while the keys play
  a 303.
- The pattern that's playing, such as P3. "P3 >5" means that pattern 5 plays next. If the part is
  longer than 16 steps, you also see which steps the white keys show, such as 33-48.
- The tempo. It turns amber when X0X follows an external MIDI clock.
- A play symbol while X0X plays, and a red dot while it records. A small gray dot means you have
  changes that aren't saved yet.

When you press a button, the top line often says what it did, for example SAVED or P1 PASTED TO
P5.

The **knobs** are at the bottom. The tag above them says what they belong to:

| Tag | What the knobs set |
|---|---|
| BD | the drum track you chose |
| 909 KIT | the whole drum machine |
| 303A TONE | a 303's sound |
| P3 SEQUENCE | the pattern |
| PARTS: 303A, 909 MIX: CP | a channel on the mixer |
| 303A STEP 5 | the 303 step you're holding |
| BD P-LOCK STEP 5 | a p-lock on the step you're holding |

A number such as (1/2) in the tag means there's more than one page. The dots at the end of the
line are the screen's pages, and the lit one is the page you're on. A setting with only a few
choices shows a row of small squares in place of a ring.

When you turn a knob, you see its value in large type for a second, with what it belongs to, such
as BD TUNE or P3 LENGTH. If it belongs to a pattern, each pattern has its own value. If it's a
sound, it stays the same in every pattern.

The **footer** on the bottom line says what the keys do on this screen, for example BLACK: TRACK
and WHITE: STEP. Until you press a button for the first time, it says HOLD ANY BUTTON: WHAT IT
DOES.

![The 909 screen while KNOB1 turns: a box over the grid says SD TUNE 70, and the TUNE knob below is highlighted at 70.](img/screen-readout.png "Turning a knob")

---

## 5. 909 and 808

Each drum machine has eleven tracks, one on each black key:

| Key | 909 | 808 |
|---|---|---|
| 1 | Bass drum (BD) | Bass drum (BD) |
| 2 | Snare (SD) | Snare (SD) |
| 3–5 | Low, mid and high tom | Low, mid and high tom, or congas |
| 6 | Rim shot (RS) | Rim shot, or claves |
| 7 | Clap (CP) | Clap, or maracas |
| 8 | Closed hat (CH) | Cowbell (CB) |
| 9 | Open hat (OH) | Cymbal (CY) |
| 10 | Crash (CR) | Open hat (OH) |
| 11 | Ride (RD) | Closed hat (CH) |

The 909's hats and cymbals are samples, as on the original machine. All the other drums are
synthesized. On both machines, the closed hat cuts off the open hat.

On the 808, some tracks have two sounds: tom or conga, rim shot or claves, and clap or maracas.
Use the track's SOUND setting to switch between them.

### Write a beat

Press a black key to choose a drum. Then press white keys to place it on those steps. To take a
hit off, tap its key again.

To add an accent, hold ENV and press the step's white key. Every drum on that step plays louder.

While X0X is stopped, you hear a drum when you choose it. While it plays, you don't, so you can't
add a stray hit by accident. To hear drums at all times, press GLO and set KEY SOUND to ALWAYS.

A pattern can be up to 64 steps long. Press SEQ and turn LENGTH to make it longer. The white keys
show 16 steps at a time. Press OCT+ for the next 16 and OCT- to go back. The top line shows which
ones you're on.

### Mute a drum

Hold HOME and press the drum's black key. Do it again to bring it back. The row of a muted drum
turns gray.

X0X doesn't save these mutes. If you mute the whole drum machine on HOME, they stay as they are.

### Change a drum's sound

Press EDIT and choose a drum with its black key. The knobs set its sound. The 909's kick has two
pages, and the others have one. The last page, KIT, has ACCENT, which sets how much louder
accented steps are.

For a drum's DRIVE and DIST (distortion), press SEL and look under MORE.

For its level, pan, reverb and delay, press LFO and go to 909 MIX or 808 MIX. You see all eleven
levels there. Press a black key to choose a drum, and use the knobs to set its LEVEL, PAN, REV and
DLY. On the 808, the two sounds of a track share one pan, so the conga sits where the tom does.

SEQ has the drum machine's LENGTH and RATE. SWING is on HOME, because it works on every part.

---

## 6. 303A and 303B

X0X has two 303s. They're the same, but each has its own sound and its own line.

![The 303A screen: the pattern's notes on a piano roll from A1 to A3, with rows for accents (AC) and slides (SL), the scale A MIN and SEED B5CD. The 303A TONE knobs: CUTOFF 48, RESO 100, ENVMOD 85, DECAY 64.](img/screen-303.png "303A")

### Write a line step by step

Press a white key to turn a step on, and tap it again to turn it off.

To change a step, press SEQ. Then hold the step's white key and turn the knobs:

- KNOB 1 sets the note. Press OCT- or OCT+ to move it an octave.
- KNOB 2 sets how long it plays: REST, NOTE, a length or TIE.
- KNOB 3 turns the accent on or off.
- KNOB 4 turns the slide on or off. A slide glides from this note into the next.

You can do this on an empty step too. It turns on as soon as you press it, so you can hold it and
set its note right away.

On EDIT, holding a step and turning a knob does something else. It gives that step its own sound
(see [P-locks](#p-locks)).

### Make a note longer

On SEQ, hold the note's step and press a later step. The note now lasts through that step. The
screen shows LEN and the number of steps. To make the note one step long again, hold its step and
press its last step again.

You can also hold the step and turn KNOB 2. After NOTE come LEN 2, LEN 3 and so on, up to the next
note. After those comes SLIDE, which holds the note until the next one and glides into it.

The steps a long note covers are called ties. A **tie** carries on the note before it and doesn't
play it again. On the screen, the note and its ties are one long bar. To turn a tie into a note of
its own, hold it and turn KNOB 1.

A note can't go past the end of the pattern.

### Play and record on the keys

Press REC, and all 27 keys play the 303 like a keyboard. The top line says KEYS. Press OCT- and
OCT+ to change the octave. X0X writes what you play:

- While the pattern plays, each note goes where you play it and lasts as long as you hold the key.
- While it's stopped, each key fills the next step.

To slide between two notes, press the second key while you still hold the first. Press REC again
when you're done, and the white keys are steps again.

### Play the 303 without recording

To try things out without changing the pattern, press SEQ, turn SELECT to the KEYS page and set
FREE PLAY to ON. The keys now play the 303 on all of its screens, so you can go to EDIT and shape
the sound as you play. The top line says FREE PLAY.

If you press REC, X0X records what you play, as above. To use the white keys as steps again, set
FREE PLAY to OFF. Each 303 has its own FREE PLAY, and both are off when you switch the FM-1 on.

### Change the sound

Press EDIT. There are two pages:

- TONE has CUTOFF, RESO (resonance), ENVMOD (how much each note opens the filter) and DECAY.
- VOICE has ACCENT, WAVE (saw or square), DRIVE and SLIDE (how long a slide takes).

Press SEL for TUNE, VOLUME, DRIVE TYPE (off, soft or RAT) and ACCENT DECAY.

DRIVE is off at 0. Turning it up adds distortion more than volume: at the top, the 303 is at most
3 dB louder. RAT starts mild and gets steadily dirtier. VOLUME comes after the drive, so you can
change the level and keep the same distortion.

SEQ has the line's LENGTH (1 to 64 steps), RATE, DIRECTION (forward, reverse, ping-pong or random)
and TRANSPOSE. To set a 303's level, pan, reverb and delay, press LFO for the mixer.

---

## 7. TB-3PO

TB-3PO writes 303 lines for you. Choose a 303 with ALGORITHM and press ARP.

![303A with TB-3PO: the generated line on the piano roll, A MIN, SEED B5CD. The P1 GENERATE knobs: DENS 70%, ACCENT 40%, SLIDE 25%, OCTS 2. At the bottom: OCT+: NEW LINE, OCT-: MUTATE.](img/screen-tb3po.png "TB-3PO")

- Press **OCT+** to write a new line.
- Press **OCT-** to change about a quarter of the steps in the line you have. X0X calls this
  MUTATE.

The knobs set what the next line will be like. They don't change the line you're hearing, so your
own edits are safe until you press OCT+ or OCT-. If you've changed the knobs since the last line,
the screen shows NEW LINE with a star.

There are two pages. Press ARP again, or turn SELECT, to switch between them.

- GENERATE has DENS (how many steps play), ACCENT (how many are accented), SLIDE (how many slide)
  and OCTS (how many octaves the line covers, from 1 to 3).
- SCALE has ROOT, SCALE (minor, Phrygian, harmonic minor, minor pentatonic, Dorian or major) and
  OCTAVE. It also has MUTATE, which makes TB-3PO change the line by itself every 1 to 16 bars, or
  never.

Every line has a number called a seed, which you see on the screen. The same seed and settings
always give the same line. Schwung's TB-3PO module writes the same lines.

To edit the line by hand, press SEQ. To change its sound, press EDIT.

---

## 8. Break

The break is a drum loop cut into eight slices. X0X plays the slices in a new order as it goes.

![The BREAK screen: the loop's waveform cut into 8 slices, the one playing highlighted, all 8 ON; A 909 GR, B 909 FL, PLAYING A. The P1 LOOPS knobs: LOOP A 909 GR, LOOP B 909 FL, B CHANCE 0%, PITCH 0.](img/screen-break.png "The break, slice 5 playing")

### Choose when it plays

The white keys are the steps. Press one to have the break play there, and tap it again to stop it
there.

### Play the slices yourself

Hold black keys 1 to 8 to play the slices. Hold black key 9 to play backward, 10 to play at half
speed and 11 to stutter. When you let go, X0X goes back to choosing the slices.

### Put a slice on a step

Hold a white key and press black key 1 to 8. That step now always plays that slice of loop A. Its
box shows the slice's number. Do the same again to let X0X choose for that step.

This way you can fix the kick and snare where you want them, and let X0X play with the rest.

### Choose how much it jumps around

Press SEQ. There are two pages, GROOVE and RETRIG.

- COMPLEXITY (CMPLX on the screen) is the main one. It sets how often X0X jumps to a different
  slice. At 0, the loop plays straight, and ROLL and FILL do nothing. They reach their full effect
  when COMPLEXITY is at 25%, so a lower setting stays close to the loop.
- ANCHOR sets how strongly the kick and snare stay on beats 1 and 3.
- ROLL sets how often a slice repeats or moves to the one beside it.
- FILL sets how wild the last bar of a phrase gets.
- RETRIG 2X, 3X, 4X and 8X (RTG on the screen) set the chance, in each bar, that one beat stutters
  at that speed.

Press SEL for three more. PHRASE sets how long a phrase is: 2, 4, 8 or 16 bars, or off. A LENGTH
and B LENGTH set how often X0X chooses a new slice, from every quarter of a bar to every 8 bars.

### Choose the loops

Press EDIT. The break uses two loops, LOOP A and LOOP B. B CHANCE sets how likely it is to switch
to loop B in the last bar of a phrase. If PHRASE is off, it can switch in any bar.

Loops follow the tempo by playing faster or slower, so their pitch goes up and down with it, as on
a sampler. Use PITCH to raise or lower it from there.

Press EDIT again for FILTER and LEVEL. FILTER is off in the middle. Turn it left to take away the
highs, or right to take away the lows. With the lows gone, you keep the loop's hats and can let
the 909 or 808 play the kick and snare.

X0X comes with two loops, 909 GR and 909 FL, which were made with its own 909. Your own loops come
after them.

The steps, slices and loops are saved with the pattern. To set the break's level, pan, reverb and
delay, press LFO until you see PARTS and press black key 5.

### Your own breaks

Connect your FM-1 and open the [break loops page](https://charlesvestal.github.io/fm1-x0x/breaks/)
in Chrome or Edge. The loops you load are called BR1, BR2 and so on, and come after X0X's own.
There's room for about 21 seconds, or around nine one-bar loops.

<details><summary>From the command line</summary>

With the FM-1 connected, run:

```
python3 tools/upload_breaks.py --bars amen.wav think.wav funky.wav ...
```

`--bars` keeps one bar of each file. Without it, each file is sent whole. Uploading replaces all
your loops. `--dry-run FOLDER` shows what would fit, without the FM-1. If you have
schwung-breakbeat next to X0X, `--bbgen` sends BB Gen's classic breaks. To build loops into the
firmware itself, see BUILDING.md.

</details>

---

## 9. Patterns

X0X has 32 patterns. Use them for the different sections of your music: a beat, the same beat with
a fill, a breakdown. A pattern repeats until you choose another.

![HOME, pattern P1 at 125 BPM: a row of pattern slots, then a line of steps for each part: 909, 808, 303A, 303B and BRK. The PERFORM knobs: TEMPO 125 bpm, SWING 50%, FILTER OFF, PUMP 4.0 dB.](img/screen-home.png "HOME")

Press **HOME** to see them. Each box is a pattern, and each white key is a box. You see patterns 1
to 16 first. Press OCT+ for 17 to 32 and OCT- to go back.

The lines in a box show which parts have notes in that pattern. A line is bright if its part is
playing that pattern now.

### Make a second pattern

The quickest way is to copy the first one and change it:

1. Hold SAVE. The top line says P1 COPIED.
2. Press white key 2. The top line says P1 PASTED TO P2. Let go of SAVE.
3. Press HOME, then press white key 2. You're now on pattern 2.
4. Turn ALGORITHM to the part you want to change, press EDIT and change its steps.

Pattern 1 stays as it was. To start from nothing instead, leave out the copy: press HOME and press
the white key of an empty pattern.

Copying takes all five parts, each from the pattern it's playing, with their knob motion. If the
pattern you're copying to already has notes, X0X asks first. To copy to patterns 17 to 32, press
OCT+ while you hold SAVE.

### Switch patterns

- On HOME, press a white key or turn PRESETS.
- On any other screen, hold HOME and press a white key.
- From another device, send a Program Change (see [Program Change](#program-change)).

While X0X plays, the new pattern starts at the end of the bar, so you can press the key early.
While it's stopped, the pattern changes right away.

### Change the pattern of one part

Each part can play a different pattern. For example, the drums can play pattern 7 while the 303s
play pattern 3.

Choose the part with ALGORITHM, press SEQ or EDIT and turn PRESETS. Only that part changes. It
starts from step 1, and the other parts carry on.

To bring all five parts back together, press a white key on HOME.

### Play several patterns in a row

On HOME, hold the white key of the first pattern and press the key of the last one. For example,
hold white key 1 and press white key 4. X0X plays patterns 1, 2, 3 and 4, a bar each, and then
starts again. This is called a chain. To end it, press a single white key.

A chain always plays from the lower number to the higher one. To choose your own order, or to play
a pattern for more than one bar, make a [song](#s10).

### Clear a pattern

To clear one part, go to its screen, hold SAVE and press REC. X0X asks first. This clears only the
pattern the part is playing.

To clear all five parts, press GLO and choose CLEAR PATTERN.

### What a pattern holds

A pattern holds each part's steps, length and rate. It also holds the break's settings, the swing,
the knob motion, the p-locks and the probabilities.

It doesn't hold the sounds, the effects or the mix. If you change the 303's CUTOFF, it changes in
every pattern. To have a sound change with the pattern, record [knob motion](#knob-motion) or use
[p-locks](#p-locks).

### Mute parts

On HOME, press black keys 1 to 5 to mute the 909, 808, 303A, 303B or the break. Press the key
again to bring the part back. X0X doesn't save these mutes, but you can write mutes into a song.

### Tempo and swing

HOME's four knobs are there for playing live: TEMPO, SWING, FILTER and PUMP. FILTER and PUMP are
the same as on the [master](#s14).

SWING delays every second 16th note in all the parts. 50% is straight and 75% is the most. Each
pattern has its own swing, stored with the 909's steps.

To tap the tempo, hold HOME and tap SEQ in time with the beat. The third tap sets the tempo. Keep
tapping, and it follows your last four taps. Pause for two seconds to start over.

<details><summary>More about tapping the tempo</summary>

One or two taps change nothing, so pressing SEQ by accident does no harm.

While X0X plays, each tap from the third on also lines the beat up with you. Every part jumps to
the nearest quarter note and plays on from there. If your tap is a little late, X0X goes back to
the beat it just passed. If it's a little early, X0X skips ahead to the next one. If you tap just
before the end of the bar, the bar ends on your tap and the next pattern, or the song's next bar,
comes in.

Tapping does nothing while X0X follows an external MIDI clock, because the clock sets the tempo.

</details>

### Parts of different lengths

You can set a LENGTH for each drum machine and each 303 on its SEQ screen. If the lengths are
different, the parts drift against each other and the music takes longer to repeat. The 909's
length sets how long a bar is.

---

## 10. Song

Use a song to play your patterns in an order you choose. A song is a list of up to 192 bars. For
each bar, you choose the pattern each part plays and the parts that are muted.

![The SONG screen, song S3 at 120 BPM: bar 1 plays P1 on all five parts, bar 2 P2 (303B P5), bar 3 P1 with the 808 silent, and bar 4 is END; bar 3 is playing. The BAR knobs: BAR 1, 303B P1, BREAK P1, REPEAT x1.](img/screen-song.png "SONG")

Press HOME until you see the SONG screen. From any other screen, that's twice. Press HOME again to
go back to the patterns.

### Write a song

Press a white key for each bar. For example, press 1, 1, 1, 2 for three bars of pattern 1 and one
bar of pattern 2. Each key fills the selected bar and moves on to the next. At the end of the
song, it adds a bar.

### Play it

Press PLAY on the SONG screen. The song starts at the selected bar and goes back to the start when
it reaches the end.

You can go to other screens while it plays, to mute parts or change sounds. The top line shows S
and the number of the bar.

X0X plays the song only if you start it from the SONG screen. If you press PLAY on any other
screen, it plays the pattern. The top line shows S for the song and P for a pattern.

### Change a bar

Turn KNOB 1 to select the bar. Then:

- Press a white key to change the pattern of all five parts.
- Turn the other knobs to change the pattern of one part. Turn SELECT for the rest of the parts.
- Press black keys 1 to 5 to mute parts in that bar.
- Turn SELECT to the second page and turn REPEAT to play the bar up to 8 times. The row then ends
  in x2 to x8.

Press SEL for INSERT BAR, DELETE BAR, LENGTH and CLEAR SONG.

### Record a song as you play

1. Turn KNOB 1 to the bar you want to start from.
2. Press REC, then press PLAY.
3. Switch patterns and mute parts as you like. X0X writes each bar into the song as it goes by.

If you play past the end, the song gets longer. Recording replaces what was in those bars before.

---

## 11. Recording

Press REC to turn recording on, and press it again to turn it off. What X0X records depends on the
part and on whether it's playing.

| To record | Do this |
|---|---|
| drums | Turn REC on, press PLAY and play the black keys. You always hear them while REC is on. Hold ENV for accents. |
| a 303, live | Turn REC on, press PLAY and play the keys. |
| a 303, step by step | Stop X0X and turn REC on. Each key you press fills the next step, starting from step 1. |
| MIDI notes | Turn REC on, press PLAY and play X0X over MIDI (see [Record MIDI notes](#record-midi-notes)). |
| knob moves | Turn REC on, press PLAY and turn any sound knob (see [Knob motion](#knob-motion)). |
| a song | Go to the SONG screen, turn REC on and press PLAY (see [Song](#s10)). |

When you record a 303 step by step:

- Hold ENV and press a key for an accent.
- Hold LFO and press a key for a slide.
- Hold ENV and press OCT- or OCT+ for a rest.
- Hold LFO and press OCT- or OCT+ for a tie.

---

## 12. Knob motion, p-locks and probability

These three ways of changing a pattern as it plays are all saved with the pattern.

### Knob motion

![The 303A screen playing a recorded cutoff sweep: a dot beside CUTOFF marks its motion, and it reads 18; RESO 100, ENVMOD 85, DECAY 64.](img/screen-motion.png "A recorded cutoff sweep playing")

To record a knob, press REC, press PLAY and turn any sound knob. Press REC again when you're done.
X0X plays the movement back every time the pattern repeats. It glides from step to step, and fills
short gaps so a slow sweep sounds smooth.

To clear a knob's motion, hold SAVE and turn the knob.

- A knob with motion has a dot in its corner, and its ring moves as the recording plays.
- On steps where you didn't move the knob, it plays at its own setting.
- If you turn the knob while REC is off, you take over until the pattern has gone around once.
  Then the recording plays again.
- When you stop, every knob goes back to its own setting.
- A 303's knobs are recorded into that 303's pattern. The effects and the master are recorded into
  the 909's pattern. If you copy or clear a pattern, its motion goes with it.

### P-locks

Use a p-lock to give one step its own sound. You can tune one kick higher, open the filter on one
303 note or raise the pitch of the break for one step.

On EDIT, hold a step and turn a sound knob. That step plays the new value, and the other steps
stay as they were. If the step was empty, it turns on when you press it.

While you hold the step, the tag says P-LOCK STEP 5, the knobs show that step's values, and an
amber dot marks the knobs you've locked. If X0X is stopped, you also hear the step.

To clear a lock, hold the step, hold SAVE and turn the knob.

P-locks work on EDIT only. On SEQ, holding a 303 step and turning the knobs changes its note.

### Probability

To make a step play only some of the time, hold it on SEQ or EDIT and turn SELECT. You can set the
chance from 100% down to 5%. The top line shows it, for example STEP 5: 50%. At 50%, the step
plays about every other time.

Keep turning past 5% to make the step play on certain repeats. These are called **cycles**, and
there's nothing random about them. A step at 1:4 plays on the first of every four times through
the pattern. A step at 2:4 plays on the second. The cycles go from 1:2 to 8:8.

Each part counts its own repeats. It starts again from 1 when you press PLAY or when the part
changes pattern.

- On the 909 and 808, each drum on a step has its own chance, so you can set the kick and the hat
  separately.
- On a 303, a step that doesn't play is a rest.
- A drum hit that doesn't play sends no MIDI note.

### Good to know

- A step with a p-lock or a probability has a small notch on the grid.
- If you lock a knob on two steps next to each other, it glides from one value to the other.
- All your patterns together have room for 160 recorded or locked knobs. Each setting you lock in
  a part's pattern counts as one, however many steps use it. So does each drum's, 303's or break's
  probability. When there's no more room, the top line says MOTION FULL.

---

## 13. Effects

X0X has one reverb and one delay, and all the parts share them. You choose how much of each part
goes to them.

![The FX screen: REVERB and DELAY sends for 909, 808, 303A, 303B and BRK as bars; DELAY 1/8. TAPE, FEEDBACK 40%, REVERB 57. The REVERB knobs: DECAY 73, TONE 57.](img/screen-fx.png "FX")

To add reverb or delay to a part, press LFO until you see PARTS. Press a black key to choose the
part, and turn KNOB 3 (REV) or KNOB 4 (DLY). For a single drum, do the same on 909 MIX or 808 MIX.

To change the reverb and the delay themselves, press FX. The screen shows how much each part
sends. There are two pages:

- REVERB has DECAY and TONE. It's a smooth, wide stereo reverb.
- DELAY has TIME, FEEDBACK, TONE and TAPE. TIME is a note value, from a 1/32 note to a dotted half
  note. With TAPE all the way left (DIGI), you get a clean 12-bit digital delay. Turn it up for a
  tape delay that wobbles, distorts and wears out more as you go. With a lot of feedback, it can
  keep feeding itself.

Press SEL and look under MORE for each effect's low cut and return level, and for PING WIDTH. PING WIDTH
makes the echoes bounce between left and right. At 0 it's off, and at 127 the bounce is widest. A
new project starts at 20, which is a narrow bounce.

---

## 14. Mix and master

![The MIX screen with the compressor pumping: the output's waveform, a gain reduction meter (GR), COMP -14dB, PUMP 11.5dB, AUDIO LOAD 0%. The MASTER knobs: DRIVE 41, COMP 78%, PUMP 11.5 dB, FILTER OFF.](img/screen-mix.png "MIX, with the compressor pumping")

Press LFO to open the mixer. Press it again, or turn SELECT, to go through its four pages:

- **PARTS** has a level and a meter for each part. Press black keys 1 to 5 to choose the 909, 808,
  303A, 303B or the break. Use the knobs to set its LEVEL, PAN, REV and DLY.
- **909 MIX** and **808 MIX** show the level of every drum. Press a black key to choose a drum,
  and use the knobs to set its LEVEL, PAN, REV and DLY.
- **MASTER** works on the whole mix. The screen shows the level over the last couple of seconds,
  so you can see what the compressor and the pump do.

To mute a channel, hold HOME and press its black key. Do it again to bring it back. This mutes a
part on PARTS, and a drum on 909 MIX and 808 MIX. The key of the channel you chose is bright, and
it blinks while the channel is muted. Other channels are dim, or dark if they're muted.

Turn ALGORITHM to go straight to a part's page. You get 909 MIX or 808 MIX for the drum machines,
and PARTS for the 303s and the break.

### The master

| MASTER | What it does |
|---|---|
| DRIVE | Adds distortion to the whole mix. It's the same drive as the 909's. |
| COMP | Compresses the mix. It's off at 0. As you turn it up, it squeezes harder and makes up the lost volume. X0X starts at about three quarters, which is a hard squeeze. |
| PUMP | Ducks the whole mix on each kick, by up to 24 dB, and lets it swell back up. Accented kicks duck it more. It works with COMP at 0 and even with the kick muted, so you can pump to a kick you don't hear. |
| FILTER | Filters the whole mix. It's off in the middle. Turn it left for a low-pass, which takes away the highs, or right for a high-pass, which takes away the lows. |

The red bar on the right of the screen shows how much the compressor is turning the mix down.

PUMP follows the 909's kick, the 808's or both. To choose, press SEL and set PUMP BY.

> **X0X starts with a loud big beat mix.** The break is up front with the 909 kick under it, the
> 303s go through RAT distortion and a tape delay, and the clap has reverb. For a clean mix, set
> COMP and PUMP to 0.

<details><summary>The master in detail</summary>

Press SEL and look under MORE. The compressor has these settings:

- THRESH, from -48 to 0 dB
- RATIO, from 1:1 to 20:1, and INF
- ATTACK, from 0.1 to 100 ms
- RELEASE, from 10 to 1500 ms
- MAKEUP, from 0 to 24 dB
- MIX, from dry to fully compressed, for parallel compression

You'll also find PUMP BY, the filter's RESO, and the drive's DIST type, GLUE compressor and
VOLUME. LIMIT keeps the output from clipping, so leave it on.

COMP sets THRESH, RATIO and MAKEUP together. At three quarters, that's 4:1 from -24 dB with +16 dB
of makeup. If you turn COMP or FILTER after you've changed their details, X0X sets the details
again.

</details>

---

## 15. Settings and saving

![The GLOBAL list: CLOCK OUT ON (highlighted), NOTES OUT OFF, 909 MIDI CH 10, 808 MIDI CH 11, 303A MIDI CH 2, 303B MIDI CH 3.](img/screen-global.png "GLOBAL")

Press GLO to open the settings. Turn SELECT to move through the list and ALGORITHM to change a
value.

| Setting | What it does |
|---|---|
| CLOCK OUT | Sends MIDI clock, start and stop. |
| NOTES OUT | Sends the patterns out as MIDI notes. |
| 909 … BREAK MIDI CH | Sets each part's MIDI channel, for notes and CCs in both directions. Choose 1–16, or OFF to ignore MIDI for that part and send none. |
| CC OUT | Sends knobs as MIDI CCs. OFF (the default) sends none. KNOBS sends the knobs you turn. ALL also sends what knob motion and p-locks play. See [MIDI CC](#midi-cc). |
| MIX MIDI CH | Sets the MIDI channel for the mixer's levels, the effects and the master: 1 (the default) to 16, or OFF. |
| PC IN CH | Sets the MIDI channel X0X takes Program Changes on, 1–16, so another device can switch its patterns. OFF (the default) ignores them. See [Program Change](#program-change). |
| OUTPUT | NORMAL, or LOUD for 6 dB more from the headphones, the line out and USB audio. Use LOUD if your headphones are too quiet. Keep the master's LIMIT on so it doesn't clip. |
| USB AUDIO | With FOLLOWS KNOB (the default), the MASTER knob also sets the level of USB audio. With FULL, USB audio stays at full level, so you can record with the speaker turned down. |
| LIGHTS | ON lights the keys, and lights the buttons dimly so you can read them. KEYS lights only the keys. OFF turns both off. |
| KEY SOUND | With STOPPED (the default), you don't hear a drum when you choose it, or a 303 step when you change it, while X0X plays. With ALWAYS, you do. You always hear them while REC is on, and you always hear the 303 when you play it from the keys. |
| THEME | Sets the screen's color: green, amber, cyan, red or mono. |
| SAVE PROJECT | Saves everything. |
| AUTOSAVE | With ON (the default), X0X saves by itself when it's stopped and you haven't touched anything for four seconds. With OFF, it saves only when you press SAVE. |
| CLEAR PATTERN | Clears all five parts of the current pattern. |
| FACTORY RESET | Brings back the factory sounds and clears the patterns, the song and the knob motion. The project you saved stays until you save over it. |
| PERFORMANCE | Shows how hard the FM-1 is working (see below). |
| 2ND CORE | With ON (the default), X0X uses both of the FM-1's processor cores. With OFF, it uses one. A change takes effect the next time you switch on. If X0X crashes with two cores, it sets this to OFF by itself. |
| ABOUT X0X | Shows the version, how full the pattern memory is (MEM) and the audio load. |
| BATTERY | Shows the battery's charge: FULL, 2/3, 1/3 or EMPTY. It says USB POWER while a computer powers the FM-1. |

### Saving

Press SAVE to save the sounds, all 32 patterns, the song, the knob motion, the tempo and the
settings.

X0X also saves by itself. When it's stopped and you haven't touched anything for four seconds, it
saves and says AUTOSAVED. You can turn this off with GLO > AUTOSAVE.

A small gray dot at the top right of the screen means you have changes that aren't saved yet. You
lose them if you switch off.

> **X0X can't save while it plays.** Saving would interrupt the sound. If you press SAVE while it
> plays, it says SAVES WHEN STOPPED and saves when you stop.

<details><summary>How much fits</summary>

Empty steps take almost no room, so most projects use a small part of the memory. To see how much
yours uses, press GLO, choose ABOUT X0X and read MEM.

If a project gets too big, X0X says MEMORY FULL: NOT SAVED and keeps the last version you saved.
To make room, clear patterns you don't need.

Projects from earlier versions still load. Their steps are on 1–32 and their patterns on 1–16.

</details>

<details><summary>How hard the FM-1 is working</summary>

Press GLO and choose PERFORMANCE. The page shows the audio load and its peak, any dropouts, and
how much of the processor each part uses. It updates every second.

To measure your FM-1, press SEL and choose RUN PERF TEST. X0X plays three patterns of its own for
about 15 seconds, from a simple loop to the busiest it can be. Then it puts your project back as
it was and shows the results. Press HOME or PLAY to stop the test early.

**When X0X gets close to the limit**, it makes the sound a little simpler so it doesn't drop out.
Bright 303 notes get slightly grittier, and 808 sounds end a little sooner. GUARD lights up in
amber next to the audio load, and goes off after three quiet seconds. The page counts how often
this has happened, for example GUARD 3x.

**X0X uses both of the FM-1's processor cores.** The 808 and the break run on the second one. The
top right of the page says 2 CORES. In the 808's row, you see how long the first core waits for
the second. On one FM-1, the test's three patterns took 43%, 83% and 115% on one core, and 39%,
54% and 68% on two.

On some FM-1s, the second core misreads its data. X0X notices the first time and carries on with
one core, and the page says 1 CORE: BAD READS in red. Everything still works, but the busiest
patterns may drop out.

If X0X crashes while it uses both cores, it restarts with one and sets GLO > 2ND CORE to OFF. The
page then says 1 CORE (GLO). To try two cores again, set 2ND CORE to ON, switch the FM-1 off and
switch it on. If X0X crashes while starting, it also uses one core for the next start.

**The voltages** under the cores are the ones X0X runs the processor at: 1.38 / 1.60V, the same as
M-VAVE's own firmware. The FM-1 starts up lower, at 1.26 / 1.40V. At those voltages, some FM-1s
misread their memory when both cores are busy.

**After a crash**, X0X shows a red screen for a few seconds and starts again. The performance page
keeps the crash's numbers in red at the bottom (CRASH PC … RA …, EMU … DBG …) until you switch
off.

If you report a crash, send a photo of those numbers. If you report a dropout, send a photo of the
test results and one of the pattern.

KNOB 1 turns on some extra counters (STALLS). They're experimental. If the FM-1 misbehaves with
them on, switch it off and on again.

</details>

### Back up your project

X0X holds one project. To keep more than one, or to keep yours while you try another firmware,
save it to a file on your computer. Connect the FM-1 by USB and open the [backup
page](https://charlesvestal.github.io/fm1-x0x/backup/) in Chrome or Edge.

**To back up**, stop X0X and press Back up on the page. You get an .x0b file in your downloads. It
holds the sounds, all 32 patterns, the song, the knob motion, the tempo and the settings. You can
back up while X0X plays too, but then the file doesn't have the changes you haven't saved yet.

**To restore**, stop X0X, choose the file on the page and press Restore. The FM-1 asks RESTORE
FROM USB? Press SEL to restore, or HOME to keep what you have. The backup replaces the project on
the FM-1 and loads right away. X0X checks the whole file before it changes anything.

The file doesn't hold your own break loops. Keep their WAV files, and load them again on the
[break loops page](https://charlesvestal.github.io/fm1-x0x/breaks/).

You can restore a backup from an earlier version of X0X in a later one.

<details><summary>From the command line</summary>

With the FM-1 connected, run:

```
python3 tools/x0x_backup.py backup my-song.x0b
python3 tools/x0x_backup.py restore my-song.x0b
```

`python3 tools/x0x_backup.py info my-song.x0b` shows what a backup holds. The files are the same
as the ones the backup page makes.

</details>

---

## 16. MIDI and USB audio

### MIDI notes and clock

Connect the FM-1 by USB, and it shows up as a MIDI device called "X0X FM-1". You can also use its
TRS MIDI IN jack. X0X treats both the same way.

Each part listens on its own channel. These are the defaults:

| Input | What it plays |
|---|---|
| Channel 10 | The 909, with General MIDI drum notes: 36 kick, 38 snare, 41, 45 and 50 toms, 37 rim, 39 clap, 42 closed hat, 46 open hat, 49 crash, 51 ride. |
| Channel 11 | The 808, with the same notes, plus 56 for the cowbell and 49 for the cymbal. |
| Channel 2 | 303A. Overlapping notes slide, and a velocity of 100 or more plays an accent. |
| Channel 3 | 303B, in the same way. |
| Channel 4 | The break. Notes 36–43 play slices 1–8. |
| Clock | X0X follows a MIDI clock by itself, and goes back to its own tempo half a second after the clock stops. Start, Stop and Continue work too. |

To change a part's channel, press GLO and turn to 909 MIDI CH and the settings after it. Set a
part to OFF if another device sends notes on its channel that you don't want X0X to play.

X0X can send MIDI too. Set CLOCK OUT to ON to send clock, start and stop. Set NOTES OUT to ON to
send the patterns as notes, each part on its own channel.

While X0X follows an external clock, the tempo on the top line is an average over about a second.

### Record MIDI notes

Turn REC on, press PLAY and play the 909, the 808 or a 303 over MIDI. X0X writes each note into
the pattern its part is playing, on the step where you play it. You can record several parts at once,
whatever part is on screen.

- A 303 note lasts as long as you hold it. Overlapping notes slide.
- On a 303, a velocity of 100 or more writes an accent.
- On a drum machine, hold ENV to write an accent, as with the keys. An accent applies to every drum
  on that step.
- With X0X stopped and REC on, each note fills the next step of the 303 on screen.

X0X doesn't record MIDI notes for the break, or on the SONG screen. If NOTES OUT is on too, make sure
your DAW doesn't send X0X's notes back while you record, or they're written again.

### Program Change

X0X can switch patterns along with another device, such as a drum machine that sends a Program
Change when its pattern changes. Press GLO and set PC IN CH to the channel it sends them on.

Program Change 0 plays pattern 1, 1 plays pattern 2, and so on up to 31, which plays pattern 32.
X0X ignores higher numbers and other channels. Some devices show these numbers starting from 1.

A Program Change works like turning PRESETS on HOME. All five parts switch at the end of the bar, or
right away when X0X is stopped. If you were playing several patterns in a row, that ends.

- If the other device also sends Program Changes for its kits, as a TR-8S does, send those on a
  different channel.
- A drum machine often sends its notes on the same channel. If you don't want X0X's 909 to play or
  record them, set 909 MIDI CH to OFF.
- While a song plays, and on the SONG screen, the song chooses the patterns, so X0X ignores Program
  Changes. While you record a song, they're recorded as pattern changes.

### MIDI CC

You can turn X0X's knobs from a MIDI controller. Each part takes CCs on the same channel as its
notes. The mixer, the effects and the master use MIX MIDI CH, which is channel 1 by default.

A CC works just like turning the knob, whatever screen you're on. If REC is on while X0X plays,
the movement is recorded as knob motion. If the knob already has motion, the CC takes over until
the pattern has gone around once. You can undo a whole sweep in one go.

You can't change which CC sets which knob. The first banks match CTL-1's, so you can use CTL-1
without setting anything up.

On a part's channel (909 on 10, 808 on 11, 303A on 2, 303B on 3, the break on 4):

| CC | 303A and 303B | 909 and 808 | Break |
|---|---|---|---|
| 7, 10, 91, 93 | The part's level, pan, reverb send and delay send | The same | The same |
| 16–19 | CUTOFF, RESO, ENVMOD, DECAY | | 16 FILTER, 17 LEVEL, 18 PITCH |
| 20–23 | ACCENT, WAVE, DRIVE, SLIDE | 20–30: TUNE of tracks 1–11 | |
| 24–27 | TUNE, VOLUME, DRVTYP, ACCDEC | | |
| 74, 71, 75 | CUTOFF, RESO, DECAY again (taken in, never sent) | | 74: FILTER again |
| 70–80 | | DECAY of tracks 1–11 | |
| 102–112 | | LEVEL of tracks 1–11 | |
| 12 | | The kit's ACCENT | |

The drum tracks count in screen order. On the 909 that's BD, SD, LT, MT, HT, RS, CP, CH, OH, CR,
RD, and on the 808 BD, SD, LT, MT, HT, RS, CP, CB, CY, OH, CH. The 909 clap's DECAY is its TAIL.
The 909 rim shot has no DECAY, so CC 75 does nothing on channel 10.

On MIX MIDI CH:

| CC | What it sets |
|---|---|
| 16–19 | The MASTER page: DRIVE, COMP, PUMP, FILTER (64 is off) |
| 74, 71 | The master's FILTER again, and its RESO |
| 20, 21 | The reverb's DECAY and TONE |
| 22–25 | The delay's TIME, FEEDBACK, TONE and TAPE |
| 102–106 | The level of the 909, 808, 303A, 303B and break |

A switch such as WAVE changes at 64. CC 120 (all sound off) and CC 123 (all notes off) on a part's
channel let go of the notes that MIDI is holding there.

### Send CCs from X0X

Press GLO and set CC OUT. With KNOBS, X0X sends a CC each time you change a knob by hand, on a
page or in a list. With ALL, it also sends what knob motion and p-locks play, so your patterns can
move the knobs on another synth.

When a project loads, and after an undo or a redo, X0X sends every knob once. A controller with
LED rings then shows the right values.

<details><summary>More about the CCs X0X sends</summary>

X0X never sends back a CC it received, so a DAW that echoes MIDI doesn't cause a loop. With ALL,
X0X ignores a CC that comes back with the value it just sent.

A part's level goes out twice: as CC 7 on the part's channel, and as CC 102–106 on MIX MIDI CH.

Knob motion and p-locks send at most 4 CCs every 6 ms, and only when there's room left after the
notes. A busy pattern never loses a note to its CCs.

</details>

### USB audio

Over the same USB cable, the FM-1 is also an audio input on your computer. It's called "X0X FM-1",
and you don't need a driver. It sends what you hear in the headphones, in stereo at 44.1 kHz.

Record it in any audio app, or listen to it live through one. It stays in time with the computer,
so it doesn't drift or drop out. You may hear a click when an app first opens the input.

The MASTER knob changes the level you record. To record at full level whatever the knob says,
press GLO and set USB AUDIO to FULL.

### Screen reader

X0X can send its screen to a screen reader. Connect the FM-1 by USB, open the [FM-1 Screen
Reader](https://charlesvestal.github.io/fm1-reader/) in Chrome or Edge and click Connect.

It reads the page you're on, its knobs and their values as you turn them. It also reads lists,
help cards, questions, messages, the steps you turn on or off, and play and stop. In a list, it
says where you are, for example "clock out on, 1 of 23". It uses whole words: "bass drum tune 37",
not "BD TUNE 37".

The page can speak with its own voice, and you can set the speed and pitch. Or it can pass
everything to your own screen reader, such as VoiceOver, NVDA, JAWS or TalkBack. Press W to hear
the whole screen again.

The FM-1 sends nothing until the page connects, so this doesn't get in the way of a DAW on the
same cable.

---

## 17. Troubleshooting

### A part makes no sound

- Press HOME and look at the part's row. If it's muted, press its black key (1 to 5) to bring it
  back.
- Press LFO and go to PARTS. Choose the part with its black key and check that LEVEL is up.
- Check that the part has steps in the pattern it's playing. Its pattern can be different from the
  other parts' (see [Change the pattern of one part](#change-the-pattern-of-one-part)).

### The white keys don't write steps

The keys work differently on some screens. On HOME, they choose patterns. On SONG, they write
bars. On a 303, they play notes while REC or FREE PLAY is on. Press SEQ or EDIT to get back to the
steps, and look at the bottom line of the screen, which says what the keys do.

### A button or knob does the wrong thing

Calibrate the FM-1. Hold OCT- and OCT+ while you switch it on. The screen asks you to press each
button and turn each knob in turn.

### X0X crashes

X0X shows a red CRASH screen and restarts by itself after a few seconds. When it starts, it shows
RESTARTED AFTER A CRASH and an address (PC ...) for a moment. If you report the problem, send that
address and say what you were doing.

If X0X crashes twice in a row while starting, it starts in SAFE MODE. There's no sound, but USB
works, so you can reinstall X0X or go back to the stock firmware from the web installer. Press
PLAY to try a normal start again. If safe mode fails twice too, the FM-1 goes into its chip's own
update mode, and you need the [rescue script](#recovering-an-fm-1-that-won-t-start).

### Put the FM-1 in update mode

Hold OCT- and OCT+ together for five seconds. A countdown appears. Let go before it ends to
cancel.

<details><summary>Stuck on the start screen after changing BRIGHTNESS (0.9-beta and earlier)</summary>

Versions up to 0.9-beta had a brightness setting that could freeze the FM-1. The setting was
saved, so the FM-1 froze at every start, even after reinstalling. Install 0.10-beta or later from
the web installer. It no longer has the setting, and the FM-1 starts normally.

</details>

### Recovering an FM-1 that won't start

Try the web installer first. If X0X says SAFE MODE, the installer can fix it.

If the screen stays blank and only the red charging light is on, the FM-1 may be in its chip's own
update mode. This can happen if an install was cut short, for example because the cable came out
or the computer went to sleep. Versions before 0.5-beta also went there after two crashes. The web
installer and M-VAVE's updater can't see an FM-1 in this state. On a Mac, you can use a script to
put M-VAVE's firmware back, with your normal USB cable.

You also need the script if you put X0X 1.2.0 on one of the newer FM-1s, sold since autumn 2026
with the UC25HQ80 flash chip. X0X starts on them, but it can't save, and no installer can reach
it. Run the script, then install X0X 1.2.1 or later, which works on these FM-1s.

Open Terminal, paste this line and press Return:

```
bash -c "$(curl -fsSL https://raw.githubusercontent.com/charlesvestal/fm1-x0x/main/tools/fm1_rescue.sh)"
```

1. If a window asks you to install the command line developer tools, click Install. When it has
   finished, paste the line again.
2. If it asks for a password, type your Mac password and press Return. Nothing shows as you type.
3. When it says it's waiting, plug the FM-1 in and switch it on. It crashes and goes blank, and
   the script finds it. If X0X starts normally instead, hold OCT- and OCT+ until the countdown
   ends and the screen goes black.
4. The script checks the chip and saves a backup of the FM-1's memory in the `fm1-rescue` folder
   in your home folder. Then it asks before it writes anything. Type **yes** and press Return.
5. Leave everything plugged in until it says it's restarting the FM-1. The FM-1 starts with
   M-VAVE's firmware, and you can install X0X again from there.

You can run the script again as often as you need. If it fails, copy everything in the Terminal
window and [open an issue](https://github.com/charlesvestal/fm1-x0x/issues).

If the FM-1 never shows up at all, Felucca's
[FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter) can still reach it. It's a
small RP2040 board that you wire to the USB lines.

<details><summary>What the script does</summary>

It downloads M-VAVE's FM-1 firmware (V16, and V15 from the Internet Archive) and JieLi's flash
loader, and checks that they're the right files. It puts back the version that matches the
bootloader your FM-1 already has. To go from V15 to V16 after that, use M-VAVE's M-UPGRADE.

It writes only the firmware area of the memory, never the bootloader or the FM-1's own settings,
and it checks everything it writes.

</details>

---

## 18. Parameters

Drum settings go from 0 to 127. DIST chooses the kind of distortion: DIODE, CLIP, SAT, BFZ, PDIST,
FOLD or CRUSH. PAN goes from L64 through C (the middle) to R63.

Each drum's Level, Pan, Rev and Dly are on the mixer (909 MIX and 808 MIX). Its Drive and Dist are
in SEL's list. The rest are on its EDIT pages.

<details><summary>909 tracks</summary>

| 909 track | Settings |
|---|---|
| BD | Tune, Attack, Decay, Level, Pitch depth, Pitch, Drive, Dist, Rev, Dly, Pan |
| SD | Tune, Tone, Snappy, Decay, Level, Drive, Dist, Rev, Dly, Pan |
| LT, MT, HT | Tune, Decay, Level, Attack, Drive, Dist, Rev, Dly, Pan |
| RS | Level, Tune, Drive, Dist, Rev, Dly, Pan |
| CP | Level, Tune, Tail, Drive, Dist, Rev, Dly, Pan |
| CH, OH | Decay, Level, Tune, Drive, Dist, Rev, Dly, Pan |
| CR, RD | Tune, Level, Decay, Drive, Dist, Rev, Dly, Pan |
| KIT | Accent (how much louder accented steps are) |

</details>

<details><summary>808 tracks</summary>

| 808 track | Settings |
|---|---|
| BD | Level, Tone, Decay, Tune, Attack, Drive, Dist, Rev, Dly, Pan |
| SD | Level, Tone, Snappy, Tune, Decay, Drive, Dist, Rev, Dly, Pan |
| LT, MT, HT | Level, Tune, Decay, Sound, Drive, Dist, Rev, Dly, Pan |
| RS | Level, Tune, Decay, Sound, Drive, Dist, Rev, Dly, Pan |
| CP | Level, Tune, Decay, Attack, Sound, Drive, Dist, Rev, Dly, Pan |
| CB, CH | Level, Tune, Decay, Drive, Dist, Rev, Dly, Pan |
| CY, OH | Level, Decay, Tune, Drive, Dist, Rev, Dly, Pan |
| KIT | Accent |

</details>

<details><summary>303</summary>

| 303 setting | Range |
|---|---|
| Cutoff, Reso, EnvMod | 0–127 |
| Decay | 200–2000 ms |
| Accent | 0–127 |
| Wave | Saw or square |
| Tune | A from 400 to 480 Hz; the middle is 440 Hz |
| Volume | 0–127 |
| Drive, Drive type | Off, soft or RAT |
| Slide | 2–360 ms |
| Accent decay | 30–3000 ms |

</details>

<details><summary>Break</summary>

| Break setting | Range |
|---|---|
| Complexity, Anchor, Roll, Fill | 0–100 |
| Retrig 2x, 3x, 4x, 8x | 0–100 |
| Phrase | Off, 2, 4, 8 or 16 bars |
| B chance | 0–100 |
| A length, B length | 1/4, 1/2, 1, 2, 4 or 8 bars |
| Level | 0–127 |
| Pitch | -12 to +12 semitones |
| Filter | LP 100%–1%, OFF, HP 1%–100% |

</details>

<details><summary>Effects and master</summary>

| Effect page | Settings |
|---|---|
| REVERB | Decay, Tone; in the list: low cut, return level |
| DELAY | Time (1/32, 1/16T, 1/16, 1/8T, 1/16., 1/8, 1/4T, 1/8., 1/4, 1/2T, 1/4., 1/2, 1/2.), Feedback, Tone, Tape (DIGI, then tape and its wear); in the list: low cut, return level, ping width (0 = off) |
| MASTER | Drive, Comp, Pump, Filter; in the list: the compressor's details, pump by, resonance, limiter, the drive's type, glue and volume |

The delay follows the tempo, including an external MIDI clock. A delay longer than two seconds
(1/2. below 90 BPM, 1/2 below 60) plays at half that length, which still lands on the beat. With
PING WIDTH above 0, the echoes bounce from left to right, one delay time apart. Delays longer than
one second play in the middle instead.

</details>

---

## 19. Credits

X0X is free software under the GNU General Public License, version 3. If you share the firmware,
you must also share its source code.

- The platform (hardware layer, USB, update loader, installer and storage) comes from **Felucca**
  by Leo Kuroshita, Hügelton Instruments.
- The 909 comes from **9W9** by athousanddetails, which is based on **ER-99** by Matthew Cieplak.
  Its hat and cymbal samples are ER-99's.
- The 808 comes from **8W8** by athousanddetails.
- The reverb is by **luchak**.
- The 303 comes from **schwung-303**, built on Open303 by Robin Schmidt (MIT license), with
  extensions based on jc303 and dm-Rat.
- TB-3PO comes from **schwung-tb3po**, which is a port from the Phazerville Hemisphere Suite.
- The break generator comes from **BB Gen** by mestela, used with permission.
- The fonts are Barlow Semi Condensed and Terminus (SIL Open Font License).

M-VAVE and FM-1 are trademarks of their owners, and TR-808, TR-909 and TB-303 are Roland
trademarks. X0X is not affiliated with M-VAVE, Roland or Hügelton Instruments.

