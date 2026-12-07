# SEED 2

A split keyboard for the M-VAVE FM-1. Pick your scale from a few notes, give each octave its own way of playing,
and record what you play onto the last three keys. Early development: this is the first test build.

## 1. Start: your scale

![Your scale](img/seed2-scale.png)

SEED 2 starts on YOUR SCALE. Play a few notes you like; SEED 2 lists the scales that hold them, the best first, and
uses the first. Play a note again to take it out.

| Knob | Does |
|---|---|
| K1 | the scales that fit (MATCHES) |
| K2 | the root |
| K3 | the scale, by name |

Press **HOME** to play. **Hold GLO** to come back to this page at any time.

## 2. Play: two halves

![Play](img/seed2-play.png)

The keyboard is split in two octaves: **LEFT** is F3 to E4, **RIGHT** is F4 to E5. Each half has its own play mode,
its own sound or MIDI channel, and its own octave.

- **PRESET** turns the left half's mode, **ALGO** the right half's.
- **K1 to K4** change the four settings of the half you played last. The small knobs and the four boxes show them.
- **OCT- / OCT+** move the half you played last.

The screen: the left half on top, the right half under it, each lighting the notes it is sounding (any octave). White keys are white and turn AIR when they play; black keys are INK and turn WATER when they play. Every note of your scale has a small dot (the root's is EARTH). The bass note of the chord has a FIRE line across the bottom of its key. On the chord modes the whole chord of the key you hold stays lit, so an arp or a pattern keeps showing its chord. On NOTES and CHROMATIC the keys follow a chord: the one you hold on the other half; let go, the sequence you have selected while it plays (or the one you started last); with neither, what the other half still sounds. They follow it the way SEED's note keys followed the chords: its bass is EARTH, its other notes WATER, so you see what to play over it; your own notes are AIR.
oval map at the bottom is the FM-1's keyboard: blue the left half, red the right, orange the sequences.

## 3. The modes

| Mode | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| CHORDS | STYLE | SPREAD | INVERT | LOOSE |
| STRUM | STYLE | STRUM time | DIR (up, down, alternate) | HUMAN |
| ARP | STYLE | DIR | RATE | RANGE (octaves) |
| CHORD PAT | PATTERN | STYLE | SPEED | SWING |
| NOTE PAT | PATTERN | SPEED | RANGE | HUMAN |
| NOTES | FIT (all, chord notes, follow) | VOICE (poly, mono) | SLIDE | OFF-KEY (snap, the default, or silent) |
| CHROMATIC | VOICE | SLIDE | VELOCITY (played, fixed) | HUMAN |

- **Every chord is in your scale.** A key off your scale plays the chord of the nearest note in it.
- **STYLE**: the chord library: triad, 7th, 9th, sus2, sus4, add9, 6th, shell, rootless 9, 11th, 13th, cluster,
  quartal, power, open 5th, gospel 9. Every chord is built from your scale, from the key you press.
- **SPREAD**: how wide the chord opens: close, drop 2, open, wide, two octaves.
- **INVERT**: which note is at the bottom, the chord kept in the same range.
- **LOOSE**: each note a little early or late and a little softer or harder, like a hand.
- **NOTE PAT** plays a figure from the key you press, once: runs, grace notes, turns, trills, gospel runs, flares.
- **NOTES** plays single notes of your scale; a key off your scale plays the nearest note that's in it (OFF-KEY
  SNAP, the default), or nothing (SILENT). FIT CHORD plays the nearest note of the
  chord on the other half; FOLLOW plays the other half's bass note. MONO with SLIDE makes a bass line.
- The note modes show the other half's notes faint under yours, and a dot where both play the same note.

ARP is a mode like the others: turn PRESETS or ALGORITHM to it. The ARP button has no job for now.

## 4. Sequences: the last three keys

The last three keys (F5, F#5, G5) are three sequences. Each records exactly what the halves play and plays it back
the same, on its own part (sound or MIDI).

PLAY and REC belong to the sequences.

- **Record**: nothing records until **REC** and a track's key are both pressed: tap **REC** (it lights), then tap a
  track; or hold a track and tap **REC**. The metronome starts, and bar 1 starts the instant you play your first
  note, at your tempo, up to 16 bars. Tap **REC** again: the recording stops (rounded to whole bars) and the track plays
  on, looping.
- **Overdub**: hold a track that has notes and tap **REC**: it plays and what you play is added as a new layer on top,
  the same length. **REC** stops the overdub; it plays on.
- **Another track**: tap **REC**, then a different track (or hold it and tap **REC**): you record on that one, locked to
  what's playing (the longest one's length, laid where they are). Keep recording past once round and its length
  doubles (4 bars, 8, 16), still in time. **REC** stops it; every loop plays on.
