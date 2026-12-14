<p align="center">
  <img src="media/banner.gif" alt="Chop And Punch, tape chops and punch-in effects for the OP-1, in five clips drawn by its own screen code: juggle the bar (three chops in the order pressed, then first to last, then last to first), turn the width (each chop cut to its first part, then its last), play it backwards (Back held: the window flips), punch in (Gate's track squares lighting, then Phase, then Echo over Phase: two at once), record a loop (Filter, then Gate, written in red and played back in orange along the bottom edge)" width="100%">
</p>

<p align="center">
  <a href="https://github.com/lessavyfav/chop-and-punch/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/lessavyfav/chop-and-punch?style=flat-square&label=release&color=698EFF"></a>
  <img alt="Original OP-1 with hundekraft 3.3.1 or newer" src="https://img.shields.io/badge/OP--1-hundekraft_3.3.1+-00ED95?style=flat-square">
  <a href="LICENSE"><img alt="License: GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-E8E8EE?style=flat-square"></a>
</p>

<h3 align="center">Tape chops and punch-in effects for the original OP-1, on the tape trick key</h3>

<p align="center">
  Tap <b>key 6</b> (the tape's Chop trick) on the tape screen and the keyboard plays the tape:<br>
  16 chops of the bar under the head, taking turns on the grid,<br>
  or 19 effects to punch in, on the whole mix or on single tracks,<br>
  and a loop that records them.<br>
  Let go and the tape lands where it would have been.
</p>

<p align="center">
  A tape trick by <a href="https://github.com/lessavyfav">lessavyfav</a>.<br>
  For the original OP-1 with <a href="https://hundekraft.github.io/op1-workshop/">hundekraft</a> 3.3.1 or newer.
</p>

<p align="center">
  <a href="https://github.com/lessavyfav/chop-and-punch/releases/latest/download/chopunch.knl"><img alt="Download chopunch.knl" src="https://img.shields.io/badge/download-chopunch.knl-FF5B37?style=for-the-badge"></a>
  &nbsp;
  <a href="https://github.com/lessavyfav/chop-and-punch/releases/latest/download/chopunch-manual.pdf"><img alt="Download the manual (PDF)" src="https://img.shields.io/badge/manual-PDF-698EFF?style=for-the-badge"></a>
</p>

<br>

<table>
  <tr>
    <td width="50%" valign="top">
      <img src="media/juggle.gif" alt="The chop juggler: chops 7, 2 and 12 in the order pressed, then sorted first to last, then last to first; the arrow turns down, right, left">
      <p><b>Juggle the bar.</b> The bottom 16 keys are chops of the bar under the head. Hold a few and they take turns, in the order you pressed them, or sorted with Order. 2x plays each chop's first half twice.</p>
    </td>
    <td width="50%" valign="top">
      <img src="media/width.gif" alt="Orange turned while three chops play: the width box shrinks to each chop's first part, then its last">
      <p><b>Turn the width.</b> With chops held, orange plays only the first part of each chop, or only the last. In the middle they play whole.</p>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="media/back.gif" alt="Back held: the window is drawn mirrored and the head runs back through each chop">
      <p><b>Play it backwards.</b> Hold Back and each chop plays backwards. The window flips while you hold it.</p>
    </td>
    <td width="50%" valign="top">
      <img src="media/punch.gif" alt="FX mode: Gate's four track squares lighting blue as track keys are held, then Phase turned, then Echo held over it, both playing, Phase's name under Echo's while orange turns Echo from 1/16 to 1/2">
      <p><b>Punch in.</b> Tap Shift for 19 effects. Gate, Trem, Fade and Sway can work on single tape tracks: hold a track key and its square lights.</p>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="media/record.gif" alt="Record held with Filter, then with Gate: the fist turns over and the bottom edge turns red where it writes; let go, the loop plays them back, orange where it holds an effect and dim orange ahead; Record tapped alone over Filter's end leaves it white">
      <p><b>Record a loop.</b> Hold Record with an effect and it goes into a loop of up to 4 bars, in time. The bottom edge shows what the loop holds: orange where there's an effect, red while you write.</p>
    </td>
    <td width="50%" valign="top">
      <img src="media/latch.gif" alt="The juggler with Latch on: three chops keep playing after they're let go, then a new set of two">
      <p><b>Latch the chops.</b> Tap Latch and the chops you let go keep playing. Press one with none held to start a new set.</p>
    </td>
  </tr>
</table>

## Install

1. Download [`chopunch.knl`](https://github.com/lessavyfav/chop-and-punch/releases/latest/download/chopunch.knl) (the latest build is also in this repo: [`chopunch.knl`](chopunch.knl)). Had 0.21 or older? Remove `tapechop.knl` from the OP-1 first: both use key 6.
2. In the [hundekraft workshop](https://hundekraft.github.io/op1-workshop/), add it under **Your plugins**, press **Review changes** and send it to the OP-1. Then press **T1** on the OP-1.
3. On the tape screen, with the tape playing, tap **key 6**. There's nothing to pick: key 6 is Chop And Punch now. Hold a few of the bottom keys, then tap key 6 again to let go.

It needs an original OP-1 running hundekraft 3.3.1 or newer. It works on the tape screen and the mixer; elsewhere, and with STEFAN on, key 6 does what it did before.

## The keys

**Key 6: the chop juggler.** Tap key 6 to latch it, or hold it.

<img src="manual/img/keys-chop.png" alt="The chop juggler's keys: low F to high G# are chops 1 to 16; high A 1/8, A# Back, B 1/4, C 8T, C# Order, D 4T, D# 2x, E Latch" width="100%">

- **Chops:** hold one and it repeats. Hold several and they play one a step, in the order pressed.
- **Lengths** stay set: tap one, tap another to replace it, tap it again to turn it off.
- **Order** stays set: tap it for first to last, again for last to first, again for the order pressed.
- **2x** stays set: each chop plays its first half twice, so 1/16 chops step at 1/32.
- **Latch:** chops you let go keep playing until you tap it off.
- **Back** works while held.

**Shift: FX mode.** With key 6 on, tap Shift to flip, or hold it and it flips back when you let go.

<img src="manual/img/keys-fx.png" alt="FX mode's keys: low F Record, F# Gate, G Trem, G# Fade, A Sway, A# Filter, B Thick, C Thin, C# Wah, D Mouth, D# Phase, E Comb; high F Wobble, F# Ring, G Pitch, G# Crunch, A Grit, A# Bounce, B Ghost, C Echo; high C# to E tracks 1 to 4" width="100%">

- **Two effects at once:** hold one, then another, and both play, the first one first. A third drops the first.
- **Track keys:** Gate, Trem, Fade and Sway on just those tracks. With none held, the effect is on the whole mix. With two effects, the track keys go to the one pressed last; the other keeps its tracks.
- **Record** (low F): hold it and what you play goes into the loop, writing over what was there. Hold it alone to clear a stretch. An effect you hold always plays over the loop.
- **Gate at manual** (orange all the way down): a mute while you hold it.

| | 🟠 orange |
|---|---|
| **Turn** | With chops held: their width. In FX mode: the setting of the effect pressed last. |
| **Push** | Whole chops again, or the effect's default. |
| **Push and turn** | In FX mode with nothing held: the loop's length (off, 1 to 4 bars). |

Otherwise orange is the tape's or the mixer's own.

## Good to know

- **The tape keeps time.** When key 6 lets go, the tape is where it would have been if you had never pressed it.
- **Two modes, one keyboard:** a key let go in the other mode stays on. Set up chops, flip to FX mode, lift your fingers, and play effects over them.
- **Mouth** jumps up or down at random on every step, by up to an octave, and glides there. Turn orange to slide through the vowels, from oo to ee.
- **Echo and Ghost** ring on after you let go of the key, and fade out when key 6 lets go.
- **The loop** plays on in the juggler, waits while key 6 is off, and stays on the tape's bars, so a stop or a moved head keeps every effect where you recorded it. Off clears it.
- **no memory:** Echo, Bounce, Record and Back need up to 408 KB of hundekraft's memory pool. Without it they show no memory instead of their value. Ghost brings its own.
- **Your settings stay:** orange's settings, the chop width and the loop come back after the OP-1 is turned off.
- **Keys 4 and 5** stay as they were.

## More

- **The manual:** download [the PDF](https://github.com/lessavyfav/chop-and-punch/releases/latest/download/chopunch-manual.pdf), and the same text is in [MANUAL.md](MANUAL.md), with all 19 effects and what orange sets on each.
- **Building it, the tests and how it works:** [DEVELOPING.md](DEVELOPING.md).

## License

GPL-3.0-or-later with the OP-1 firmware permission (see [LICENSE](LICENSE) and [NOTICE](NOTICE)). By lessavyfav. Built on hundekraft's kennel SDK. Not affiliated with Teenage Engineering or hundekraft.
