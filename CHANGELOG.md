# Changelog

Chop And Punch's file and id are `chopunch` (`tapechop` until 0.21). Effects are named as they were at the time; 0.18 renamed Close, Throw and Formant to Thick, Echo and Mouth. s6 is key 6, the tape's Chop trick (the docs call it that since 0.23).

## 0.31 (2026-12-13)

- A little lighter again. With key 6 off, Chop And Punch rests once its effects' tails have faded: it only keeps count, on every page.
- Back's memory records only in the chop juggler, not in FX mode, where Back can't be pressed. That leaves the effects about 4,000–6,000 cycles a block more.
- So Back pressed in the first step after Shift back to the juggler starts a step later, as it does just after key 6 goes on. Letting go of Back can also end with up to 0.7 ms of silence where 0.30 played a sliver of older sound.
- Fixed: with key 6 on, stopping the tape, moving it back past where the chops' bar starts and playing again could make Back's memory write outside its own memory. 0.28 to 0.30 did this too.
- The CPU build shows where the time goes: while key 6 is on, a toast every 3 seconds or so gives each part's cycles (average and peak). The next one gives the screen: the OP-1's own tape drawing, the pop-up's, and frames a second.
- Fixed (second build, 0.31b): after turning the OP-1 off and on, the older of two recorded effects could play on the whole mix instead of its own tracks. The saved loop now keeps each effect's tracks. A loop saved by 0.29 to 0.31 still loads, as before; record it again to keep its tracks.
- Everything else sounds and looks as 0.30 did.

## 0.30 (test build, 2026-12-13; released in 0.31)

- Lighter on the OP-1's CPU, the same sound and screen. The pop-up now keeps the parts that don't move and puts them back each frame instead of drawing them again: about 23 drawing calls a frame instead of 108.
- The pop-up's black background is one piece now. The old strips could let the tape screen show through faintly along 11 thin rows.
- The loop's bottom edge, the labels and the chops' places no longer use slow divisions each frame, and neither do the chops' and the effects' timing each block. Back and Width run tighter loops.
- Everything sounds as 0.29 did.

## 0.29 (test build, 2026-12-13; released in 0.31)

- Letting go of key 6 doesn't clear anything now (Tim: exiting "should not clear the punch recording or release latched chops"). The punch loop and its length, chops held by Latch, a latched length, Order and 2x all wait, silent, till key 6 comes back on, and then play again at once. Keys still down as key 6 goes off are dropped, as before, and so is Record.
- The punch loop is cleared only by setting its length to off, or by recording over it with Record and no effect held (Tim).
- The punch loop is pinned to the tape's bars: each of its bars is always the same bar of the tape, counted from the tape's start (Tim: "Yes, pin it"). Stopping the tape, moving the head and pressing key 6 again keep every effect where you recorded it on the tape. A 2-bar loop over a 3-bar tape loop plays its bars 1 2 1, 1 2 1. A tape loop whose in point is off a bar line keeps the tape's own bar lines. With nothing recorded, the loop starts on the tape's bar you're in. If the OP-1's clock isn't following the tape, the loop starts on the beat you press key 6 in, as before.
- Coming back in, each effect's orange is at once where the loop left it at that point, unless you hold that effect.
- The punch loop is saved on the OP-1 (`chopunch-loop.bin`), half a second after it last changed but not while Record is held, and comes back after power save or turning the OP-1 off (Tim: "even after power save", "off too"). A file that doesn't check out is ignored. Pressing key 6 before it has been read back (in the first tenth of a second) skips it, and the file stays as it was.
- Everything else sounds as 0.28 did.

## 0.28 (2026-12-11)

