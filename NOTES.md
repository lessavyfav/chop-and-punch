# Tape tricks: can we replace them?

*The dated log of Chop And Punch: the feasibility study first, then each version, newest first (README.md until 0.23, when README.md became the GitHub page).*

**Yes, very likely, with a feature plugin and no audio path of our own.** Stock chop is dull because it's fixed: it repeats the 1/16 note before your press for as long as you hold s6. The keys reach our plugin first, and a jump can land on the beat to the sample. Nothing has run on the OP-1 yet: one small probe (`ttprobe.knl`) is ready, waiting for your OK.

## What I found (from R246's code)

- **Keys:** s4 = break, s5 = reverse, s6 = chop (key codes 0x10 / 0x11 / 0x12). They work on the tape screen and on the mixer, while held, and stop when you let go on any screen. The code I read doesn't check Shift; the probe will confirm.
- **We see them first:** hundekraft passes every key to features before R246 does, and a feature can keep the key for itself. So we can replace one trick, or all three, or leave the stock ones alone.
- **Stock chop:** a loop one beat / 4 long, ending where you pressed, held as long as the key is. **Break:** saves the playhead when you press and jumps back to it when you let go. **Reverse:** plays backwards while held. The sound itself is made in R246's encrypted code, which we can't patch, but we don't need to.

## Timing

- A playhead jump (R246's locate) is a request. R246's audio code acts on it at the start of a later 64-sample block, so it is never instant.
- If that delay is the same every time, aiming the jump early puts the beat's start exactly on the beat. The host model proves it for 1, 2 or 3 blocks of delay. The probe measures the real delay, and whether it varies.
- Unknown until you test: whether a jump clicks.
- **STEFAN** has per-track speed and reverse, but a plugin can only move STEFAN's playhead and loop. Speed isn't open to plugins, so break or reverse on STEFAN would need hundekraft to add that.

## Chop designs, best first

1. **Stock chop, our settings:** drive R246's own chop with our own length (1/4 to 1/32, triplets) and re-trigger on the beat. It uses R246's own sound engine, so it should be as clean as the stock chop. Small: 1–2 days. Unproven: whether R246 accepts other lengths (a second probe).
2. **Beat jumps** (this probe): repeat, rolls that halve each time, skip ahead, or play the beats in a new order, all on the grid. A few days. Depends on the delay being steady and the jumps not clicking.
3. **A tape-track insert:** record each track as it plays and repeat it, like hundekraft's STUTTER but per track. Sample-exact, with fades, brake and gate. About a week. It takes the slot the channel strip uses (one plugin at a time), and it can only repeat what has already played.
4. **The tape loop points:** R246 loops cleanly, but every change also saves the tape's settings to the OP-1's database, overwrites your own loop, and the first pass may click. Last choice.

A fully separate tape player (reading the tape through hundekraft's tape-reading hook, muting the stock tape) is weeks of work, about as big as STEFAN. Not needed.

## Rule for every trick: the tape keeps time (Tim, 2026-12-04)

While a trick is held, the tape runs on unseen. When you let go, the playhead lands where it would be if you'd never pressed: the press point plus the time held, wrapped round the tape loop if one is on. It lands exactly on the sample, using the same early-aimed jump.

- **Chop:** repeat the slice, then rejoin the tape where it would be.
- **Break:** slow down or stop, then rejoin in time (R246 may already do this: the probe checks).
- **Reverse:** play backwards, then rejoin in time, not from wherever reverse took it.

All four designs follow this rule. The plugin keeps its own count of where the tape should be, so the stock tricks don't need fixing.

## Decision: s6 acts on the whole tape (Tim, 2026-12-04)

s6 tricks work on all four tape tracks together, and the tape keeps time underneath (the rule above). Per-track designs (a chop on one track, the per-track insert stutter) are out as the main s6 behaviour. Jumps of R246's playhead already move all four tracks at once.

## The probe (`build/ttprobe.knl` 0.3, 7,940 B, sha256 803e0561…; 0.2 in `build/old/`)

**Changed on 2026-12-04, before your test:** 0.2 replaces 0.1 (sha 9f76df83). Use 0.2. The old file is in `build/old/`.


It changes nothing on its own: R246 still gets every key, except Shift + s6.

- Plain s4–s8 on the tape screen: a pop-up shows the key, whether Shift was held, and which stock trick turned on (b, r, c), plus the stock chop's length in samples (L).
- Letting go of s4, s5 or s6 (alone): a pop-up a moment later, "drift N ms": how far the stock trick left the playhead from where it should be. 0 means R246 kept time. For s4 it also shows how far the break's saved playhead moved.
- Shift + s6 held: the beat under the playhead repeats, on the beat, until you let go. **New in 0.2:** letting go jumps to where the tape would be had you never pressed (slip). Then a pop-up shows the number of jumps, the delay (in blocks), the error and "slip N" (how many samples the release jump landed off; 0 is perfect).

### Steps on the OP-1 (after your OK)

1. STEFAN off. Record or keep a drum loop on the tape at the OP-1's tempo. Metronome on.
2. Workshop: add `ttprobe.knl`, Send to OP-1, press T1.
3. Tape screen, tape playing: hold s4, then s5, then s6, about 2 s each. Photo each pop-up. Then the same three with Shift held.
4. Hold s4, then s5, then s6 for about 3 s each and let go: photo each "drift" pop-up.
5. Hold Shift + s6 for about 8 beats. Listen: does each repeat land on the click, and after you let go is the loop still in time? Any click or gap at the jumps? Photo the pop-up. Then once more at a different tempo, and once with the tape loop on.
6. Done: untick ttprobe in the workshop and send again.

What I need back: the photos, and "on the beat / late / clicky", and whether the tape is in time after letting go.

## Keys while s6 is held (Tim's question, 2026-12-04)

**Yes: while s6 is held, the keyboard can steer the chop and play no notes.** Keyboard keys reach plugins first, as key events (hundekraft's latch plugin works the same way). A plugin can keep them from the synth on the tape screen and the mixer. MIDI and sequencer notes take another path, so they still play.

- **No stuck notes, with one rule:** a key let go after s6 is still taken, so it stays silent. A key already down before s6 must get its release, or R246 halts the next time that key is pressed. The probe follows that rule.
- **How the keys could steer it, best first:**
  1. **Pick the slice:** the keyboard is a bar cut into 16 (or 24) slices. Press a key and that slice plays, on the beat: playing beats in a new order like a sampler. Uses beat jumps (design 2).
  2. **Pick the length:** keys from left to right pick 1/4, 1/8, 1/16, 1/32, with triplets on the black keys. Hold two keys for a roll that halves. Works with design 1 (stock chop, our settings).
  3. **Roll rate by position:** the further right the key, the faster the repeat; let go and it plays on normally.
  4. **Record an order:** tap keys while holding s6 to make a beat order that loops until you let go.
- Pitch by key (tape speed) isn't open to plugins, so it isn't on the list.

**Second probe, `build/ttprobe2.knl`** (2,592 B, sha256 521e486e…), separate from ttprobe and safe to install with it. While s6 is held on the tape screen or the mixer, keyboard keys don't sound. A pop-up shows "tape key N dn taken", and on letting go of s6: how many were taken, still held, or passed. s6 itself still reaches R246 (and ttprobe's Shift + s6 test still works).

Steps (after your OK): install it with ttprobe. On the tape screen, tape playing:
1. Hold s6, play a few keys: silent? Photo a pop-up.
2. Hold a key, then press s6, let the key go, then s6: the note should stop normally.
3. Press s6, hold a key, let s6 go first, then the key: no stuck note.
4. Steps 1–3 once on the mixer.

## Effects on the tape, not just jumps (Tim's question, 2026-12-04)

**Yes: s6 + a key can run a one-bar, tempo-synced filter sweep on all four tape tracks**, with the live synth left dry. A plugin can only do that today through the tape-track insert, and only one plugin can own that slot: the channel strip has it if you use the strip. On the whole master (tape and live synth together) it works anywhere, with no clash.

Routes, best first for "all four tracks":
1. **Tape-track insert** (the slot the channel strip's tape strips use): the same filter on each of the four tracks, tape only. CPU is small (four simple filters, a few thousand cycles a block), but the OP-1 then runs hundekraft's own tape mix too. It clashes with the channel strip: one owner.
2. **Ask hundekraft for a tape-mix hook:** the core already has the tape's stereo mix in hand, before the synth is added (fxroute's `fr_snap`), but no plugin hook there. A hook would give one stereo filter on the tape only, no clash, the least CPU. Small for them; the cleanest.
3. **The whole master, from the plugin's block hook:** it runs where the output holds tape + live synth, before the master FX. No slot, no clash with your master FX, tiny CPU. The live synth gets swept too.
4. **The master-bus insert:** also the whole master; clashes with the channel strip (one owner). No better than 3.
5. **Driving your master FX's knobs, or R246's EQ:** whole mix, and only does something sensible if a filter is loaded there. Takes over your FX. Last.
6. **The LFO route (as Heaven's Gates):** it moves a sound's own controls (synth or drums), not the tape. Not for this.

Same kind of throws, all on the same routes (bar-synced, from s6 + a key):
- **Gate / stutter-gate** and **volume duck or fade:** cheap. For level only, even simpler: the plugin can move R246's own four track volumes for a moment, tape only and no clash (addresses known from hundekraft's code).
- **Bitcrush / sample-rate throw:** cheap, on route 1, 2 or 3.
- **Tape stop on the whole tape:** writing R246's tape speed from the block hook might do it with no audio code (unproven: R246 may set it back every block). Otherwise it needs a buffer: about a week.
- **Delay throw:** hundekraft's FX2 tape sends aren't open to plugins (ask hundekraft), so our own short echo on route 1 or 2 instead.

One thing to know from you: do you use the channel strip plugin (the tape strips)? If not, route 1 is free now.

## s6's own effects: a shortlist (Tim's question and choices, 2026-12-04)

**Hold s6 and press a key: the left octave picks a trick, the right octave picks an effect.** Effects go on the whole master (Tim). s4 (tape stop) and s5 (rewind) stay stock, so nothing here copies them. 22 of the 24 are cheap: tape jumps, or a little maths on each block. 2 need a short buffer. Effects never move the playhead, so the tape keeps time. The names are ours.

**Left octave, tricks** (tape jumps, no audio code, all cheap). The key order is the one Tim approved in the mockup (`test/mock_s6/`):

| Key | Trick | What it does |
|---|---|---|
| F | Repeat bar | repeat the 4 beats from the beat you're in |
| F# | Skip | play every other beat |
| G | Repeat 1/2 | repeat 2 beats |
| G# | Shuffle | each 4 beats in a new order |
| A | Repeat beat | repeat 1 beat (also s6 alone) |
| A# | 8T | repeat 1/8 triplet |
| B | Repeat 1/8 | repeat 1/8 |
| C | Repeat 1/16 | repeat 1/16 |
| C# | 16T | repeat 1/16 triplet |
| D | Repeat 1/32 | repeat 1/32, a buzz |
| D# | 6/8 | a beat's first three 16ths, each a triplet long |
| E | Roll | 1/4, then 1/8, 1/16, 1/32, one step a beat |

**Right octave, effects** (on the beat, end when you let go):

| Key | Effect | What it does | Cost |
|---|---|---|---|
| 13 | Close | low-pass sweeps shut over 1 bar | cheap |
| 14 | Thin | high-pass sweeps up over 1 bar | cheap |
| 15 | Wah | resonant filter swings at 1/8 | cheap |
| 16 | Slice gate | 1/16 on-off gate | cheap |
| 17 | Pump | ducks on every beat | cheap |
| 18 | Crunch | bitcrush plus lower sample rate | cheap |
| 19 | Grit | drive and soft clip | cheap |
| 20 | Ring | ring mod: metallic, bell-like; carrier pitch on a knob, or locked to the tempo | cheap |
| 21 | Sway | autopan, left-right once a beat (a knob picks 1/8 to 1 bar) | cheap |
| 22 | Tilt gate | gate whose rate follows how you tilt the OP-1 | cheap |
| 23 | Lift | an octave up | buffer (~20 KB) |
| 24 | Throw | 1/8 dotted echo that rings on after you let go | buffer (~70 KB at 120 BPM) |

**Dropped to make room:** Brake (tape stop, s4 does it), Sink (pitch dive, too close to tape stop) and Scrub (scratch, too close to rewind).

**Tilt gate:** the original OP-1 has an accelerometer (3 axes, no gyro), and a plugin can read it: Sketch+ already does, on hardware. Tilt left-right picks the rate, snapped to the grid so it stays in time: flat 1/8, a little right 1/16, more 1/32, a little left 1/4, more 1/2. Each gate opens on the beat grid, so changing the rate mid-bar never pulls it out of time. Tilt toward you could set the gate's length (short to long). The angles are first guesses, to tune on hardware.

- **Stereo:** the master at our hook point is two buffers, L and R, so Sway works.
- **Combine:** hold two effect keys to stack them (Close plus Thin makes a band-pass sweep). A trick and an effect go together too.
- **Depth:** the keys don't sense pressure, so a knob sets the depth while s6 is held.
- **CPU:** the cheap effects cost a few thousand cycles a block, and an FX gets 193k. The two buffer effects need under 100 KB between them; whether a feature can get that much memory is still to check.
- **On the master** the live synth gets the effects too (Tim's choice: no clash with the channel strip).

**What TE's effects do, as research** (PO-33, PO-32, EP-133, OP-Z):
- **Repeats and loops:** PO-33 has 16, 12 and shorter loops plus stutters. PO-32 has two beat-repeat speeds. EP-133 has repeat and stutter. OP-Z has two loop lengths.
- **Filters:** EP-133 has LPF, HPF and a filter LFO. PO-32 has an EQ sweep. OP-Z has a filter sweep.
- **Level:** EP-133 has tremolo. OP-Z has duck.
- **Lo-fi:** EP-133 has decimate. PO-32 has half rate, distortion and squash.
- **Pitch:** PO-33 has octave up and down, and unison. EP-133 has tape stop, octave down and random pitch. PO-32 has a pitch bend up and a pitch LFO. OP-Z has pitch and ramps.
- **Other:** PO-33 has scratch, reverse and 6/8 quantise. PO-32 has granular and a bouncing ball. OP-Z has echo, stereo and random.

The shortlist keeps the kinds of effect, not the names or screens. TE's manuals give no lengths: the bar and beat lengths above are our choices.

## Hardware results

- **ttprobe2, 2026-12-05 (first run):** on the tape screen, with the tape playing, Tim pressed s6, held three keys and let s6 go first. The pop-up read "s6 up: took dn3 up0 held3", as expected: all three key-downs were taken, and their key-ups were still to come, so they'll be taken too. This proves the plugin sees and takes keyboard keys before R246 on the hardware. Still to hear: were the keys silent, and did anything sound or stick when he let them go?
- **ttprobe2, 2026-12-05 (second run):** Tim held one key, then pressed s6, then two more keys. The pop-up read "s6 up: took dn2 up0 held2". The key held before s6 kept sounding and stopped when he let it go, whatever s6 was doing: the rule works (a sounding key always gets its release). The two keys pressed after s6 were taken. No "pass" count is right if the first key was let go after s6. The count only covers releases while s6 is down, because the pop-up comes at s6 up. Still to check: whether the two taken keys were silent, and the mixer.
- **ttprobe 0.2, 2026-12-05 (s5 drift):** stock reverse, held about 3 s, read "s5 off: drift -7944 ms". **Stock reverse doesn't keep time.** Drift = (speed − 1) × time held. That fits either a 4 s hold at normal reverse speed, or a 3 s hold at about 1.65× reverse. R246's code points to the second. Reverse puts the tape in its wind mode (`0xFF802960` = 3) and writes `0xC0000000` to `0xFF8029D0`, which looks like a wind speed target, so stock reverse may spin up past 1×. A hold timed against the metronome (8 beats) will tell. Either way, our version slips back in time.
- **ttprobe 0.2, 2026-12-05 (s6 drift):** after a long hold of stock chop (length not timed), the pop-up read "s6 off: drift -10634 ms". Chop holds the head inside its beat/4 loop, so the drift is roughly minus the hold time: about 10.6 s held. This matches Tim's complaint, "the stock s6 throws the whole thing out of time". The slip rule fixes it.
- **ttprobe 0.2, 2026-12-05 (Shift + s6, our jump):** the pop-up read "jump n9 lat2 err64..64 slip64". **The jumps work and the delay is steady (2 blocks), but every jump landed 64 samples (1.45 ms) early, and the slip landed 64 samples ahead.** The OP-1 shows the head one block after the locate takes effect, which 0.2 didn't expect. 0.2 also only made up a jump's error once, so the repeats crept about 1.45 ms earlier each beat: about 13 ms early by the 9th. The host model now reads the head 64 past, as the OP-1 does, and with 0.2's code it gives the same pop-up. **0.3** learns that offset and the delay on every jump, aims early by it, and makes up each jump's error on the next. Host model: every jump on the grid, slip 0, with delays of 1–3 blocks, with or without the offset. On the OP-1, 0.3 should read "err0..0 slip0 b64" (b = the offset learned). Not on hardware yet.
- **ttprobe 0.3, 2026-12-05 (Shift + s6, 16 beats held):** "jump n15 lat2 err0..0 slip0 b64". **Every jump and the release landed to the sample.** 15 jumps in 16 beats: the first beat plays, then it repeats 15 times. b64 is the offset 0.3 learned (the OP-1 shows the head one block late), as predicted. This proves design 2 (beat jumps) and the slip rule on hardware, as far as timing goes. Still to hear: does it click at each jump, and does it sit on the metronome?
- **ttprobe 0.3, sound (Tim, 2026-12-05):** "No clicks". Beat jumps are exact to the sample and click-free on the OP-1, so design 2 is settled.
- **ttprobe 0.3 again, 2026-12-05 (Tim thought it was tapechop):** "jump n7 lat2 err0..0 slip0 b64" and "jump n10 lat2 err0..0 slip0 b64". Two more sample-exact passes. That toast is ttprobe's, so tapechop wasn't running. With both loaded, tapechop would have taken s6 (and Shift + s6) first: input filters run before R246's tape key hooks, where ttprobe takes it. Neither claims anything, so both load. Untick ttprobe and ttprobe2 to test tapechop.
- **tapechop 0.1 on hardware, 2026-12-05 (3 photos):** s6 is taken on the tape screen, and the pop-ups show the right tricks ("repeat beat" for s6 alone, "repeat 1/8" for B, "roll" for E). The key choice works. **The slice bar collides with the stock screen:** at y 110 it sits on the stock row of tape icons (circles, square, slash), between the reels and the track lines. It's readable, but cluttered. The juggler build needs it moved. Tim: "it sounds great". The pop-up is `op1_toast`, a fixed ~2 s, so it lingers after a key is released. Tim wants it to follow the keys on and off. Next build: draw our own label in the tape `draw` hook (op1_text_*, the stock font) while s6 or a key is held, gone the moment it's released. Use the toast only for the error report.
- **tapechop 0.2 on hardware, 2026-12-05 (4 photos: fx too slow, drop, throw, crunch):** "things sound and work pretty good". The panel and label are right: Tim says "the pop up seems good", and the orange FX label sits at the top of the panel. **Throw got its memory:** the label read "fx throw", not "no memory". **Grit was too slow:** it showed "too slow", and the flag stayed on until a power cycle. Grit did three 64-bit divisions a sample in software (384 a block); it's the only effect that divided per sample. **New bar wasn't what Tim meant:** it grabbed the 4 beats from the beat it was pressed on. Tim wants the bar under the head *from the same place in the bar as s6* ("always at that shaker chop"). Tim is happy to swap Grit for something else. Fixed in 0.3.
- **Tim's FX notes, 2026-12-05 (after 0.6 was sent; he didn't say which build was on the OP-1):** "no low should be more extreme". Crunch "gets too loud; the texture is great". "grit is too subtle - let's make it a lo-fi bit crush thing". Ring "could use a higher modulator", and could it follow the amplitude envelope? "narrow is underwhelming - can we make it some kind of ghosty reverb? Or a delay variation; throw is so good". Close and Thin: "if you keep holding it they should come back, like a slow lfo". And: "if the reverb is too heavy we could replace narrow with 6/8 as a buffer effect". All handled in 0.7; the reverb fits, so 6/8 wasn't needed.
- **tapechop 0.7 on hardware, 2026-12-05 (Tim):** "no too slow errors, levels are good", "ghost rules". **Ghost and No lo's second stage fit the CPU** (no "too slow"). Ring's chirp was "a little off" and "too high": fixed in 0.8. He asked what Pump does, and whether s6 could take over the orange knob ("so I could change the ring mod carrier live"): proposed in `test/mock_knob/orange-knob.png`, waiting for his OK.
- **tapechop 0.10 on hardware, 2026-12-05 (Tim):** Crunch showed "too slow". Its top-end cut "is good at full distortion but should happen less as you lower the distortion amount". Both are handled in 0.11.

## Next step (proposed, 2026-12-05)

A first real s6 feature, tricks only:
- s6 alone repeats the beat under the head (no Shift).
- s6 plus a left-octave key picks the trick (keys 1–12 in the shortlist).
- Keys pressed while s6 is held stay silent, using ttprobe2's rule.
- On release, the tape slips back into time.
- s4 and s5 stay stock.

The right-octave effects come in a second build. A mock of the key map comes first, for Tim's yes.

## tapechop 0.1: the first real s6 (working name; tricks only, 2026-12-05)

`build/tapechop.knl` (11,784 B, sha256 c16c76bc). Not on hardware yet.

- On the tape screen and the mixer, **s6 is ours**: holding it repeats the beat you're in, and s6 plus a left-octave key picks a trick (the table above). If you hold two trick keys, the last one pressed wins; letting it go goes back to the other. Letting go of every key goes back to repeat beat.
- Keys pressed while s6 is held never sound, both octaves. The right octave does nothing yet. A note already sounding when s6 goes down keeps its release.
- **Letting go of s6 lands where the tape would be.** Each new trick also starts from where the tape would be now, so switching tricks never pulls the tape out of time.
- **The screen:** a pop-up names the trick, and the slice bar above the tracks shows the slice that is playing and the head inside it.
- s4 and s5 stay stock. With STEFAN on, and on other screens, s6 stays stock.
- A pop-up "s6 jumps N err .. lat b" appears after letting go only if a locate landed wrong.
- **Host test** (`test/host_tc.c`): all 12 tricks are checked against a separate reference model on every block. It covers 4 tempos, 3 beat phases, a locate delay of 1–3 blocks, and a head read 0 or 64 samples late. The release lands exactly, and the key rule matches ttprobe2.

## Chop And Punch 0.31: resting with key 6 off, Back in the juggler, the split CPU readout, the tracks kept (2026-12-13: `build/chopunch.knl` and the repo's `chopunch.knl`, 103,720 B, sha256 499cadc4…, without the pop-up. Test builds with the pop-up: the first `build/old/chopunch-0.31a.knl`, 105,592 B, sha256 b4abcadf…, and its timing build `build/old/chopunch-0.31a-cpu.knl`; the second (0.31b) `build/next/chopunch.knl`, 105,860 B, sha256 67c0f204…, timing build `build/cpu/chopunch.knl`, 107,368 B, d53f021f…)

- **The cuts that change nothing you'd hear or see (Tim: "Yes", for his heavy scene):**
  - **Rest with key 6 off:** once the effects' tails have faded, a block only keeps count. `test/host_rest.c` (new) runs a random player and checks that each resting block leaves all of the program's memory as the whole block would: 40 runs of 40,000 blocks, none differ.
  - **Back's memory records in the juggler only,** not in FX mode, where Back can't be pressed (about 4,000 cycles a block on the OP-1). Two tiny edges differ from 0.30: Back pressed in the first step after Shift back starts a step later, and letting Back go after key 6 off can end with up to 0.7 ms of silence.
  - **The timing build's toasts** (`build/cpu`, the same id): each part of the block (effects, chops, locate, Back, width, Record) and the screen (the stock tape drawing, the pop-up's, frames a second, the governor). In Tim's heavy scene (Sketch+, Heaven's Gates, Woof): 53k cycles a block on average, 103k at worst; the screen at 1.4 fps, the stock tape page ~180 ms of a ~714 ms frame and the pop-up ~130 ms, all stretched by the audio (gov 1). So the pop-up alone can't fix that frame rate, and covering the whole track (Tim's question) would save nothing: R246 redraws the tape page every frame and nothing skips it.
