# Chop And Punch

*Chop the bar, punch in effects and loop them, on the OP-1's tape.*

## Quick start

Chop And Punch takes over key 6, the tape's Chop trick, on the tape screen and the mixer. While it's on, the keyboard plays the tape: chops of the bar, or effects with Shift. When you let go, the tape lands where it would have been, on the beat.

1. **Install it.** Add `chopunch.knl` under Your plugins in the hundekraft workshop and send it to the OP-1. Then press T1.
2. **Tap key 6.** With the tape playing, tap key 6. The knife pops up: the chop juggler is on.
3. **Hold chops.** Hold one of the bottom 16 keys and that slice of the bar repeats. Hold three and they take turns.
4. **Change how they play.** Tap high A for 1/8 chops or high B for 1/4. Hold high A# to play them backwards.
5. **Punch in an effect.** Tap Shift. The fist pops up: FX mode. Hold low F# for Gate. Hold low F, Record, as well and Gate goes into a loop.
6. **Turn orange.** It sets the effect you pressed last, or, with chops held, how much of each chop plays. Tap key 6 to let go.

| | The chop juggler | FX mode |
|---|---|---|
| Turn it on | Tap or hold key 6 | With key 6 on, tap or hold Shift |
| Bottom keys | Chops 1–16 | Record and 19 effects |
| Top keys | Lengths, Back, Up, Down, Latch | Tracks 1–4 |
| Orange | How much of each chop plays | The effect's setting; none held, the loop's length |
| Push orange | Whole chops | The effect's default |

## The chop juggler

Tap key 6 to latch the juggler, or hold it. Tap it again to let go.

**Chops.** The bottom 16 keys are the 16 chops of the bar under the head. Hold one and it repeats. Hold a few and they play one a step, in the order you pressed them. With none held, the tape plays on.

**Lengths** stay set. Tap high A for 1/8, B for 1/4, C for 8T or D for 4T. Tap it again to go back to 1/16.