- Fixed: after the tape stopped mid-bar (or under key 6 while a chop played), a fresh key 6 press could put the chops' bar a step or so off the tape's bar line: the screen showed key 1 on the first 1/16 while you heard the second (Tim). The bar now comes from the tape's position, whatever the OP-1's clock is doing.
- With nothing held and orange pushed for the loop's length, the window shows only the length, not the effects the loop is playing (Tim: "it's jumping around to any recorded FX states at the same time"). Turning the length doesn't touch what the loop recorded.
- Two effects recorded together play back in the order you pressed them, whichever you let go first (Tim: "Ghost followed by gate is different from gate followed by ghost"). Letting go of the second one first used to swap them. Three held together record as they play: the two newest.
- A shorter loop keeps the bars past its end: turn it longer again and they come back as they were (Tim). Off still clears the loop, and so does letting go of key 6.
- Filter has a little resonance: about 4 dB at the cutoff, low and high pass, so its sweep is more pronounced (Tim: "increase the resonance on the DJ filter a little"). It was flat before.
- Keys 4 and 5 (the OP-1's tape stop and reverse) under key 6: the engine no longer takes their moves of the playhead for its own jumps, so it learns nothing wrong from them. A chop right after one could land up to 1,024 samples (23 ms) off; it doesn't now (Tim's photos of the pop-up: "both times I was hitting 4s and 5s").
- Private test builds: the "s6 jumps" pop-up is shorter, to fit the OP-1's 47 characters (it was cut after "off"). It also says how many jumps landed far off (o), the last one's time before the run ended (z), the first's after the tape started (a) and after key 4 or 5 (k), whether the run went on after a stop under key 6 (r), and the moves keys 4 and 5 made (s).

## 0.27 (2026-12-10)

- Up and Down are one Order key on high C#: each tap goes to the next order, as played, forward, backward (Tim).
- 2x on high D# (Tim): each chop plays its first half twice, so 1/16 chops step at 1/32, 1/8 at 1/16, and so on. Tap it again for off; key 6 off clears it. It only does something while chops play.
- Width and Back work on each half: 2x with width at 75 % plays 75 % of each half, and Back plays each half backwards.
- "2x" shows right after the length's arrow, in the arrow's colour (Tim), centred on the line like "latch", and flips with Back.
- The chops' bar starts on the tape's bar line, not the beat you press 6 in, so the leftmost key is the 1 of the bar (Tim: "I'd expect to be on the 1 of the bar and hear that kick"). A loop that doesn't start on a bar line starts its first bar on its first beat. If the OP-1's clock isn't following the tape, it's the beat you press 6 in, as before.
- With no effect held, orange sets the loop's length only while it's pushed: push and turn (Tim: turning between effects kept changing or clearing the loop). There, a turn alone or a push alone does nothing. With an effect held, orange works as before.
- While orange is pushed for the length, and for 1.5 s after, the window shows the tape screen's loop sign, in orange, and the length: off, 1 bar, 2 bars, 3 bars or 4 bars (Tim). "Bar" stays in one place; only the s comes and goes (Tim).
- Fixed: if the tape stopped, or hiccuped for a moment, while a chop played, the chops came back a step or so off: key 1 played the second step and key 16 the kick (Tim). They now go on from where they were.
- Fixed: with the tape loop on, a chop that ended at the loop's end could send the next chop up to a bar off (Tim's photo of the "s6 jumps" pop-up). The tape's own wrap of the playhead was taken for our jump.
- The "s6 jumps" pop-up, which said a jump landed off, is gone from the release (Tim). Private test builds can turn it back on (`TC_REPORT`, see DEVELOPING.md): there it comes up 4 times, about 2 s apart, so it can be photographed, and says how many times the tape loop wrapped while a jump was due (w).
- With 2x off everything sounds as 0.26 did.

## 0.26 (2026-12-10)

- Gate, Trem, Wah, Sway, Thick, Thin and Phase all run from 1/32 to 4 bars, in the same 12 steps with triplets: 1/32, 16t, 1/16, 8t, 1/8, 4t, 1/4, 2t, 1/2, 1, 2 and 4 bars (Tim). Gate's manual is still left of 1/32.
- Fade and Bounce run from 1/32 to 4 bars (Fade's 8 bars is gone). Echo gets 16t, 8t and 4t.
- Every setting the effects had sounds the same, and the defaults haven't moved.
- Your orange settings and the chop width are saved, so they come back after the OP-1 is turned off (Tim). A push of orange still gives the default.
- If the beat clock runs while the tape is stopped, a rate longer than a beat no longer starts over every beat.

## 0.25 (2026-12-06)

- With Back on, "latch" flips too, so the whole chop window reads backwards (Tim). The sound is the same.

## 0.24 (2026-12-06)

- **Record** (Tim) on low F. 6/8 is gone; Gate and every effect after it move one key right. Hold Record and what you play in FX mode goes into a loop of up to 4 bars: the effects, the track keys and orange's turns, in time. Let go and the loop plays them back as if you held them.
- Record writes over what's there: what you hold goes in, nothing from under it. Held alone it writes silence, so a tap clears that spot.
- An effect you hold plays over the loop, with or without Record: only yours plays and shows while you hold it.
- Orange with nothing held sets the loop's length: off, or 1 to 4 bars (2 to start; a push goes back to 2). Shorter keeps the bars before the cut; off clears it. Record has no orange of its own.
- The loop starts empty with key 6 and keeps playing in the juggler and back in FX mode; Record works only in FX mode. Letting go of key 6 clears the loop.
- On screen, holding Record turns the fist over (an orange window, a black fist). The main window's bottom edge shows the loop's bars and what they hold: orange where an effect is recorded, white where nothing is, dim orange ahead; red for what the press you're holding writes.
- **Latch** (Tim) takes 16T's key, high E: 16T was faster than needed. With Latch on, chops you let go keep playing; press one with none held and it starts a new set; tap Latch again to turn it off. It stays on over Shift and key 6 until you tap it off, and the juggler says "latch".
- **Up and Down** stay set (Tim), like the lengths: tap one, tap the other to swap, tap it again for the order you pressed. Letting go of key 6 clears them. Back is still held.
- **Gate's manual** (Tim), left of 1/32 on orange: a mute while you hold it, on the whole mix or the tracks held.
- The manual is shorter: 6 pages instead of 11. Page 1 has a drawing of key 6.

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
