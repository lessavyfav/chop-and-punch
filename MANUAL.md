# Chop And Punch

*Chop the bar and punch in effects, on the OP-1's tape.*

## What is this?

Chop And Punch is a new tape trick for the original OP-1. It takes over key 6, the tape's Chop trick (one of the OP-1's Tape Tricks keys 1 to 8), on the tape screen and the mixer. While key 6 is on, the keyboard plays the tape instead of the synth:

- **The chop juggler** (key 6 alone). The bottom 16 keys are chops of the bar under the head. Hold one and it repeats. Hold a few and they take turns, one a step. The top keys set the length, the order and Back.
- **FX mode** (key 6 and Shift). The keys are 20 effects to punch in, on the whole mix or on single tape tracks.

Tap key 6 to latch it, or hold it. When key 6 lets go, the tape lands where it would have been if you had never pressed it. It keeps time the whole way, so you come back on the beat.

There's nothing to pick or load. Once it's on the OP-1, key 6 is Chop And Punch. A window pops up while key 6 is on: a knife for the juggler, a fist for FX mode.

![The chop juggler: chops 3, 6 and 10 held, 6 playing, each cut to its first 75 %.](manual/img/tapechop-chop.png)
![FX mode: Echo held, set to 1/8 dotted.](manual/img/tapechop-punch.png)

## Quick start

1. **Install it.** Add `chopunch.knl` under Your plugins in the hundekraft workshop and send it to the OP-1. Then press T1 on the OP-1.
2. **Tap key 6.** On the tape screen, with the tape playing, tap key 6. The knife pops up: the chop juggler is on. The tape plays on until you hold a key.
3. **Hold chops.** Hold one of the bottom 16 keys and that chop of the bar repeats. Hold three and they take turns, a 1/16 each.
4. **Change how they play.** Tap high A for 1/8 chops or high B for 1/4. Hold high C# for Up or high D# for Down. Hold high A# to play them backwards.
5. **Punch in an effect.** Tap Shift. The fist pops up: FX mode. Hold low F for Gate. Add high C#, the first track key, to gate only track 1.
6. **Turn orange.** In FX mode, orange sets the effect you pressed last. In the juggler, with chops held, it sets how much of each chop plays. Push orange to reset. Tap key 6 to let go.

| | The chop juggler | FX mode |
|---|---|---|
| Turn it on | Tap or hold key 6 | With key 6 on, tap or hold Shift |
| Bottom keys | Chops 1–16, low F to high G# | 20 effects, low F to high C |
| Top keys | Lengths, Back, Up, Down, high A to high E | Tracks 1–4, high C# to high E |
| Orange | Width, while chops are held | The effect's setting |
| Push orange | Whole chops | The effect's default |
| Let go of key 6 | Everything stops, in time | Everything stops, in time |

## The chop juggler

Tap key 6 to latch the juggler, or hold key 6 for as long as you need it. Tap key 6 again to let go. It works on the tape screen and the mixer. Leave them and key 6 lets go.

**The chops.** The bottom 16 keys, low F to high G#, are 16 chops of the bar under the head. A bar is 4 beats, counted from the beat you pressed key 6 on. The chops come from each new bar as the tape plays, so a chop that lands on a shaker stays on the shaker.

- Hold one chop key and its chop repeats.
- Hold several and they play one a step, in the order you pressed them.
- Let a key go and it drops out. With no chop key held, the tape plays on.

**The keyboard plays the tape.** While key 6 is on, the keys don't play the synth or the drums. A note that was sounding before you pressed key 6 still gets its release.

**Letting go.** When key 6 lets go, everything stops and the tape lands where it would be if you had never pressed key 6. Keys still down stay silent until you lift them.