**Up and Down** (high C# and D#) stay set too. They play the chops in bar order: first to last, or last to first. Tap the other to swap, or the same one again for the order you pressed them. The arrow after the length turns right or left.

**Latch** (high E). Tap it and the chops you let go keep playing. Press a chop with none held to start a new set. Tap Latch again to turn it off. It shows as "latch" at the top right.

**Back** (high A#, held) plays each chop backwards. The window flips.

**Width.** With chops held, turn orange left to play only the start of each chop, or right to play only the end. The box at the top right shows how much plays. Push orange for whole chops.

![Chops 2, 7 and 12 held, 7 playing. The white line is the head.](manual/img/tapechop-press.png)
![The chop juggler's keys.](manual/img/keys-chop.png)

## FX mode

With key 6 on, tap Shift to flip to FX mode. Hold Shift instead and it flips back when you let go. Tap Shift again to go back to the juggler.

**Effects.** Low F is Record (see *Record*), and the 19 keys above it are effects (see *The effects*). Hold one and it plays. Hold a second and both play. A third drops the first.

**Orange** sets the effect you pressed last. Push it to go back to the effect's default.

**Tracks.** Gate, Trem, Fade and Sway can play on single tape tracks. Hold them with the top 4 keys, tracks 1 to 4, and those tracks' squares turn blue. With no track key held, an effect is on the whole mix.

**Echo and Ghost** ring on after you let go of the key.

**Chops under effects.** A key you let go in the other mode stays on. Hold a few chops, tap Shift, lift your fingers, and the chops keep playing under your effects. Tap Shift again and they let go.

![Filter held, then Gate on tracks 1 and 4: orange turns Gate, Filter's name is under it, and the blue squares are Gate's tracks.](manual/img/tapechop-two-gate.png)
![FX mode's keys.](manual/img/keys-fx.png)

## Record

**Record** (low F, held) puts what you play in FX mode into a loop: the effects, the track keys and orange's turns, in time. Let go and the loop plays them back, as if you were still holding them.

- **It writes over.** Hold Record with an effect and only that effect goes in where you hold it. Hold Record alone and that stretch goes quiet, so tap it alone to clear a spot.
- **An effect you hold wins.** Hold one over the loop and only yours plays, with or without Record. Let go and the loop plays on.
- **The length.** With nothing held, turn orange: off, or 1 to 4 bars. It starts at 2, and a push goes back to 2. A shorter loop keeps the bars before the cut; off clears it.
- **Its life.** The loop starts empty when key 6 goes on, and keeps playing in the juggler and back in FX mode. Record itself works only in FX mode. Letting go of key 6 clears the loop.
- **The screen.** Holding Record turns the fist over. The window's bottom edge is the loop's bars, filling as it plays: orange where the loop holds an effect, white where it holds none, and dim orange ahead where it holds one. While you hold Record, the stretch you're writing is red.

![Record held with Filter: the fist turned over, the red stretch is what this press writes, orange is what the loop already holds, and dim orange is ahead.](manual/img/tapechop-record.png)

## The effects

In key order from low F#. The last column is what orange sets, with the default in bold.

**Volume / pan**

| Key | Effect | What it does | Orange |
|---|---|---|---|
| Low F# | Gate | Cuts the sound on and off. At manual it mutes while you hold it. | Manual, 1/32 to 1/4 (**1/16**) |
| Low G | Trem | The volume wobbles. | 1/32 to 1/2 (**1/8**) |
| Low G# | Fade | Fades out. Held on, it fades back up. | 1/2 bar to 8 bars (**1 bar**) |
| Low A | Sway | Pans left and right. | 1/4 beat to 4 beats (**1 beat**) |

**Filter**

| Key | Effect | What it does | Orange |
|---|---|---|---|
| Low A# | Filter | A DJ filter. | Low pass on the left, high pass on the right (**low pass 1 kHz**) |
| Low B | Thick | A low pass sweeps shut and back. | 1/4 bar to 4 bars (**1 bar**) |
| Low C | Thin | A high pass sweeps up and back. | 1/4 bar to 4 bars (**1 bar**) |
| Low C# | Wah | A filter that swings like a wah pedal. | 1/32 to 1 bar (**1/8**) |
| Low D | Mouth | A vowel filter that jumps up or down at random every step, and glides there. | oo, oh, **ah**, eh, ee |
| Low D# | Phase | A phaser. | 1/4 bar to 4 bars (**1 bar**) |
| Low E | Comb | A metallic, ringing tone. | ±2 octaves (**tuned to the tempo**) |

**Weird**

| Key | Effect | What it does | Orange |
|---|---|---|---|
| High F | Wobble | A worn tape's wow and flutter. | None to x2 (**x1**) |
| High F# | Ring | Metallic, bell-like ring modulation. | ±3 octaves (**tuned to the tempo**) |
| High G | Pitch | Shifts the pitch. | −12 to +12 semitones (**−12**) |
| High G# | Crunch | A warm fuzz. | +3 to +30 dB (**+15 dB**) |
| High A | Grit | Lo-fi: a low sample rate and few bits. | 2.8 to 22 kHz (**7.4 kHz**) |

**Time**

| Key | Effect | What it does | Orange |
|---|---|---|---|
| High A# | Bounce | The hit repeats like a dropped ball. Held on, it bounces back. | 1/2 bar to 4 bars (**1 bar**) |
| High B | Ghost | A dark, slow, wide reverb. | 1 to 10 s (**4 s**) |
| High C | Echo | An echo. | 1/16 to 1/2 (**1/8 dotted**) |

## Good to know

- It needs hundekraft 3.3.1 or newer on the original OP-1. Up to 0.21 its file was `tapechop.knl`: delete that one, as both use key 6.
- Key 6 is Chop And Punch on the tape screen and the mixer. Elsewhere, and with STEFAN on, it does what it did before. Keys 4 and 5 stay as they were.
- While key 6 is on, the keys don't play the synth or the drums.
- With fewer chops than keys, the keys wrap round: at 1/8, keys 9 to 16 play chops 1 to 8 again. Back with no chops held plays the bar backwards.
- With two effects, the track keys go to the one pressed last. When key 6 lets go, every track's volume and pan goes back.
- **no memory**: Echo, Bounce, Record and Back need up to 408 KB of hundekraft's memory pool. Without it they show no memory and don't play. Back also needs Echo's memory, so a ringing Echo stops.
- **too slow**: an effect that needs more of the processor than is free stops until key 6 lets go.
- Orange's settings last until the OP-1 is turned off. A length, Up or Down you set clears when key 6 lets go; Latch stays on until you tap it off.