- **Fixed, found by the rest test:** since 0.28, with the head before the chops' bar start (the tape moved back while stopped under key 6, then played), Back's memory could write up to its own length before itself.
- **Fixed (0.31b, Tim: "let's fix that"):** the saved loop didn't keep each effect's own tracks, so after the OP-1 was turned off and on the older of two recorded effects played on the whole mix. The file (version 2) now keeps them; a 0.29–0.31 file still loads, without them. host_pin's new cases fail on 0.31 and pass now.
- **On the OP-1 (Tim):** key 6 off keeps the loops and chops; Back works in the juggler and right after Shift back; "tracks kept after the reboot".
- **The manual:** Record's "Its life" for 0.29 (the loop waits while key 6 is off, stays on the tape's bars, is saved) and the last line of Good to know. The README's two loop lines. Screens and key maps unchanged.

## Chop And Punch 0.30: the speed pass (2026-12-13; a local test build, not sent, released in 0.31: `build/old/chopunch-0.30.knl`, 103,736 B, sha256 932fdea0…, the "s6 jumps" pop-up on; its timing build `build/old/barcpu-0.30.knl`, 100,896 B, sha256 f267a775…)

- **Why (Tim, via the hub):** "Heaven's gates found it was wasting a lot of processing on unnecessary screen redraws can you have all the plugins check against that? And make sure we are squeezing efficiency we can. In graphics and audio."
- **The pop-up redrew everything each frame.** With key 6 on, it's drawn over the tape page, and the tape page redraws itself every frame while playing. 0.29a made 77–205 drawing calls a frame, 108 on average over 22 test scenes.
- **One background line:** the pop-up's black was 22 overlapping strips; now it's one line. That's 21 calls fewer a frame. The strips overlapped by an eighth of a pixel, so every 5th pixel row (11 rows) was only partly covered and could let the tape page show through faintly. One line covers it all.
- **The still part kept:** the icon, the texts, the length, the arrow, the ticks and the loop sign are kept as pixels once they've held for 3 frames, as Heaven's Gates 0.47 does, and put back each frame. Only the frame, the chop playing and the head are drawn. That's 23 calls a frame once kept, and 86 when something changes. It draws afresh every 90 frames, never keeps from a frame the screen throws away, and puts nothing back if the black underneath doesn't read as it did. It uses 16 KB more memory.
- **The juggler's maths:** finding the bar and the chop at the head took about 11 64-bit divisions a block (slow library calls). Now the bar is remembered and stepped (the same, the next or the one before), the rest are 32-bit divisions, and the head is a short long-division. By count, ~7–8k cycles a block less with chops playing; not measured.
- **The same sound and screen:**
  - 48 million places (blocks played through, jumps, wraps, tempos from 30 to 300 bpm) give 0.29a's answers exactly.
  - 23,760 frames (22 scenes, 3 panels, turns and keys, thrown-away frames) are the same with the kept part on and off. Against 0.29a, only those 11 seam rows differ.
  - Every effect renders bit for bit as 0.28 (413 files), and all the other tests pass.
  - 17 of 18 planted bugs were caught; the one missed changes nothing.
- **Second pass (Tim, via the hub: "Chop And Punch should be in the mix too", everything the other plugins found):**
  - **The kept part's signature is the drawing itself, run dry** (Sketch+'s way): nothing the pop-up shows can be left out of it.
  - **The loop's bottom edge did a slow library division for every 1/16 beat, every frame:** 64 a bar, up to 256 on a 4-bar loop, roughly 12k–49k cycles a frame. Now it counts its way along instead.
  - **Smaller per-frame cuts:** the numbers on the labels, the chops' places, the length's arrow and the width box no longer call the slow division either.
  - **Sound:** the slow signed divisions by a constant (the triplet rates, Pump, Echo, Ring, Comb, Mouth) are now exact unsigned ones, a few multiplies each. The chop count is a table. Back's and the width's sample loops are now hardware loops, with no calls inside. By count, about 1–4k cycles a block less with chops playing, less in FX mode; not measured.
  - **The same sound and screen:** every frame of the screen test is identical to the first pass, every effect renders bit for bit as 0.28, and 32 million checks of the new helpers match C's own results. 18 of 22 planted bugs were caught; the other 4 change nothing.
- **Size:** 103,736 B with the pop-up (0.29a is 99,200).
- **To check on the OP-1, in that build:**
  - Key 6 on with the tape playing: nothing flickers or stays stale after a turn or a key (width, length, tracks, Back's mirror, Latch, 2x, Order).
  - The Record-held orange window is solid.
  - A 4-bar loop with effects recorded: its bottom edge fills as before.
  - The CPU monitor with chops playing and with a loop, against 0.29a.

## Chop And Punch 0.29: the loop kept, pinned to the tape's bars, saved (test build 2026-12-13, the "s6 jumps" pop-up on: `build/old/chopunch-0.29a.knl`, 99,200 B, sha256 e2a770cc…, sent to Tim; released in 0.31)

- **Kept over key 6 (Tim, playing 0.28: "exiting chop and punch should not clear the punch recording or release latched chops etc. It would be really fun to have a bunch of crazy punch effects looping, and chops latched, then hit 6s and have everything get clean for a while. Then later I tap back in to chop and punch, and it's immediately back where it was. Or I can toggle 6s back and forth for even more dynamic changes. Meaning that the punch loop only gets cleared with a length of zero or if recorded over with no fx keys pressed – even after power save"; then "off too"):** key 6 off goes silent and keeps the loop, its length, Latch's chops, a latched length, Order and 2x; key 6 on plays them again at once. Keys still down as it goes off are dropped, as before, and so is Record. Keeping it costs nothing while off: the loop is only memory, read when key 6 is on.
- **Pinned to the tape (Tim asked what stopping, moving the head or the tape loop's in and out points would do; his rule: "the lowest key in chop mode (the first 16th) is always related to the first 16th of the current bar"; "Yes, pin it"):** with the loop kept, its bar 1 can't be the beat key 6 came on in any more, so it's a bar of the tape: the loop's bars count the tape's own bars from its start (4 beats a bar, as the chops' bar lines since 0.27). Recorded at a place on the tape, an effect plays at that place: after a stop, a head moved by hand, key 6 again, and over a tape loop of any length (a 2-bar FX loop over a 3-bar tape loop: 1 2 1, 1 2 1). An in point off a bar line doesn't move the bar lines (the metronome's 1). Empty, the loop starts on the tape's bar you're in. Without the tape's grid (the OP-1's clock not following the tape), bar 1 is the beat key 6 came on in, as before. Found while testing: after a stop under key 6, x has counted the tape loop's wraps, so the loop's anchor is put back on the tape too (the host test catches the old way after an odd number of wraps).
- **Back in at once:** each effect's orange is set to where the loop's steps leave it at that point (the last step before, else the loop's last), not for an effect you hold, so a filter the loop turned doesn't wait for its next step.
- **Saved (Tim: "even after power save", "off too"):** `/yaffs2/user/chopunch-loop.bin`, through kennel's file calls on the main loop (hundekraft's undo uses them): the length, bar 1, the order stamps, the rows as runs and orange's steps, with a sum. Written half a second after the loop last changed, not while Record is held; a few hundred bytes for a typical loop. Read back once at boot, after the loop's memory is wiped (about 70 ms), unless key 6 came on first; a file that doesn't add up is ignored and left as it is.
- **Tests:** host_tc's key 6 and record parts rewritten for keeping; `test/host_pin.c` (new, 10 cases: kept, the tape stopped and moved, its loop, back in, the file written, read, broken, missing, key 6 first). 14 planted bugs caught, the old anchor among them. host_tc both ways, host_cpu, host_ghost, host_restart, host_fresh pass; reg.sh 413 of 413 bit for bit 0.28 (render_back and render_width now start each demo afresh: a latched 1/8 carried into the next).

## Chop And Punch 0.28: the bar from the tape, the loop's length alone, Filter's resonance (released 2026-12-11: `build/chopunch.knl`, 90,836 B, sha256 91a8d2c2…, without the pop-up. Test builds, 2026-12-10 and 11, the "s6 jumps" pop-up on: the first `build/old/chopunch-0.28a.knl`, 91,788 B, sha256 4ce43bce…, sent to Tim; the second `build/old/chopunch-0.28b.knl`, 91,000 B, sha256 f5a044de…, not sent; the third `build/old/chopunch-0.28c.knl`, 90,768 B, sha256 c9134d32…, sent to Tim; the fourth `build/old/chopunch-0.28d.knl`, 93,212 B, sha256 e1ea11b3…, sent to Tim; on the OP-1: "no pop-up with 4s and 5s, all sounded good"; the fifth `build/old/chopunch-0.28e.knl`, 93,252 B, sha256 7cc9f91c…, sent to Tim; on the OP-1: "it's great")

