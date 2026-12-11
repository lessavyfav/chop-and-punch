# tapetricks: developer notes

A feasibility study for replacing R246's tape tricks. `ttprobe/` is the probe feature (id `ttprobe`), `test/host.c` the host model of its beat jump. The findings for Tim are in NOTES.md (the dated log, README.md until 0.23; README.md is the GitHub page).md.

## Build and test

```bash
SDK=../sdk/hundekraft-3.3.1/hundekraft-3.3.1-source/ext/kennel/synth_sdk
cc -std=gnu99 -DOP1_HOST -fsanitize=address,undefined -Wall -Wextra -I test/mock -I $SDK test/host.c -o test/host && test/host
```

Pack: copy `ttprobe/` to `synth_sdk/plugins/ttprobe/`, then from `ext/kennel`:
`PATH=<op1-plugins>/toolchain/bfin/bin:$PATH python3 tools/kennel/pack.py synth_sdk/plugins/ttprobe -o <op1-plugins>/tapetricks/build/ttprobe.knl`.
Imports: `_op1_tape_transport`, `_op1_tape_stefan`, `_op1_tape_pos_set`, `_op1_toast` (libgcc's divisions are linked in).

Chop And Punch now (0.22: the folder, id and file are `chopunch`; the version sections below use the names of their day):

```bash
SDK=../sdk/hundekraft-3.3.1/hundekraft-3.3.1-source/ext/kennel/synth_sdk
cc -std=gnu99 -DOP1_HOST -fsanitize=address,undefined -Wall -Wextra -I test/mock/harness -I test/mock -I $SDK -I chopunch test/host_tc.c -o test/host_tc -lm && test/host_tc
cc -std=gnu99 -DOP1_HOST -DTC_CPU -fsanitize=address,undefined -Wall -Wextra -Wno-deprecated-declarations -I test/mock/harness -I test/mock -I $SDK -I chopunch test/host_cpu.c -o test/host_cpu -lm && test/host_cpu
cc -std=gnu99 -DOP1_HOST -O1 -fsanitize=address,undefined -Wall -Wextra -Wno-unused-function -I test/mock/harness -I test/mock -I $SDK -I chopunch test/host_ghost.c -o test/host_ghost -lm && test/host_ghost
cc -std=gnu99 -DOP1_HOST -O1 -Wall -Wextra -Wno-deprecated-declarations -Wno-unused-function -I test/mock/harness -I test/mock -I $SDK -I chopunch test/host_restart.c -o test/host_restart -lm && (cd test && ./host_restart)   # 0.27: a fork per case; ~3 min with -fsanitize
bash test/perf/reg.sh OUT && bash test/perf/cmp.sh OUT REF
cc -std=gnu99 -DOP1_HOST -I test/mock/harness -I test/mock -I $SDK -I chopunch test/render_ui.c -o test/render_ui -lm && python3 test/screens_rec.py ../design/font/opfont.svg <mockup dir> OUT
```

**The "s6 jumps" report** (a pop-up when a locate landed off, for photos of private builds) is built only with `TC_REPORT` (0.27, Tim: "Save it as a debugging feature we can turn on for future private builds"): add `#define TC_REPORT 1` above the includes in a scratch copy of `chopunch.c` before packing, or `-DTC_REPORT` on the host (`host_tc` runs its report checks with it, and checks that it stays quiet without). barcpu (`TC_CPU`) always has it. Public builds import no `op1_toast` at all.

Pack from `ext/kennel` (K), with the toolchain on PATH: `cp -R chopunch $K/synth_sdk/plugins/chopunch`, `python3 tools/kennel/pack.py synth_sdk/plugins/chopunch -o <tapetricks>/build/chopunch.knl`, then `rm -rf "${K:?}/synth_sdk/plugins/chopunch"`. barcpu: `barcpu/barcpu.c`, `barcpu/plugin.json` and `chopunch/*.c`, `chopunch/*.h` into `plugins/barcpu/`, the same way.

## R246 tape tricks (stock op1_246.op1, disassembled 2026-12-04; not yet seen on hardware)

How to look: the LDR's plain blocks mapped into a flat 0x01800000 image, then `bfin-elf-objdump -D -b binary -m bfin --adjust-vma=0x01800000`. The scratch loader is in this session's scratchpad (`ldr2bin.py`); rebuild it from `make_firmware.py`'s `ldr_blocks` if it's gone.

| Address | What |
|---|---|
| `0x01A589A8` | tape screen key down (vtable `0x01911B28`); codes 0x06..0x2F, table `0x018FC038` |
| `0x01A57520` | tape screen key up (table `0x018FBE50`); 0x10..0x14 only consume |
| `0x019DB7C4` | mixer key down: 0x2D..0x2F loop keys, 0x10 / 0x11 / 0x12 the same three tricks (table `0x018E3554`) |
| `0x019ACD60` | global key up (table `0x018DDEAC`): 0x10 break end `0x01A56BA8`, 0x11 reverse end `0x01A5860C`, 0x12 chop end `0x01A56984` |
| `0x01A56994` | break start: saves the head (`0xFF802974`) in `0xFF8029C0`, flag `0xFF8029CB` = 1. End: locate to `0xFF8029C0 >> 6`, flag 0, `0xFF8029C4` = 1 |
| `0x01A585A8` | reverse start: flag `0xFF8029CC`, calls set_mode `0x01A581F4` |
| `0x01A56BFC` | chop start: len = (beat_len `0x01AADAD8` >> 8) / 4 (1/64 samples: beat / 4), `0xFF802984` = len, `0xFF802980` = head, `0xFF80297C` = head - len (or 0), `0xFF802988` / `0xFF802989` = 1, flag `0xFF8029CD` = 1. End: flag 0 |
| `0x01A55024` | locate: only stores the request (`0x018C17C4`) and clears loop effective (`0xFF8029C6`); R246's L1 tape tick applies it |
| `0x01AADAD8` | metronome beat length, 1/16384 samples (`op1_beat_t.len`) |

The trick audio (what the flags do per block) is in R246's encrypted L1 code. `master` table columns `trick_1` / `trick_2` (0x018E3594) are something else: 8 words each at `0x01AAD644` / `0x01AAD65C`, keys 0x13 / 0x14 (likely the master M1 / M2).

## Hook order (hundekraft 3.3.1 dispatcher.c `key_event_body`)

Features' `input` (`kn_features_input`) runs before the tape `key` hooks (`kn_tape_key`), then STEFAN's `tfs_key`, then R246 (`KEY_DISPATCH`). Either can return 1 to keep a key from R246. Key-ups pass through the same path, so a taken key-down must take its key-up too (else R246's global key up runs the trick's end).

## The probe's jump

Tape `block` hook, once per block: with Shift + s6 held, the beat under the head (from `op1_beat_clock`: start = head + next - len) repeats. A locate issued in block N shows in block N + lat; it is aimed at `start - (end - q)` with `q` = the head lat blocks on, so the head reaches the beat's start exactly when the beat ends. The first jump measures lat (assumed 1) and its error is made up on the next one. Host model: on the grid for lat 1..3, 4 tempos, 3 phases, 3 start points. Assumes normal tape speed when the clock doesn't follow the tape.

## Open questions for hardware

- Is the locate's delay constant (lat), and is the jump declicked?
- Does break's saved head move while s4 is held (a running shadow head, resume in time)?
- Do the trick keys need Shift (stock)?
- Does R246's chop accept other lengths written into `0xFF80297C..84` (design 1)?

## Slip (0.2, Tim's rule: the tape keeps time)

The audio thread keeps `jt_ideal`, the head at each block start had the trick never been pressed: the head at the first block after the press, plus the samples a block (`TAPE_SPEED >> 21`) every block, wrapped into the tape loop the press was in (`op1_tape_loop_get` at the press). On release it locates to `jt_ideal + lat x adv`, so the head shows there in the block it takes effect; the toast's `slip` is how far off it showed. Stock drift: the audio thread notes the head at the next block after s4 / s5 / s6 go down, and 8 blocks after they come up compares the head with that plus the blocks since (exact to the block on the host). Open: locate clears the loop's "effective" byte; does R246's loop catch the head again when it lands inside the loop?

## Bias (0.3, from the OP-1, 2026-12-05)

0.2 on hardware: "lat2 err64..64 slip64". The head we read shows a locate 2 blocks on and 64 samples past its target: it is read one block after the locate takes effect. The host models this as `lead` (head read 64 past the block start), and with 0.2's code it gives the same toast. 0.3 measures `raw` = head − target on every jump, keeps it as `jt_bias` and the latency as `jt_lat` (both kept across holds), and aims every jump and the slip bias samples early. `err` = raw − bias − (lat − jt_lat) × adv is the jump's phase error against the grid. It goes into `jt_d` on every jump (0.2 did it only on the first, so a 64 error crept 64 a beat). Host: on the grid for lead 0 / 64, lat 1..3, fresh or learned; a learned second hold reads err 0..0.

## tapechop (0.1, the first real s6)

`tapechop/tapechop.c`, test `test/host_tc.c` (`cc -std=gnu99 -DOP1_HOST -fsanitize=address,undefined -Wall -Wextra -I test/mock -I $SDK test/host_tc.c -o test/host_tc -lm`). Pack it as ttprobe, id `tapechop`.

- **Keys:** the input hook (priority 880) takes s6 down and up in modes 2 and 3 (not with STEFAN), and every keyboard key while s6 is held, plus those keys' ups (ttprobe2's rule). The left octave (index 0..11, low F = 0) is a press-ordered list. `want` (−1 up, 0 alone, 1..12) and `want_seq` go to the audio thread.
- **Engine:** `x` is the never-pressed head (p-frame, unwrapped, + adv each block). Each block, for the block a locate issued now would show in (x + tc_lat·adv, its last sample), off = xe − material(xe). If off differs from what the locates issued so far planned, locate to wrap_loop(xl − off) − tc_bias. tc_lat / tc_bias start at the OP-1's 2 / 64 and are re-learned on every jump. A new want re-anchors at x; on release, off goes to 0, then the engine stops.
- **material():** in Q14 against the beat grid g0 / lenq from the press. Repeat: anchor + (u mod L). Roll: L = beat >> min(k, 3). Skip: x + k·beat. Shuffle: perm4 per group of 4, never the identity. 6/8: slot j = 3v / beat, playing 16th j.
- **Screen:** the tape `draw` hook draws 17 ticks, the slice and the head at y 110. It draws nothing while idle or with STEFAN on.
- **Open:** the CPU of the 64-bit divisions (a few per block, libgcc); whether R246's loop catches the head again after a locate.

## tapechop 0.2 (the chop juggler + FX mode, 2026-12-05)

Spec: NOTES "s6 rev 3" and "Chop juggler". 0.1's source and test are in `test/old/`, its .knl in `build/old/`.

```bash
SDK=../sdk/hundekraft-3.3.1/hundekraft-3.3.1-source/ext/kennel/synth_sdk
cc -std=gnu99 -DOP1_HOST -fsanitize=address,undefined -Wall -Wextra -I test/mock/harness -I test/mock -I $SDK -I tapechop test/host_tc.c -o test/host_tc -lm && test/host_tc
```

`TC_VERBOSE=1` prints each effect's change and level on the test tone. Pack it as before, id `tapechop`, sources `tapechop.c` + `tc_tables.h` (generated sine quarter and 2^x tables). The build shows 26,848 B, sha256 6df28b39. Imports are as 0.1's. There's no `memcpy`: kennel doesn't export it, so the snapshot is copied byte by byte.

- **Keys** (input hook, priority 880):
  - s6 as 0.1. Shift (0x26) is taken only while s6 is held, with a tap / hold flip (172 blocks, the Shift latch rule).
  - Each mode keeps its keys in press order (`ord[mode]`). `owner_fx` records the mode each taken key was pressed in.
  - A key's up in its own mode removes it. Entering a mode keeps only keys still down and owned by that mode.
  - `publish()` writes a `snap_t` into the free half of a double buffer, so the audio and draw threads never see a half-written state.
