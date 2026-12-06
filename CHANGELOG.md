# Changelog

Chop And Punch's file and id are `chopunch` (`tapechop` until 0.21). Effects are named as they were at the time; 0.18 renamed Close, Throw and Formant to Thick, Echo and Mouth. s6 is key 6, the tape's Chop trick (the docs call it that since 0.23).

## 0.23 (2026-12-06)

- Ghost is lighter on the CPU, with exactly the same sound (Tim: "lighter Ghost"). It keeps its memory in faster RAM and works through each block in longer, straighter runs.
- The plugin asks for 408 KB of the shared pool (432 KB before): Ghost no longer takes its 26 KB from there.
- Docs (Tim): s6 is called key 6, the first four effects' group Volume / pan, and the punch-in clips show Gate, Phase and Echo.

## 0.22 (2026-12-06)

- Two effects at once (Tim's rules). Hold a second FX key and both play, the first one first. Orange turns the one pressed last; let go of it and orange turns the other. A third key drops the first.
- The track keys go with the newest effect, and the other keeps its tracks. Two level effects on one track multiply.
- The screen shows the newest as before, a little higher, with the other's name small and grey under it (Tim's B).
- Any two work together, 6/8 and Bounce too: each effect has its own memory. The plugin asks for 432 KB of the shared pool (384 KB before).
- If the two are too slow, the newest stops first.
- The file is now `chopunch.knl` (Tim). Delete `tapechop.knl` from the OP-1: both use s6.

## 0.21 (2026-12-05)

- Less CPU, the same sound: the effects find their place in the beat with quicker maths, and Ghost clears its memory a little at a time instead of all at once.
- Stopping the tape while s6 is on no longer shows a stray report.
- Renamed Chop And Punch (Tim; it was Bar Fight). The file stays `tapechop.knl`.

## 0.20 (2026-12-05)

- Mouth the other way round (Tim picked it from two demos): orange slides through the vowels, oo, oh, ah, eh and ee, and every step (1/16, or the latched length) the whole mouth jumps up or down at random, by up to an octave. Ah is the default.
- Chop And Punch tells the workshop it uses s6, so another plugin that takes s6 can't run beside it.

## 0.19 (2026-12-05)

- Less CPU: a pass over all the code. Apart from Mouth, the same sound and screens as 0.18.
- Mouth jumps to a random vowel on every step (1/16, or the latched length) and glides there, like a sample and hold (Tim). Orange: random, the default, then ah, eh, ee, oh and oo to stay on one.
- Named Bar Fight (Tim). The file stays `tapechop.knl`.

## 0.18 (2026-12-05)

- The new pop-up, from Tim's mockups: a little window with his icons, the knife for chop (in the UI blue) and the fist for FX, and the main window beside it.
- FX: the name, the value on the right, and an orange bar for a master effect or 4 squares for a track effect, held tracks in blue.
- Chop: the length, an arrow for the order, a box for the width, and the chop bar. While Back is held the window is mirrored.
- Close, Throw and Formant are named Thick, Echo and Mouth on screen.

## 0.17 (2026-12-05)

- The FX keys in Tim's four groups, from low F: Gate, Trem, Fade, Sway (per track too); Filter, Close, Thin, Wah, Formant, Phase, Comb; Wobble, Ring, Pitch, Crunch, Grit; 6/8, Bounce, Ghost, Throw.
- New Formant: a vowel filter. Orange picks the vowel (ah, eh, ee, oh, oo) and it glides there.
- Pump is off the keys (Tim: "I might get rid of pump").

## 0.16 (2026-12-05)

- Chop width isn't stepped (Tim): 1/64 of the chop a click, the label in %.

## 0.15 (2026-12-05)

- Chop width on orange, while chops are held (Tim: "width it is"): turned left each chop plays only its first part, turned right only its last. A push makes them whole.

## 0.14 (2026-12-05)

- Sway with track keys swings those tracks' own pans (Tim).
- Sway and Fade run per track, each from its key's press. Lift one and it glides back; press it again and it starts over.

## 0.13 (2026-12-05)

- Bounce let go while it rises rises to the top and stops (Tim: "it should just rise").

## 0.12 (2026-12-05)

- Back (high A#, held): chops, steps or the whole bar play backwards, in time. It borrows Throw's memory.
- Held on, Bounce bounces back and Fade fades back up.

## 0.11 (2026-12-05)

- Crunch cuts less top end at lower drive (from Tim's test). Less CPU in every effect.

## 0.10 (2026-12-05)

- Filter: No lo and No hi in one DJ filter on orange. Pitch: Lift and Drop in one key, −12 to +12.
- New 6/8 (each 16th on a triplet) and Bounce (a dropped ball). Crunch is a warm fuzz.

## 0.9 (2026-12-05)

- Orange in FX mode sets the held effect's own setting. A push resets it, and each effect keeps its setting until power off.
- The memory buffer is up to 384 KB.

## 0.8 (2026-12-05)

- Ring's chirp lifts less (Tim: "too high").

## 0.7 (2026-12-05)

- Six effects reworked from Tim's notes: Close and Thin sweep there and back, No lo is harder, Crunch is quieter, Grit is a lo-fi crush, Ring follows the hits.
- Ghost, a dark, slow reverb, replaces Narrow.

## 0.6 (2026-12-05)

- s6 latches on a tap (Tim). The juggler is back on s6, and Shift flips to FX.
- Leaving the tape screen and the mixer lets s6 go.

## 0.5 (2026-12-05)

- s6 alone was FX, Shift the juggler (Tim). The lengths latch.

## 0.4 (2026-12-05)

- The chops refresh every bar, as the OP-Z and OP-XY do (Tim). New bar is gone and 16T takes its key.
- Wobble, a worn tape's wow and flutter, replaces Tilt.

## 0.3 (2026-12-05)

- The chops come from the bar under the head and keep their place in it. Grit uses less CPU. "Too slow" stops only that effect.

## 0.2 (2026-12-05)

- The chop juggler and FX mode (Tim's design): 16 chop keys, lengths, Up and Down; 20 effects, one at a time, and 4 track keys.

## 0.1 (2026-12-05)

- The first s6 of our own: hold it to repeat the beat, add a key for a trick. Letting go lands the tape in time. On the OP-1, Tim: "it sounds great".