![Chops 2, 7 and 12 held at 1/16, 7 playing. The white line is the head.](manual/img/tapechop-press.png)
![The chop juggler's keys.](manual/img/keys-chop.png)

## Lengths, Up, Down and Back

The top 8 keys, high A to high E, set how the chops play.

**Lengths.** High A is 1/8, B 1/4, C 8T, D 4T and E 16T. The juggler starts at 1/16.

- Tap a length to set it. It stays set.
- Tap another to replace it, or the same one again to go back to 1/16.
- Letting go of key 6 clears it.

The length sets how many chops a bar has: 16 at 1/16, 8 at 1/8, 4 at 1/4, 12 at 8T, 6 at 4T and 24 at 16T. With fewer chops than keys, the keys wrap round: at 1/8, keys 9 to 16 play chops 1 to 8 again. At 16T the keys reach the first 16 of the 24.

**Up and Down** (high C# and D#, held) play the held chops in their order in the bar: first to last with Up, last to first with Down. A chop held on two keys, such as 1 and 9 at 1/8, plays twice in a row. Hold both and the last one pressed wins. The arrow after the length shows the order: down for the order you pressed, right for Up, left for Down.

**Back** (high A#, held) plays backwards.

- With chops held, each step plays its chop backwards.
- With a length set and no chops held, each step plays backwards where it is.
- Alone, the bar plays backwards.

The step you're in finishes, and the next one plays backwards. Let go and it plays forwards again within a few milliseconds. While Back is held, the window is mirrored. Back borrows Echo's memory, so an Echo that's still ringing stops (see *FX mode*).

![Up at 1/8: the arrow points right.](manual/img/tapechop-up.png)
![Down at 8T: the arrow points left.](manual/img/tapechop-down.png)
![Back held: the window is mirrored.](manual/img/tapechop-back.png)

## Width

Turn orange while you hold chops to set how much of each chop plays.

- Turn it left and each chop plays only its first part.
- Turn it right and each chop plays only its last part: it comes in late.
- In the middle, the chops play whole.

The rest of each step is silent. The width isn't stepped: a click of orange is 1/64 of the chop, and at least 1/64 always plays. Push orange to make the chops whole again. The width stays as you left it until the OP-1 is turned off.

Without chops held, orange is the tape's or the mixer's own.

The box at the top right shows the width. Its grey outline is the whole chop, and the blue part is what plays.

![Turned left: the first quarter of each chop.](manual/img/tapechop-w-first.png)
![The middle: whole chops.](manual/img/tapechop-w-whole.png)
![Turned right: the last half of each chop.](manual/img/tapechop-w-last.png)

## FX mode

With key 6 on, tap Shift to flip to FX mode, or hold Shift and it flips back when you let go. The fist pops up. Tap Shift again to go back to the juggler.

**The effects.** The bottom 20 keys, low F to high C, are 20 effects (see *The effects*). Two can play at once: hold one, then another, and both play, the first one first. A third key drops the first. Let one go and the other plays on. Let them all go and the sound is dry.

**Tracks.** The top 4 keys, high C# to high E, are tape tracks 1 to 4. With none held, the effect is on the whole mix: the tape and anything playing live. Gate, Trem, Fade and Sway can work on single tracks (see *Tracks*).

**Orange** sets the effect you pressed last. Let that one go and orange sets the other. With none held, it sets the last one you held. A click is a step, and Ring and Comb move a semitone. The window shows the value. Push orange to put the effect back to its default. Each effect keeps its setting until the OP-1 is turned off.

**Echo and Ghost** ring on after you let go of the key, and fade out when key 6 lets go.

![Ghost held, then Mouth: orange turns Mouth, and Ghost's name is under it. The orange bar: Mouth is on the whole mix.](manual/img/tapechop-two.png)
![FX mode's keys.](manual/img/keys-fx.png)

## The effects

In key order from low F. The last column is what orange sets, with the default in bold.

**Volume / pan**

| Key | Effect | What it does | Orange |
|---|---|---|---|
| Low F | Gate | Cuts the sound on and off. | 1/32 to 1/4 (**1/16**) |
| Low F# | Trem | The volume wobbles up and down. | 1/32 to 1/2 (**1/8**) |
| Low G | Fade | Fades out. Held on, it fades back up. | 1/2 bar to 8 bars (**1 bar**) |
| Low G# | Sway | Pans left and right. | 1/4 beat to 4 beats (**1 beat**) |

**Filter**

| Key | Effect | What it does | Orange |
|---|---|---|---|
| Low A | Filter | A DJ filter: low pass on the left, flat in the middle, high pass on the right. | 44 Hz to 5.7 kHz each way, half an octave a click (**low pass 1 kHz**) |
| Low A# | Thick | A low pass sweeps shut, then back open. | Sweep 1/4 bar to 4 bars (**1 bar**) |
| Low B | Thin | A high pass sweeps up, then back down. | Sweep 1/4 bar to 4 bars (**1 bar**) |
| Low C | Wah | A resonant filter swings from 400 Hz to 2.4 kHz. | Rate 1/32 to 1 bar (**1/8**) |
| Low C# | Mouth | A vowel filter. Every 1/16, or every step of the length you set in the juggler, the whole mouth jumps up or down at random, by up to an octave, and glides there. | The vowel: oo, oh, **ah**, eh or ee, sliding from one to the next |
| Low D | Phase | A phaser. | Sweep 1/4 bar to 4 bars (**1 bar**) |
| Low D# | Comb | A metallic, ringing tone. | ±2 octaves in semitones (**tuned to the tempo**) |

**Weird**

| Key | Effect | What it does | Orange |
|---|---|---|---|
| Low E | Wobble | The wow and flutter of a worn tape. | None to x2 in quarters (**x1**) |
| High F | Ring | Ring modulation: metallic and bell-like. It chirps up on loud hits. | ±3 octaves in semitones (**tuned to the tempo**) |
| High F# | Pitch | Shifts the pitch. | −12 to +12 semitones, no 0 (**−12**) |
| High G | Crunch | A warm fuzz. | +3 to +30 dB (**+15 dB**) |
| High G# | Grit | A lo-fi crush: a thin band, a low sample rate and few bits. | Sample rate 2.8 to 22 kHz (**7.4 kHz**) |

**Time**

| Key | Effect | What it does | Orange |
|---|---|---|---|
| High A | 6/8 | Each 16th lands on a triplet: a swung feel. | Straight, 25 %, 50 %, 75 %, full (**full**) |
| High A# | Bounce | The hit repeats like a dropped ball. Held on, it bounces back. | 1/2 bar to 4 bars (**1 bar**) |
| High B | Ghost | A dark, slow, wide reverb. It rings on after you let go. | Decay 1 to 10 s (**4 s**) |
| High C | Echo | An echo. It rings on after you let go. | 1/16, 1/8, 1/8 dotted, 1/4, 1/4 dotted, 1/2 (**1/8 dotted**) |

## Tracks

Gate, Trem, Fade and Sway can work on single tape tracks. Hold one with any of the track keys, high C# to high E:

- Gate, Trem and Fade move those tracks' volumes, as the mixer does.
- Sway moves their pans.
- The other tracks and the rest of the mix are left alone.

**Each track on its own clock.** Sway and Fade start on each track when its key goes down. Press tracks 1 and 2 a beat apart and they stay a beat apart. Lift a track key and that track glides back in 6 ms. Press it again and it starts over.

The other 16 effects ignore the track keys and stay on the whole mix. When key 6 lets go, every volume and pan goes back to where it was, unless you moved it in the mixer meanwhile.

**With two effects** the track keys go to the one you pressed last. The other keeps the tracks it had. Hold Gate and track 1, press Trem, then let go of track 1: Gate stays on track 1 and Trem is on the whole mix. Let go of Trem and Gate keeps track 1 until you press or lift a track key. Two effects on one track multiply.

In the window, an effect that can take tracks shows 4 squares, tracks 1 to 4 from the top. A held track's square turns blue. The other effects show an orange bar. With two effects, these are the newest one's.

![Gate with no track held: on the whole mix.](manual/img/tapechop-gate.png)
![Gate on tracks 1 and 3.](manual/img/tapechop-gate-13.png)
![Filter, then Gate on tracks 1 and 4.](manual/img/tapechop-two-gate.png)

## The pop-up

While key 6 is on, a window pops up over the tape screen. It goes the moment key 6 lets go. The little window on the left shows the mode: the knife for the chop juggler, the fist for FX mode.

**In the juggler** the main window shows:

- the length, and the arrow for the order;
- the width box, at the top right;
- the chop bar: a tick between chops, the held chops dim, the playing chop lit, and the head in white.

**In FX mode** it shows:

- the effect's name, with orange's value on the right;
- with two effects, the newest a little higher, and the other's name small and grey under it;
- an orange bar for an effect on the whole mix, or 4 squares for one that can take tracks;
- with no effect held, just the fist. If you turn orange then, it sets the last effect you held, and the window shows it for a moment.

**Warnings** take the value's place:

- **no memory**: Echo, 6/8, Bounce and Back need a memory buffer, up to 408 KB, from hundekraft. Without it, those effects don't play, and Back lets the tape play on. Ghost brings its own.
- **too slow**: the effect needs more of the processor than is free. Only that effect stops, until key 6 lets go. With two, the one pressed last stops first.

![No effect held: just the fist.](manual/img/tapechop-none.png)
![Echo without its memory.](manual/img/tapechop-nomem.png)
![Back without the memory: no mirror.](manual/img/tapechop-back-nomem.png)

## Two modes, one keyboard

Every key belongs to the mode you pressed it in.

- Let it go in the same mode and it lets go.
- Let it go after Shift has flipped the mode, and it stays on: a chop keeps playing, an effect stays in.
- Flip back to its mode and the keys that stayed on let go.
- Keys already down when Shift flips do nothing in the new mode.

So you can set up chops, flip to FX mode, lift your fingers, and play effects over the chops.

<!-- right -->

**An example**

| | You | Mode | You hear |
|---|---|---|---|
| 1 | Tap key 6 | Juggler | The tape, as before |
| 2 | Hold chop 2, then chop 1 | Juggler | 2, 1, 2, 1 |
| 3 | Tap Shift | FX | 2, 1, no effect |
| 4 | Lift chops 2 and 1 | FX | 2, 1 keeps looping |
| 5 | Hold Gate and track 2 | FX | 2, 1, with Gate on track 2 |
| 6 | Tap Shift, then lift Gate and track 2 | Juggler | Gate stays on track 2; the chops let go |
| 7 | Tap Shift | FX | Gate lets go |
| 8 | Tap key 6 | – | Everything stops, in time |

## Good to know

- Chop And Punch needs hundekraft 3.3.1 or newer on the original OP-1.
- Its file is `chopunch.knl`. Up to 0.21 it was `tapechop.knl`: delete that one from the OP-1, as both use key 6.
- It works on the tape screen and the mixer. On other screens, and with STEFAN on, key 6 does what it did before. Keys 4 and 5 stay as they were.
- The tape keeps time. Whatever you play, when key 6 lets go the tape is where it would have been.
- Orange's settings, the width included, last until the OP-1 is turned off. A latched length clears when key 6 lets go.