- **Juggler:** `material(x)` = bar0 + chop × L + phase, where chop = seq[step mod n].
  - seq is the chop keys mod (chops a bar), in press order or stably sorted for up / down.
  - bar0 is the beat floor at the press, and New bar sets it again.
  - The locate engine is unchanged from 0.1.
- **FX** run in the same block hook on `OUT_L / OUT_R` (0xFF800D34 / DB4: tape + live, after fxroute's capture, before the metronome and the master FX).
  - Monophonic. A change fades out over 4 blocks, resets, and fades in.
  - The beat grid comes from x / g0 while juggling. Otherwise it's the beat clock, or its own count when the clock stands still (tape stopped).
  - Level effects and Sway are computed at block rate and ramped across the block. The filters are a Chamberlin SVF (Q4 state, f capped at 0.92).
  - Lift / Drop: a 4096-sample two-tap shifter (static).
  - Comb: 512 samples (static).
  - Throw: the declared `tc_echo` pool buffer (0..192 KB). Without it, the label reads "no memory".
- **Per track:** the level effects write `T_VOL` (0xFF801928, as kennel/kn_mx.c does) as base × gain, once a block. They hand back base when done, unless the knob moved.
- **CPU guard (device only):** FX over 120k cycles for 16 blocks in a row switches the effects off ("fx  too slow"). The cost isn't measured on the OP-1 yet.
- **Screen:** a black panel with a frame at y 56..100, like the pop-up. The label is firmware text, size 11, at y 62; the chop bar is at y 90. It's drawn only while s6 is held. The label's exact baseline on the OP-1 is unchecked.
- **Not in 0.2:** Back (needs the reverse probe), and the non-level effects per track (need the insert slot).

## tapechop 0.3 (2026-12-05)

Build and test as 0.2. The build shows 26,828 B, sha256 b61d5df0; the imports are unchanged. 0.2's source is `test/old/tapechop-0.2.c`, rebuilt from 0.3 by undoing the edits; it packs to 0.2's exact bytes (6df28b39).

- **New bar:** `bar_a` is the beat s6 went down on, and `bar_kq` (Q14) the whole bars from it to the bar under `x`: `fdiv((x - bar_a) << 14, 4 lenq) × 4 lenq`. material() counts steps from `bar_a` and plays from `bar_a + bar_kq`, so the arp stays in time and the chop keeps its place in the bar. The test's reference does the same in doubles. Its script steps are now 100 blocks (they were 30), so New bar lands 1–2 bars on.
- **The cost:** 0.2's Grit did 3 `__divdi3` a sample. To find calls like that, compile with `fx_sample` / `fx_block` / `svf` marked `noinline` and count the `R_BFIN_PCREL24` relocations per function (`bfin-elf-objdump -dr`). In 0.3, `fx_sample` has no division and 5 `__muldi3` (it had 11). Phase is `y = x1 + a (y1 - x)` with a Q14 coefficient, at most 9 of 32768 off 0.2's. The wet mix is 32-bit: `sat16(l)` first, then `|l - dry| < 2^16`.
- **Guard:** the guard after `fx_block` runs on the host too (`host_cycles` stands in for the CYCLES count). 16 blocks over 120k: `fx_slow = fx_cur`, and the effect is cut at once (wet 0, volumes given back, `fx_reset`). `want` skips `fx_slow` until `cur.on` drops.
- **Known (old, not from 0.3):** only one locate is in flight at a time. A press within lat blocks of a chop's edge makes that edge's jump a block late (1.5 ms of the wrong chop). The test allows exactly one such block after a press. It happens only at lat 3 in the script, never at the OP-1's lat 2. A fix needs to know whether a second `op1_tape_pos_set` while one is pending replaces it (a probe).

## tapechop 0.4 (2026-12-05)

Build and test as 0.2. The build shows 26,764 B, sha256 623ba0fb; the imports are unchanged. 0.3 is in `test/old/` and `build/old/`.

- **Refresh every bar:** material() takes the bar `k = u / 4 lenq` and the step `j = v / L` in it (clamped to n − 1: a triplet bar's last step is a hair long, since L is truncated). It plays chop `seq[(k n + j) mod nseq]` at `bar_a + k bar + c L + (v − j L)`. `u` is a whole number of samples in Q14, so `c == j` gives xv exactly and no jump. The off `ceil((j − c) L)` depends only on `j − c`, not on the bar. New bar, `bar_kq` and `newbar` are gone.
- **16T** is `LEN_16T` (1 / 6 beat, 24 a bar) on key 23 (`J_L16T`).
- **Wobble** (`FX_WOBBLE`, Tilt's slot 9) is a delay in `comb[]`, Q8, read with linear interpolation. It's `256 + 176 sin(pos / 2 beats) + 7 sin(pos / (beat / 4))` samples, worked out at block rate and ramped across the block, like the level gains. Wet holds at 0 until `fx_t >= 448`, so the buffer is full before it fades in. `fx_level()` is now an explicit list (gate, pump, trem, fade).
- **Test:** the reference refreshes each bar too, the script has 16T where New bar was, and "all chops in order" runs at 5 lengths × 4 tempos need 0 jumps. Wobble's pitch is measured on a 1 kHz tone, period by period. The known late block (one locate in flight) is allowed once a press, and only at lat 3.

## tapechop 0.5 (2026-12-05)

Build and test as 0.2. The build shows 27,060 B, sha256 4174d2af; the imports are unchanged. 0.4 is in `test/old/` and `build/old/`.

- **Modes:** `mode` 0 is still the juggler and 1 is FX. s6 down now starts at 1; everything else (flip, enter_mode, owner_fx) is unchanged.
- **Lengths:** `len_sel` in the key thread. A length key's down in the juggler toggles or replaces it (`len_of()`), and isn't put in `ord[0]`; its up is still taken. `publish()` copies `len_sel`. s6 down and up reset it to LEN_16.
- **Anchor:** `bar_a` is set in the audio thread the first block the snapshot shows the juggler (`anchored`), not at the engine's start. The screen's chop bar waits for it too (it read a stale `bar_a` before, a negative shift UBSan caught).
- **Test:** script step `-2` is Shift. The scripts tap Shift after s6, the main one 150 blocks on, so some runs anchor in another beat (`n_anchor_moved`). The reference toggles lengths on key down. The FX tests use s6 alone.

## tapechop 0.6 (2026-12-05)

Build and test as 0.2. The build shows 28,176 B, sha256 af60a3b6; the imports are unchanged. 0.5 is in `test/old/` and `build/old/`.

- **s6 latch (key thread):** `s6_down`, `s6_t0` (blk_count at the press) and `s6_other` (a key or Shift went down meanwhile). On s6 up, a tap (`!s6_other`, within `TAP_BLOCKS`) sets `s6_latched`; otherwise `all_off()`. A latched s6 down calls `all_off()` and sets `s6_eat_up`, so its up is swallowed.
- **Modes:** s6 down starts in `mode` 0 (the juggler) again, so `bar_a` anchors at the press. Shift flips to FX as the juggler did in 0.5.
- **Leaving the page:** `OP1_EV_MODE` with a mode other than tape (2) or mixer (3) sets `page_left`. The audio thread then treats the snapshot as off, and `tc_draw` hides. The next input clears the flag and calls `all_off()`; an input whose `mode` is not 2 or 3 does the same. A key still down keeps its taken bit, so its up is swallowed.
- **Engine restart:** the engine (re)starts whenever `!active && cur.on` and the tape is playing, not only after a press, so a latched s6 comes back after stop and play. `start_req` only clears `anchored`. A stop under s6 is `fail` 1, which shows no report.
- **Test:** the reference models the latch (tap within `TAP_BLOCKS`, no key between). The main script runs a second time latched (tap at 10, s6 again at the end); a mutant that never latches fails 321 checks. New key checks: tap / s6 again / long hold / a key or Shift during it, the page events, and stop and play while latched. The FX tests tap Shift after s6 again.

## tapechop 0.7 (2026-12-05)

Build and test as 0.2. The build shows 31,456 B, sha256 e56b2d3f; the imports are unchanged. 0.6 is in `test/old/` and `build/old/`.

- **Levels:** `CRUNCH_G`, `GRIT_DRIVE`, `GRIT_OUT`, `RING_G` and `GHOST_WET` sit together above `fx_cur`. They were set on the demo loop: `test/render_fx.c` prints each effect's K-weighted loudness against dry (`DEMO_GAP=1` silences the loop at the release, to hear and measure a tail alone).
  `cc -std=gnu99 -DOP1_HOST -O2 -I test/mock/harness -I test/mock -I $SDK -I tapechop test/render_fx.c -o test/render_fx -lm && test/render_fx test/demo [names]`, then `afconvert -f m4af -d aac -b 192000` for Tim's phone.
- **Close / Thin:** `sweep_t()` folds `fx_t` into a triangle a bar each way.
- **No lo:** a second SVF stage (`sv2`). It costs 3 more `___muldi3` a channel a sample (the SVF multiplies in 64 bits), as Close's one stage does twice over.
- **Grit:** one-pole filters in 32 bits (`gr_hp`, `gr_lp`), then `grit_q()`: a sign and 16 levels from the `GRIT_LV` / `GRIT_TH` tables, at every 6th sample.
- **Ring:** `ring_env` is each block's peak (attack at once, release 395/32768 a block, about 120 ms). `ring_step()` turns it into the sine's step with `log2_q16()` and `exp2_q14()`, once a block.
- **Ghost:** `ghost_run()` runs after `echo_run()` and, like it, every block while `gh_live` (6 s after the last send). The pool buffer is split: `gh_mem()` is the last `GH_BYTES` when the pool is at least 64 KB, and `echo_cap()` is what's left for Throw. Nothing sent means nothing in (the filters' rounding left a −41 dBFS DC floor before that). The feedback and damping round, and the input high-pass keeps its state in Q7. s6 up fades `gh_gain` and clears the buffer.
- **Test:** Grit's levels and holds, No lo at 80 Hz and 4 kHz, Close at 1, 2 and 3 bars, Ring's base at every tempo and its lift and release, Ghost's tail and its slice past Throw's, and "no memory" without the pool. The old Grit check against 0.2's maths is gone.

## tapechop 0.8 (2026-12-05)

Build and test as 0.2. The build shows 31,456 B, sha256 15e1c0e9; the imports are unchanged. 0.7 is in `test/old/` and `build/old/`.

- **Ring:** `ring_step()` lifts `o / 14` octaves (0 dBFS: half an octave; 0.7 had `o * 3 / 14`). `RING_G` 28500 (−1.2 dB) keeps it as loud as 0.7 on the demo loop. The test checks 1.38–1.45 times the base at full level, and 1.12–1.2 at −24 dBFS.
- **Orange knob (proposal):** `tc_input` returns 0 for knobs today (`in->type != OP1_IN_KEY`). Knob events carry `code` 3 for orange and `delta` 1024 a detent; the push arrives as key 0x3E. Mock: `test/mockup_knob.py`.

## tapechop 0.9 (2026-12-05)

Build and test as 0.2. The build shows 37,580 B, sha256 3f34a342; the imports are unchanged. 0.8 is in `test/old/` and `build/old/`.

- **The orange knob:** `tc_input` takes `OP1_IN_KNOB` code 3 only with s6 on and in FX mode (`mode == 1`); everything else returns 0. `kn_acc` gathers `delta` into whole detents (1024 each). A turn the other way, a push, an end stop or a new effect clears what's left over, so each detent counts from a fresh start. `kn_fx` is the held effect or the last one held, set in `publish()`. The push is key 0x3E (blue..orange are 0x3B..0x3E in the SDK's `kn_pages.c` / `kn_drum.c`). It resets `kv[f]` to `KN_D[f]`, and `kn_push` takes the release too.
- **The settings:** `kv[FX_N]` is one setting per effect (`KN_N` steps, `KN_D` the default), read by the audio thread once a block. Gate / Trem / Wah: `(Lb << k) >> 3`. Fade: `Lb << (k + 1)`. Pump: `PUMP_FLOOR`. Close / Thin / Phase / Sway: `kn_mul()`, ×1/4 .. ×4. No lo / No hi: `kn_cut()`, a quarter octave a step. Crunch: the bit mask. Grit: `GRIT_H`, the hold. Ring / Comb: `(k − D) * 65536 / 12` semitones into `ring_step()` / `comb_dq8()` (Comb's delay is Q8 now, so a semitone is exact). Lift / Drop: `LIFT_INC` / `DROP_INC`. Ghost: `GH_G[k]`, the four lines' feedback for 1..10 s, and `gh_live` (k + 1) × 1.5 s. Throw: `THROW_Q`, quarters of a beat; a change crossfades over one block.
- **Close / Thin** run on `sw_ph`, a 32-bit phase, so the leg can change mid-sweep without a jump (0.8's `sweep_t()` folded `fx_t`). Wobble's wet waits 896 samples above x1 (its longer delay must fill), 448 as before at x1 and under.
- **Buffer:** `OP1_BIGBUF(tc_echo, 0, 384 * 1024)`. Throw's time halves while it doesn't fit `echo_cap()`.
- **The label:** `put_kn()` writes the value. `make_label` shows it while `kv != KN_D`, or within `KN_SHOW` (1034 blocks, 1.5 s) of a turn or push. "no memory" and "too slow" take its place: with both, 213 of the 843 possible labels were wider than the panel. Now the widest is 226 of 251 px (`opfont_render.text_width`, size 11).
- **CPU:** no new per-sample libgcc calls. `fx_sample` still has 5 `___muldi3`, `echo_run` 4, `ghost_run` none. `ring_step` has 3 divisions, once a block. `put_hz` has divisions for the label only.
- **Regression:** at the defaults, `test/render_fx.c` against `test/old/tapechop-0.8.c` (in a scratch copy) gives 18 effects bit for bit the same. Close and Thin are −77 and −64 dB off, from the new phase counter.
- **Test:** the knob's rules (which knob and mode, detents, half detents, a turn back, the ends, the push, nothing held, kept across s6, the juggler), every step of every effect on 330 Hz + 4 kHz (bounded, not silent, dry after s6; the level effects are measured over 420 blocks, since a 1/4 gate is off for a beat), `kn_cut`, Comb's and Ring's semitones, Close at a 1/4-bar leg, Throw 1/2 back after exactly 2 beats, and Ghost at 10 s against 1 s.

## tapechop 0.10 (2026-12-05)

Build and test as 0.2. The build shows 42,760 B, sha256 f25fb92a; the imports are unchanged. 0.9 is in `test/old/` and `build/old/` (`test/old/tapechop-0.10.c` and `host_tc-0.10.c` are this build's copies).

- **The keys:** `FX_FILTER` and `FX_SIX` take No lo's and No hi's places, `FX_PITCH` and `FX_BOUNCE` Lift's and Drop's, so the key map is unchanged. `KN_N` / `KN_D` for them: Filter 31 / 9, 6/8 5 / 4, Crunch 10 / 4, Pitch 24 / 0, Bounce 4 / 1.
- **Filter:** `fl_hz(k)` is 1 kHz × 2^((k − 9) / 2) under `FL_FLAT` (15) and 2^((k − 25) / 2) over it: 44 Hz .. 5,657 Hz each side. Two `svf` stages (q 30274 and 12540, 4-pole Butterworth): their lows for the low pass (aux 1), their highs for the high pass (aux 2); flat is the dry signal and zeroes the states. The Chamberlin SVF is stable for the q 1.85 stage only up to about 6.3 kHz, so 5.7 kHz is the top.
- **6/8:** writes the input into the shared bx buffer. Each beat, the 16th in slot n is played at a delay of n × `aux`, where `aux` = k × beat / 48 (full: a 16th becomes a triplet). Slot n's length is `fq` = beat / 4 + `aux`, and it gates after `fq − aux` with a 6 ms fade, so it never runs into the next 16th (0.10's first try flammed). The beat clock resyncs when `sx_r` drifts from `pos % Lb`. Straight (k 0) or no memory is dry.
- **Pitch:** the old Lift / Drop two-tap shifter, `PITCH_INC[24]`, −12 .. −1 then +1 .. +12.
- **Bounce:** `bounce_run()` after `echo_run()`. The press records `min(Lb × 2^k / 2, BX_N)` frames from the press, then replays that snippet at each bounce: level × `BO_RL` (−1.7 dB) and the gap −1/4 each time, until the gap is under 600 samples. 32-sample fade in, 128 out. It keeps going after the key; s6 off fades it in about 16 blocks. Holding 6/8 stops it (they share bx).
- **Crunch, a fuzz:** HP 40 Hz, the lows under 250 Hz +5 dB, LP 3 kHz, then `clip3()` (cubic soft clip) of (x + `CR_TILT` × envelope) × `CR_G[k]` (+3 .. +30 dB). The bias follows a 30 Hz envelope of |x|, so even harmonics stay at every drive (2nd −14 dB at full). Then a 20 Hz DC block, two poles at 2.2 kHz, and `CR_OUT[k]`, set so every step is 2 dB under dry (K-weighted). `cr[2][7]` holds the states.
- **Buffer:** the 384 KB pool is Throw (the rest) | bx 48 KB (`BX_N` 12288 stereo frames) | Ghost 26 KB. `bx_mem()` needs the pool at 128 KB or more; `echo_cap()` ends where bx starts, so Throw's 1/2 fits from about 67 bpm.
- **Labels:** "lp " / "hp " + `put_hz`, "flat", `KN_SIX`, "+%d db", "-12" .. "+12", `KN_FADE`. All 1,106 effect × step × warning labels fit, the widest 246 of 251 px (`opfont_render.text_width`, size 11).
- **CPU:** `fx_sample` still has 5 `___muldi3`; `bounce_run` has none. The new divisions are in `fx_block`, once a block. The filter is two SVF stages, as 0.7's No lo.
- **Regression:** at the defaults, the 15 unchanged effects render bit for bit as 0.9. Crunch differs, as meant.
- **Test:** Filter (500 Hz cutoff: low pass 80 Hz −0.0 dB, 4 kHz −69.6 dB; high pass −63.6 / +0.8 dB; flat exact), Pitch (1 kHz to 500 Hz at −12, to 2 kHz at +12), 6/8 full (hits 100 samples into each 16th come out at 100, 7449, 14799 a beat, no strays), Bounce (13 bounces with falling levels and gaps, rings on after the key, ends within a bar, s6 off ends it), the memory layout and "no memory" with a 96 KB pool, and every label. The every-step sweep tone is now 35 Hz + 330 Hz + 4 kHz, since the 44 Hz low pass removes 330 Hz.
- **`test/render_fx.c`:** `KN_ALL=1` renders every orange step, `SWEEP=1` turns orange end to end over the hold, and each render aligns the beat clock (`host_beat()->next`). "/" in names becomes "_" in the file name.

## tapechop 0.11 (2026-12-05)

Build and test as 0.2. The build shows 41,636 B, sha256 99100bac; the imports are unchanged. 0.10 is in `test/old/` and `build/old/`.

- **Crunch** runs in its own block loop, `crunch_run()`, called from `fx_block` before the per-effect switch, with its step's numbers read once. `CR_PRE` / `CR_POST` hold the one-pole before the clip and the two after it, per step. They were fitted on the demo loop (`fit.py` in this session's scratchpad: bisection a step) so that above 4 kHz the loop runs −3.7 dB against dry at +3 dB, down in even dB steps to 0.10's −12.5 at +30. At +3 dB both are open (32767 / 32751); at +30 they're 0.10's 3 kHz and 2.2 kHz. `CR_OUT` is refitted for −2.0 dB a step (K-weighted). THD on a 110 Hz sine at −18 dBFS is unchanged: 2.1 % .. 43 %.
- **No 64-bit multiplies a sample.** `svf()` used `(int64_t)f * bd >> 14` three times, each a `___muldi3` call. `mq14()` gives the same result exactly from two 32-bit multiplies: (a >> 14) b + ((a & 0x3fff) b >> 14), with |a| < 2^28 (`clampst`) and b < 2^15. Gate / Pump / Trem / Fade, Ring, Sway, Pitch and Throw's products are a 16-bit sample times a gain under 2^15.5, so they fit 32 bits: plain multiplies now. `fx_sample`, `svf` and `echo_run` have no libgcc calls left (`noinline` + `bfin-elf-objdump -dr`); `fx_block`'s are once a block.
- **Cache:** kennel's `docs/father-redesign.md` says the data cache doesn't allocate on a write miss, and its model counts ~100 cycles for a lone SDRAM store. Throw, 6/8 and Bounce write far from where they read, so every store missed: 128 a block each. `touch_frames()` reads one word of each 32-byte line the block will write (8–9 line fills) before the loop. Ghost reads each place 10–20 samples before rewriting it (`GH_MOD` 20), so it already hits.
- **The CPU guard:** over `FX_MAX_CYCLES` for 16 blocks, the live tails that aren't the held effect's (Throw 1, Bounce 2, Ghost 4 in `tail_cut`) fade like s6 up, over 16 blocks. The count waits while they fade, then starts again. Only then is the held effect too slow. `slow_kc` keeps that block's cycles in thousands for the label, "too slow 131k". The number is left out when tracks show (with "trk 1 2 3 4" it's 267 of 251 px); the widest warning label left is 232.
- **Regression:** `test/render_fx.c` (`KN_ALL=1`, the defaults and `SWEEP=1`, 327 renders) against 0.10: all the same except Crunch's.
- **Test:** the guard with a Ghost tail under Crunch at 200k cycles: the tail is cut at block 15, gone by 31, and Crunch is too slow at 46, "fx crunch  too slow 200k". The 16-bit `mul16` asm idea was dropped: GCC folds a C 16 × 16 against a constant back into a 32-bit multiply, and the split form came out no shorter than the 32-bit one here.


## tapechop 0.12 (2026-12-05)

Build and test as 0.2. The build shows 51,028 B, sha256 b90c423f; the imports are unchanged. 0.11 is in `build/old/` and `test/old/` (`test/old/tapechop-0.12.c` and `host_tc-0.12.c` are this build's copies).

- **Back (A#), `back_run()`, called after `chop_block` and before `fx_block`.** The ring is Throw's memory (`echo_cap()` stereo frames). Each sample reads `idx`, then writes the input there. At a step boundary `base += dir*(len-1); dir = -dir`, so the step just written plays out backwards while the next is written over it. The grid (`step_at`, Q14, boundaries rounded up) is recomputed only when the length changes.
  - **The head reads a step ahead.** In Back the planner aims at `ahead(xv) = end of the next step's region - (b1 - xv)`, end-aligned so 5512 / 5513-sample steps still mirror exactly. The region starts at `material(b0)` with chops, at `b0` in place (a length latched), and at the bar mirror `s0 + s1 - b1` alone. `ahead()` is cached per step.
  - **Start:** `bk_start()` takes the next boundary at least `(2*tc_lat+1)` blocks ahead whose step before was recorded from `rec <= b0 + 64`. `bk_tail` mutes that first step's unrecorded end, so a press right after s6 still starts a step later, not two.
  - **Mutes and fades:** where the head jumped (`play_off` moved more than 2) in a boundary's block, the step's first k samples are muted. Every backwards step fades in over 32 samples and out over its last 16; at full gain the sample passes exactly. Modes: 0 backwards, 1 the step before `bk_from` (muted if the head jumped), 2 the release crossfade (32 samples, once the head plays forward again and no ahead-locate is pending), 3 fading the live sound out over the 16 samples before `bk_from`.
  - **Locates:** in Back, changes of 2 samples or less aren't located (hysteresis). Locates of 8 or less are "small": the watch can't see them, so they count as landed at `tc_lat` (`small_jump`, `pend_off`, `pend_x`).
  - **Memory:** the ring runs if `bk_can` (anchored, adv 64, the memory there, a step + 4 frames fits) and Throw isn't using it, or Back already is. Back stops Throw (`echo_run` returns and clears while `bk_ring`). A step too long reads "no memory" in the label (`bk_nomem`).
  - **CPU:** about 30 instructions a sample on mode 0, ~3k cycles a block. libgcc divisions and 64-bit multiplies run once a block or once a step; the loop keeps `idx / bnext / bcur / mute / dir` in locals (GCC reloaded the globals every sample).
- **Bounce held:** the drop is precomputed once per press (`bo_tk` times, `bo_gk` gaps, `bo_lk` levels, `K` bounces, `P = 4*g0`). Down, then up (events at `T0 + 2P - tk[k]`, k falling), the hit at `T0 + 2P` at full level, `T0 += 2P`, down again. At the first up event it stops if Bounce isn't held (`bo_held()`).
- **Fade held:** `D = Lb << (kv+1)`, `r = t % 4D`: out as (1 - r/D)², silent, the same curve mirrored up, full, again.
- **Test (`test/host_tc.c`):** 14 Back cases × 3 latency / lead pairs, checked sample by sample against `bk_M()` (the model: each sample from its place, in phase, forward on release, slip exact); random keys (6 seeds); the juggler with the ring on; a Throw tail stopped by Back; no memory at 30 bpm. Bounce held 4 lengths comes back up; Fade held runs out / silent / up / full within 2 %. "back: ... (3458307 samples checked backwards, 8514 muted)". Four mutation builds (deliberate faults in Back, such as Back alone playing each step in place) each fail it.
- **`test/render_back.c`:** the three Back demos through the engine on a model tape that lands locates 2 blocks late (ttprobe 0.3's numbers).
  `cc -std=gnu99 -DOP1_HOST -O2 -I test/mock/harness -I test/mock -I $SDK -I tapechop test/render_back.c -o test/render_back -lm && test/render_back test/demo`. Against `test/proto_back.c`: correlation 0.996–0.9995 a bar.
- **Regression:** `test/render_fx.c` (327 renders) against 0.11: 319 bit for bit; the 8 that differ are Bounce and Fade held past their length.

## tapechop 0.13 (2026-12-05)

Build and test as 0.2. The build shows 51,124 B, sha256 038f614f; the imports are unchanged. 0.12 is in `build/old/` and `test/old/`.

- **Bounce:** at the top of a rise (`bo_ph == 2`), the hit plays, then `bo_next = -1` if Bounce isn't held, so let go while rising it stops there. Let go while falling is checked at the first rising bounce, as in 0.12.
- **Test:** "bounce let go rising": held through the drop, let go half way up; 27 bounces (13 down, 13 up mirrored, the hit at 2 bars), nothing after. Against 0.12's source it fails (40 bounces: it dropped again).

## tapechop 0.14 (2026-12-05)

Build and test as 0.2. The build shows 53,592 B, sha256 865a0be4; the imports are unchanged. 0.13 is in `build/old/` and `test/old/`.

- **Track pans:** `T_PAN` = 0xFF801930 + t, −0x4000 .. 0x4000, centre 0 (kennel's `kn_mx.c`, next to the volumes at 0xFF801928). `host_pan[4]` stands in for them on the host (host_tc, render_fx and render_back define it).
- **`sway_tracks()`:** while Sway runs with track keys, each held track's pan = its own + sin(phase) × 0x4000 × depth × wet, clamped. A track's phase (`sw_tph`, a turn is 2^32) restarts when its bit in `cur.tracks` goes up. Tracks held when Sway starts start together (`fx_reset` clears `sw_on`). A lifted track's depth falls 8192 a block, then `pan_give()` hands the pan back. A pan turned meanwhile becomes the base (`pan_last` against the word), as with the volumes. `pans_release()` runs where `vols_release(0)` does on an effect change or too slow.
- **`fade_tracks()`:** the same for Fade through `vols_set(1 << t, …)`, each track on its own clock (`fd_t`) through `level_gain(FX_FADE)`. `fd_live` keeps lifted tracks gliding when none are held and the master path runs. At full depth the gain is exact, so faded out is 0.
- **CPU:** `fade_tracks` calls `level_gain` once per track a block (a 64-bit modulo and division each); `sway_tracks` one 32-bit division a block.
- **Test:** "sway per track" (tracks 1 and 2 in step, track 3 pressed 86 blocks on runs exactly 86 behind, lifted it glides back in 4 blocks, pressed again it starts over, the master dry, track 4 untouched, a turned pan swung from, all given back; the label "fx sway  trk 1 2 3"). "fade per track" the same at 1/2 bar. Built so tracks snap into step, the sway test fails.
- **Labels:** the widest new one is "fx sway  trk 1 2 3 4  too slow", 230 of 251 px.
- **Regression:** `test/render_fx.c` (the defaults, `KN_ALL=1`, `SWEEP=1`) against 0.13: all bit for bit.

## tapechop 0.15 (2026-12-05)

Build and test as 0.2. The build shows 55,440 B, sha256 0951800e; the imports are unchanged. 0.14 is in `build/old/` and `test/old/`.

- **The knob:** in `tc_input`, orange (knob 3) is ours in the juggler when `chops_held()` (a chop key in `ord[0]`), as well as in FX mode. `cw_k` −7 .. 7, a detent of 1024 (the FX knob's `kn_acc`), clamped. The orange push there sets it back to 0. `cw_t` times the label, as `kn_t` does for FX.
- **`width_run()`,** after `back_run()` and before `fx_block()`: on when `chop_block` ran (`wd_go`), active, anchored, `nseq` and `cw_k`. Per step (`step_at(bk_x + i)`, the steps as material() plays them), the open part is [a, e): k < 0, [0, L(8 + k)/8); k > 0, [Lk/8, L). Inside it the gain ramps over 44 samples at each end; a slew of 745 a sample (1 ms shut to open) covers turns and chops coming and going. Open and off, nothing is touched (`wd_g` 32767 returns at once).
- **The label:** "  first " / "  last " + `CW_NAME`, or "  whole" within `KN_SHOW` of a turn or push, after the order and before "back"; left out with "no memory" (it would be 313 px of 251).
- **Test:** "width": no chops, orange isn't ours; first 1/2 then last 1/8 with chops held on a steady tone, every sample against the gate from `step_at` (shut is 0, open past the edges is the tone exactly); the labels; a push, whole; the chops let go, the tone untouched.
- **`test/render_width.c`:** render_back's harness with an orange schedule (a fixed width, or a sweep), four chops held over four bars.
  `cc -std=gnu99 -DOP1_HOST -O2 -I test/mock/harness -I test/mock -I $SDK -I tapechop test/render_width.c -o test/render_width -lm && test/render_width <dir with dry.wav>`.
- **Regression:** `test/render_fx.c` (the defaults, `KN_ALL=1`, `SWEEP=1`) and `test/render_back.c` against 0.14: all 309 files bit for bit.

## tapechop 0.16 (2026-12-05)

Build and test as 0.2. The build shows 55,588 B, sha256 b3259b89; the imports are unchanged. 0.15 is in `build/old/` and `test/old/`.

- **`cw`** (int32, the key thread writes, the audio reads; an aligned word) takes the knob's `delta` straight in, before `kn_acc`'s detents: `CW_FULL` 65536 is the whole chop, so a tick (1024) is 1/64; clamped to ±`CW_MAX` (63 ticks). `width_run` cuts `L |cw| >> 16` off the end (cw < 0) or the start (cw > 0), and keeps at least 88 samples open (two edges). A turn recomputes the step's edges once a block at most.
- **The label:** the part that plays, `(100 (CW_FULL − |cw|) + CW_FULL/2) >> 16`, held to 1 .. 99 % so only 0 reads "whole".
- **Test:** "width" turns 32 ticks back (first 50 %) and 88 on (last 13 %), checks every sample against the gate, that 300 (under a tick) moves it 300 ("last 99 %"), and that 100 ticks back stop at `CW_MAX` ("first 2 %").
- **`test/render_width.c`:** widths in ticks, a sweep sent a tick at a time.
- **Regression:** `test/render_fx.c` and `test/render_back.c` against 0.15: all 309 files bit for bit.

## tapechop 0.17 (2026-12-05)

Build and test as 0.2. The build shows 56,864 B, sha256 b5128f72; the imports are unchanged. 0.16 is in `build/old/` and `test/old/`.

- **The key map:** `KEY_FX[20]` gives the effect on each FX key, from low F (Tim's order); `publish()` reads it. The enum stays as it was, so the tables indexed by effect don't move. `FX_FORMANT` is appended (`FX_N` 21). `FX_PUMP` has no key; its code and tables stay.
- **Formant:** `FM_O[5][3]`, each formant's frequency in octaves under 4 kHz (Q16). `FM_C[5][3]`, its level on the band-pass's peak (Q12, with 1/Q and the makeup in). `FM_Q`, damping 1/Q in Q14 for Q 8, 10 and 12. The levels are 1, 0.5 and 0.25, × 1/Q, times each vowel's makeup.
  - The makeup puts each vowel 1 dB under the dry loop (K-weighted, `KN_ALL=1 test/render_fx <dir> formant`). The peak is 29,206 on oh, and nothing clips.
  - `formant_run()` is its own block loop, as `crunch_run()` is. Once a block, `fm_o` / `fm_c` move 1/16 of the way to orange's vowel, and `fm_f` = `svf_f(4000 · 2^fm_o)`. `fx_reset()` sets `fm_snap`, so it starts on its vowel with no glide in.
  - Then each channel's three band-passes run one at a time over the 64 samples, with their state in locals, and are summed into `acc[64]`. That gives the same sums as `svf()` a sample at a time (the renders are bit for bit the same), but without 6 calls a sample.
  - The inner loop is 48 instructions, with 8 32-bit multiplies (`bfin-elf-objdump`, with `formant_run` noinline). That's about 6 × 64 × 63 ≈ 25k cycles a block, against roughly 20k for Filter (4 `svf()` calls a sample). It isn't measured on the OP-1.
- **Tests:** `key_of()` / `fxk()` (`host_tc.c`, `render_fx.c`) press an effect's key. The loops over effects skip the ones with no key. The per-track label test uses Trem (it was Pump).
  - Formant: 730 Hz is over 6 dB louder through ah than through ee, and 2.3 kHz the other way. It starts on ah, and two detents give ee and the label "fx formant  ee". The glide is 1/16 after a block, 90 % after 36 and there by 186. With track keys it says "master".
  - Mutations caught: no glide, all three filters at the first formant's frequency, and the label stuck on ah.
- **`test/render_fx.c`:** renders only the effects that have keys. **Regression:** 317 files, every FX render (default, `KN_ALL=1`, `SWEEP=1`) plus `render_back` and `render_width`, all bit for bit as 0.16. Pump is gone and Formant is new.
- **Labels:** the widest Formant label is "fx formant  master  too slow" at 227 px; "fx formant  ee  master" is 172.

## tapechop 0.18 (2026-12-05)

Build and test as 0.2. The build shows 59,940 B, sha256 91b655db; the imports are unchanged. 0.17 is in `build/old/`.

- **The pop-up (`tc_draw`), Tim's design:** the panel 28..292 × 56..100 as before, a divider at x 72 (`IX1`) for a square little window, the main window 72..292. The background is 22 rows of 2.1 units (`UPX`: a line's width is in device pixels, 1.25 a unit) so it reaches the frame. The old single 44 px line left about 3 units each side.
  - `make_view()` fills `tc_view` (a `view_t`: name, value or warning, the bar or squares and the held tracks, the arrow, the width, the mirror). It replaces `make_label()` / `tc_label`. The host test formats `tc_view` as a string for its checks.
  - Text has 4 slots (`T_LEN`, `T_WARN`, `T_NAME`, `T_VAL`), each with its position, size, alignment and colour fixed at its first draw. The punch value uses R246's right alignment (`op1_text_ctor_a` align 2, used on hardware by Heaven's Gates 0.23), ending at x 273. The chop warning ends at x 245.
  - Colours: the knife `C_BLUE` 69 8E FF (Tim: "the UX blue"), the fist and punch text `c_fx`, the arrow and width fill `C_LEAK` 36 4B 92 (Heaven's Gates' LFO fill), the width outline `c_frame`.
  - The arrow is a 2 px shaft and a head drawn in 6 rows. The width box is one line as thick as the box, plus a 1 px outline.
  - **Back's mirror:** every main-window x goes through `MX()` (x → 364 − x). R246's text can't mirror (Heaven's Gates 0.23), so the length is drawn from `LEN_MIR` at 2 px, as Heaven's Gates' backward S is.
- **`tc_ui.h`**, written by `test/gen_ui.py` (don't edit):
  - Tim's icons (`test/icons/`) as polylines, 30 units on their long side, centred in the little window: the knife 28 lines, the fist 50.
  - `LEN_W`, each length's width in the text model, so the arrow sits 5 units after the text.
  - `LEN_MIR`, the 6 lengths in our own line glyphs (1 / 4 6 8 T: lines and arcs in the font's ink boxes, placed by the model). `--check DIR` draws them over the font's.
  - The font is only read for widths, never copied. All coordinates are screen units × 64.
- **Renames:** `FX_NAME` only (thick, echo, mouth). The enum and code keep FX_CLOSE, FX_THROW and FX_FORMANT. The warning is "too slow" without the cycles: "too slow 200k" (138 units at size 16) would run into "wobble".
- **Tests:**
  - The host test checks the lines and texts drawn (`host_line` / `host_text`, with `TC_HOST_TEXT` defined before the include). It checks:
    - each icon and its colour;
    - the length at size 11;
    - the arrow pointing left for Down;
    - the width fill for the first 75 % and the last 50 %;
    - Back: the icon and frame as they were, the rest mirrored exactly, the glyphs inside the mirrored text's box;
    - no memory: no mirror and the warning right-aligned;
    - punch: the name left, the value right, tracks 1 and 3 blue with track 1 on top, and Mouth's bar.
  - Mutations caught: the ticks not mirrored, the squares upside down, the value left-aligned, Down's arrow pointing right.
- **Screens from the code:** `test/render_ui.c` sets each scene's state and prints `tc_draw`'s lines and texts; `test/render_ui.py <opfont.svg> test/screens_ui` draws them.
- **Regression:** 329 files bit for bit as 0.17: every FX render (default, `KN_ALL=1`, `SWEEP=1`, with the renamed files mapped), `render_back` and `render_width`.

## tapechop 0.19, Chop And Punch (2026-12-05)

Build and test as 0.2. The build is 63,376 B, sha256 aa5a76aa; the imports are unchanged. 0.18 is in `build/old/`. The id, the file and `FEATURE_tapechop` stay. Chop And Punch is the name in the manual and on GitHub only.

- **Each effect's own loop:** `fx_loop(f, …)` is always inlined with a constant `f`, one copy per effect (`FXL` in `fx_block`). `fx_sample`'s switch then folds away, so it runs once a block, not each sample. `svf` and `fx_sample` are `AI` (always_inline). 6/8's memory is read once a block (`sx_m`), not each sample.
- **Multiplies:** on this Blackfin a 32-bit `R *= R` is 3 cycles and a 16 × 16 `R = R.L * R.L (IS)` is 1 (ADI EE-197, for the BF533's core). The rule: swap a 32-bit multiply for 16 × 16 ones only with the same other operations. A split of a 17-bit value (Woof's `mq15` form, 2 multiplies plus 5 operations) loses at 3 cycles, so it was tried and dropped.
  - `mul16(a, b)`: both must fit 16 bits. On the Blackfin it is written as the instruction itself, because GCC, seeing that the values fit, drops `(int16_t)` casts and goes back to `R *= R`. A power-of-2 constant goes to GCC (it shifts; the instruction cost Thick and Thin 11 to 15 %).
  - `mq14(a, b)`: \|a\| < 2^29, 0 ≤ b < 2^15. The svf's values stay under 2^29 (its state clamped to 2^26; Filter's second stage the most, ~1.15 · 2^28). `mq15(a, b)`: \|a\| < 2^30. Crunch's and grit's values stay under 2^27.
  - `mix16(d, y, w)`: the wet mix, as y w − d w (exactly (y − d) w). `lerp8(a, b, fr)`: the delay lines' reads between two samples.
  - What stays 16 bits: a one-pole of 16-bit inputs with a floor step stays between its inputs (`gr_hp`, ghost's `gh_lp`, `lp1`'s state, in Q8). Gains are 0..32767. Sway's gains reach 46341, so they stay 32-bit.
  - Still 32-bit (17 bits or more): the phase allpasses, ghost's matrix and wet, grit's lows, crunch's drive and output level, the ramps (GCC makes them running sums).
- **Mouth on random:** `KN_N[FX_FORMANT]` is 6. Orange 0 is random (the default); 1..5 are the vowels (`formant_run(k - 1)`).
  - `mouth_vowel(Lb, pos)`: a new step is `step_at(x)`'s start when the juggler is anchored (its bars, `cur.len`), else `fdiv(pos · den, Lb · num)` on the beat clock.
  - On a new step, an LCG picks one of the other 4 vowels (`(v + 1 + top 2 bits) % 5`).
  - Random's steps glide `>> 2` a block (90 % in ~13 ms); a turn glides `>> 4` as before.
- **Tests:**
  - Host: Mouth's pinned vowels at their new orange steps. Random checked at 1/16, 1/8 latched and with the tape stopped: the right number of changes, a step apart, never the same vowel, all 5 seen, the label "random", and a push returns to random. The test now waits 2 blocks after s6, as a real press does, so the juggler's bars start.
  - Mutations caught: the low half of `mq14` and of `mq15`, `mix16`'s d term, `lerp8`'s a term, grit's high-pass, the level ramp, `mul16` off by one, the same vowel twice, the latched length ignored, random never called.
  - Regression: `test/perf/reg.sh OUT`, then `test/perf/cmp.sh OUT REF`. 326 files: everything bit for bit as 0.18 except Mouth's 8 (random). The pinned vowels are bit for bit as 0.18's at their old steps.
- **Measuring:** `test/perf/apart.py SRC OUT [old]` writes a copy with each effect's loop in its own noinline function. `test/perf/persample.py A.o B.o` weighs each one's per-sample loop (1 an instruction, 3 a 32-bit multiply, inner loops ×2). `test/perf/loops.py` counts multiplies and libgcc calls. These are static guides, not cycles: the OP-1's CPU monitor is the measurement.

## tapechop 0.20, Chop And Punch (2026-12-05)

Build and test as 0.2. The build is 63,732 B, sha256 a9559819 (the first, without the claims, 63,640 B, in `build/old/0.20-noclaim/`); the imports are unchanged. 0.19 is in `build/old/`. Tim picked version B from two demos (`test/proto_mouth.diff`: a scratch copy built with `-DMOUTH_PROTO=1` or `2`; demos in `test/demo/m4a/mouth-A-*`, `mouth-B-*`).

- **Mouth's orange:** `KN_N[FX_FORMANT]` 33, `KN_D` 16 (ah). `FM_O` / `FM_C` are now in orange's order, oo oh ah eh ee. Step k sits between vowels `k >> 3` and the next, `k & 7` eighths of the way (the octaves and the levels both straight lines). The label is the nearest vowel, `KN_VOW[(k + 4) >> 3]`.
- **Mouth's sample and hold:** `mouth_step()` (was `mouth_vowel()`) picks one of `FM_SH` = 9 places on each new step, never the same (`(v + 1 + r) % 9`, r 0..7 from the LCG's top bits). The shift is (place − 4) quarter octaves, added to all three formants' octaves.
- **Level:** the formants' levels × 2^(sh · 0.648) shifted up (+3.9 dB an octave), × 2^(sh · 0.916) shifted down (−5.5 dB an octave). On the demo loop the K-weighted level stays within about 1 dB of dry across orange. The worst peak (oo an octave down) is 31,615, where 0.648 both ways gave 38,003.
- **`formant_run(to, tc, w0)`:** it takes where the three formants go and their levels, and always glides a quarter of the way a block. Its sample loop is unchanged.
- **Tests:**
  - Host: the filter through `formant_run` itself (730 Hz through ah, 2.3 kHz through ee, 1460 Hz through ah an octave up). In FX mode: ah the default, on its shift from the first block, the nearest-vowel labels, the clamps at oo and ee, the push, the quarter-way glide. The sample and hold at 1/16, 1/8 latched and with the tape stopped: a change every step, never the same place, all 9 seen, and there within 64 (1/1000 octave) 30 blocks in.
  - Mutations caught: the shift held, the same place twice, the shift not added, the label rounding down, a slower glide, no interpolation between vowels, 8 places.
  - Regression: `test/perf/reg.sh`, then `cmp.sh` against 0.19: 318 files bit for bit; the 35 others are Mouth's (33 orange steps now).
- **Claims:** `"key:tape:s6"`, `"key:mixer:s6"` in `plugin.json` and `tc_claims`. Two features with the same claim can't both run: the workshop asks which stays on, and at boot the core switches the other off (`kn_features.c resolve_claims`). A file switched off in the workshop isn't loaded, so it takes no pool memory; one that loses a claim at boot was loaded, so its big buffer may still be granted.

## barcpu, the CPU build (2026-12-05)

Chop And Punch with a CPU readout: `barcpu/barcpu.c` defines `TC_CPU` and includes `tapechop.c`. Its id, file and symbol are `barcpu` / `barcpu.knl` / `FEATURE_barcpu` (`TC_ID`, `TC_FEATURE`); the claims are the same, so only one of the two runs.

- **Packing:** copy `barcpu/plugin.json`, `barcpu/barcpu.c` and `tapechop/*.c`, `tapechop/*.h` into `$K/synth_sdk/plugins/barcpu/`, pack it as tapechop is, and delete the copy. 64,740 B, sha256 7982ec66.
- **The readout:** `tc_block` reads `CYCLES` around the juggler (`chop_block`, `back_run`, `width_run`) as well as `fx_block`. `cpu_note(who, c)`: who is the effect and its orange step (FX mode) or the length and Back (the juggler); a change restarts it and skips 8 blocks (a new effect clears its buffers). The peak of each 256 blocks goes to `cpu_now`, the peak since the change to `cpu_max`. `put_cpu` writes "31k 40k" in the value's place (FX) or the warning's (the juggler).
- **Tests:** `test/host_cpu.c` (build line at its top): the id and claims, the readout, a peak block, the reset on a turn of orange, the skipped first blocks, the juggler's own count. Mutations caught: no skip, no peak, orange left out of who. The release build is unchanged: `reg.sh` 353 files bit for bit.
- **Screen:** `test/screens_ui/barcpu-readout.png` (a scratch `render_ui` with `-DTC_CPU` and the numbers set): "bounce 118k 120k" fits.
- **On the OP-1 (2026-12-05):** the numbers are in NOTES (barcpu). `fx_block`'s count includes `echo_run`, `bounce_run` and `ghost_run` even when their key isn't held, so a ringing tail adds to the held effect's number. A 211k single block (seen twice on Echo) matches `gh_clear` at the end of Ghost's tail: 12,953 int16 stores to SDRAM in one block. Not fixed yet: the plan is to wipe 1/16 a block.
- **More from the OP-1 (2026-12-05):** Comb reads 4k and Gate 19k with the same loop, so the 64-bit `%` and `/` in the block-rate helpers (`level_gain`, `sway_gains`, `wobble_delay`, `mouth_step`) cost ~15k a block. That answers this file's open question on their CPU. The report toast also fires on a plain tape stop under s6 (0 jumps, f1): `tc_service` tests `err_lo != 0` on the unset range.

## 0.21: less CPU, the same sound (2026-12-05)

From Tim's barcpu photos (NOTES, under 0.20). `reg.sh` 353 files bit for bit as 0.20; host_tc and host_cpu pass.

- **`q64` / `r64`** (beside `fdiv`): exactly C's `/` and `%` on int64, from `uint32_t` or `int32_t` division when the divisor is in 1..2^31−1 and the dividend fits (0..2^32−1, or down to −(2^31−1)); else the 64-bit one. Noinline: one copy each. Used in `level_gain` (Gate, Pump, Trem, Fade), `sway_gains`, `wobble_delay`, `svf_f`, `fdiv` (Mouth's step) and `fx_block`'s 6/8, Wah and Phase. After this, `loops.py` finds `___divdi3` / `___moddi3` only in `q64` / `r64` (the fallback), `material`, `step_at`, `bk_region` and `chop_block`: the chops' Q14 numbers don't fit 32 bits. The test runs 225 edge pairs and 2 million random ones; a mutation (negatives divided unsigned) fails it.
- **Ghost's wipe:** `gh_clear` sets `gh_wipe = GH_WORDS` and resets the state (`gh_reset`); `ghost_run` clears `GH_WIPE` words a block from the end (`gh_wiping`, 32-bit stores; `no-tree-loop-distribute-patterns` keeps GCC from making it a `memset`) and returns, so a press waits ≤ 16 blocks. The first use only resets: kennel clears the pool at boot (kn_mem.h) and Ghost's slice is past `echo_cap` and `bx_mem`. Test: 16 blocks, ≤ 405 words a block, Ghost held meanwhile waits, then rings. Mutations caught: all in one block; not waiting.
- **The report:** `tc_service` checks the error range only when `err_hi >= err_lo` (it's unset, lo > hi, when nothing jumped). Test: a stop under s6 says nothing; fail 4 still reports. The 0.20 check reproduces Tim's "s6 jumps 0 lat2 b64 f1".
- **Pack:** tapechop 63,792 B, sha256 bfacbb14; barcpu 64,632 B, sha256 87bceb60. Imports unchanged, no `memset`. 0.20's are in `build/old/` (`tapechop-0.20.knl`, `barcpu-0.20.knl`), with its manual PDF.
- **Renamed Chop And Punch (Tim, the same day):** the manual (`manual/Chop And Punch 0.21 manual.pdf`, `make_page.py` NAME), the GitHub page (`github/README.md`, `README.md` since 0.23: links to `lessavyfav/chop-and-punch`), its banner (`test/readme_gifs.py` TITLE; `media/banner.png`, `banner.gif`), the preview, MANUAL.md and the comments. The id, file and symbol stay `tapechop` (as Heaven's Gates' are `hvnsg8s`). Both .knl files re-packed to the same bytes.
- **Two effects, the pop-up mockup:** `test/mock_two/` (NOTES, "Two effects at once"). Re-render: apply `proto_two.diff` to a scratch copy, build its `render_ui`, then `TC_RENDER_UI=<it> python3 test/mock_two/sheet.py . <opfont.svg> <out>`.

## 0.22: two effects at once, the file chopunch (2026-12-06)

Tim chose layout B and the file name `chopunch`; his rules: "orange knob controls whichever was pressed last", "if a third key gets pushed, the first effect gets dropped". The folder, `plugin.json` "name", file and symbol are `chopunch` / `chopunch.knl` / `FEATURE_chopunch` (the packer wants the folder to match the name). 0.21's source and test are `test/old/tapechop-0.21.c` and `host_tc-0.21.c`; its .knl files are in `build/old/`.

- **Keys (`publish`):** `snap_t` has `fx` (the newest held) and `fx2` (the one before it), from the FX keys in press order, so a third drops the first, and letting go of the third brings the first back if it's still held. `tracks` is the newest's: the track keys held. `trk_of[f]` keeps each effect's tracks from when it was last the newest, which gives `tracks2`. When the newest is let go, the other keeps its own tracks (`keep_own`, from `pv_fx`, `pv_fx2`) until a track key moves. Orange follows `fx` (`kn_fx`), as before.
- **Slots (`fx_block`):** `sl[2]` = {effect, tracks, wet, t}. Wanted: `wn`, `wo` (`cur.fx`, `cur.fx2`, unless too slow). Not wanted: it fades (−8192 a block), then `fx_stop`. Wanted and not running: it starts in a free slot (`fx_start`, the per-effect part of 0.21's `fx_reset`), so a third waits ~4 blocks for the first's fade. `sl_first` is the older's slot while both are wanted; while one fades the order stays. `slot_run` is 0.21's single-effect body. Time effects: Echo, Bounce, Ghost run in 0.21's order, held or as tails, except one in the second slot, which runs after the first slot. One effect alone runs exactly as 0.21 (`reg.sh`: 353 files bit for bit).
- **Own state for every effect:** `sv[4][2]` (Thick, Thin, Filter, Wah; `SVI`), `sw_ph[2]` (Thick, Thin), Wobble's own `wob` buffer, and 6/8 its own 48 KB: the pool is throw | 6/8 (`sx_mem`, from 192 KB) | bounce (`bo_mem`, from 128 KB) | ghost (`gh_mem`). `OP1_BIGBUF` asks 432 KB (384 in 0.21), with min 0 as before. The tests' pools grew by 48 KB, so `echo_cap` is the same as 0.21's.
- **Track volumes:** `vols_set` multiplies into `vg[t]`, and `vols_apply` writes them once a block (0.21's base / last / T_VOL rule); tracks no effect claims are given back. `fade_tracks` no longer releases.
- **The wipes:** 0.21's `fx_reset` cleared Comb's 4 KB and Pitch's 16 KB in one block on every switch (~10k stores to SDRAM), hidden by barcpu's 8-block skip. 0.22 clears a buffer after use instead: `fx_stop` marks it (`wp_mark`), and `wipe_run` clears 256 words a block, from the end (Comb and Wobble 4 blocks, Pitch 16). Pressed again meanwhile, an effect waits (`wp_busy`), dry. `fx_reset` is test-only now (`OP1_HOST`).
- **Too slow:** `fx_slow` is a mask of effects, cleared when s6 is let go. Over `FX_MAX_CYCLES` 16 blocks running (both effects and tails together): the tails fade first, then the newest stops, then the older. A mask, so a cut one doesn't come back when the other is cut.
- **Screen (Tim's B):** `view_t.name2`; with two, `T_NAME_HI` / `T_VAL_HI` at `NAME_Y2` 60 (size 16, `c_fx`) and `T_OLD` at `OLD_Y` 83 (size 11, `c_lit`); the bar or squares are the newest's. Each position its own text slot (R246 fixes a slot's place at its first draw). `test/render_ui` scene `two:older,k,newer,k,tracks`; manual `img/tapechop-two.png`, `tapechop-two-gate.png`.
- **barcpu 0.22:** no skip: every block counts, the switch too. `who` is both slots and the newest's orange step.
- **Tests:** host_tc's "two" part: every pair both ways (380: both run, the older first; s6 up: dry, both slots free, tracks, pans, tails and wipes done), the order by sound (Crunch then a low Filter is duller than the reverse), a third drops the first, orange, tracks (multiplied on a shared track, kept on release, given back exactly), too slow with two and with a tail, the wipes, 6/8 with Bounce, the B screen. host_cpu: the first blocks count, two together. Mutations caught: the order reversed, no `keep_own`, no multiply, no wipe wait, `fx_slow` not a mask.
- **CPU (static):** the same imports as 0.21, no `memset`. The per-sample loops are within a few instructions of 0.21's (`loops.py`); .bss +4.8 KB (Wobble's buffer, the filter states).
- **Pack:** chopunch 66,636 B, sha256 adc96956; barcpu 67,904 B, sha256 872352ca.

## 0.23: a lighter Ghost, the same sound (2026-12-06)

Tim: "Yes, lighter Ghost". barcpu 0.22 read Ghost ~62k alone and in every heavy pair (Mouth + Ghost 105–122k, at the 120k guard).

- **Memory:** `gh_buf` (GH_BYTES, 25,908 B, 32-aligned) is Ghost's own `.bss`: the code arena, heap 0, SDRAM bank 0, write-back cacheable (`kn_mem.h`). Before, it was the pool's last 26 KB: bank 2, beside display framebuffer A, where kennel's K1b measured a cold line fill at 354 cycles against bank 0's 193 (`plugins/rackverb/README.md`). The loader zeroes `.bss`; the packer keeps the 32-byte alignment. The pool is throw | 6/8 (`sx_mem`, from 192 KB) | bounce (`bo_mem`, from 128 KB, at the end); `OP1_BIGBUF` asks 408 KB, and Echo gets 333 frames more than 0.22 (79,872 against 79,539). `gh_mem` is gone; Ghost never says no memory.
- **The rings** start at fixed places (`GH_APO`, `GH_LNO`; host_tc checks them against `GH_AP`, `GH_N`). The state is one 32-aligned struct `gh`: the rows `ws[5][16]`, `apw`, `w`, `lp`, `hp`, `lo`, `ph`.
- **Runs:** a block is runs of up to `GH_RUN` (16) samples, each stopping where any of the 11 places (3 diffusers, 4 writes, 4 reads) wraps, so every ring is a straight run inside it. Each stage goes over the run on its own: the band in (`X` row), the 3 allpasses in turn, lines 0 and 2 (lerp), lines 1 and 3, the writes for lines 0 and 2, then 1 and 3, the wet out. It works because a line's reads lead its writes by 2–20 samples (lines 0 and 2: `di` = N + 1 .. N + 18 of N + 20; their second sample one less), so no read meets a write of its own block. Lines 0 and 2 read one new sample a sample: the other they mix with (`rb = ra - 1`) is the one read before (`pv`, carried across runs and wraps).
- **Code:** `gh_sat` (a saturating shift up and back down: GCC's `sat16` became two jumps) and `gh_x5` (5v in data registers: GCC moved it through a pointer register) are inline asm on the Blackfin, plain C on the host. `gh_touch` reads the first run's write lines (the reads don't bring them in) and the rows' 5 lines.
- **Static count (`loops.py`):** 0.22 about 450 instructions a sample (its 299-instruction loop runs its allpass, line and write loops 3–4 times over), ~29k a block; 0.23 about 200 (input 22, allpass 16 × 3, lines 14 × 2 and 8 × 2, writes 27 + 26, out 31), ~13k. `ghost_run` grew 1,420 → 2,134 B of code (~22 more cache lines cold). Estimate, not measured: 15–20k cycles less a block.
- **Tests:** `test/host_ghost.c` runs 0.22's `ghost_run` (copied, state `rf_*`) beside 0.23's for 40,000 blocks: random sends and none, full-scale square waves (clips), orange and gain changes, two tails ending in wipes, s6 up's fade and cut, every ring wrapping. Each block's output and state, and both rings at the end, must match exactly. Deliberate bugs caught: the sample before from the wrong place, no read wrap, no write wrap, g1 / g3 swapped, halves before the sum, the band's state kept, an allpass gain one off, `pv` not carried, the low pass halved, the wet's sum. (A run of 17 is equivalent, still exact.) reg.sh: 351 of 353 bit for bit 0.22; `k/echo-4` and `s/echo` differ only because the 120 KB test pool now leaves Echo more room (with 0.22's room they match).
- **Pack:** chopunch 67,552 B, sha256 19b5e85b; barcpu 68,820 B, sha256 5d196c3d. `.bss` 53,536 (+26 KB).

## 0.24: Latch, Gate's manual, Record (2026-12-06)

Tim, after 0.23 on the OP-1: Latch for 16T, a manual mute on Gate, Record (a loop of FX mode) for 6/8, on low F with Gate and the rest one key right; mockup round 2: no word record, the fist turned over, the bottom edge red while writing. 0.23's source and test are `test/old/chopunch-0.23.c` and `host_tc-0.23.c`.

- **Latch:** `J_LATCH` 23 (16T's key; `LEN_16T` stays in the tables, no key sets it). `lat_on` toggles in the juggler only (in FX, 23 is track 4). While it's on, a chop's up doesn't `set_del`, `enter_mode(0)` keeps the chops, a chop pressed with none down (`chop_down`) drops the set (`chops_let_go(1)`), and tapping it off drops the chops that are up (`chops_let_go(0)`). `all_off` leaves it.
- **Gate:** `KN_N` 5, `KN_D` 2; step 0 is manual (`level_gain` 0), the slot's −8192 a block its edge; `P = (Lb << (k - 1)) >> 3`, so 1 .. 4 are 0.23's 0 .. 3. At full wet the master keeps dry × 1/32768 (an LSB), as Gate's off half always has.
- **Record's key:** the FX enum's `FX_SIX` is `FX_REC` (5, so the tables keep their places), `KEY_FX[0]`, `K_REC` 0. `publish` fills `snap_t.rec`, `fk[] / nfk` (the FX keys in press order, for `merge`), skips Record for `fx / fx2`, and gives orange to the last pressed of the effects and Record (`nw`): Record pressed last, orange is its bars (`kv[FX_REC]`, off .. 4); an effect let go with Record held, orange is Record's again. Orange's steps (not Record's) go to the audio thread through `kq[32]` (`kq_put`, an SPSC ring of effect << 8 | step). The s6 press and `all_off` set `kv[FX_REC]` back to 2; the press bumps `lp_sess`.
- **The loop (`rec_block`, before `chop_block`, so `x` is the block's start):** `lp_mem()` is 6/8's 48 KB, between Echo and Bounce (`echo_cap` as before). 768 ticks a beat (`LP_TPB`), `LP_ROWS` 12,288 words: bits 1 .. 23 the keys held at that tick, the top byte the bar's generation (`lp_bg[4]`); a word counts only if its byte is its bar's now. `lp_dirty` marks written bars: `lp_clear` gives them new numbers, `lp_cut` one bar. The wipe (768 words a block, from the end; the loop waits) runs when the memory first appears or moves (`lp_m0`) and when `lp_gn` passes 128; a wipe under way isn't restarted. Orange's steps: `ke[512]`, tick << 12 | effect << 7 | step in tick order (`ke_put` replaces the same effect at a tick; `ke_play` from `ke_i`, `lp_nx` the next block's expected start).
- **Time:** anchored (`lp_x0 = beat_floor(x)`, `lp_P0` 0) when the engine starts: key 6, or the tape playing again. A block covers ticks `lp_tick(x) .. lp_tick(x + adv − 1)`, so it can share its first tick with the block before: a key can play back one block early (1.5 ms at 120). `lp_len`: longer keeps `P0` (the same place); shorter cuts the bars and steps past it and keeps the place within the new length; from off, it starts on the bar grid. `lp_sess` changed or `!cur.on`: cleared, `lp_n` 2.
- **`merge` (after `rec_block`):** `mo[24]` is the press order over yours and the loop's (a key keeps its place while held by either). If the loop adds no key you don't hold, `cur` keeps publish's values (`lv_*`), 0.23's exactly; otherwise publish's rules run over `mo` with their own state (`m_trk_of`, `m_pv_*`, `m_keep_own`), and `vw_*` give the screen what plays.
- **Screen:** `view_t` gains `latch`, `inv` (FX, Record held, memory), `bars` (`lp_bars`), `wr`, `pos`. `T_LATCH` (size 8, `c_blue`, right at `WARN_X`, `LAT_Y` 63) only with no warning. `inv`: the little window's rows in `c_fx`, the fist in `c_bg`. `bars`: the bottom edge is the frame from PX0 to IX1, then n bars (`EDGE_GAP` 2.5, `UPX(2)`, `c_tick`) filled in `c_head`, `c_rec` (#FF1E3C) while writing. Record held without memory: "no memory" in the value's place. `test/render_ui` takes `LOOP=bars,tick,writing,rec` and `LATCH=1` from the environment; `test/screens_rec.py` draws them beside `test/mockup_rec.py`'s frames.
- **barcpu 0.24:** both readouts include `rec_block` and `merge` (`rec_cyc`).
- **Tests:** host_tc: the 16T scripts use 4T and 1/8; Latch in "keys"; Gate's manual on the mix and tracks; the pairs skip Record (342); a "record" part with `lblk` (a block that keeps its input and its first tick, `lb_a`), `lw_rec` and `lw_pass` (every block's effect and tracks against the ticks written, running, dry elsewhere): written and played back, overdub, yours on top and a third dropping the oldest, orange's steps, 3 / 1 / 2 bars and off, the juggler, the tape stopped, key 6 let go (latched and held), the screen's lines and colours. `reg.sh` against 0.23: 6/8's 7 files gone, Record's 7 new (dry), `k/gate-1..4` are 0.23's `gate-0..3` bit for bit, `gate-0` silent while held (1 LSB), `s/gate` differs (its sweep has the new step); the other 341 bit for bit.
- **Pack:** chopunch 75,236 B, sha256 e5c0fde9; barcpu 76,400 B, sha256 b8b3199e. `.text` 44,388, `.bss` 56,000 (`ke` 2 KB, the snapshot's keys).
- **Review pass (same day):** `lp_tick` is `(v − lp_x0) × lp_k >> 32`, `lp_k` = 768 << 46 / `lenq` once an anchor (under 2^32 to 3,400 bpm; at most a tick under fdiv's). `ke_from` is a binary search (a block nearly always starts on the last one's tick, so it ran most blocks). The wipe is 256 words a block, `touch`ed first; `lp_cut`'s fallback too. `rec_block`: `!active || adv <= 0` still applies orange's length (`lp_len(n, 0)`; the anchor resets the place); anchored on `beat_floor(x_blk)`, the start of the block `chop_block` last ran. Turns drained from `kq` set `kv` after `ke_play`. `merge`: keys down since last block (`fresh`) go to the end of `mo`; the loop's new keys go in `lp_st` order (each key's place in `cur.fk`, stamped as it's written). Tests added for each (they fail on the first build), plus Latch off, overdub on the same ticks, the older's own tracks, a step at tick 0 over the wrap, `ke_put` / `ke_from`. Pack: chopunch 77,156 B, sha256 5ad95920; barcpu 78,324 B, sha256 2b8bc8c1.
- **Tim's answers (same day):** `flip()` into the juggler `set_del(1, K_REC)`: Record stops, held or latched. Writing is an overwrite: each tick Record passes gets `gen << 24 | live` (live 0 too), except the tick the last writing block ended on (`lp_wl`, `lp_pe`: it keeps that); the steps over it go (`ke_cut`, both sides of the wrap); effect keys new since the last writing block (`live & ~lp_wl`) get `ke_put(a, f, kv[f])`; no `ke_play` while writing, `ke_i = ke_from(lp_nx)` after. `kv_own[]` follows your turns and pushes (key thread); `ke_play` keeps the first value it overrides and marks `lp_kvd`; `lp_clear` puts those back. Pack: chopunch 79,144 B, sha256 5e3b2847; barcpu 80,256 B, sha256 9d908c44.
- **Tapping Record (Tim, same day):** held alone (`tent`: no keys, and no orange turn in this press, `lp_lh`), the loop plays nothing (`keys = 0`) and the stretch grows (`lp_t0`, `lp_tn`; a tick shared with the last block isn't counted twice). Let go, or a key coming in, `lp_erase` keeps it: its steps go (`ke_cut`), its rows are pending (`lp_ez0`, `lp_ezn`, `lp_ezL`), read as empty (`lp_pend`) and cleared 256 a block (`lp_ez_run`, each line read first; all at once if a write lands in them). Orange in the press (`nt`) sets `lp_lh` and drops the stretch. Tests: Record alone over Ring, three taps over Filter, orange cancels, held past the loop, a punch over orange's steps, `ke_cut`'s ends. The harness's `quiet` was hidden by a local in two tests (now `qb`, `mute_n`); Gate manual's check now wants the 4-block fade from the block after the press. Planted bugs 54 of 56 (missed, no change: the shared tick's `lp_tn--`, `ke_i` after a write). `reg.sh`: 354 files bit for bit the overwrite build. Pack: chopunch 81,880 B, sha256 abe3e5d9; barcpu 83,176 B, sha256 92b2d1a2.
- **Orange and the length (Tim, same day):** `publish` gives `kn_fx` the newest held effect, Record never; none held, `FX_REC` (the loop's length). `kn_t`, `KN_SHOW` and the label's "just turned" case are gone (nothing held, the label names nothing); `put_hz` / `put_kn` are left out of the CPU build. Record held alone and orange: the length, `nt` drops the quiet stretch as before. Tests: nothing held turns the length (not the last effect), a push there is 2 bars, Record pressed after Gate leaves orange Gate's, a length change mid-loop with nothing held. Planted bugs 56 of 58 (new: Record takes orange; nothing held keeps the last). `reg.sh`: 354 bit for bit the tap build. Pack: chopunch 81,672 B, sha256 68059696; barcpu 78,744 B, sha256 5e4960bf.
- **Tim's confirmation (same day):** `publish`: Record alone gives `kn_fx` -1 (orange does nothing), nothing held `FX_REC`. `lp_lh` is gone: Record held always records (`tent = wr && !live`), and `if (wr) keys = live`, so under Record only what you hold plays (not the shared tick's last keys). `merge`: an effect key held (`live & 0x000FFFFE`) takes publish's path, the loop silent; `m_ovr` marks it, and the first loop block after puts the loop's newest on its own track keys (`lp_keys >> 20`, `m_keep_own`) till a track key moves. No effect held: the loop's two effects with the highest `lp_st` (newest, older); `mo`, `nmo`, `m_live` and the fresh / insertion-sort order are gone. `ke_play(a, e, hf)` skips the effects you hold. Tests: Record alone and orange (nothing, still quiet, erased on release), held over the loop (alone, the loop's fades, the screen), across a recorded step (yours), back on its own track, three recorded together. Planted bugs 56 of 59 (missed, no change: the shared tick's `lp_tn--`, `ke_i` after a write, the kq loop's `kv[f] = v`, now that held effects skip the loop's steps). `reg.sh` 354 bit for bit. Pack: chopunch 81,032 B, sha256 ef868602; barcpu 78,028 B, sha256 b221f240.
- **The map (Tim's B, same day):** `lp_map[8]`, a bit per `LP_CELL` (48 ticks, 1/16 beat; 64 a bar). `rec_block`'s rows loop ORs each row's effect keys (`w & 0x000FFFFE`, after a write; not under `tent`) into `lp_ma` for the cell `lp_mc`; leaving the cell commits it (`lp_mset`). A cell entered at its start begins from 0; entered mid-way (a jump, `a` not `lp_nx` / `lp_pe`, or `lp_mc` -1 after the anchor, `lp_clear` or `lp_cut` of its bar) from its old bit. `lp_cut` clears the bar's two words. `lp_wn` counts the ticks this press wrote (the shared tick once), for the red. The edge (`tc_draw`) draws runs per cell, split at `pos + 1` and the red's start: red under `wn`, then played orange (`c_fx`) / white, ahead dim orange (`c_fxd` 0x73,0x29,0x19) / grey. `put_kn`'s name tables are inside its `#ifndef TC_CPU`. Tests: the edge's runs and colours held, let go, the next pass and in 3 bars; the map under Wah twice, a Record tap, a pass on, a cut to 1 bar and back, a jump, off. `test/render_ui` takes `LOOP=bars,tick,writing,rec[,wn]` and `MAP=a-b,...` (ticks; the cells whose middles fall in them); `test/screens_map.py` sets them beside `test/mockup_map.py`'s tiles (screens_rec's record scenes now draw no red: wn 0). Planted bugs 65 of 69 (missed, no change: the shared tick's `lp_tn--`, `ke_i` after a write, the kq loop's `kv[f] = v`, the map's jump check, which the anchor and `lp_cut` already cover). `reg.sh` 354 bit for bit. Pack: chopunch 82,440 B, sha256 bbb2841d; barcpu 79,424 B, sha256 b55923f4.
- **Up / Down latched (Tim, same day):** `dir_sel` (0 press order, 1 Up, 2 Down) is set on the key-down in the juggler as `len_sel` is (the same again: 0; the other: it), and cleared where `len_sel` is (`all_off`, key 6 down); `publish` copies it to `order`, and `J_UP` / `J_DOWN` no longer go into `ord[0]`. In FX mode they are track keys 1 and 3 as before. Tests: host_tc's reference `run` latches them too (the script taps Up, Down replaces it held, let go it stays, tapped again off); "keys" has tap on, again off, the other replaces (held over the first too), with a length and a chop, FX mode's track keys, Shift and back, key 6 off, held, and on again. Planted bugs 70 of 74 (new: never off, any tap off, kept after key 6, in FX mode too, held again; missed as before, no change). `reg.sh` 354 bit for bit. Pack: chopunch 82,668 B, sha256 e85a0b73; barcpu 79,652 B, sha256 3361f848.
- **Docs (same day):** `test/keymap.py` has Latch and Record (6/8 gone; groups REC, VOLUME / PAN, FILTER, WEIRD, TIME, TRACKS). `test/render_ui.py`'s `frame` takes `LOOP=..;MAP=..;LATCH=1|scene`, render_ui's env for that scene. `manual/make_page.py`: `tapechop-record` (test/screens_map.py's map-rec) and `tapechop-latch`; the gate scenes at k 2 (1/16, as manual is step 0); the quick start's lede on page 1 (`css/page.css`); no knob chip on the edge's colour words ("dim orange", "orange where", "orange is"). `test/readme_gifs.py`: `record.gif` (a 2-bar loop, 60 frames a pass: Record + Filter, playback, Record + Gate, a tap alone over Filter's end; the banner's cut 32 frames a pass, no tap) and `latch.gif` (not in the banner, `NOT_IN_BANNER`).
- **Key 6 on page 1 (Tim, same day):** `test/key6.py` writes `manual/keys/key6.svg`, a 100-unit viewBox drawn as the knob PNGs are (flat gradients, light from the top left, a darker facet to the bottom right): the square key, its cap's cast shadow, bevel ring and top, the 6 as a bowl with a straight stroke at its left tangent, and the dots, no text (so no font). `make_page.py` puts it after the eyebrow as `img.k6hero`, absolute at the top right of `.manual-body` (124 px; 84 px on screens under 900 px, in the flow under 560 px). The PDF's pages 2–6 render pixel for pixel as before.
- **0.25, latch flips with Back (Tim):** `test/gen_ui.py` writes `LAT_MIR`, "latch" in line glyphs (new `l a c h`; `t` as before) placed by the text model at its text's place: `LAT` = size 8, right-aligned at `WARN_X` 245, `LAT_Y` 63 (`layout()` now takes x, y, size and align; `LEN_MIR` comes out byte for byte the same). `tc_draw`: with `mir`, `tc_poly(LAT_MIR, 1, OP1_Q10(2), c_blue)` instead of the `T_LATCH` text; a warning still goes first. `--check` overlays latch on the font's too. Test (host_tc, screen): Latch and Back draw no text, `segs(LAT_MIR)` more lines, blue, 2 wide, inside `MSUM - WARN_X` .. +34 and `LAT_Y` .. +8; no memory shows the warning, not latch. It fails on 0.24's drawing. `reg.sh` 354 bit for bit against v0.24's source. Pack: chopunch 83,240 B, sha256 133fd2db; barcpu 80,212 B, sha256 cd0321d6.
- **0.26, rates and saved settings (Tim):** `kn_rate(Lb, k)`, 12 steps (Lb a beat): `v = Lb << RT_S[k]`, then `v >> 3`, or `v / 12` for the triplets (steps 1, 3, 5, 7, `RT_TRIP`); for gate (`k - 1`, manual at 0), trem, wah, sway, thick and thin's leg and phase; `KN_RATE[12]` labels them. `kn_str(Lb, k) = (Lb << k) >> 3`, 8 steps, for fade (D) and bounce (its first gap, a quarter); `KN_STR[8]`. Echo: `THROW_Q[9]` in 1/12 beats, `D = Lb * Q / 12`. KN_BAR, KN_NOTE, KN_BEAT, KN_FADE and kn_mul are gone. 0.25's steps map to 12-step 0 2 4 6 8 9 10 11 (thick, thin, phase from 1/4 bar: + 3 of those; sway + 1), fade and bounce + 4, echo 1 3 5 6 7 8; KN_D moved with them. The saved row's tag is "2:" (the first 0.26 build wrote "1:", 8 steps). Saved: `kv_mine[]` (the key thread's: turns and pushes via `sv_mine`, Record's length left out) and `cw` go to `op1_setting_set_str(TC_ID, "orange", "2:" + FX_N steps + "," + cw)` from `sv_service` (OP1_EV_SERVICE) 345 blocks after `sv_touch`; `sv_load` (OP1_EV_BOOT_DONE, or the first service pass) reads it into kv, kv_own and kv_mine unless something was turned first; a row that doesn't parse is ignored, a value out of range keeps its default. TC_ID/TC_FEATURE moved above it. fx_block with the tape stopped: `own = own_beats + in`, a beat added when the place in the beat drops by more than half a beat. Test stubs for the two settings calls in every test that includes chopunch.c (host_tc's keeps the row). Pack: chopunch 85,292 B, sha256 32d1dd54; barcpu 82,496 B, sha256 fa427026 (the first 0.26 build, 8 straight steps: 84,660 B f9332a46, `build/old/chopunch-0.26a.knl`).
- **0.27, Order and 2x (a demo, Tim):** `J_ORDER` (20, high C#) cycles `dir_sel` 0 → 1 → 2 → 0 on its key-down; `J_DBL` (22, high D#) toggles `dbl_sel`, published as `snap.dbl` and cleared where `dir_sel` is (all_off, the s6 press). `dbl_on()` = `cur.dbl && nseq`. `material`: the place in the step `w`, less `h = L >> 1` (Q14) once past it. `step_at`: with `dbl_on()`, the half holding xv (`a += h` or `e = a + h`); Back's ring, width and Mouth take their steps from it. `grid_id()` = `cur.len | dbl_on() << 3` renews Back's grid (`bk_glen`) and width's cached step (`wd_gr`) when 2x or the chops change. Screen: "2x" size 8 c_leak (the arrow's colour, Tim) at `DBL_Y` 63 (centred on the line, as latch), x = the arrow's left edge + `DBL_AT[side]` (tc_ui.h from `test/gen_ui.py`: the length-to-arrow gap after the arrow's ink, 10.6 down / 15.3 side); a text slot per place, `T_DBL + 2 * len + side` (12; a slot's place is set at its first draw; the host build counts any slot drawn elsewhere in `host_slot_moved`, host_tc checks it's 0), and `DBL_MIR` (glyphs `2 x`, laid out from x 0) moved by `tc_poly`'s dx with Back. `test/render_ui` takes `DBL=1`; `test/mock2x.py` draws the A / B sheet; `test/render_dbl.c` renders the samples. host_tc's `ev_t.dbl` and `bk_case_t.dbl` model it. Bar lines (fourth build, Tim): `bar_a = bar_floor(x)`: x's beat (from g0) less r beats, r = the beat's number on the tape (`wrap_loop(beat)` << 14 + lenq / 2, / lenq), mod 4; while `lp_on`, r drops until the bar's start is no more than half a beat before `lp_in`. Only with `tape_grid` (`follows_tape && step > 0`, read where the engine starts); else r = 0. Record's `lp_x0` stays `beat_floor`. host_tc: `ft_on` sets the mock clock's `follows_tape` (and the reference steps back to the bar line); the "bar lines" runs put the grid at multiples of the beat (phase = −head0 mod Li). The length pushed (fifth build, Tim): in `tc_input`'s knob branch, `kn_fx == FX_REC` without `kn_push` takes the turn and does nothing (`kn_acc` 0); the push's down no longer resets `FX_REC` (effects as before), so `kn_push` is orange held down. host_tc's `lenk(d)` is push, turn, let go. The report: `tc_service` builds it in `rep_t` and toasts it again every `REP_GAP` (1,450) blocks, `rep_n` 3 more times, dropped when `lp_sess` moves. The watch (sixth build, Tim's photo): a jump whose err is over 8 but lands within adv + 8 of `prev + adv − (lp_out − lp_in)`, with `prev + adv + 8 >= lp_out` and `lp_on`, is R246's wrap: `n_wraps++`, the watch goes on; `tc_lat` / `tc_bias` are learned only for |err| <= `LEARN_MAX` (1,024). host_tc: `tl_on` / `tl_in` / `tl_out` feed `op1_tape_loop_get`; `run` wraps the model head when `head + ld >= tl_out` (`n_tlw`) and compares head and reference mod the loop. The label: `len_t` set on the orange push's down and up while `kn_fx == FX_REC`; `make_view`, nothing held and not Record, shows "loop" and the length while `kn_push` or for `LEN_SHOW` (1,034 blocks) after: off in `val`, else the number in `lnum` (`T_LNUM`, right-aligned at `VAL_X - LPB_AT[0]`) and "bar" / "bars" in `lbar` (`T_LBAR`, left-aligned at `VAL_X - LPB_AT[1]`), so "bar" never moves (seventh build, Tim); `test/gen_ui.py` writes `LPB_AT` (the width of " bars" plus the text gap, and of "bars"). host_tc checks the two texts' places. The name is the loop sign (eighth build, Tim): `v->lic`, `tc_poly(IC_LOOP)` at `UPX(1.4)` in `c_fx`; `gen_ui.py`'s `loop_icon()` builds it from `NAME` (80, 70, 16): the box as one polyline (a pill, half-circle ends, 2.75 wide as tall: tenth build, Tim), the head as upright strokes. host_tc's `loop_sign()` finds every one of its lines in the draw. The tape stopped under s6 (ninth build, Tim: "the kick/1 on 16"): the stop line saves `rs_x` (x, then plus adv each stopped block: the tape's own motion), `rs_off` (`play_off`, or `cur_off` if the locate in flight already shows at p in that block), `rs_off2` (`cur_off`), `rs_fl` (`watch`), `rs_ok` (`cur.on`); the start branch, with `rs_ok` and the same `b.len`, takes the offset p shows (`rs_at`: within 72 samples of `wrap_loop(rs_x - o)`, a loop either way), else moves `rs_x` by p's difference (a hand move), and sets x, `cur_off`, `play_off`, keeping `bar_a`, `anchored`, `g0`, `lenq`, `tape_grid`; `start_req` clears `rs_ok`. `test/host_restart.c` runs the cases. Pack: chopunch 91,012 B, sha256 a006e101; barcpu 88,000 B, sha256 98b15eb6 (the ninth build: 91,020 B 7340c440, `build/old/chopunch-0.27i.knl`, barcpu 3f80ad6d; the eighth build: 89,816 B b917bd33, `build/old/chopunch-0.27h.knl`, barcpu 106f91c5; the seventh build: 89,484 B 0cee3484, `build/old/chopunch-0.27g.knl`, barcpu 0ba23a31; the sixth build: 89,236 B e89e26b2, `build/old/chopunch-0.27f.knl`, barcpu 10fd42f7; the fifth build: 88,036 B 9973ee19, `build/old/chopunch-0.27e.knl`, barcpu e06e1c34; the fourth build, bar lines: 87,492 B 788fb4e8, `build/old/chopunch-0.27d.knl`, barcpu afdfc6f1; the third build, 2x after each arrow: 86,840 B 7568b5cd, `build/old/chopunch-0.27c.knl`; the second build, 2x at one place: 86,564 B 13580f2e, `build/old/chopunch-0.27b.knl`; the first demo, 2x in c_blue: 86,624 B 5ca9212d, `build/old/chopunch-0.27a.knl`).