- **Key 1 heard on the second 1/16 (Tim, after 0.27: "graphically pressing low F showed looping at the first 1/16th but I could hear that it was playing the second, that offset went all the way up the scale. Then I turned the mode on and off a few times, and it resolved itself"):** a fresh key 6 press took its bar's phase from the OP-1's beat clock (`b.next`) and only the beat number from the tape. After a stop mid-bar, a clock that starts on a beat where the tape starts (Heaven's Gates 0.3 saw that on the OP-1) puts its beats off the tape's grid; after a stop under key 6 with a chop playing, a clock that lines up at the tape's start and then keeps its play time is off by what the chop moved the head. Either way the bar, the screen with it, sat a fraction of a step to a step off the tape's bar line, until a press found the clock on the grid. Reproduced in `test/host_fresh.c`: key 6 latched with a chop held, the tape stopped (24 places through a beat and more) and played again, key 6 off, then a fresh press and key 1; the tape stopped with key 6 off, then a press; a plain press. Four clock models (A a beat at the tape's start, B its play time, C the tape's position, D the tape's grid at the start then its play time), 103, 120 and 133.7 bpm, keys 2, 3, 8, 16 held: 573 of 1,728 wrong on 0.27, one 1/16 off in many. The fix: with the clock following the tape, the bar's beats are the tape position's multiples of the beat length (`b.tape_pos`, the playhead), so the clock's phase no longer matters. 0 of 1,728 wrong. Tim's latch and length idea can't be it as such: key 6 sets the length back to 1/16 on every press, and the bar doesn't depend on the length.
- **The loop's length alone (Tim: "When adjusting the FX loop with the orange encoder pushed, the UI should only show the loop value; currently it's jumping around to any recorded FX states at the same time. That's confusing and may be impacting the recording"):** with nothing held, the window shows what the loop plays, and that took the place of the length's sign and value. Now, while orange is down for the length and for 1.5 s after, the window shows only the length. A host test records Gate, pushes and turns over its playback: on 0.27 the window said "gate 1/16" for 98 of 1,074 blocks. The push and turn don't touch the recording: its steps and Gate's setting are the same after, and going back to 2 bars keeps them. What did change it, since 0.24: a shorter length dropped the bars past its end (kept from the second build, below), and off clears the loop.
- **Shorter keeps the rest (Tim, asked whether a shorter length should keep the dropped bars until key 6 goes off: "yes, unless the user moves the bar count to 0, that should clear the loop"):** the second build. `lp_len` no longer cuts: a shorter loop plays its first bars and the rest keep their rows, orange's steps and the edge's map, so turning it longer brings them back as they were. Off and key 6 let go still clear it all (`lp_clear`); `lp_cut` is gone. Playback already stopped at the loop's end (`ke_play` to L − 1, the rows to L), and a Record punch cuts steps only inside the loop, so the hidden bars are left alone until they're back. Tests: 3 bars to 1 and back to 2 (bar 2's Trem and Filter and Filter's turn play again), stopped 3 to 1 to 3 (bar 3's Ring plays again), the map at 1 bar and back, the edge one bar wide at 1 bar; the backwards-block check now counts only its own Filter past the end. All six fail with 0.27's cut. The first 0.28 build is `build/old/chopunch-0.28a.knl`.
- **The order of two in the loop (Tim, after the first build: "in the fx record loop the order of fx when there are 2 at once should be stored. Ghost followed by gate is different from gate followed by ghost, but it seems to default to gate after ghost either way"):** the third build. Live, the older of two runs first in the chain (Ghost then Gate gates Ghost's tail; Gate then Ghost blurs the gate). The loop wrote each tick's keys but kept the order as one stamp per key, the last block it was written in, anywhere in the loop. So letting go of the second effect before the first made the first the newest: the order swapped on playback, which with the other way round both came out as Ghost then Gate. Reproduced: Gate then Ghost and Ghost then Gate, let go together, the second first, the first first; the second first was wrong in both orders, 18 of 18 blocks. Now each word keeps what plays, the two newest effects (a third drops the first, as held), and bit 0 (Record's, never written) says whether the higher key went down last; playback takes the order from the block's last tick with effects, and the stamps only for an effect ending in that block. All six cases right; planted bugs caught: the stamps alone, the bit the wrong way round, all three held written. The second build (shorter keeps the rest, not sent) is `build/old/chopunch-0.28b.knl`, 91,000 B, sha256 f5a044de.
- **The off jumps (Tim's photo: "s6 jumps 232 err-17208..10911 lat2 b64 f1"):** 232 jumps; at least one landed 17,208 samples early and one 10,911 late (2 to 3 sixteenths at 120 bpm); no tape loop wraps seen (no w); f1, the run ended on a tape stop. Not reproduced: in the host every locate lands exactly, before and after a stop and play under key 6 (3,888 cases of host_restart, err 0). So the OP-1 moved the playhead in a way the host doesn't model, or took a locate somewhere else. For the next photo the pop-up adds `off<n>` (jumps past 1,024 samples), `at<s>s` (the first one's time after the tape started) and `r` (that run went on after a stop under key 6).
- **Keys 4 and 5 under key 6 (Tim's photos of the third build: "s6 jumps 1133 err-74860..273738 lat2 b64 f1 off" and "s6 jumps 130 err-343243..336338 lat2 b64 f1 off", both cut after "off"; "Both times I was hitting 4s and 5s (tape stop and tape reverse) while FX loops were playing and I had latched keys. That said, it all sounded and worked the way I expected"; then "s6 jumps 69 err-5817..0 lat2 b64 off15 at5.2s" for "one where I only did a series of tape stops and another where I only did reverse", though both photos show the same numbers):** the fourth build. The cut: kennel's toast shows 47 characters (`toast_text[48]`, kn_core.c) and the 0.28 fields ran past them. The last photo: 15 of 69 jumps far off, all early (up to 5,817 samples, about a 1/16 at 114 bpm), never late, and no f, so the engine never saw the tape stop: the speed we read (TAPE_SPEED) didn't follow the tape stops, or not to 0. A jump watched for while the head moved at its own pace was taken for ours as soon as the head moved otherwise than the speed said, measured from where the head still was: up to the jump's length early. One within 1,024 samples was learned as the OP-1's lat and bias, so the next chop could land that far off (relearned on the one after). The break's jump back when key 4 goes up is the same kind of move. The fix: the head over 1,024 samples from where ours is aimed isn't ours, and the watch goes on for ours (8 blocks, then f4, as before). While key 4 or 5 is down and 0.5 s after (`ST_SETTLE`), nothing is learned or counted as an error; their moves are counted apart (`n_st`). Keys 4 and 5 stay stock: the input filter only notes them (`st_t`, `st_dn`). Not changed: where the engine is after them (x keeps its own time; with chops held the next jump puts the head back in time, as Tim heard). Host: keys 4 and 5 held through chops, with the speed we read following the tape or not (a tape stop slowing to a stand, then back to where it went down; a reverse at −100 samples a block, then on from there): nothing learned, no error, no f4, no report. The old watch (both changes undone) learned 2 to 4 times in each. The pop-up, shorter to fit: `s6 j<jumps> o<far off> z<s> a<s> k<s> e<lo>..<hi> f<n> r w<n> s<n> l<lat> b<bias>`: z the last far one's time before the run ended, a the first's after it started, k the first's after key 4 or 5 last went down or up; l and b only when they've moved from 2 and 64. Tim's numbers fit whole.
- **Filter's resonance (Tim, the release on hold: "I'd like to increase the resonance on the DJ filter a little so it's more pronounced"):** the fifth build. Filter was a 4-pole Butterworth (two Chamberlin stages, Q 0.54 and 1.31): no peak at all. Three sweeps on the demo loop (`build/sounds/filter-sweep-*.m4a`: 2 bars dry, orange end to end over 4 bars, 2 dry): now; A, Q 0.71 and 2.0, +4 dB at the cutoff; B, Q 0.71 and 3.2, +7.5 dB, which clipped on the bass at low cutoffs. Tim: "A, +4 dB". Simulated across the range: low pass +4.0 at 250 Hz to +3.0 at 5.7 kHz, high pass +4.2 to +10.6 (the Chamberlin high pass already rose +9.3 at 5.7 kHz). Held at its default (low pass 1 kHz) it's 0.1 dB louder than before; the sweep peaks at 29,985, no clipping. `FL_Q1` / `FL_Q2` (Q14 damping), no CPU change. host_tc: the peak at 1 kHz, +3.8 low pass and +4.6 high pass (fails at the old values: −0.6, +0.5). reg.sh against 0.27: only Filter's 32 renders differ.
- **The regression check, redone:** the 0.27 reference had been rendered with this session's own source (test/render_*.c include `../chopunch/chopunch.c` relative to themselves, so `-I` didn't point them at the old copy): the "bit for bit 0.27" checks above compared the source with itself. Rendered again from the v0.27 tree's own reg.sh: 0.28 with the old resonance is 413 of 413 bit for bit 0.27, so those results stand.
- **The manual (Tim: "Yes, edit the manual"):** two lines in Record. The length: "A shorter loop keeps the bars past its end, so turning it longer brings them back. Off clears it." The opening: "the effects (two at once in the order you pressed them)". `manual/Chop And Punch 0.28 manual.pdf`, 6 pages; only page 4's text moved, every screen and key map re-rendered byte for byte as 0.27's. The README needs nothing.
- **Tests:** host_fresh (new); host_tc: the loop's length over the loop's Gate, the report's new fields, a locate 5,000 off counted and not learned; its "not silent" sweep now takes the louder side (a 2-bar Sway sat on the right once the clock had run longer). host_tc both ways, host_cpu, host_ghost, host_restart pass; reg.sh 413 of 413 bit for bit 0.27. Planted bugs caught: the old bar (573 wrong), the loop's effects over the length, no off count, no run start.
- **On the OP-1 (the first build, Tim: "successful tests"):** the kick on low F after a stop mid-bar (key 6 off), the same with Latch and 1/8, the length alone on the window with the loop playing, and chopping with and without a stop under key 6. Then the stop under key 6 with a chop held (low G), key 6 off and on, low F: the kick (Tim: "this test worked as expected"; he'd asked which key 3 meant, the tape's 3 and the loop key both being 3: named by note now). The released 0.27 build is `build/old/chopunch-0.27.knl`.

## Chop And Punch 0.27: Order key and 2x (2026-12-10, `build/chopunch.knl`, 89,768 B, sha256 8643ea87…; on the OP-1: "2x feels good"; released)

- **2x (Tim: "what about a 2x toggle. It could work in one of two ways: 1. cutting off the latter half of the chop and playing the first half 2 times? So 16ths play at 32nds 8ths paly like 16th, etc 2. 2x plays the same chop but gated by width"; then "a mock and sound sample would be great, unless it's faster just to make a demo build and I try it on the actual op1"):** his first way, with width applied to each half, which gives his second way's gate too. High D# toggles it, latched like the lengths; key 6 off clears it. With chops playing, each step plays as two halves, both its chop's first half. With no chops it does nothing. Back plays each half backwards; width cuts each half; Mouth moves each half.
- **Order (Tim: "Or maybe the playback order is 1 button with 3 toggles (as played, forward, backward); that would free up a button"):** Up and Down are one key on high C#: as played, forward, backward, a tap each.
- **The screen:** "2x", small, after the length's arrow, at one place for every length (an OP-1 text's place is fixed when it's first drawn), on the length's line; with Back it flips, drawn in our own glyphs (`DBL_MIR`). The other place mocked: beside "latch" (B, `build/old/2x-0.27-ab.png`). Tim chose A: "after the arrow, same color as the arrow"; it's the arrow's dim blue now (`build/2x-0.27.png`). The first demo build (2x in latch's blue, 86,624 B, sha 5ca9212d) is `build/old/chopunch-0.27a.knl`.
- **2x's place (Tim, a photo of the second build: "the alignment of the 2x is off"):** it sat at one place, after the longest length's side arrow, so after "1/4" and its down arrow it floated about 12 px away, and it sat on the length's bottom, lower than the arrow and "latch". Now it starts as far after the arrow as the arrow is after the length (4.75 px of gap, from the text model: `test/gen_ui.py` writes `DBL_AT`, 10.6 after a down arrow's left edge, 15.3 after a side arrow's), and it's at y 63, centred on the line like "latch". An OP-1 text's place is fixed when it's first drawn, so each length and arrow has its own text slot (12, `T_DBL` + 2 × length + side). With Back, `DBL_MIR` is drawn from x 0 and moved there (`tc_poly` takes an offset). The sheet's top row is the old place, as on Tim's photo (`build/2x-0.27.png`). The second build (86,564 B, sha 13580f2e) is `build/old/chopunch-0.27b.knl`.
- **The bar from the tape's bar lines (Tim, a 2-bar loop with a kick on the first 1/16 of each bar: "When I hit 6 to go to chop mode and press the low F (leftmost key), I'd expect to be on the 1 of the bar and hear that kick ... I can't really tell why that key picks what part of the tape to make into a chop"; the old rule, the 4 beats from the beat s6 went down in, was his own from 2026-12-05; then "let's try from bar lines and I'll report back"):** the fourth build. The bar starts on the tape's bar line at or before the beat s6 goes down in. With the beat clock following the tape, a beat sits at a multiple of its length on the tape, so its number on the tape (rounded to the nearest, as a beat isn't a whole number of samples), mod 4, is how many beats to step back (`bar_floor`). It never steps back past the loop's start: a loop that doesn't start on a bar line starts its first bar on its first beat. With the clock not following the tape (`follows_tape` 0, read at the engine's start), it's the beat, as before. Everything counting from `bar_a` follows: the chops, Back's grid, width, Mouth, the screen's chop bar. Record's loop still starts on the beat (`lp_x0`), so with the juggler its bars can now differ from the chops'. On the OP-1 (Tim, his 2-bar loop): "Works, the kick is on the leftmost key now. I was wrong; this is much more musical and playable." The third build (2x placement) is `build/old/chopunch-0.27c.knl`, 86,840 B, sha 7568b5cd.
- **The loop's length, pushed and turned (Tim: "I keep accidentally changing the length of the FX recording loop. When I'm performing knob changes and switching between them rapidly to get a chaotic feel, I keep accidentally turning it without pressing any keys and changing/erasing the loop"; he asked what's best of push-and-turn, white, or Record + Shift, and the encoders' rating; "Yes, build it"):** the fifth build. With no effect held, orange sets the length only while it's pushed; a turn alone or a push alone does nothing there (a push alone was 2 bars). With an effect held, a push still resets it and a turn still turns it, pushed or not. Why not the others: white is a second knob for one setting; Record + Shift would need one key to wait, as each acts the moment it goes down (Shift goes to the juggler, Record mutes the loop). The rating: TE doesn't publish the OP-1's encoder; similar small push encoders (Alps EC11 family) are rated 15,000–30,000 turns and 20,000 pushes at minimum, and push-and-turn adds one press per length change. Not checked on the OP-1: that it sends turns while orange is pushed (the SDK's input hook takes them apart, so it should). Same cause as 0.26's "leaving FX mode cleared the loop".
- **The report, 4 times (Tim: "the current version still occasionally pops up the "debug" window, I'm not sure why/when and never can photograph it fast enough"):** that's `tc_service`'s "s6 jumps N err lo..hi lat L b B [f F]" toast, after the engine stops, only if a locate landed off (err) or never showed (f4); a plain tape stop says nothing since 0.21. In this build it comes up again every ~2.1 s (`REP_GAP` 1,450 blocks), 3 more times, so ~8 s in all, and stops when s6 goes down again (`lp_sess`). What the numbers will say: err is how far off a jump landed, in samples; f4, a jump that never showed in 8 blocks. The fourth build (bar lines) is `build/old/chopunch-0.27d.knl`, 87,492 B, sha 788fb4e8.
- **The report's numbers (Tim's photo of the fifth build: "s6 jumps 1223 err-102749..101968 lat2 b64 f1"):** 1,223 jumps; one measured up to −102,749 samples off and one +101,968 (a bar is 102,757 at 103 bpm); lat 2 and bias 64 as always by then; f1, the tape stopped under s6, which ended the run. The cause: with the tape loop on, a chop that ends at the loop's end meets R246's own wrap of the head (from the loop's end to its start) a block before our locate shows, as the head we read is a block ahead. The watch took that wrap for our jump, learned a bias up to a bar wrong, and the next chop was aimed that far off (one step from the wrong place); the jump after it measured the error back, hence the ± pair. Fixed: a jump that lands where the tape's wrap would put the head (a loop back from the head, at the loop's end, ±a block) and not where ours should is the tape's; the watch goes on for ours (`n_wraps`, " w" in the report). And an error over 1,024 samples is never learned (`LEARN_MAX`). The model tape now loops (`tl_on`, wrapping the head we read at the loop's end) and the reference is compared in the loop: the main script with the loop's end where chop 5 ends, and the bar's last chop held with the loop's end at the bar's end (0, −40, +50, −100 samples off), 4 tempos, lat 1 to 3, lead 0 and 64: 358 of 733 wraps met a jump, every jump exact. With the old watch: −88,200 (a bar at 120 bpm) and a chop 7,350 samples off. Tim's tempo and loop aren't known; not checked on the OP-1.
- **The length in words (Tim: "When changing the FX loop length we need some user feedback other than the line. On screen it should say OFF (zero bars) 1 BAR, 2 BAR, etc"):** the sixth build. While orange is down with nothing held, and 1.5 s after it comes up (`len_t`, `LEN_SHOW` 1,034 blocks), the window shows "loop" in the name's place and the length in the value's: off, 1 bar, 2 bars, 3 bars, 4 bars ("bars" as Bounce's and Fade's values). Mock from the code: `build/looplen-0.27.png` (`test/mocklen.py`, render_ui's `LEN=n`). The fifth build is `build/old/chopunch-0.27e.knl`, 88,036 B, sha 9973ee19.
- **"Bar" in one place (Tim, on the mock: "let's keep the BAR consistently placed, so when it's 1 BAR the S goes away but the type doesnt re-rag"):** the seventh build. The number and "bar" / "bars" are two texts: "bar" starts where "bars" must start to end at the value's right edge, and the number ends a space before it (`T_LNUM` right-aligned, `T_LBAR` left-aligned, `LPB_AT` from `test/gen_ui.py`: 49.8 and 39.3 px back from `VAL_X`). Off is the value as before. The sixth build (one right-aligned text, never sent) is `build/old/chopunch-0.27f.knl`, 89,236 B, sha e89e26b2.
- **The kick on 16 (Tim, the fifth build: "I had an error where beat 1 was playing beat 2. Not sure why, I hit reverse for a second and it fixed itself"; then "loop was on, I could tell it was wrong because I didn't hear the kick on 1, investigating and I found the kick/1 on 16"; "loop set by markers"; "reverse meaning pressing a# in chop mode"):** the ninth build. Not the loop's length (on the markers it's whole bars to half a sample) and not Back (it can't move `bar_a`). The cause, reproduced in the host: the tape stopped under s6 (or one block of it glitched: the transport, the speed or STEFAN) while the head played a chop. The engine stopped, and when the tape played again it started afresh: x was set to the head, which was playing the chop, and the bar came from the beat clock. With a clock that keeps its play time (our locates don't move it), the bar ended up as far off as the chop was: key 3 held at the stop put key 1 on the second step and the kick on key 16, Tim's case, and it stayed until s6 went down again. With a clock that restarts on a beat at the tape's start (Heaven's Gates 0.3 saw that on the OP-1) it was a fraction of a step off, depending on where the tape stopped. Only a clock on the tape's position, moved by our locates, was right. Back fixing it was chance: a second stop or glitch while Back aimed a step ahead put it right in 2 of the 6 places tried. The fix (`chop_block`, `rs_*`): when the tape stops under s6, the engine keeps where it was. x for the next block counts the tape's own motion while stopped (adv, so a spin-down or backwards too). At the stop it notes the offset playing and, with a locate in flight, the one aimed; the locate may already show in that block, before the watch sees it. When the tape plays again with the same tempo, the head shows which offset it plays. If it shows neither, the tape was moved by hand while stopped and x moves with it. The bar, the grid, the loop and the offsets stay. A new tempo, or a new s6 press, starts afresh as before. A locate still in flight is overtaken by the next block's, as the offsets differ. Test: `test/host_restart.c` (each case in its own process): s6 latched, a chop held (keys 1, 3, 8, 16), the tape stopped at 27 places through a step (every 3rd block), for 200 blocks, one block (a glitch), 200 with a 40-block spin-down, and 200 moved 12,345 samples by hand. Then key 1 must play the bar's first step, where the step is, and with no chops the tape must be where it would have played, to 8 samples. Run at 103, 120 and 133.7 bpm, the three clocks, a 2-bar loop on the bar markers: 3,888 cases, plus 972 with a new tempo while stopped (afresh). All right; without the fix, 3,774 of 3,888 are wrong. Deliberate bugs caught: no resume, no motion while stopped, the in-flight locate not considered, the stop block's showing not checked, x not moved with a hand move, the stop block's own motion left out, the tempo not checked. Not checked on the OP-1: what the beat clock really does after our locates; what glitches the transport; that a stop and play under s6 latched keeps the chops on the bar (latch key 3, stop the tape, play, then key 1: the kick). The ninth build (the fix, the square sign) is `build/old/chopunch-0.27i.knl`, 91,020 B, sha 7340c440. The eighth build (the loop sign) is `build/old/chopunch-0.27h.knl`, 89,816 B, sha b917bd33. Found by a forked session in scratch copies (its clock models A, B, C and the first resume, bounded to 4 blocks); here unbounded, with the motion count, the in-flight choice and the stop block's check, which its cases didn't need.
- **"LOOP", not "FX LOOP" (Tim: "the graphics look good. Should they says "FX LOOP" Maybe too busy on screen"):** recommended keeping LOOP: the fist already says FX mode, effects show their name alone, and the manual calls it the loop.
- **The loop sign (Tim, a comp and a photo of the tape screen: "this green arrow is part of the stock UI, maybe we use it in the orange like this comp"; "My comp is probably a little aysemetrical, not pixel accurate"):** the eighth build. The word "loop" is now the tape screen's loop sign, drawn in our own lines in orange (`IC_LOOP`, `test/gen_ui.py` `loop_icon`): a rounded box open at the top with an arrowhead pointing left at the gap. Its proportions are from his photo: 2.62 wide as tall (the photo 2.75), corners 0.3 of its height round, the gap from 0.26 to 0.36 of the width, the head to 0.56, half as tall as 0.29 of the box. It sits in the name's place: from the name's first stroke (x 79.1), as tall as the caps (y 70.2 to 85.1), at the caps' weight (1.75 px), symmetric, not his comp's place (x 91, a little lower). It isn't in the OP-1 font (`opfont.svg` has no loop glyph), so it's not R246's own drawing. Then (Tim: "The loop sign you made is too square. Please check the reference where it's got more of a pill shape"): by the numbers the photo's corners are about 0.29 of its height round, as ours were, but its ends read as half circles; ours is now a pill, its ends half circles, 2.75 wide as tall as in the photo (the tenth build; `build/loopsign-0.27.png` sets it beside the photo). Mock: `build/looplen-0.27.png`. Awaiting Tim's yes. The seventh build ("loop" as a word) is `build/old/chopunch-0.27g.knl`, 89,484 B, sha 0cee3484.
- **Sound samples** (`test/render_dbl.c`, 120 bpm): the loop, 2 bars of chops, the same chops with 2x for 2 bars, the loop again: 1/16, 1/8, 8t, 1/16 forward, 1/16 at width 75 %, 1/16 with Back. Also his second way at width 75 % for comparison (a scratch build without the halving).
- **Tests:** host_tc's reference model knows 2x: a second juggler script (2x on with no chop, chops, an arp, 1/8, 8t, 4t, 1/4, up and down, off and on mid-arp) at 3 locate delays, 4 tempos and 3 phases; five Back cases with 2x (exact at 122.5 bpm, within 2 samples at 133.7); Back's ring on the grid while 2x flips 20 times; width with 2x flipped mid-run; the keys (the Order cycle, 2x latched, kept across Shift, high C# and D# still tracks 1 and 3 in FX mode, key 6 clears both); the screen (2x's text, its mirror; 2x after every length's arrow, down and to the side, mirrored too, centred on the line; every text slot stays where it was first drawn); the bar lines: the main juggler script on the reference with the clock on the tape's grid, s6 in each beat of the bar, 4 tempos, lat 1 to 3, and `bar_floor` itself (the tape's bar lines, a loop on them and wrapped, a loop off them, no tape grid, a beat off whole samples); the length (nothing held: a turn alone, a push alone and a part detent before the push do nothing, pushed and turned sets it, a loop playing stays as it was; an effect held pushed and turned is its own; Record alone pushed and turned, nothing); the report (3 more times ~2 s apart, none early, stopped by s6); the tape loop (above); the length's label (pushed, turned, held down, 1.5 s after and gone, a turn alone none, off, 1 bar, 4 bars, Record alone none; "bar" from the same left edge for 1 and 4, the number a space before it, "bars" ending at the value's edge; the loop sign drawn, all of it, in orange, and not the word, gone with the label, with off too). The 0.26 trem check allows one beat that barely moves (its turn's top or bottom), since where it starts depends on the earlier tests. Deliberate bugs caught: no halving, no half steps, Back's grid or width's step not renewed when 2x flips, 2x not cleared by key 6, the Order cycle, no 2x text, no mirror; for its place: one slot for every place, a down arrow's place for every arrow, the old y, the mirror not moved, the old fixed x; for the bar lines: the beat instead, no loop guard, the grid always on, no rounding; for the length: a turn alone sets it, a push alone 2 bars, the turn not taken, a push never counted; for the report: no repeat, forever, early, not stopped by s6; the old watch; the label: none, no linger, always, always "bars", no number, "bar" right-aligned, the number at "bar"'s place, one slot for both, no sign, the sign always, the sign in blue, the word as well; the 0.26 trem bug still. One 0.26 check (trem at 4 bars with the tape stopped) assumed where in its turn trem starts, which depends on the earlier tests; it now checks that it moves every beat. reg.sh: 413 of 413 bit for bit as 0.26.
- **Smoothing at the edges (Tim, the tenth build: "2x feels good. At 2x 16 ant tempos over 120 maybe remove or reduce the smoothing at the ends (if that's happening)"):** none on plain chops or 2x halves, which are straight locates. Width's edges ramp over 1 ms and Back's ring fades in over 32 samples and out over 16; R246's locate is click-free on its own (ttprobe 0.3). Tim: "The width as was works well ... no need to change it."
- **Released (Tim: "Other than that let's build", then "Yes, release 0.27"):** the manual for 0.26 and 0.27 (Order, 2x, the bar line, push-and-turn, the new ranges, saved settings; screens `tapechop-2x` and `tapechop-looplen`; the effect screens back at Gate 1/16, Echo 1/8 dotted and Sway 1/4, which 0.26's steps had moved), the key maps, the GitHub page, GitHub v0.27 and Drive.
- **The report out of the release (Tim, a photo of it on the released build: "S6 JUMPS 232 ERR-17208..10911 LAT2 B64 F1"; "I don't think this screen should be anywhere in the public release. Save it as a debugging feature we can turn on for future private builds, but update .27 without it; no need for a new release"):** the "s6 jumps" pop-up is built only with `TC_REPORT` (DEVELOPING.md); barcpu keeps it (byte for byte as before, 88,000 B, sha256 98b15eb6…). 0.27 is now 89,768 B, sha256 8643ea87…, with no `op1_toast` import; the first 0.27 file, with the report (91,012 B, a006e101…), is `build/old/chopunch-0.27-report.knl`. The photo's numbers, not looked into yet: 232 jumps, off by −17,208 to +10,911 samples, the tape stopped under key 6 (f1).
- **Not checked on the OP-1:** how 2x sounds and feels at fast tempos (1/16 2x at 180 bpm jumps every 42 ms; 8t 2x is 1/24 notes); 2x with Back; the Order key's feel; the "2x" label's place; push-and-turn for the length. The 0.26 builds are `build/old/chopunch-0.26.knl` and `barcpu-0.26.knl`. reg.sh: 413 of 413 bit for bit (its renders don't follow the tape). barcpu 88,000 B, sha256 98b15eb6… (the ninth build's 88,008 B 3f80ad6d is `build/old/barcpu-0.27i.knl`; the eighth build's 86,912 B 106f91c5 is `build/old/barcpu-0.27h.knl`; the seventh build's 86,584 B 0ba23a31 is `build/old/barcpu-0.27g.knl`; the sixth build's 86,368 B 10fd42f7 is `build/old/barcpu-0.27f.knl`; the fifth build's 85,064 B e06e1c34 is `build/old/barcpu-0.27e.knl`; the fourth build's 84,520 B afdfc6f1 is `build/old/barcpu-0.27d.knl`; the third build's 83,892 B 79b3c758 is `build/old/barcpu-0.27c.knl`; the second build's, 83,728 B cf59b1ae, is `build/old/barcpu-0.27b.knl`).

## Chop And Punch 0.26: rates 1/32 to 4 bars with triplets, saved settings (2026-12-10, `build/chopunch.knl`, 85,292 B, sha256 32d1dd54…)

- **The rates, first build (Tim: "all time-based fx settings should go from 1/32 to 4 bars. As is it's not consistent and makes assumptions about rate based on typical uses"; then "echo is fine, it's mostly modulation based time-effects"):** Gate (after manual), Trem, Wah, Sway, Thick, Thin and Phase have the same 8 steps: 1/32, 1/16, 1/8, 1/4, 1/2, 1 bar, 2 bars, 4 bars. Before, Gate ran 1/32 to 1/4, Trem to 1/2, Wah to 1 bar, Sway 1/16 to 1 bar, and Thick, Thin and Phase 1/4 bar to 4 bars. Each old step sounds the same, and the defaults haven't moved. Echo, Bounce and Ghost keep theirs, and so does Fade (1/2 to 8 bars, a one-shot fade, not a cycle; Tim agreed). Wobble's orange is its depth, so it's unchanged.
- **Triplets, Fade and Bounce (Tim, after the first build: "Why not fade and bounce?"; "good on bounce, fade can drop 8 bars. we should add triplets where typical"; then "Sounds good, lets build"):** the seven modulation effects have 12 steps: 1/32, 16t, 1/16, 8t, 1/8, 4t, 1/4, 2t, 1/2, 1 bar, 2 bars, 4 bars (triplets stop at 2t). Fade and Bounce go 1/32 to 4 bars, straight (Fade's 8 bars is gone; a 1/32 Bounce is a single quick flam). Echo gets 16t, 8t and 4t: 16t, 1/16, 8t, 1/8, 4t, 1/8 dotted, 1/4, 1/4 dotted, 1/2. Labels in the juggler's style ("8t"). Every old step still sounds the same and the defaults haven't moved. The first 0.26 build (8 straight steps, sha f9332a46) is `build/old/chopunch-0.26a.knl`; its saved rows ("1:") are ignored by this one ("2:"), so settings saved with it start from the defaults once.
- **Saved (Tim: "I'd save that even after a power cycle - some users might want that to be their default"):** each effect's orange setting and the chop width are written to op1.db half a second after the last change, and read back at boot. A push of orange still gives the built-in default. Record's loop length isn't saved (key 6 resets it), and nor are the loop's own turns. Latch stays as it was (on until power off, not saved).
- **Found on the way:** with the tape stopped and the beat clock running, the effects counted only the place in the current beat, so a rate longer than a beat started over every beat. They count the beats now.
- **Before this (Tim, same day):** he thought leaving FX mode cleared the Record loop. It doesn't: what cleared it was orange with nothing held, which sets the loop's length (off clears it). His rules for keys held across Shift are already 0.25's.
- **Tests:** host_tc's new checks: every label and the top end for all ten (the seven, Fade, Bounce, Echo), a push to the default, 0.25's steps exactly, the triplets a third of the step above; saving half a second on and once, a power cycle reading it back, a push saved, the width alone saved, rows that don't parse left alone, a value out of range keeping its default, the loop's turns not saved; Trem at 4 bars rising beat after beat with the tape stopped. Planted bugs (the old beat count, no save on a turn, no width read, no save on a width turn or push, no triplets, an old row read, a wrong Echo time) all fail. host_cpu and host_ghost pass. Renders (`test/perf/reg.sh`): 0.25's files bit for bit under their new step numbers (332 of 333 in d, k, b, w; the one gone is Fade's 8 bars); new are the triplets, the steps past the old ends and nine sweeps (Bounce's sweep fires at its default, so it's unchanged).
- **Not checked on the OP-1:** that the settings come back after a power cycle; Sway at 1/32 and 1/16 on tracks (it moves R246's pans once a block); how the 2- and 4-bar steps feel. The released 0.25 builds are `build/old/chopunch-0.25-release.knl` and `barcpu-0.25-release.knl`. barcpu 82,496 B, sha256 fa427026.

## Chop And Punch 0.25: latch flips with Back (2026-12-06, `build/chopunch.knl`, 83,240 B, sha256 133fd2db…; on the OP-1: "works great"; released)

- **Latch reverses too (Tim, on the OP-1 with Latch and Back on: "latch needs to reverse as well, it should be like the whole pallet thing flips"; "sound-wise it's good"):** with Back on, "latch" flips with the rest of the chop window: it sits left, beside the width box, and reads backwards, drawn in our own line glyphs as the length is (the OP-1's text can't be mirrored). Only the screen changed: the 354 renders match 0.24 bit for bit. Tim saw the screen render first ("Yes, build it"). The released 0.24 builds are `build/old/chopunch-0.24-release.knl` and `barcpu-0.24-release.knl`. barcpu 80,212 B, sha256 cd0321d6.
- **On the OP-1 (Tim, same day):** "works great".
- **Released (Tim, same day: "Yes, release 0.25"):** on GitHub (main and the v0.25 tag) and Tim's Drive. Only the version changed in the manual, the GitHub page and its images are as for 0.24. The web Release is Tim's to make.

## Chop And Punch 0.24: Latch, Gate's manual, Record (2026-12-06, `chopunch.knl`, 82,668 B, sha256 e85a0b73…; released)

Tim, after trying 0.23 ("everything seems to work right"): Latch in place of 16T, a manual mute on Gate, and Record, a loop of what you play in FX mode, in place of 6/8. The screens follow his mockup round 2 (no word record, the fist turned over, a red bottom edge while recording). 0.23's source and test are `test/old/chopunch-0.23.c` and `host_tc-0.23.c`; its .knl files are in `build/old/`.

- **Latch (high E):** chops let go keep playing; one pressed with none down starts a new set; tapped again, off (a chop still down stays till it's let go). Mine: it stays on over Shift and key 6 until tapped. "latch" in blue, size 8, in line with the width box; a warning takes its place.
- **Gate's manual:** orange's first step, a mute while held. The slot's fade (4 blocks) is its edge. 1/32 to 1/4 are 0.23's steps, one along.
- **Record (low F):** 6/8 is gone, Gate and the rest one key right. Held, it writes the FX keys and track keys held, and orange's turns, into a loop of 768 ticks a beat (4 bars at most), in 6/8's 48 KB of the pool. The loop's keys play as if held: with yours, the two-at-a-time rule runs over both, in the order they went down. When the loop adds nothing, everything is 0.23's, bit for bit.
- **Its length:** orange with Record pressed last, off / 1–4 bars, 2 to start. Longer keeps its place; shorter keeps the bars before the cut (their orange steps too); off clears it; on again it starts on the bar. Let go of an effect while Record is still held and orange goes back to Record, as with two effects.
- **Its life:** key 6 starts it, empty, on the beat the juggler starts on. It plays on in the juggler and back in FX. Tape stopped, it waits; played again, bar 1 starts on that beat. Key 6 let go clears it and its length goes back to 2.
- **Screen:** Record held turns the fist over (an orange window, a black fist); the word record never shows. The main window's bottom edge is the loop's bars, filling as it plays: white, red while Record is held. Without the pool, Record shows no memory and does nothing.
- **Clearing is instant:** each bar has a generation in its words' top byte, so clearing a bar is a new number, not a wipe. The 48 KB is wiped once at the start (16 blocks, 768 words each) and again only when the numbers run low.
- **Tests:** host_tc's new parts: Latch, Gate's manual on the mix and on tracks, and a Record section (writes and plays back, track keys, overdub, yours on top and a third dropping the oldest, orange's steps, 3, 1, 2 bars and off, the juggler, the tape stopped, key 6 let go, held and latched, and the screen's lines and colours). All passed; host_cpu and host_ghost pass. The renders (`test/perf/reg.sh`): everything is 0.23's bit for bit except 6/8's files (gone), Record's (new, dry), and Gate's steps, which are 0.23's one along; manual is silent while held. `test/screens_rec.py` draws the code's screens beside the mockup: under 0.3 % of pixels apart.
- **barcpu 0.24** (`build/barcpu.knl`, 76,400 B, sha256 b8b3199e…): the readout now counts Record's loop too, in both modes.
- **To check on the OP-1:**
  - Latch: chops stay when let go, a new set, off; the "latch" text lines up with the width box.
  - Up / Down: tapped, it stays on (the arrow too); tapped again, the press order; the other replaces it; gone after key 6.
  - Gate at manual: a clean mute while held, no click in or out, on the mix and on a track.
  - Record: the inverted fist while held; the red edge filling; let go, it plays back in time (one block early at most); punched in over the loop (nothing from under it); tapped over a held effect, a gap at each tap; Record held alone, orange does nothing; orange with nothing held sets the length; an effect held over the loop plays alone (1, 3 bars, off); the loop playing on in the juggler; gone after key 6.
  - The edge's map: orange where the loop holds an effect, white where it holds none (and after Record tapped alone), dim orange ahead where it holds one; under Record, red only for what this press writes.
  - barcpu 0.24: Record held with two heavy effects (Ghost with Mouth or Echo), against 0.23's 62–82k.
- **Review pass (same day, before hardware; the first build is `build/old/chopunch-0.24.knl`, sha e5c0fde9):** an independent review and planted bugs (36 of 37 caught; the one missed changes nothing). Fixed: with the tape stopped, orange's length was ignored (off and on again kept the loop); loop keys that come in the same block now go in the order they went down, and a key you press is the newest even if the loop holds it; the loop's bar 1 is the juggler's when a beat falls in the first block; a block the tape doesn't move forward in is a stop (it could write a step past the loop's end); your turn wins the block it lands in. CPU: the loop's ticks are a multiply (were 4 libgcc 64-bit divisions a block), the step search is binary, the wipe is 256 words a block with each line read first. Everything else renders bit for bit the first 0.24 build. barcpu 78,324 B, sha256 2b8bc8c1.
- **Tim's answers (same day; the review build is `build/old/chopunch-0.24b.knl`):** (1) Record never works in the juggler: going there it stops, held or latched (pressed again in FX, it records again). (2) Record is pure overwrite, never a mix: held, it punches in what you hold now and nothing from under it, keys, track keys and orange's steps (an effect coming in gets a step of its setting as you hear it); held alone, it punches in silence, so changing the length (Record held) also clears what plays under it while held (asked). (3) Mine, Tim asked which: when the loop clears, the effects whose orange it turned go back to what you last set. Tests for each (they fail on the review build); planted bugs 45 of 47 (the two missed change nothing). barcpu 80,256 B, sha256 9d908c44.
- **Tapping Record (Tim, same day; the overwrite build is `build/old/chopunch-0.24c.knl`):** held alone, Record quiets the loop at once (the edge red), and that quiet is kept when you let go or a key comes in, so tapping it over a held filter drops the filter at each tap. Turn orange (the length) in the same press and the press is ignored: nothing goes, the loop plays on, the edge white. Held alone past the loop's whole length, all of it goes. Planted bugs 54 of 56 (the two missed change nothing). Found on the way: a test variable named `quiet` hid the harness's own and silently skipped the checks inside it; renamed, Gate manual's check wanted the wrong fade (the plugin is fine: the 4-block fade every effect has had since 0.23). The 354 renders match the overwrite build bit for bit. barcpu 83,176 B, sha256 92b2d1a2.
- **Orange and the length (Tim, same day; the tap build is `build/old/chopunch-0.24d.knl`):** with no effect held, orange sets the loop's length (off, 1–4 bars; a push, 2). Record has no orange of its own, so orange stays with the newest effect held, whenever Record was pressed. So orange no longer turns the last effect after you let it go. Record held alone and orange: the length, and that press erases nothing (mine; asked). Planted bugs 56 of 58 (the two missed change nothing); the 354 renders match the tap build bit for bit. barcpu 78,744 B, sha256 5e4960bf (smaller: its pop-up shows cycles, never a value, so the value's code is left out).
- **Tim's confirmation (same day; the orange build is `build/old/chopunch-0.24e.knl`):** Record has no orange at all: held alone, orange does nothing, so Record always records in FX mode (a turn no longer cancels the press). An effect you hold overrides the loop, Record or not: only what you hold plays and shows, and the loop's recorded turns don't move it; let go, the loop plays again as recorded (its last two effects in the order they went down, on their own tracks till a track key moves). This replaces my overdub (the loop's effects under yours). Under Record the effect you just let go no longer plays one more block. Planted bugs 56 of 59 (the three missed change nothing); the 354 renders match bit for bit. barcpu 78,028 B, sha256 b221f240.
- **The loop's map on the edge (Tim, same day: "could the bar have orange bits to indicate places where the loop has an effect recorded?"; he picked mockup B; the override build is `build/old/chopunch-0.24f.knl`):** behind the play position the edge is orange where the loop holds an effect and white where it holds none (never recorded, or quieted by Record held alone); ahead of it, dim orange where it holds one and grey where not. While Record is held, only the stretch this press has written is red; the rest of the edge keeps showing the loop. The map is a bit for each 1/16 beat (32 bytes for 4 bars), kept up as the play position passes, so the screen only reads it; track keys alone count as nothing. Planted bugs 65 of 69 (the four missed change nothing); the 354 renders match bit for bit; `test/screens_map.py` draws the code's screens beside the mockup, under 0.2 % of pixels apart. barcpu 79,424 B, sha256 b55923f4.
- **Up and Down latch (Tim, same day: "direction should toggle on/off or be replaced if say I'm toggled on forward and hit backward"; the map build is `build/old/chopunch-0.24g.knl`):** Up and Down work as the lengths do: tap one and it stays on, the arrow with it; tap it again for the press order; tap the other and it replaces it. Letting go of key 6 clears it, as it clears the length. Back stays held (Tim: "Back stays held"). The manual still says held: it waits for the hardware test. Planted bugs 70 of 74 (the four missed change nothing); the 354 renders match bit for bit. barcpu 79,652 B, sha256 3361f848.
- **Docs for 0.24 (Tim, same day: "I think we can make all the updates to files, manuals, and the repository"):** the manual is the shorter one drafted after 0.23 (6 pages, about half the words: the quick start under the title, one screen and the key map a page), with a Record page, Latch and Up / Down latched in the juggler, the effects one key along from Gate on low F#, and Gate's manual. The key maps have Latch and Record. The GitHub page has two new clips, `media/record.gif` (Record with Filter, then Gate, then a tap alone) and `media/latch.gif`, and the banner ends on Record's. Tim tried the Record builds ("this is all working great"), then the map and Up / Down latched ("orange and up/down working as expected"). 0.23's manual PDF is in `build/old/`.
- **Key 6 on page 1 (Tim, same day: "the main page should have some image like the knobs but for the button 6s"):** a drawing of key 6 beside the title, in the knob images' style and from Tim's photos of the key: the square key, the raised round cap and its bevel, the 6 and its orange dots (`manual/keys/key6.svg`, drawn by `test/key6.py`). Only page 1 changed; the PDF before it is `build/old/Chop And Punch 0.24 manual (before key 6).pdf`. On GitHub main and Tim's Drive (Tim: "Yes, both"); the web Release's PDF is Tim's to swap (`releases/chop-and-punch-0.24/chopunch-0.24-manual.pdf` is the new one).

## Chop And Punch 0.23: a lighter Ghost, the same sound (2026-12-06, `build/chopunch.knl`, 67,552 B, sha256 19b5e85b…; on the OP-1)

Tim: "Yes, lighter Ghost". barcpu 0.22 read Ghost ~62k alone, and it is the heavy half of every big pair (Mouth + Ghost 105–122k, at the 120k too-slow line). 0.22 and its barcpu and manual are in `build/old/`.

- **Its memory moved:** Ghost's 26 KB was the pool's last 26 KB, in the SDRAM bank it shares with the display, where kennel measured a cold cache line at 354 cycles against 193 in bank 0. Now it's Ghost's own, in the plugin's memory (heap 0, bank 0). The pool request drops to 408 KB (432 before); Echo has 7.5 ms more room than in 0.22.
- **Runs, not samples:** 0.22 did every stage sample by sample, working out and wrapping each ring's place each time (about 450 instructions a sample). 0.23 does a block in runs of up to 16 samples that stop where any ring wraps, each stage over the whole run (about 200 a sample). This works because a line's reads lead its writes by 2–20 samples, so no read meets a write from its own block.
- **The same sound, exactly:** a new test runs 0.22's Ghost beside 0.23's for 40,000 blocks (sends and none, clipping, orange and gain changes, tails, wipes, s6 up's cut, every ring wrapping). Every block matches exactly, and 10 deliberate bugs were all caught. The 353 renders are 0.22's bit for bit, except two Echo ones where the test's pool now leaves Echo more room.
- **Estimate (not measured):** 15–20k cycles less a block: Ghost alone ~40–45k instead of ~62k, Mouth + Ghost ~85–105k instead of 105–122k. Ghost's code is bigger (1.4 → 2.1 KB), which is counted in.
- **No memory:** Ghost never shows it now.
- **barcpu 0.23** (`build/barcpu.knl`, 68,820 B, sha256 5d196c3d…): the same readout as 0.22.
- **Manual:** `manual/Chop And Punch 0.23 manual.pdf` (11 pages): the no-memory line.
- **To check on the OP-1, barcpu 0.23 first:**
  - Ghost alone (0.22: ~62).
  - Mouth, then Ghost under it (0.22: 105–122); Filter, then Ghost (104–111); Ghost and Echo back and forth (90–103).
  - Ghost sounds as before.
  - Still open from 0.22: how the pairs sound, orange, the third key, the track keys.
- **On the OP-1 (Tim, 2026-12-06):** "ghost and everyone sound good, knob, keys, track keys all working as expected". So 0.22's pairs, orange, keys and track keys are confirmed too.
- **barcpu 0.23 (Tim's 7 photos; thousands of cycles a block, now / peak; the newest first):**
  - Ghost alone: 43/43 (0.22: ~62). 19k less, inside the 15–20k estimate.
  - Ghost, then Mouth under it: 82/82 (0.22, the other way round: 105–122).
  - Ghost with Echo: 69/69 (blurred), and Echo with Ghost: 62/62 (0.22: 90–103).
  - One over the other's tail: Echo 57/57 and 55/56, Ghost 59/59.
  - Not measured this time: Filter with Ghost.
- **Release prep (2026-12-06, Tim: "Yes, release prep"):** the folder now matches the repo, as the other plugins do: the GitHub page is `README.md` (was `github/README.md`), this log `NOTES.md` (was `README.md`), the page preview `build/readme-preview.png`, and `LICENSE`, `NOTICE` (kennel's) and `chopunch.knl` sit at the root. The sources changed in comments only: both builds re-pack to the same bytes.
  - The repo is `lessavyfav/chop-and-punch`, from v0.23. `build/`, the manual PDF, test binaries and `test/demo/` stay out of it.
  - The web Release: the knl, `chopunch-0.23-manual.pdf`, `chopunch-0.23-source.zip` (without `media/`), the hero PNG and the banner GIF.
- **Docs after the release (2026-12-06, Tim):** the docs say **key 6** for s6 ("I think people don't know what 6s means"; the TE guide calls keys 1–8 in tape mode the Tape Tricks keys, 6 is Chop, and players say "6"), keys 4 and 5 for s4 and s5. The code and DEVELOPING keep s6, the firmware's name. The first four effects' group is **Volume / pan** (was "Per track too": "call them volume/pan"). The punch-in clips (`media/punch.gif`, the banner's cut) show Gate, Phase and Echo ("let's showcase gate, phase, and echo"), Echo held over Phase so two play at once ("one of them should show double effects"). The manual PDF is rebuilt as 0.23; the one before is `build/old/Chop And Punch 0.23 manual (s6).pdf`. Among the manual's images only the key maps changed: the group names are centred over their keys (Tim's mockup: "this tagging will look better"; `test/keymap.py`).

## Chop And Punch 0.22: two effects at once, the file chopunch (2026-12-06, `build/old/chopunch-0.22.knl`, 66,636 B, sha256 adc96956…; not on hardware)

Tim, on the mockup: "B is better". On the file: "the knl file should be called chopunch". His rules: "orange knob controls whichever was pressed last" and "if a third key gets pushed, the first effect gets dropped". Every pair works, none left out. 0.21 and its barcpu and manual are in `build/old/`.

- **Two at once, in series:** hold one effect, then another, and both play, the first one first. A third key drops the first; it waits for the first to fade (~4 blocks, 6 ms). Let go of the third while the first is still held and the first comes back.
- **Orange** turns the one pressed last. Let go of it and orange turns the other.
- **Tracks:** the track keys go with the newest; the older keeps the tracks it had. Hold Gate and track 1, press Trem, let go of track 1: Gate stays on track 1, Trem goes to the whole mix. Let go of Trem and Gate keeps its tracks until a track key moves. Two level effects on one track multiply, and everything is given back exactly.
- **Echo, Bounce and Ghost** keep their order, held or ringing on, unless one is the second effect: then it comes after the first.
- **Every effect its own memory:** 6/8 and Bounce 48 KB each (the pool request is 432 KB, 384 before; kennel's cap is 512 KB a plugin), Comb and Wobble 4 KB each, and Thick, Thin, Filter and Wah a filter state each.
- **Switching costs less:** 0.21 cleared Comb's and Pitch's buffers (20 KB) in one block on every effect switch, ~10k stores to SDRAM, hidden by barcpu's 8-block skip. 0.22 clears a buffer after its effect stops, 1 KB a block. Pressed again within ~23 ms, that effect waits, dry.
- **Too slow** counts both effects and the tails: the tails fade first, then the newest stops, then the older. Neither comes back until s6 lets go.
- **The screen (Tim's B):** the newest as before, 10 higher; the older's name small and grey under it. The bar or squares are the newest's. Screens: `manual/img/tapechop-two.png` (Ghost, then Mouth), `tapechop-two-gate.png` (Filter, then Gate on tracks 1 and 4).
- **One effect alone is unchanged:** 353 renders bit for bit as 0.21. Host tests: every pair both ways (380), the order by ear (Crunch then a low Filter is duller than the reverse), the third key, orange, tracks, too slow, the wipes, 6/8 with Bounce, the screen.
- **The file:** `chopunch.knl`. **Delete `tapechop.knl` from the OP-1:** both take s6, so the workshop would ask which stays on.
- **barcpu 0.22** (`build/old/barcpu-0.22.knl`, 67,904 B, sha256 872352ca…): every block counts now, the switch too (0.21 skipped 8). With two, it counts both and the tails, and restarts when either effect or the newest's orange changes.
- **Manual:** `build/old/Chop And Punch 0.22 manual.pdf` (11 pages): FX mode, Tracks, the pop-up and Good to know updated; two new screens.
- **To check on the OP-1 (chopunch 0.22):**
  - Pairs: hold one, then another; both heard, the first one first. A few of each kind: Filter then Thick, Gate then Trem on one track, Ghost then Mouth, Mouth then Echo, 6/8 with Bounce.
  - Orange turns the last pressed; let go of it and orange turns the other.
  - A third key: the first drops out, and comes back if you let go of the third while still holding it.
  - Tracks: Gate with track 1, then Trem, then let go of track 1: Gate stays on 1, Trem on the whole mix.
  - The screen: the newest a little higher, the older's name under it, in grey.
- **Then with barcpu 0.22:** the heavy pairs (Ghost + Mouth, Ghost + Filter, Mouth + Wah), and Ghost and Echo back and forth again: every block counts now, so a switch peak shows if there is one.
- **barcpu 0.22 on the OP-1 (Tim's 14 photos, 2026-12-06).** Thousands of cycles a block, now / peak; the newest first:
  - Ghost + Echo, both ways: 90/99, 96/102, 103/103, 97/112. In 0.21, one over the other's tail read 82–89, with peaks up to 142.
  - Filter, then Ghost under it: 104/125, 111/111.
  - Mouth, then Ghost under it: 105/105, 115/132, 116/141, 118/130 (twice), 122/122. The heaviest pair: right at the 120k too-slow line (16 blocks running over it), which no photo shows tripping.
  - Wah, then Mouth under it: 68/138, 131/134. Steady ~68 (Wah 32 + Mouth 47 alone), so a lone spike of ~70k over; cause not pinned. The other pairs' peaks are 0–25k over their steady number.
  - A pair costs about its two effects added up: Mouth 47 + Ghost 62 ≈ 109 against 105–122. Ghost is the heavy half of every big pair.
  - The B pop-up on the OP-1: as rendered (the newest's name and value in orange, the older's name in grey under it, the bar on the right).
  - Not yet reported: how the pairs sound, orange, the third key, the track keys.

## Chop And Punch (tapechop 0.21): less CPU, the same sound (2026-12-05, `build/old/tapechop-0.21.knl`, 63,792 B, sha256 bfacbb14…; on the OP-1)

From Tim's barcpu photos (below, under 0.20). Tim: "Good on all this". Renamed the same day (Tim: "I decided Bar Fight is a dumb name, over clever. Let's call this thing 'Chop And Punch'; please update it globally"): the manual, the GitHub page and its banner, and the docs; the id and file stay `tapechop` (like Heaven's Gates' `hvnsg8s`). The suggested repo is `lessavyfav/chop-and-punch`. Every render is bit for bit as 0.20 (reg.sh, 353 files). 0.20 is in `build/old/`, with its barcpu and manual.

- **The effects' block-rate maths in 32 bits:** Gate, Trem, Fade, Pump, Sway, Wobble, Wah, Phase, 6/8 and Mouth found their place in the beat with a 64-bit `%` and `/` (libgcc) twice a block. Thick, Thin, Wah, Filter and Mouth did a 64-bit divide in `svf_f`. `q64` and `r64` give exactly C's results, from a 32-bit division whenever both numbers fit. Here they always do, short of 13 hours of the beat clock running. Tested against `/` and `%` on 2 million pairs. The chops' maths (`material`, `step_at`, Back) is left as it is: in Q14 the numbers don't fit 32 bits. That is next if the OP-1 shows this helped.
- **Ghost's wipe over 16 blocks:** when its tail ends, or s6 cuts it, Ghost clears its 26 KB a sixteenth a block (~13k each), not all in one (the 211k block). Ghost pressed in those ~23 ms waits for it. The first use wipes nothing: kennel clears the pool at boot and only Ghost writes there.
- **No report on a plain tape stop:** the toast Tim saw, "s6 jumps 0 lat2 b64 f1", came from stopping the tape with s6 on. That's harmless, and 0.21 says nothing then. A real locate error still shows.
- **barcpu 0.21** (`build/old/barcpu-0.21.knl`, 64,632 B, sha256 87bceb60…): the same readout, on 0.21.
- **Manual:** `manual/Chop And Punch 0.21 manual.pdf`, the same text (11 pages).
- **To check on the OP-1 with barcpu 0.21:**
  - Gate, Trem, Fade, Sway, Wobble, Mouth, Wah, Phase, Filter, Thick and Thin, each held ~3 s. If the divides were the cost, Gate falls from 19k toward Comb's 4k.
  - Ghost: let its tail end while Echo is held; the peak should stay near Echo's 25k (no 211k).
  - Stop the tape with s6 on: no toast.
- **Results on the OP-1 (Tim's 19 photos, 2026-12-05).** Thousands of cycles a block, as now / peak:
  - Gate 15/16 (19 in 0.20), Trem 17, Fade 18/19, Sway 20, Thick 24, Thin 25, Phase 27/28, Wah 32, 6/8 32/33, Filter 35, Mouth 47. So the divides cost Gate ~4k; the rest of the light effects' cost is something else.
  - The 211k spike is gone.
  - Ghost over Echo's tail, back and forth ("I did a lot of back and forth between ghost and echo"): 82–89 steady (Ghost ~62 plus Echo's tail ~24). Single peaks of 109–142, cause not pinned: barcpu 0.21 skipped 8 blocks after each change, so 0.22 counts them all.
  - Ghost's sample loop is 299 instructions (static count), ~20k a block, against 62k measured: it's mostly waiting on memory (SDRAM).
  - Stopping the tape with s6 on: no message (Tim).

## Chop And Punch (tapechop 0.20): Mouth the other way round (2026-12-05, `build/old/tapechop-0.20.knl`, 63,732 B, sha256 a9559819…; not on hardware)

Tim wanted orange on Mouth to have a job of its own, so I made two demos. A: a random vowel each step, with orange shifting the mouth. B: a random shift each step, with orange sweeping the vowels. Tim: "B".

- **Orange sweeps the vowel:** oo, oh, ah, eh, ee, in 8 steps from one to the next, so it slides. In this order each vowel sits next to its neighbours in the mouth (0.19's order went from ee straight to oh). The label shows the nearest vowel. Ah is the default, and a push goes back to it.
- **The step shifts the mouth:** every chop step (1/16, or the latched length) all three formants jump together to one of 9 places, a quarter octave apart, from an octave down to an octave up. It never lands on the same place twice in a row, and each move takes about 10 ms.
- **Level:** shifted up, it gets quieter (~3.9 dB an octave on the demo loop), so that is made up. Shifted down, it gets 5.5 dB an octave quieter, a little more than its loudness alone would need, so oo an octave down still peaks under full scale. Across the whole knob it stays within about 1 dB of the dry loop.
- **The rest is 0.19:** every other effect renders bit for bit as 0.19 (318 files). Mouth's sample loop is the same; the new work (the place between two vowels, the shift, the level) is once a block.
- **s6 claimed** (rebuilt the same day; the first 0.20, 63,640 B, sha256 469795fb, is in `build/old/0.20-noclaim/`): Chop And Punch tells the workshop it takes s6 on the tape screen and the mixer, so a second feature that takes s6 can't run beside it. The workshop asks which one stays on. The sound is the same: 353 files bit for bit.
- **Not checked on the OP-1:** Mouth's sweep and steps, with and without a latched length, and the CPU monitor on Mouth. Plus 0.19's list below.

### barcpu: the CPU build (`build/old/barcpu-0.20.knl`, 64,740 B, sha256 7982ec66…; on the OP-1, 2026-12-05)

Tim: "the more you know about how the CPU performs the better", with two effects at once in mind. The stock monitor can't be seen while s6 is on: it's the clock screen, and leaving the tape screen lets s6 go. So barcpu is Chop And Punch 0.20 with its own readout, under its own id (one at a time with Chop And Punch: they both claim s6).

- **The readout:** the pop-up's value shows two numbers, in thousands of cycles a block: the peak of the last ~0.4 s, then the peak since the effect, its orange setting or the chop length changed. FX mode shows the effect, the juggler the chops (with Back and the width). A block is ~580k; Chop And Punch calls an effect too slow over 120k.
- **What to report:** with all 4 tracks playing, each effect held ~3 s (both numbers), Mouth at oo and at ee, 3 chops at 1/16 with and without Back. Plus the stock monitor's page 1 (clock, Shift + help, T1) with the tape playing and s6 off, for what's left over.
- **Results on the OP-1 (Tim's 23 photos, 2026-12-05).** Thousands of cycles a block, as now / peak:
  - Ring 20/20, Bounce 15/18, Grit 25–29/34, 6/8 33/33, Crunch 36/40, Pitch 36–41/42.
  - Echo alone 24–25/25. Ghost alone 62–64.
  - The FX number counts any tail still ringing, because Echo, Bounce and Ghost ring on after their key. So Echo over Ghost's tail read 90–98 (peak 114), and Ghost over Echo's tail read 74–92 (peak 108). Orange doesn't change either effect's cost.
  - Echo twice peaked at a single 211k block. That is almost certainly the block where Ghost's tail ends and `gh_clear` wipes Ghost's 26 KB in one go: 12,953 stores to SDRAM. The too-slow guard doesn't trip on one block. But it is 36 % of a block on its own. The proposed fix is to wipe it over 16 blocks.
  - Chops: 3 at 1/16 read 42/43, and 56/58 with Back.
  - Stock monitor, s6 off: CPU 16 %, audio 25 % (≈145k), "INST 0 ENV 0 FX 0 REST 25", RAM 24.1 / 31 MB.
  - The second batch: Gate 19/19, Trem 19/20, Fade 18/21, Sway 23/23, Filter 34/34, Thick 26/26, Thin 26/26, Wah 34/35, Mouth 46–47/50 (oo and ee alike), Phase 28/28, Comb 4/4, Wobble 31/32.
  - Comb at 4k sets the floor: the beat clock, the loop and the mix. Gate does less work a sample than Comb but reads 19k, so ~15k goes to the block-rate maths in `level_gain`: two calls, each a 64-bit `pos % P` (libgcc) and, for Gate and Trem, a 64-bit divide. `sway_gains`, `wobble_delay` and `mouth_step` do the same. Each 64-bit divide likely costs a few thousand cycles, not hundreds. That's the next CPU pass: a running 32-bit phase instead.
  - A busy song (Tim: a sequencer playing an instrument with its FX, and the master FX), s6 off: CPU 44 %, audio 69 %, "INST 22 ENV 5 FX 6 REST 36". That leaves 31 %, ≈180k. On top of it: Ghost alone (63k, 11 %) is 80 %. Ghost plus chops with Back (121k) is 90 %. With Echo's tail stacked as well (166k) it's 98 %. The 211k spike (36 %) would go over, so likely a click in a busy song.
  - A toast "s6 jumps 0 lat2 b64 f1" came up. That's `tc_service`'s report after the tape stopped with s6 on (fail 1, no jumps). It's meant to stay quiet, but the check `err_lo != 0 || err_hi != 0` sees the unset range (0x7FFFFFFF..-0x7FFFFFFF) as an error. Harmless; fix: test the range only when `err_hi >= err_lo`.

## Chop And Punch (tapechop 0.19): faster, and Mouth on random (2026-12-05, `build/old/tapechop-0.19.knl`, 63,376 B, sha256 aa5a76aa…; not on hardware)

Tim: "comb through all the code, make sure everything is thoroughly optimized, then prepare a manual and mock up the GitHub page… I want to title it Bar Fight". Then "Formant frequency should randomly change at a sample and hold that is the equivalent or same as the chop length". The feature's id and file stay `tapechop` / `tapechop.knl` (a new id would be a second feature hooking s6). Its name was Bar Fight in the manual and on GitHub (Chop And Punch since 0.21). 0.18 is in `build/old/`.

- **Less CPU, the same sound:** every effect except Mouth renders bit for bit as 0.18 (326 files: every effect at its default, every orange step and the sweeps, Back and width).
  - Each effect has its own sample loop, so the effect switch runs once a block, not each sample.
  - 16 × 16 multiplies (1 cycle on this Blackfin) replace 32-bit ones (3 cycles) wherever the values fit, with the same results.
  - Estimated from the compiled loops (not measured on the OP-1), a sample costs: Crunch −37 %, Ring −33 %, Gate / Trem / Fade −29 %, Grit −25 %, 6/8 −13 %, Comb, Sway and Mouth −11 %, Echo −10 %, Filter −9 %. Ghost, Bounce, Back and Pitch save 1 to 3 %. Thick and Wobble cost 2 to 4 % more (register juggling), and the rest are within 2 %. That compares the multiplies alone: the switch no longer running each sample saves a little more on top.
- **Mouth on random** (Tim): the new default, orange's first step ("random"). Every chop step (the latched length, or 1/16 with none) it moves to another of the five vowels at random. It never lands on the same vowel twice in a row, and it holds between steps. Each move takes about 10 ms, so the steps don't click. The steps follow the juggler's bars when it has them, otherwise the beat clock. Turn orange one step right for Ah, then Eh, Ee, Oh and Oo, to pin a vowel as before (bit for bit as 0.18). A push of orange goes back to random. Demo: `test/demo/m4a/mouth-random-0.19.m4a`. Screen: `test/screens_ui/tapechop-mouth-random.png`.
- **Not checked on the OP-1:**
  - 0.15's to 0.18's lists.
  - The CPU monitor (clock screen, Shift + help, then T1): the effects should read lower than 0.18, Crunch most of all.
  - Mouth on random, with and without a latched length.

### Two effects at once (Tim's question, 2026-12-05; built in 0.22)

Moderate risk. One key alone would behave exactly as now; the risk is in the pairs.

- **The sound engine:** two effect slots in series. Thick, Thin, Wah and Filter share one filter state: each slot needs its own, which is small. Comb and Wobble share a 4 KB buffer, which can be doubled. 6/8 and Bounce share 48 KB, so that pair would keep "one stops the other". Echo, Ghost and Bounce already ring on alongside the next effect.
- **Tracks:** two level effects on one track multiply their gains, which is easy.
- **CPU, the real unknown:** a heavy pair (Ghost with Crunch or Filter) could near kennel's limit. 0.19's savings help. The too-slow guard would drop the second effect rather than both. This has to be measured on the OP-1.
- **Your design call:** which effect orange turns (the last pressed?), what the pop-up shows with two (two names, smaller?), and what a third key does (replace the older one?).
- **Suggested order:** after 0.19 checks out, a 0.20 that first measures the heaviest pairs on the OP-1.
- **After barcpu (2026-12-05).** Tim: "if you are not confident in 2 fx let me know. Only doing some of them and not others is something I'd pass on". So every pair, or none.
  - Confident: every pair can work, none left out. That means giving each effect its own memory and state.
    - 6/8 and Bounce each get their own 48 KB. The pool's request rises from 384 KB to 432 KB, under kennel's 512 KB cap.
    - Comb and Wobble each get their own 4 KB.
    - Thick, Thin, Wah and Filter get a filter state per slot.
  - CPU: the heaviest pair, Ghost with Mouth, is ≈110k (0.20's numbers), under the 120k guard on its own. Add the chops with Back and the tails, in a load like Tim's heaviest (audio 69 % before Chop And Punch), and it reaches the OP-1's limit. One effect with tails already gets there today (98 %). The guard should count all of Chop And Punch (the chops and both effects) and, when it's over, fade the tails, then the second effect.
  - Tim's heavy load (4 tracks, Sketch+ on a busy drawing on a poly synth, Heaven's Gates fully randomized, a long plug-in reverb) he calls unlikely: someone trying everything at once.
- **Tim's rules (2026-12-05):** orange turns whichever was pressed last; a third key drops the first. Proposed with them: let go of the newest and orange goes back to the other; the track keys go with the newest, like orange; the two run in press order (the older first).
- **Pop-up mockup** (`test/mock_two/two-effects-mockup.png`; a scratch copy of tapechop's own `tc_draw`, `test/mock_two/proto_two.diff`, in the OP-1's font). Two layouts, each in three states: Ghost then Mouth; then Echo, so Ghost drops out; Filter then Gate on tracks 1 and 4.
  - A: two rows at size 11, the older above in grey with its value, the newest below in orange.
  - B (suggested): the newest as now at size 16, 10 higher, the older's name small and grey under it.
  - In both, the bar or the squares on the right are the newest's. On the OP-1 each text position needs its own slot (R246 fixes a text's place, size and colour at its first draw): 2 more for B, 4 for A.

## tapechop 0.18: the new pop-up, Tim's design (2026-12-05, `build/old/tapechop-0.18.knl`, 59,940 B, sha256 91b655db…; not on hardware)

Tim sent his mockups and two icons (a butcher's knife for chop, a fist for punch, i.e. FX mode), then "values should be aligned right if FX", "let's make the chop knife the UX blue for fun", and "Yes, build it". Mocks: `test/mock_ui/` (`test/mockup_ui18.py`). The screens as the code draws them: `test/screens_ui/` (`test/render_ui.c` + `render_ui.py`). 0.17 is in `build/old/`.

- **Renames on screen:** Close is Thick, Formant is Mouth, Throw is Echo (Tim: "formant = mouth close = thick throw = echo"). The cheat sheet has the new names.
- **The pop-up:** a little square window on the left with the icon, the main window beside it.
- **Punch:**
  - The fist, in orange.
  - The effect's name on the left and its orange value on the right, both larger (size 16). The value always shows now, not only after a turn. A warning ("no memory", "too slow") takes the value's place; "too slow" no longer shows the cycles.
  - Far right: an orange bar for a master effect, or 4 squares for one with track options (Gate, Trem, Fade, Sway), tracks 1 to 4 from the top. A held track's square turns blue.
  - With no effect held, just the fist (and, for a moment, the one orange just turned).
- **Chop:**
  - The knife, in the UI blue.
  - The length, then an arrow in the darker blue from Heaven's Gates' LFO: down for the press order, right for Up, left for Down.
  - Top right, the width box: a light grey outline for the whole chop, dark blue for the part that plays (from the left for the first part, from the right for the last).
  - The chop bar below, as before.
  - **Back held:** the main window is drawn mirrored. The OP-1's text can't mirror, so the length is drawn with the plugin's own lines then. With no memory for Back, no mirror and "no memory" by the width box.
- **Everything sounds the same:** all FX renders, the Back demos and the width demos are bit for bit as 0.17 (329 files).
- **Not checked on the OP-1:**
  - 0.15's, 0.16's and 0.17's lists.
  - The pop-up as a whole: the icons read at that size, the arrow's dark blue shows, the background covers the panel to its frame.
  - The punch value sits right against the bar or squares (R246's right alignment).
  - Back's mirrored lengths look like the OP-1's own digits.

## tapechop 0.17: Tim's key order, Formant (2026-12-05, `build/old/tapechop-0.17.knl`, 56,864 B, sha256 b5128f72…; not on hardware)

Tim: "I'd like to try this order", "can you demo formant, I might get rid of pump", then "Formant is great! Orange picks the vowel". 0.16 is in `build/old/` and `test/old/`.

- **The FX keys in Tim's groups,** from low F:
  - On tracks too: Gate, Trem, Fade, Sway.
  - Filters: Filter, Close, Thin, Wah, Formant, Phase, Comb.
  - Weird: Wobble, Ring, Pitch, Crunch, Grit.
  - Time: 6/8, Bounce, Ghost, Throw.
  - The top 4 keys are still tracks 1..4.
- **Pump has no key.** That's my reading of "I might get rid of pump": 21 effects don't fit 20 keys. Its code stays, so it's easy to put back on a key.
- **Formant, new:** a vowel filter, three band-passes at a vowel's first three formants, the second 6 dB and the third 12 dB under the first.
  - Orange picks the vowel: ah, eh, ee, oh, oo. The default is ah. The label shows it ("fx formant  ee"), and a push goes back to ah.
  - A turn glides to the new vowel, 90 % of the way in about 50 ms.
  - Each vowel is 1 dB under the dry loop (K-weighted), with no clipping on it.
  - Master only: with track keys it says "master".
- **CPU:** Formant has its own block loop, as Crunch has. By instruction count that's about 25k cycles a block, a little over Filter's. It isn't measured on the OP-1.
- **Demo:** `test/demo/m4a/formant-sweep-0.17.m4a`, from the engine. Orange goes from ah to oo over 4 bars.
- **Everything else sounds the same:** all FX renders, the Back demos and the width demos are bit for bit as 0.16 (317 files).
- **Not checked on the OP-1:**
  - 0.15's and 0.16's list.
  - The new key order: each key plays the effect the cheat sheet says.
  - Formant by ear, the vowels and the glide, and that it never says "too slow".

### Proposed: Tim's key order, and Formant (Tim: "Formant is great! Orange picks the vowel"; built in 0.17)

Tim, after 0.16: "I'd like to try this order", in four groups from low F: the effects that also work on tracks (Gate, Pump, Trem, Fade, Sway), the filters (Filter, Close, Thin, Wah, Formant, Phase, Comb), the weird ones (Wobble, Ring, Pitch, Crunch, Grit), and time (6/8, Bounce, Ghost, Throw). Mock: `test/mock_fx/fx-keys-order-proposal.png` (`test/mockup_fx17.py`).
- **Formant is new,** so the list is 21 effects for 20 keys. Tim: "I might get rid of pump".
- **Formant, prototyped** (`test/proto_formant.c`, a model, not the engine): a vowel filter, three band-passes at a vowel's first three formants (a e i o u, Peterson and Barney), the second 6 dB and the third 12 dB down, levelled to the dry loop. Three ways orange could work, in `test/demo/m4a/`:
  - `formant-vowels-a-bar`: the vowels cycle a e i o u once a bar.
  - `formant-talk-on-the-beat`: oo and ah swap on the beat, a talking wah.
  - `formant-one-vowel-a-bar`: one vowel held, a bar each of a, e, i, o.

## tapechop 0.16: chop width not stepped (2026-12-05, `build/old/tapechop-0.16.knl`, 55,588 B, sha256 b3259b89…; not on hardware)

Tim: "width shouldn't be quantized to anything". 0.15 is in `build/old/` and `test/old/`.

- **Orange moves the width by every bit of the turn,** not in eighths. A tick is 1/64 of the chop, so it's 128 ticks end to end, like a MIDI CC. At the ends, 1/64 of the chop still plays.
- **The label shows the part that plays, in %:** "chop 1/16  first 50 %", "last 13 %". The middle is "whole", and a push still goes back to it.
- **Demo:** `test/demo/m4a/width-sweep-0.16.m4a`, first 2 % to last 2 % over 4 bars, a tick at a time.
- **Everything else sounds the same:** all FX renders and the Back demos are bit for bit as 0.15.
- **Not checked on the OP-1:** 0.15's list, and whether 1/64 of the chop a tick feels right on the knob.

## tapechop 0.15: chop width on orange (2026-12-05, `build/old/tapechop-0.15.knl`, 55,440 B, sha256 0951800e…; not on hardware)

Tim: orange in the juggler as "a square envelope that can be shorter than the chop length", then "width it is. yes take over orange only while chops are held", and to the demos: "Yes, pack it". 0.14 is in `build/old/` and `test/old/`.
- **Orange, in the juggler, while chops are held** (otherwise it stays the tape's or the mixer's). An eighth of the chop a detent (0.16: not stepped).
  - Counter-clockwise: each chop plays only its first 7/8 .. 1/8. Clockwise: only its last 7/8 .. 1/8 (it opens late). The middle: whole.
  - A push puts it back to whole. It's kept until power off.
- **The label:** "chop 1/16  first 1/2", "chop 1/16  last 1/8", "whole" for 1.5 s after a turn back or a push. With "no memory" the width isn't shown (it wouldn't fit).
- **The gate** follows each step in its own time, after Back (a backwards chop is gated as it plays), with 1 ms edges inside the open part. Lift the chops and the tape plays whole again.
- **Demos** (`test/render_width.c`, from the engine) in `test/demo/m4a/`: `width-first-half-0.15`, `width-last-half-0.15`, `width-first-quarter-8th-0.15` (1/8 latched), `width-sweep-0.15` (first 1/8 to last 1/8 over 4 bars).
- **Everything else sounds the same:** all FX renders and the Back demos are bit for bit as 0.14.
- **Not checked on the OP-1:**
  - Everything from 0.11 to 0.14.
  - That orange reaches us in the juggler while chops are held, and stays the tape's or the mixer's without them.
  - The width by ear: the gate lines up with the chops you hear, and its 1 ms edges don't click.

## tapechop 0.14: Sway per track, and Sway and Fade run per track (2026-12-05, `build/old/tapechop-0.14.knl`, 53,592 B, sha256 865a0be4…; not on hardware)

Tim: "For sway with tracks held I'd like them to run independently … This would be a great way to get swirling stereo fields", then "If it's not aggressive of the processor I'd do the same with fade". 0.13 is in `build/old/` and `test/old/`.

- **Sway with track keys:** those tracks' own mixer pans swing left and right, at Sway's rate (orange), from where each is set. The other tracks, the live synth and the master stay put. With no track key, Sway is on the master as before.
- **Each track runs on its own,** from when its key goes down:
  - Tracks held before Sway start together.
  - A track pressed later starts from the beginning. Hold Sway at 4 beats (orange) and press 1, 2, 3, 4 a beat apart: they run a quarter turn apart. At 1 beat, presses a beat apart line up again.
  - Lift one and it glides back to its pan in 6 ms. Press it again and it starts over.
- **Fade with track keys works the same way:** each track fades on its own clock from its key, lift it and it comes back in 6 ms, press it again and it starts over.
- **Let go:** every pan and volume goes back to where it was, unless you turned it in the mixer meanwhile.
- **CPU:** a few thousand cycles a block at most, of 193k.
- **Everything else sounds the same:** all 327 FX renders are bit for bit as 0.13.
- **Not checked on the OP-1:**
  - All of 0.12's and 0.13's lists.
  - That moving the mixer's pan every block sounds smooth, and how wide its pan law sounds.
  - Fade on tracks by ear.

## tapechop 0.13: Bounce let go while rising stops at the top (2026-12-05, `build/old/tapechop-0.13.knl`, 51,124 B, sha256 038f614f…; not on hardware)

Tim, on how Bounce comes back: "I think it should just rise if you let go while rising". Fade held is right (Tim: "right on the money"). 0.12 is in `build/old/` and `test/old/`.

- **Bounce:** let go while it drops and it rests at the bottom, as before. Let go while it rises and it rises to the hit at full level and stops there (0.12 dropped once more). Held at the top, it drops again.
- **Not checked on the OP-1:** all of 0.12's list, and this.

## tapechop 0.12: Back, Bounce bounces back, Fade fades back up (2026-12-05, `build/old/tapechop-0.12.knl`, 51,028 B, sha256 b90c423f…; not on hardware)

Tim on the Back demos: "Yes, build it". Then, while it was being built: "bounce should bounce "back" if it stays held", and "fade should also fade back up after being faded out for a bit". 0.11 is in `build/old/` and `test/old/`.

- **Back (A#, held), as in the demos:**
  - With chops held, each step plays its chop backwards. With a length latched and no chops, each step plays backwards in place. Alone, the bar plays backwards.
  - The step you're in plays on, the next plays it backwards, and from then on each step plays its own tape backwards, in phase. Pressed right after s6, it still starts on the next step.
  - Let go: forward again as soon as the head is back, 2 blocks (3 ms) later.
  - How it works: the head reads one step ahead into a ring in Throw's memory, and the plugin plays the ring backwards. Back stops Throw while it has that memory.
  - Each backwards step fades in over 0.7 ms and out over 0.4 ms. Where the head jumped in the step's first block, the samples before the jump are muted first (up to 1.4 ms).
  - If a step is longer than the memory (1/4 under 33 bpm), the label reads "chop 1/4  back  no memory" and the tape plays on.
- **Bounce held on bounces back:** the drop runs backwards (the gaps grow and the bounces get louder), the hit comes again at twice the length, then it drops again. Let go and it comes to rest at the bottom.
- **Fade held on fades back up:** out over its length, out for as long again, back up the same curve backwards, up for as long, and again.
- **The demos now come from the engine:** `test/render_back.c` runs the three Back scripts through the engine itself, on a model tape whose locates show 2 blocks late, as the OP-1's do. They match the approved prototype (correlation 0.996–0.9995 a bar). The difference is the short mutes and fades where the prototype crossfaded.
- **Demos** in `test/demo/m4a/`:
  - `back-alone-0.12`, `back-in-place-8th-0.12` and `back-chops-0.12`, from the engine.
  - `bounce-back-0.12`: held 4 bars at 1 bar, so down, up, down, up.
  - `fade-back-0.12`: 1 bar, so out, silent, up, full. `fade-back-half-bar-0.12` runs the cycle twice.
- **Everything else sounds the same:** 319 of 327 renders are bit for bit as 0.11. Bounce and Fade change only from the point where they now come back.
- **Not checked on the OP-1:**
  - Everything since 0.7.
  - A locate at every step, one step ahead: whether it stays as exact as the juggler's. The pop-up after s6 reports any that miss.
  - Back by ear, mainly the fades at each step.
  - 0.11's CPU changes, and Back's ring (about 3k cycles a block).
  - Bounce and Fade held past their length.

## tapechop 0.11: Crunch lighter on top, less CPU (2026-12-05, `build/old/tapechop-0.11.knl`, 41,636 B, sha256 99100bac…; not on hardware)

From Tim's 0.10 test: Crunch showed "too slow", and the top end it cuts "is good at full distortion but should happen less as you lower the distortion amount". 0.10 is in `build/old/` and `test/old/`.

- **Crunch's top end follows the drive.** At +30 dB it's as 0.10. Lower down the filters open, until at +3 dB they're off. Above 4 kHz against the dry loop:

  | Drive | +3 | +6 | +9 | +12 | +15 | +18 | +21 | +24 | +27 | +30 |
  |---|---|---|---|---|---|---|---|---|---|---|
  | 0.10 | −16.5 | −15.9 | −15.5 | −15.0 | −14.4 | −14.0 | −13.5 | −13.2 | −12.8 | −12.5 |
  | 0.11 | −3.7 | −4.7 | −5.6 | −6.6 | −7.6 | −8.6 | −9.6 | −10.6 | −11.5 | −12.5 |

  Every step is still 2 dB under the dry loop. The fuzz itself is unchanged (2 % THD at +3 dB, 43 % at +30).
- **Why "too slow":** Crunch alone costs about what Filter does, and Filter ran fine on the OP-1. Most likely a tail was still ringing (Ghost's, Throw's or Bounce's) and the two together went over.
- **Short of CPU, the tails go first:** an earlier effect's tail fades out, and only if the held effect is still too slow does it stop. The label then gives the cycles, "fx crunch  too slow 131k", so we learn the real numbers.
- **Less CPU everywhere, same sound** (every effect and step renders bit for bit as 0.10, Crunch aside):
  - No more 64-bit multiplies per sample. Each was a slow library call, and Close, Thin, Wah and Filter made 3 of them per filter stage per sample.
  - Throw, 6/8 and Bounce read each cache line before writing it, so their writes hit the cache. The SDK's notes put a miss at about 100 cycles, and these three missed on every write.
- **Demos** in `test/demo/m4a/`: `crunch-0.11-light.m4a` (+3 dB), `crunch-0.11-default.m4a` (+15), `crunch-0.11-sweep.m4a` (orange from +3 to +30 over 4 bars).
- **Not checked on the OP-1:**
  - Everything since 0.7.
  - Crunch with and without a tail ringing. A "too slow" now comes with a number: a photo of it tells us how far over.
  - The new top end by ear.

## tapechop 0.10: Filter, 6/8, Pitch, Bounce, Crunch a fuzz (2026-12-05, `build/old/tapechop-0.10.knl`, 42,760 B, sha256 f25fb92a…; not on hardware)

Tim's OK of the proposal (`test/mock_fx/fx-keys-proposal.png`): "Yes, build 0.10". The keys stay where they were; the current map is `test/mock_fx/fx-keys.png`. 0.9 is in `build/old/` and `test/old/`.

| Key | Effect | Orange | Default |
|---|---|---|---|
| low A (was No lo) | **Filter**, DJ style, 4 poles | left low pass 44 hz .. 5.7 khz, middle flat, right high pass 44 hz .. 5.7 khz, half an octave a detent | low pass 1 khz |
| low A# (was No hi) | **6/8**: each 16th lands on a triplet | straight, 25 %, 50 %, 75 %, full | full |
| E | **Crunch**, now a warm fuzz | how hard, +3 .. +30 db in 3 db steps | +15 db |
| high A# (was Lift) | **Pitch**: Lift and Drop in one | −12 .. +12, a semitone a detent, no 0, clockwise up | −12 |
| high B (was Drop) | **Bounce**: the hit you're on repeats faster and quieter, a dropped ball | how long, 1/2, 1, 2, 4 bars | 1 bar |

- **Labels:** "fx filter  lp 1 khz", "flat", "hp 250 hz"; "fx 6/8  50 %"; "fx crunch  +18 db"; "fx pitch  -12"; "fx bounce  2 bars". All 1,106 labels fit (widest 246 of 251 px).
- **Changed from the mock:**
  - The filter stops at 5.7 kHz, not 10 kHz: the filter goes unstable above about 6 kHz.
  - The label reads "lp" / "hp", since "low pass" didn't fit.
  - 6/8 leaves a short gap: each 16th plays its own length on its triplet, then it's quiet until the next one.
- **Memory:**
  - 6/8 and Bounce share 48 KB, so holding one stops the other.
  - They need a pool of at least 128 KB, or the label says "no memory" and the sound stays dry.
  - Throw's 1/2 now fits down to about 67 bpm (0.9: 58). Below that it halves, as before.
- **Bounce** starts on the press, keeps ringing after you let go, and ends within its time. s6 off ends it too.
- **Crunch:** 40 Hz off, the lows under 250 Hz +5 dB into the drive, 3 kHz off before it, a soft clip with a bias that follows the level (even harmonics at every drive), then two poles at 2.2 kHz. Every step is 2 dB under the dry loop. Above 4 kHz it's 11–15 dB under dry. Grit stays the lo-fi crush.
- **Levels against the dry loop:** Filter −0.6 dB, 6/8 −0.3, Pitch −5.0 (as Drop was), Bounce +0.8, Crunch −2.0. The 15 other effects sound exactly as in 0.9.
- **Demos** in `test/demo/m4a/`:
  - `filter-sweep.m4a` (orange from low pass 44 Hz to flat to high pass 5.7 kHz over 4 bars)
  - `six-eight.m4a`
  - `bounce.m4a`
  - `crunch-fuzz-1-light` / `-2-default` / `-3-full.m4a`
- **Not checked on the OP-1:**
  - Everything since 0.7: 0.8, 0.9 and 0.10.
  - That knob events reach the feature hook in FX mode, and that orange's push is key 0x3E.
  - That the pool gives 384 KB.
  - The filter's CPU near 5.7 kHz (it costs what 0.7's No lo did, which was fine).
  - All five by ear, mainly 6/8's gaps, Bounce's tail and the fuzz at +30 dB.

### Proposed: Back (A#) in the juggler (Tim: "Yes, build it"; built in 0.12)

Back still shows "back soon". The plan, replacing the probe in "Can our engine play backwards?" below:

- **How:** a buffer, not the tape's own reverse. Stock s5 doesn't keep time, and our locates are proven to the sample.
  - The head plays one step ahead (1/16, or the latched length).
  - The plugin records that step, then plays it backwards when its time comes.
  - The tape only plays at 1×, so a step can't play backwards until all of it has been read: its end comes first.
- **What you hear** (as the spec below says):
  - With chops held: each step plays its chop backwards, on the grid.
  - With a length latched and no chops: the tape plays on, and each step plays backwards in place.
  - Alone: the bar plays backwards as one piece.
- **On the press:**
  - The step you're in plays on as normal.
  - The next step plays that step backwards. You hear what you just played, reversed, at most a step late (1/16 at 120 bpm is 125 ms).
  - From the step after that, it's in phase. Letting Back go is immediate.
  - The other way: wait and start in phase. That's always the right chop, but up to two steps late.
- **Memory:** one step, at most 1/4. That's 172 KB at 60 bpm. Back borrows Throw's memory, so it stops Throw if Throw is latched on.
- **Catches:**
  - The tape and the live synth reach us mixed, so a synth playing from a sequencer gets reversed too, a step late.
  - Jumps land on 64-sample blocks, so each reversed step fades in over its first 1.4 ms or less.
- **CPU:** a copy and a read a sample, no maths.
- **Not known until the OP-1:** whether a locate every step, one step ahead, stays as exact as the juggler's do now (it's the same kind of jump).
- **Demos** (Tim: "Yes, demos"), from a model of this proposal, not the engine (`test/proto_back.c`, on render_fx's loop; each jump crossfades over 1.45 ms). Back is pressed 40 % into a 16th each time, so you hear the first step play the one before it backwards. In `test/demo/m4a/`:
  - `back-alone.m4a`: 2 bars of the loop, then Back alone for 4 bars (the bar backwards), then the loop.
  - `back-in-place-8th.m4a`: 1/8 latched, no chops: each 1/8 backwards in place, for 4 bars.
  - `back-chops.m4a`: four chops held at 1/16 from bar 3, Back over bars 4 and 5, the chops forward again in bar 6.

## tapechop 0.9: the orange knob in FX mode (2026-12-05, `build/old/tapechop-0.9.knl`, 37,580 B, sha256 3f34a342…; not on hardware)

Tim's OK of the mock (`test/mock_knob/orange-knob.png`): "Yes, build it". 0.8 is in `build/old/` and `test/old/`.

- **In FX mode, orange sets the held effect's own setting,** or the last one held. A detent is a step, and Ring and Comb move a semitone a detent. Turning the other way starts a fresh detent, and the ends stop. The label shows the value ("fx ring  1.1 khz") while it's away from the default, and for about 1.5 s after a turn or a push (with nothing held: the last effect's name and value).
- **Each effect keeps its setting until power off.** Pushing orange puts it back to its default. The defaults sound as 0.8 did: 18 effects render bit for bit the same, and Close and Thin are within −64 dB (a new sweep counter).
- **In the juggler or with s6 off, orange is the tape's or the mixer's.** In FX mode on the mixer page it's ours, so it doesn't move the mixer's orange there.
- **A warning takes the value's place:** "fx throw  no memory" and "too slow" with a value don't fit on the panel (measured with the OP-1 font: the widest label left is 226 of the 251 px).
- **The buffer is now up to 384 KB** (it was 192), so Throw's 1/2 fits down to 58 bpm. Ghost keeps its last 26 KB. If the pool gives less, a time that doesn't fit halves.

| Effect | Orange sets | Range | Default |
|---|---|---|---|
| close, thin, phase | sweep length | 1/4 .. 4 bars | 1 bar |
| wah | rate | 1/32 .. 1 bar | 1/8 |
| no lo | cutoff, 1/4 octave a detent | 105 hz .. 2 khz | 500 hz |
| no hi | cutoff, 1/4 octave a detent | 150 hz .. 5.7 khz | 1 khz |
| gate | rate | 1/32 .. 1/4 | 1/16 |
| pump | depth, 2 db a detent | 0 .. −30 db | −16 db |
| trem | rate | 1/32 .. 1/2 | 1/8 |
| fade | length | 1/2 .. 8 bars | 1 bar |
| wobble | depth | none .. x2, in quarters | x1 |
| crunch | bits | 2 .. 8 | 5 |
| grit | sample rate | 2.8 .. 22 khz | 7.4 khz |
| ring | carrier, a semitone a detent | ±3 octaves | from the tempo |
| comb | pitch, a semitone a detent | ±2 octaves | from the tempo |
| sway | rate | 1/4 .. 4 beats | 1 beat |
| ghost | decay | 1 .. 10 s | 4 s |
| lift / drop | interval | +1 .. +12 / −1 .. −12 | ±12 |
| throw | time | 1/16, 1/8, 1/8 dotted, 1/4, 1/4 dotted, 1/2 | 1/8 dotted |

- **Not checked on the OP-1:** everything in 0.8 and 0.9. That knob events reach the feature hook in FX mode, and that orange's push is key 0x3E (from the SDK's own plugins). That the mixer's orange stays put in FX mode. That the pool gives 384 KB. And every setting by ear, mainly Ring's and Comb's ends, Ghost at 10 s, and Grit at 2.8 khz.

### Proposed after 0.9: fewer look-alikes, two new keys, Crunch a fuzz (Tim: "Yes, build 0.10"; built in 0.10)

Tim: "no low and no high should just get merged into a DJ style filter controlled by orange", Drop clockwise from −12 to zero "or drop and lift get one button that sweep from -12 to +12", and "grit and crunch are so similar". Mock: `test/mock_fx/fx-keys-proposal.png` (`test/mockup_fx10.py`). The keys stay where they are; the freed ones get new effects.

- **Filter** (low A, No lo's key): one 4-pole filter. Orange left is a low-pass down to 40 Hz, the middle is flat, right is a high-pass up to 10 kHz, half an octave a detent. Default: low-pass 1 kHz.
- **Pitch** (high A#, Lift's key): Lift and Drop in one, −12 .. +12 a semitone a detent (no 0), clockwise up. Default −12.
- **Crunch becomes a warm fuzz** (Tim: "a warm fuzz/overdrive where the knob determines how hard. Tone should be mid-low, a bit more woofy than rippy"). Built in 0.10: 40 Hz off, the lows under 250 Hz +5 dB into the drive, 3 kHz off before it, a cubic soft clip with a bias that follows the level (so even harmonics stay at every drive, −14 dB at full), then two poles at 2.2 kHz. Orange: +3 .. +30 dB in 3 dB steps, default +15; each step is 2 dB under the dry loop. Above 4 kHz it's 11–15 dB under the dry and the old Crunch. On a 110 Hz sine at −18 dBFS: 2 % THD at the bottom, 43 % at the top. Demos: `test/demo/m4a/crunch-fuzz-1-light.m4a` (+3 dB), `-2-default` (+15), `-3-full` (+30). Grit stays the lo-fi crush.
- **New, in the freed keys:** 6/8 (low A#, No hi's key: Tim's idea from the shortlist: each 16th lands on a triplet; orange from straight through swing to full 6/8), and Bounce (high B, Drop's key: a Throw variation: the hit you're on repeats faster and quieter, like a dropped ball; orange 1/2 .. 4 bars).
- **If Lift and Drop stay two keys,** Drop runs −12 .. −1 clockwise and Bounce waits.
- **Other ideas:** Talk (a vowel filter; orange picks the vowel), Squash (a hard compressor), Reverse (chunks played backwards, in time; it could share code with the juggler's Back), Wide (a stereo chorus).

## tapechop 0.8: Ring's chirp lower (2026-12-05, `build/old/tapechop-0.8.knl`, 31,456 B, sha256 15e1c0e9…; not on hardware)

0.7 is in `build/old/` and `test/old/`.

- **Ring's chirp lifts half an octave at full level** (0.7: 1.5 octaves; Tim: "too high"). The base is still a beat / 2^k in 700–1400 Hz, and the envelope still falls back over about 120 ms. Its level is back to 0.7's on the demo loop (−1.0 dB against dry, `RING_G` −1.2 dB); new demo `test/demo/m4a/6-ring.m4a`.
- **Not checked on the OP-1:** the new chirp by ear.

### Proposed: the orange knob in FX mode (Tim: "Yes, build it"; built in 0.9)

`test/mock_knob/orange-knob.png`. While s6 is on and in FX mode, the orange knob (knob 3 in the feature input hook, `OP1_IN_KNOB`) sets the held effect's own setting, or the last one held. One detent is one step, and Ring and Comb move a semitone a detent. The label shows the value. Each effect keeps its setting until power off, and pushing orange puts it back to the default (today's sound). In juggler mode, or with s6 off, the knob is the tape's or mixer's as usual.

## tapechop 0.7: six effects reworked from Tim's notes (2026-12-05, `build/old/tapechop-0.7.knl`, 31,456 B, sha256 e56b2d3f…; on hardware: see Hardware results)

Tim's notes are under Hardware results. 0.6 is in `build/old/` and `test/old/`. The keys and the latch are as in 0.6.

- **Close and Thin come back:** held, they sweep there over a bar, back over the next, and so on, like a slow LFO (a triangle, same speed as before).
- **No lo is harder:** 4 poles (Butterworth) at 500 Hz, up from 2 poles at 300. An 80 Hz tone is down 64 dB; 4 kHz passes.
- **Crunch is 4.5 dB quieter;** its texture is unchanged. On the demo loop it measured as loud as the dry, so the edge Tim heard is most likely its 5-bit noise floor and aliasing.
- **Grit is a lo-fi crush now:** a 250 Hz–3.3 kHz band, driven into a soft clip, held at 1/6 of the sample rate (7.35 kHz), then 5 companded bits (16 levels half an octave apart, so quiet parts stay gritty instead of dropping out). Crunch stays the bright, full-band 5-bit one; Grit is the dark, narrow, dirty one. 32-bit maths only.
- **Ring is higher and follows the envelope:** the sine (the carrier) is a beat / 2^k in 700–1400 Hz (it was 400–800). Each block's peak lifts it up to 1.5 octaves (−42 dBFS and under: the base; full level: 2.8 times higher), falling back over about 120 ms. So every hit chirps up and slides down. 3 dB quieter, since the high sidebands sound loud.
- **Ghost replaces Narrow (A, buffer group):** a dark, slow, wide reverb. A 300 Hz–3 kHz band, three diffusers, then four delay lines (50–84 ms) mixed by a Hadamard matrix, darker each time round, two of them drifting slowly (±9 samples at 0.5 and 0.37 Hz). It takes about 4 s to fall 60 dB. While held, the dry dips 6 dB. Like Throw, it rings on after the key and fades at s6 up. It uses the last 26 KB of the pool buffer (Throw has the rest; at 192 KB Throw's dotted 1/8 still fits down to 47 bpm), and shows "no memory" without it. No libgcc calls; about 470 instructions, an estimated 20k of the 193k cycles a block (not measured).
- **Levels on the demo loop** (K-weighted, against dry): Crunch −4.3 dB, Grit −1.2, Ring −1.0, Ghost 0.0 while held, then its tail about 13 dB under the loop. Demos: `test/demo/m4a/` (2 bars dry, 4 held, 2 after), made by `test/render_fx.c` from a synthesised loop.
- **Not checked on the OP-1:** everything in 0.3–0.7, the real CPU of Ghost and of No lo's second stage, and all of these levels by ear.

## tapechop 0.6: s6 latches, the juggler is back on s6, FX on Shift (2026-12-05, `build/old/tapechop-0.6.knl`, 28,176 B, sha256 af60a3b6…)

Tim: "Could we make s6 latch/toggle? That would free fingers." Then: "make chop be default, and fx be shift", since it's closer to what s6 does now. 0.5 is in `build/old/` and `test/old/`; it never went on hardware.

- **s6 latches:** a quick tap (about 250 ms or less, with no other key or Shift in between) keeps it on. Press s6 again to let go: off at the press, in time. Hold s6, or press a key or Shift while it's down, and it's momentary, as before. It's the Shift latch rule, applied to s6.
- **s6 is the chop juggler again** (label "chop 1/16"), and **Shift flips to FX:** a tap latches it, a hold is momentary. The bars count from the s6 press again.
- **The lengths still latch,** as in 0.5.
- **Leaving tape or mixer lets s6 go:** the sound goes dry and the panel goes at once. The keys come back at the next key press; a key still down stays ours until it's lifted.
- **While latched, the chops follow the tape:** stop the tape and they stop (s6 stays latched); press play and they start again, with the bars counting from there.
- The test runs the whole chop script again with s6 latched against the reference; a build where the tap doesn't latch fails 321 checks. It also checks the latch rules, leaving the page, and stop and play while latched. The audio code calls the same per-block divisions as 0.5, and none per sample.
- Mocks: `test/mock_arp/arp-keys.png` (the latch in the title), `test/mock_fx/fx-keys.png` (Shift for FX) and `test/mock_fx/modes.png` (the juggler first, the latch rules, the walk-through from an s6 tap).
- **Not checked on the OP-1:** everything in 0.3–0.6, and whether 250 ms feels right for an s6 tap. A tape loop changed while latched isn't seen until the next s6 press.

## tapechop 0.5: s6 is FX, Shift is the juggler, the lengths latch (2026-12-05, `build/old/tapechop-0.5.knl`, 27,060 B, sha256 4174d2af…; never on hardware)

Tim: "let's swap play effects and chop juggle, so chop juggle is shift". The juggler takes more fingers, Shift is hard to reach while holding chops and lengths, and the Shift latch frees them. He also said: "Maybe the division buttons in chop mode should be latching untill toggled off or replaced with another division". 0.4 is in `build/old/` and `test/old/`; it never went on hardware.

- **s6 alone is FX mode,** with the label "fx". **Shift flips to the chop juggler:** a tap latches it, a hold is momentary (the Shift latch rule, as before). The rules about which mode a key belongs to are unchanged.
- **The lengths latch:** tap 1/8, 1/4, 8T, 4T or 16T to set it, tap another to replace it, and tap the same one again to go back to 1/16. A length stays set across Shift flips, and letting go of s6 clears it. Up, Down and Back still work as held keys.
- **The bars count from the beat the juggler first comes on in that hold** (the first Shift), not from s6, which is now the FX key. The test checks this against the reference in runs where the Shift tap falls in another beat than s6; a build anchored at s6 fails it.
- Mocks: `test/mock_arp/arp-keys.png`, `test/mock_fx/fx-keys.png` and `test/mock_fx/modes.png` (FX first, the walk-through from a Shift tap).
- **Not checked on the OP-1:** everything in 0.3–0.5.

## tapechop 0.4: the chops refresh every bar, 16T, Wobble (2026-12-05, `build/old/tapechop-0.4.knl`, 26,764 B, sha256 623ba0fb…; never on hardware)

Tim, after hearing how the OP-Z and OP-XY chop: "They just refresh the chops each bar automatically". He asked for that, for New bar to go, and for 16T in its place. Then: "let's get rid of tilt … use the space to add wobble". 0.3 is in `build/old/` and `test/old/`; it never went on hardware.

- **The chops refresh every bar:** a chop key plays that chop of the bar under the head. Bars count from the beat s6 went down on, so a chop on a shaker stays on the shaker, bar after bar. With all of a length's chops held in order, the tape plays as it is: the test checks that this takes no jump at all, at 1/16, 1/8, 1/4, 8T and 4T.
- **High E is 16T:** a length like the others, 24 chops a bar. The 16 chop keys reach the first 16 of them, the first 2⅔ beats (chop key k plays chop k mod n, as at every length).
- **Wobble** (FX, D, where Tilt was): a worn tape's wow and flutter. The pitch swings about ±3 % (a slow sine over 2 beats, plus a fast one a 1/16, tempo-locked), from a modulated delay of about 6 ms in Comb's buffer. It's master only. It fades in once its delay is full; the 6 ms crossfade in and out, dry against delayed, is like Lift and Drop's. The test measures a 1 kHz tone swinging 967–1031 Hz, with no dropout once in.
- **Tilt is gone,** and so is the accelerometer read. The level effects per track are Gate, Pump, Trem and Fade.
- Key mocks: `test/mock_arp/arp-keys.png` (E 16T) and `test/mock_fx/fx-keys.png` (D Wobble).
- **Not checked on the OP-1:** the bar refresh by ear, how 16T and Wobble sound, and 0.3's fixes (Grit, too slow).

## tapechop 0.3: New bar keeps its place, Grit fixed (2026-12-05, `build/old/tapechop-0.3.knl`, 26,828 B, sha256 b61d5df0…; never on hardware)

0.2's source, test and .knl are in `test/old/` and `build/old/`.

- **New bar (Tim's rule):** the chops come from the bar under the head now, measured from where s6 went down. With s6 pressed on beat 1 of bar 2 of a 4-bar loop, New bar takes bar 1, 2, 3 or 4, always from beat 1. With s6 on the 5th 1/16 of bar 3, it's always from the 5th 1/16. A chop held on a shaker stays on that shaker. The steps keep counting from the press, so an arp carries on in time. s6 still starts the bar on the beat it's pressed in.
- **Grit:** the same sound in 32-bit maths, with no divisions (at most 2 of 32768 off 0.2's, every input checked). Phase and the wet mix lost their 64-bit maths too. Per sample, the effects now have no divisions and 5 64-bit multiplies, down from 11.
- **Too slow:** only the effect that was too slow stops, at once. Its label reads "fx grit  too slow", and the other effects still work. Letting go of s6 clears it.
- **Host test:** as 0.2, plus New bar against the reference (a whole number of bars on, the bar under the head, the arp in time), Grit and Phase against 0.2's maths, and the too-slow guard (that effect only, cleared by s6).
- **Not checked on the OP-1:** New bar by ear, Grit's CPU (it should be well under the guard now), and whether anything else ever says "too slow".

## tapechop 0.2: the chop juggler + FX mode (2026-12-05, `build/old/tapechop-0.2.knl`, 26,848 B, sha256 6df28b39…; on hardware: see Hardware results)

Built from rev 3 below after Tim's "Build it". 0.1 is in `build/old/`.

- **Juggler:** chops, the four lengths, up / down and new bar, as specced. Back shows "back soon" and does nothing yet: it needs the reverse probe.
- **FX:** all 20 effects, one at a time. The top 4 keys pick tracks for the level effects (gate, pump, trem, tilt, fade), through the track volumes; the others say "master". Throw rings on until s6 is let go, then fades over about 20 ms.
- **Screen:** a panel like the pop-up while s6 is held, with the label and, in the juggler, the chop bar. It's gone on release, and off the stock icon row.
- **Host test:** the juggler against a separate reference (4 tempos, 3 phases, lat 1–3, lead 0 / 64), the slip exact, Tim's walk-through, Shift tap and hold, each effect bounded and dry again after s6, and the track volumes given back.
- **Not checked on the OP-1:**
  - the CPU (the guard switches the FX off if it's too slow)
  - the label's position
  - whether the track volume writes hold
  - Throw's memory being granted
  - how each effect sounds

## s6 rev 3: chop juggler plus FX mode (Tim, 2026-12-05; built as tapechop 0.2, not on hardware)

**s6 is the chop juggler** (the slice arp below; Tim's name). It replaces the trick map as what s6 does. **Shift, with s6 held, flips to FX mode**, where every key is an effect. Mockups: `test/mock_arp/arp-keys.png` (juggler), `test/mock_fx/fx-keys.png` and `test/mock_fx/modes.png` (the modes and Tim's walk-through).

**FX mode keys:**
- **The 20 keys from low F up to C** are effects, grouped by kind:

| Kind | Keys | Effects |
|---|---|---|
| Filter | F–A# | Close, Thin, Wah, Phase, No lo (bass kill), No hi (top kill) |
| Level | B–D# | Gate, Pump, Trem, Tilt (0.4: Wobble, master only), Fade |
| Colour | E–G | Crunch, Grit, Ring, Comb |
| Stereo | G#–A | Sway, Narrow |
| Buffer | A#–C | Lift (octave up), Drop (octave down), Throw (echo) |

  - Ten come from the approved shortlist: Close, Thin, Wah, Gate (the slice gate), Pump, Crunch, Grit, Ring, Sway, Tilt (the tilt gate). Lift and Throw are the shortlist's two buffer effects.
  - Phase, No lo, No hi, Trem, Fade, Comb, Narrow and Drop are new, our proposals.
- **One effect at a time (Tim).** The last one pressed wins. Letting it go returns to the effect still held before it, if there is one.
- **The top 4 keys (C# D D# E) are tracks 1–4,** and several can be held together. With no track key held, the effect is on the whole master. With track keys held, the effect is only on those tracks, the live synth stays dry, and adding or dropping a track takes effect at once.

**Per track, what's possible:**
- **Level effects work per track now, with no clash:** Gate, Pump, Trem, Tilt and Fade. They move R246's own four track volumes for a moment (addresses known from hundekraft's code). The cost is next to nothing.
- **Every other effect per track needs the tape-track insert,** the slot the channel strip's tape strips use:
  - Only one plugin can own that slot, so it clashes with the channel strip.
  - CPU is up to 4 × one effect: fine for the filters and colour effects, a few thousand cycles each against 193k.
  - The buffer effects per track need 4 buffers, which isn't realistic. Lift, Drop and Throw stay master-only.
- **Or ask hundekraft for a per-track hook.** That's the clean route, but it's outside our control.

Proposed: master for everything, plus track keys for the five level effects in the first FX build. Add the insert route only if Tim doesn't use the channel strip.

**Modes and latching (the state machine):**
- s6 down: juggler mode, with nothing held.
- **Shift** follows the plugin-wide Shift latch rule. A tap flips the mode and stays. Hold Shift and press keys, and letting go of Shift flips back.
- **Each key belongs to the mode it was pressed in.** The two modes keep separate key sets, so one key can be a latched chop and an effect at once.
- **Key up in its own mode:** it lets go.
- **Key up in the other mode:** it stays latched and keeps doing its thing.
- **Entering a mode:** that mode's latched keys that are physically up let go. Keys still down stay held.
- Keys already down when Shift flips do nothing in the new mode; only new presses count.
- **New bar** is a press, so it never latches.
- **s6 up:** everything stops, and the tape lands in time. Keys still physically down are swallowed until they come up, so no synth notes. A note that was sounding before s6 keeps its release (ttprobe2's rule).
- While s6 is held, the keyboard never plays the synth or drums (as in tapechop 0.1).

**Tim's walk-through, by these rules:**

| Step | Mode | What plays |
|---|---|---|
| 1. Chops 2 then 1 | juggler | 2, 1 |
| 2. Shift | FX | 2, 1; no effect |
| 3. Lift 2 and 1 | FX | 2, 1 keep looping |
| 4. Hold Close + trk 2 | FX | 2, 1 with Close on track 2* |
| 5. Shift back | juggler | Close on track 2 stays; the chops let go |
| 6. Shift again | FX | Close and trk 2 let go |
| 7. Let go of s6 | none | everything stops, in time |

*Close per track needs the insert slot; on the master it works anywhere.

**Open for Tim:**
- ~~Do the left-octave tricks go away?~~ **Dropped (Tim, 2026-12-05).** The juggler replaces them; tapechop 0.1 stays only as the hardware test of the jump engine.
1. Do you want the 8 new effects?
2. Is it OK that only the level effects work per track in the first FX build?

## Chop juggler (the slice arp; Tim's design, 2026-12-05; spec rev 2, built in tapechop 0.2)

**Superseded by rev 3 above: s6 alone is the juggler now, and Shift is FX mode.** (Rev 2 had Shift + s6 for the slice arp and s6 alone for the tricks.) The mockup is in `test/mock_arp/`.

**Keys 1–16** (low F up to the second G#) are chops of the bar.

**The top 8 keys** (A up to high E):

| Key | Does | Kind |
|---|---|---|
| A | 1/8 | length |
| A# | back | play |
| B | 1/4 | length |
| C | 8T | length |
| C# | up | play |
| D | 4T | length |
| D# | down | play |
| E | new bar (0.4: 16T, a length) | press |

- **Lengths:**
  - With no length key held, the length is 1/16.
  - 16T, 1/2 and bar are dropped (Tim).
  - The A/B/C/D mapping is ours: straight on A and B, triplets on C and D.
  - Hold a length key to use it. If two are held, the last one pressed wins.
- **Wrap:** chop key k plays chop (k mod n), where n is how many chops of that length fit in a bar: 16, 8, 4, 12 or 6. Keys that land on the same chop play it again in the order. At 1/8, F and C# both play chop 1.
- **Order:**
  - The order is the press order, by default. Letting a key go drops it.
  - **Up / down** (C# / D#, held) sort by the chop's place in the bar, which is what you hear, not by the key. A chop held twice plays twice in a row.
  - If both are held, the last one pressed wins. Letting go returns to the press order.
- **Timing:** one chop key repeats its chop, and several play one chop a step on the length's grid. A chop comes in at its own phase, so the grid never moves.
- **Back** (A#, held):
  - **With chop keys held,** each chop plays backwards.
  - **With a length key and no chop keys,** the tape plays on with each chop of that length reversed in place.
  - **Alone,** the locked bar plays backwards as one piece, looping.
  - It starts on the press, in phase. It plays the reversed chop from the point that a reverse begun at the chop's start would have reached by now. That keeps the grid and answers at once, the same rule as the chop keys.
- **New bar** (high E, a press; gone in 0.4, where the chops refresh every bar): re-grabs the bar as the 4 beats from the beat playing now. That's the tape's real place, which keeps time underneath, not the chopped head.
- **The bar:** the 4 beats from the beat s6 went down on, locked while s6 is held (Tim confirmed this). 0.4: not locked; the chops come from the bar under the head, with bars counted from that beat.
- **No chop key held:** the tape plays on, unless Back is held.
- **The usual rules:** the whole tape, the keys stay silent, and letting go of s6 lands where the tape would be.

### Can our engine play backwards?

Not with jumps alone. A jump moves the head, but the tape still plays forward from there. Jumping back one block every block plays each block (about a millisecond) forward, which makes a buzz, not reverse. There are two ways:

1. **The tape's own reverse.** R246 can play the tape backwards: stock s5 does it by setting tape mode `0xFF802960` = 3 and writing `0xC0000000` to `0xFF8029D0`. The engine would set reverse at exactly 1× for each backwards chop, aim it with a locate at the chop's end, and set forward again after.
   - It fits the rules: it's the whole tape, and the slip on release keeps time as now.
   - Stock s5 doesn't keep time. It drifted −7944 ms in about 3 s, so it may wind past 1× (see the s5 result above).
   - Unknowns:
     - whether a feature can hold reverse at exactly 1×
     - how fast the switch is, and whether it clicks
     - how locates behave while reversed
   - It needs a probe first: ttprobe 0.4. Hold Shift + s5, set 1× reverse, and measure the head's speed per block.
2. **A buffer:** record the bar from the master and play it backwards at the hook.
   - It's sample-exact and needs no R246 pokes.
   - A bar at 60 BPM is 4 s of stereo: 705 KB at 16 bits. A chop needs at most 1/4, which is 176 KB.
   - It needs memory a feature may not get (open, as for Lift and Throw).
   - The bar has to play once before it can reverse, so Back alone would start a bar late, or only from what has played so far.

Proposed: probe 1 first. If 1× reverse holds and is clean, use it. If not, use 2, if a feature can get the memory.

**Engine:** tapechop's, with one material() per mode (chop = the bar's start + chop × length + the time into the step). Reverse adds a direction: while reversed, the expected head runs backwards, so the engine doesn't re-locate every block.

Open for Tim: the A/B/C/D length mapping; Back starting on the press in phase (our pick) or on the next chop.