- **PLAY**: everything stops, a recording too.
- **One song, three tracks**: hold a track's key and the whole song starts from the top, every track running together
  on one clock, but you hear (and the keys follow) only the tracks you hold. Hold another and it's heard, already in
  its place; let go and it's silent again, still running. **Tap PLAY while holding** and the tracks held latch and stay
  heard; **tap a latched one** and it goes silent from its end. With nothing held, latched or recording, the song
  stops, and the next press starts it from bar 1 again. Tracks loop their own lengths, and every track's place always comes from the song's one clock, so they can't drift.
- **Undo**: hold **SEQ** and tap **REC**: the last layer comes off, one at a time, back to the first recording (and
  then that too).
- **Quantize**: hold **SEQ** and tap **PLAY**: OFF (as you played it, the start), 1/16, 1/8.
- **The way they're meant**: SEQ 1 your chords, SEQ 2 the bass, SEQ 3 a lead or noodling. While SEQ 1 plays, the
  NOTES keys always follow it.
- **Bass over chords**: with SEQ 1 playing your chords, hold SEQ 2 and tap **REC**: SEQ 2 records, locked to SEQ
  1, and the NOTES keys follow SEQ 1 (its bass and chord lit) so you see the bass notes to play. Play the bass on a
  half set to NOTES (or CHROMATIC).
- **Their lights**: empty, bright; with a sequence on it, fading in and out once a bar; playing, bright with a dark
  blink at the top of each bar; armed, recording or overdubbing, a fast blink. **PLAY** is lit while one plays,
  **REC** while it's on or recording.

### The SEQ page

![Sequences](img/seed2-seq.png)

A tap on **SEQ** shows the three sequences as little piano rolls: their notes, their bars, and a playhead while they play or
record (the notes fill in as you record). Every track's notes show; the play line moves only on the tracks you hear. Touch a sequence key to choose one (it plays too), then:

| Knob | Does |
|---|---|
| K1 START | turn right: a bar off its start, bar by bar (it then starts from there); left: back. Kept when you leave the page, the rest moved up to bar 1 |
| K2 STOP | let go: it goes silent right away, or at its end |
| K3 PLAYS | loop or once |
| K4 BARS | turn left: the last bar comes off, bar by bar (9 bars, 3 clicks: 6 bars). Turn right: they come back, until you leave the page or record again. At one bar, three more clicks left clear the sequence (the box counts down) |

A new sequence takes the sound of the half it was played on.

## 5. Sounds and MIDI: SEL

![Sounds](img/seed2-sound.png)

Five parts: LEFT, RIGHT, SEQ 1, SEQ 2, SEQ 3. Touch a part (any key of a half, or a sequence key), or turn SELECT through them, then:

| Knob | Does |
|---|---|
| K1 | the sound (WARM, KEYS, ORGAN, STRINGS, PLUCK, BASS, BELL, LEAD, PAD, BRASS), then MIDI 1 to 16 |
| K2 | volume |
| K3 | pan |

A part on MIDI sends its notes out over USB and Bluetooth and plays no sound.

The sixth row, **CLICK**, is the metronome (speaker only): turn **SELECT** to reach it, K2 its volume.

Each page has its button (HOME, SEQ, SEL; GLO held for your scale): it goes to that page, and pressing it again
stays there. Press another page's button to leave.

## 6. The lights

- **Buttons**: lit when they have a job, dim while you hold them. EDIT shows the beat (and the metronome, as above). ARP, ENV, LFO and FX stay
  dark until they do something.
- **Sequence keys**: dark empty, lit with something on them, dim armed and recording, pulsing with the beat while
  playing.
- **The halves' keys** (the same on every page): on a NOTES or CHROMATIC half they follow the other half's chord, as SEED's note keys did: the
  bass bright, the chord's other notes half lit, the rest of your scale dim (on NOTES the keys off your scale are
  dark). On a chord half the keys you play are bright, the rest dim.

## 7. The rest

| Control | Does |
|---|---|
| GLO | a tap: STOP ALL (every sound and sequence off). Held: your scale |
| EDIT | a tap: TAP tempo. Held: the metronome on (held again: off), beat 1 higher. Its light flashes on with the beat when the metronome is off, and goes dark on the beat when it's on. While a sequence is armed or recording the metronome clicks by itself, its bar starting at your first note |
| SELECT | the tempo, a BPM a step |
| SAVE | saves your settings and the sequences |
| ARP | no job for now (ARP is a mode on PRESETS and ALGORITHM) |
| ENV, LFO, FX | coming next |

MIDI clock goes out at the tempo, and SEED 2 follows a clock coming in.
