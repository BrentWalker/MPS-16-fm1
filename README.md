# MPS-16 ver WEB

Source for the browser version of MPS-16. The whole app is one self-contained file, `index.html`.

Live: https://brentwalker.github.io/MPS-16-fm1/web/

## How it ships

1. Edit `index.html` here on the `web` branch and bump the build number in it (the `mps16-web-build` meta tag and the `webBuild` label in the MIDI setup panel).
2. Commit here, so every build has history.
3. Copy the files into `web/` on the `gh-pages` branch and push. GitHub Pages deploys it.

The FM1 site workflow (`site.yml` on `main`) rebuilds `gh-pages` but carries `web/` forward untouched,
so FM1 publishes never overwrite the web version, and nothing FM1 goes in `web/`.

## Locked builds

- **WEB 1.27** (Dec 9 2026), saved as the branch `web-1.27`: layout, banks, SEED dials, SETUP (assign sound, MIDI, trigger, MIDI out, MIDI in), REC, SAVE, pad to player drops. Cleaned and checked before the next big step. To get it back: `git checkout origin/web-1.27 -- index.html`, or open https://github.com/BrentWalker/MPS-16-fm1/tree/web-1.27.
- **WEB 1.37** (Dec 9 2026), the TEST BUILD, saved as the branch `web-1.37`: everything in 1.27 plus SHIFT labels, the shortening rule, the SEED / SAMPLE swap animation and the bigger slider grabber. The last build before the sound designer (WEB 1.38). To get it back: `git checkout origin/web-1.37 -- index.html`, or open https://github.com/BrentWalker/MPS-16-fm1/tree/web-1.37.
- **WEB 1.46** (Dec 9 2026), TEST BUILD, saved as the branch `web-1.46`: everything in 1.37 plus DESIGN SOUND and ASSIGN SOUND with KIT slots, the tempo keypad and drag, varied first chords, chord numbers on pads, the SAMPLE WAVE / MIDI switch, tap-outside closing, SHIFT + bank linking and INFO. The last build before the sample player. To get it back: `git checkout origin/web-1.46 -- index.html`, or open https://github.com/BrentWalker/MPS-16-fm1/tree/web-1.46.
- **WEB 1.93** (Dec 11 2026), TEST BUILD, saved as the branch `web-1.93`: everything in 1.46 plus the SEQ looper (8 sequences in step, metronome, global tempo, PLAYBACK FX, LATCH), KIT and MIDI banks with the hold-a-bank panel (SYNTH, KIT, MIDI OUT), KIT EDIT with the waveform ADSR, BUILD KIT, PLUCK and SUPERSAW in DESIGN SOUND, the OCT that follows what you touched, and a full code clean-up.
- **WEB 2.07** (Dec 12 2026), TEST BUILD, saved as the branch `web-2.07`: everything in 1.93 plus the window glide between KIT EDIT and MIDI EDIT, full SEED chord names, OCT by touch, the Ink MIDI EDIT window, the SEQ fixes (tap to close, first loop keeps the tempo, steady faders, quantize at the loop end) and slices that keep early notes with the next pad. The last build before the WHAT, HOW, WHERE pad model.
- **WEB 2.23** (Dec 15 2026), TEST BUILD, saved as the branch `web-2.23`: back to basics. The touch strip on the left, PLAYBACK as buttons (CHORD, STRUM, ARP; STRUM or RATE, SWING, HUMANIZE, LENGTH, VELOCITY, SUSTAIN) shown live in the edit window, SELECT, SAMPLE's SLICE and TO 16 PADS, the first SEQ loop setting the tempo, and the library under the edit window (GENRE, CHORD TYPE, VOICING) that reshapes only the pad you are on. SEQ, kits and sound selection come next. To get it back: `git checkout origin/web-2.23 -- index.html`, or open https://github.com/BrentWalker/MPS-16-fm1/tree/web-2.23.
- **WEB 2.54** (Dec 17 2026), TEST BUILD, saved as the branch `web-2.54`: all the functionality. Everything in 2.23 plus the SEQ tracks (record toggle, tap to switch, mute and solo, overdub, BARS), the SEQ FX button (QUANTIZE, SHIFT, SPREAD, LENGTH, VELOCITY), the keyboard following the sequence and per-bank keys, NO BASS, LOOP past SUSTAIN FULL, drag and drop for sounds, kits, MIDI and triggers (hover a pad for a single pad), ASSIGN TRIGGER, PERFORM with HUMANIZE variation shown live, and 1% fader steps. The last build before the dead-code clean-up. To get it back: `git checkout origin/web-2.54 -- index.html`, or open https://github.com/BrentWalker/MPS-16-fm1/tree/web-2.54.
