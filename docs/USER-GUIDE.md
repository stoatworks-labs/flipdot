# Flipdot user guide

Flipdot puts your picture on an electromagnetic flip-dot sign, as an FFGL effect for
[Resolume](https://resolume.com) Arena and Avenue. It runs the sign itself: a grid of discs that a
scanning driver swings between a black face and a coloured one.

It doesn't draw a "dot-matrix look" over a clip. Each disc is black on one side and painted
yellow, green or white on the other, swung from one face to the other by a pulse through its
coil, and each one stays where it is with no power at all. A driver board scans the sign a line at
a time and pulses only the discs that need to change. The wipe of a new picture across the sign,
the discs caught edge-on as they turn, the shiver as they rebound and the dead dots of an old sign
are all that hardware doing its thing. Nobody animated them.

![A sign of 64 by 36 yellow discs half way through a change: on the left the discs have turned to a new pattern, a column of discs is caught edge-on as a thin line, and on the right the sign still holds a sphere it kept from the previous clip](hero.png)

*A frame of the project video: Update Now has just been pressed on a Manual sign. Rendered by the
plugin's offline harness from one of Resolume's bundled demo clips rather than captured from
Resolume.*

> **Before you rely on this:** this is **v0.2.1**, and it's still early days. The sign is measured
> rather than asserted, by a harness that drives the real plugin class and reads each claim back
> out of the picture, at two rasters and on Apple's software renderer. After a whole-sign change
> every disc of line L finishes its swing on frame ⌈2.4 L + 6.5⌉ exactly, column by column, row by
> row, and with the host's clock at 499,000,000 ms. Only Changes moves exactly the discs whose
> picture differs and Refresh All (off, or the button) moves every one, with the unchanged ones
> coming back bit for bit. With no update the sign holds its picture bit for bit, exactly
> round(f × N) discs are stuck, and the ones freed by lowering Stuck land when Refresh All is
> pressed. The colour face's width follows the stated swing within a 1.1 px tolerance (0.99 px at
> worst) against the harness's own
> integration of the torques, a resize and a regrid keep every disc's side, and loud audio on the
> first frame fires nothing. Drawing each moment three times, as Resolume does, gives the same
> picture as drawing it once, and Resolume's millisecond clock is taken over without a jump.
> Fifteen faults, put in on purpose, are shown to make those checks fail, and all 20 controls are
> shown to change the picture.
>
> **The sign's constants are chosen, not measured from a real sign**: the swing's torque law, the
> rebound's restitution, the light and the colours. **The onset detector's constants were set on
> synthetic spectra**, not on programme material through Resolume's FFT. The sign and the dither
> run on the CPU after a read-back from the GPU, about 2 ms a frame at 1080p on the largest sign;
> **what that read-back's stall costs inside a real Resolume composition hasn't been measured.**
>
> On macOS, Resolume has only driven v0.2.1 through Arena's REST API: it loads in Arena 7.29, and
> its six presets are listed, each recalls exactly, and each was drawn there as a still on a test
> picture, never watched moving. The fleet's own test host, `oxbow`, has run it too. On Windows, a
> build of v0.1.0 loads, registers and renders in Resolume Arena 7.27.1, with every control
> matching what the plugin declares (the fleet's Arena gate, 9 of 9 checks), but on software
> rendering (win-lab, Mesa llvmpipe, no GPU), so that says nothing about a GPU or about speed.
> Twelve controls, Arena's own Opacity among them, were shown moving the picture there. The seven
> that act only while discs are moving (Scan, Scan Rate, Update, Interval, Flip Time, Rebound,
> Late) can't act on the gate's still carrier, where the sign settles once, so they weren't
> tested there, and Audio wasn't tested (no sound device). The harness covers those.
> v0.2.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (2 skipped). Try it on a spare layer before you put it in a show.
>
> This codebase was created with AI assistance, directed and reviewed by a human author.

---

## Installing

Every download carries one effect, **SW Flipdot**. Drop it into Resolume's effects folder and
restart Resolume:

```
macOS    ~/Documents/Resolume Arena/Extra Effects/
Windows  %USERPROFILE%\Documents\Resolume Arena\Extra Effects\
```

Avenue uses the same layout under its own folder name. The effect then shows up in the effects
browser as **SW Flipdot**.

The macOS download is a universal build (Apple silicon and Intel), as a `.dmg` or a `.zip`.
It's **Developer ID-signed and notarised**, so the bundle just loads. The Windows download is an
x64 installer or a `.zip`. It isn't code-signed, so the installer trips SmartScreen once:
**More info** → **Run anyway**.

---

## A flip-dot sign

A flip-dot sign is a board of small discs, each on an axle, each with a small magnet in it
between the poles of a coil. A pulse of current one way swings the disc over to its colour face;
the other way, to black. Then the current stops and the disc stays where it is, held by its
magnet: **the sign keeps its picture with no power**. Bus destination blinds, stadium boards and
old departure signs work this way, and the plugin runs that hardware:

- **The driver scans.** A real driver board doesn't pulse the whole sign at once. It reaches one
  column at a time (or one row), so a whole-sign change sweeps across the sign at the scan rate,
  and every disc of a line starts its swing the instant the driver reaches it. The plugin times
  this in double precision, inside the frame, not to the frame.
- **Only what changes moves.** The driver remembers what it last wrote and pulses only the discs
  whose picture changed. With **Refresh All** it pulses every disc, and the ones already showing
  the right face are driven hard into their stops and shiver.
- **A swing takes time.** A disc is driven from rest by a constant pull, arrives at the far stop
  at its fastest, and rebounds off it a few times, each rebound smaller. Half way over it's
  edge-on: a thin line, which catches the light when it's lit from the side.
- **One bit a dot.** A disc is black or coloured, so a grey has to be a pattern: a hard
  threshold, a 4 × 4 Bayer dither, or Floyd–Steinberg's error diffusion, at the pitch of the sign.
- **Old signs.** Some discs are stuck and never move; some coils are weak and swing late.

Nothing is animated. The sign is a state machine per disc on the CPU, and the picture is drawn
from one angle per disc.

---

## Start here

Put SW Flipdot on a layer with a **bright** clip: the metal sphere, the organic blob, the skulls,
the AV Beat loops. Out of the box you get a 64 × 36 sign of yellow discs filling a 16:9 frame,
swept column by column at 240 columns a second after the live clip, only what changes pulsed,
40 ms a swing with a small rebound, a few dead dots and slow coils, Bayer at a threshold of 0.25,
lit from 24° off the viewer's left.

**Resolume's bundled clips are dark** (their mean brightness runs from 0 to 56 of 255), and the
dark ones (the Bass and Synth loops, the astronaut, the tank) come out as a sparse sign of a few
dots. That's a correct sign of a dark picture. Lift a dark clip with a brightness effect ahead of
this one, or lower **Threshold**.

Then:

1. **Update → Manual.** Change the clip. Nothing on the sign moves: the discs keep the old picture
   with no power. Press **Update Now** and the new picture wipes across. Lower **Scan Rate** to
   about 0.3 (30 columns a second) and the wipe takes two seconds; raise **Flip Time** and each
   disc takes longer to turn.
2. **Light Angle → 0.75** and **Flip Time → 0.87** (about half a second), **Rebound → 1**. Every change is
   now a slow swing: the disc narrows to a bright edge, lands, and bounces.
3. **Only Changes → off.** Every disc is pulsed on every pass; the ones already right shiver in
   their stops.
4. **Scan → Row by Row.** The picture comes down the sign instead of across it.
5. **Columns 128, Rows 72, Dither → Floyd-Steinberg.** A finer sign, the tone as diffused dots.
6. **Stuck → 1, Late → 1.** A fifth of the discs dead and half the coils weak.

**Every slider is declared to the host as 0 to 1.** The value each position stands for is given
with each control below.

---

## The Sign group

**Columns:** 4 to 192, default 64. **Rows:** 2 to 108, default 36. The size of the sign in
discs. The pitch is square and as large as fits the output, and the sign is centred: 64 × 36 fills
a 16:9 frame edge to edge, and any other shape leaves a transparent surround, so the layer below
shows round it. Changing either re-maps the sign: each new disc takes the side of the old disc at
the same place, so nothing is cleared.

**Layout:** **Square** or **Offset**; Square by default. Offset shifts every other row half a
pitch across, as some signs are built.

**Disc Size:** 0 to 1, default 0.85. The disc's diameter as a share of the pitch: 0.4 + 0.6 ×
value, so 0.91 at the default and touching its neighbours at 1.

**Colour:** **Yellow**, **Green** or **White** on black; Yellow by default. The paint on the
colour face. The black face, the sign's face and the recess round each disc stay dark.

## The Driver group

**Scan:** **Column by Column** or **Row by Row**; Column by Column by default. Which way the
driver reaches the sign: a column at a time, left to right, or a row at a time, top to bottom.

**Scan Rate:** 0 to 1, default 0.59. How many lines the driver reaches a second: 4 × 1000^value,
from 4 to 4,000, geometric, **240 at the default** (a 64-column sweep in 0.27 s). About 0.3 is
30 lines a second, 0.4 is 63, 0.8 is 1,000.

**Update:** **Continuous**, **Interval**, **Onset** or **Manual**; Continuous by default. When
the driver makes a pass.
- **Continuous**: it sweeps for ever against the live clip, wrapping to the first line, so the
  sign chases the clip and lags it by up to one sweep. A column the driver hasn't reached again
  still shows what was there last time.
- **Interval**, **Onset** and **Manual**: each update latches the picture and starts one pass over
  it. An update during a pass latches the new picture at once (the lines not yet reached get it)
  and queues one more pass.
- **Interval**: an update every Interval, counted from when the mode was chosen.
- **Onset**: an update on each rise in the host's audio spectrum (see Audio).
- **Manual**: an update each time **Update Now** is pressed.

A switch from Continuous to one of the others lets the pass in flight finish: at a slow Scan Rate
it can still be running seconds later, and an Update Now pressed then gives the lines it hasn't
reached the new picture first.

Resolume draws each moment more than once, at the same time, for its previews, its thumbnails and
any second output. From v0.2.1 only the first draw of a moment moves the sign; the others draw it
as it stands. Before, each extra draw stepped the sign and the onset detector and heard silence, so
the next real rise always counted as an onset and Onset fired extra updates.

For the first few frames after it loads, the plugin runs on its own clock while it works out
whether Resolume counts time in seconds or milliseconds, then moves on to Resolume's. From v0.2.1
that move carries on from where its own clock left off. Before, the reading jumped by about
499,000 s on that frame, and the sign took it as a quarter-second lurch: a wipe in flight jumped
ahead, Interval lost its beat, and a small rise could fire Onset.

**Interval:** 0 to 1, default 0.65. Interval mode's period: 0.1 × 100^value seconds, from 0.1 s to
10 s, **2 s at the default**; 0.59 is 1.5 s, 0.5 is 1 s. A stall gives one update, not a burst.

**Only Changes:** on by default. On, the driver pulses only the discs whose picture changed since
it last wrote them. Off (**Refresh All**), it pulses every disc on every pass; a disc already on
the right face is driven into its stop and rebounds, a shiver, which is invisible at Rebound 0.

**Update Now:** a button. In Manual (and any other latched mode) it latches the picture and
starts a pass.

**Refresh All:** a button. The driver forgets what it last wrote and starts a pass, so every disc
is pulsed once, as Only Changes off would, and then it carries on as set. It's the full rewrite a
real sign's controller does now and then. A disc freed by lowering Stuck lands on its picture; one
already right shivers off its stop and back.

**Audio:** the audio source for **Onset**, the host's spectrum. Onset is one detector over all
64 of Resolume's spectrum bins: a rise in the summed flux against a floor that follows over about a
second, with a tenth of a second before it can fire again. It's primed on the first frame, so a
clip triggered into loud audio doesn't fire at once. **The constants were set on synthetic
spectra**; how the bins are scaled in Resolume hasn't been measured, and nothing here assumes it.
With no audio routed, Onset never fires.

## The Discs group

**Flip Time:** 0 to 1, default 0.39. The time a disc takes to first reach the far stop: 5 ms ×
200^value, from 5 ms to 1 s, geometric, **40 ms at the default** (2.4 frames at 60 fps). 0.74 is a
quarter of a second, 0.87 half a second, 0.9 six-tenths.

**Rebound:** 0 to 1, default 0.5. The stop's restitution: 0.6 × value, **0.3 at the default**. At 0
a disc lands dead; at 1 it bounces back up to about 32° and settles in a few smaller bounces.
Each rebound is shorter by the same factor; they stop once one would rise less than half a degree,
and from then on the disc is exactly at its stop.

**Stuck:** 0 to 1, default 0.015. The share of discs that never move: 0.2 × value, **0.3 % at the
default** (7 of the 2,304 discs of a 64 × 36 sign). The stuck discs are a fixed, seeded set, about
half of them jammed on the colour face; raising Stuck only adds discs to it. A disc freed by
lowering Stuck stays where it was jammed until its picture next changes, or until you press
**Refresh All**.

**Late:** 0 to 1, default 0.04. The share of discs on a weak coil: 0.5 × value, **2 % at the
default**. A weak disc swings 1.5 to 3 times slower than Flip Time, so it lands after its
neighbours.

## The Look group

**Dither:** **Threshold**, **Bayer 4x4** or **Floyd-Steinberg**; Bayer by default. How the grey
of each disc's patch of the clip becomes one bit. **Threshold**: a hard cut. **Bayer 4x4**: an
ordered 4 × 4 matrix, a regular pattern across the sign. **Floyd-Steinberg**: error diffusion,
serpentine. Each disc reads the mean Rec. 709 luma of its cell, by the clip's alpha, so a
transparent area reads as black. Resolume hands an effect its colour already multiplied by alpha,
and from v0.2.1 the plugin reads it as it arrives: a half-transparent edge reads at half its
brightness. Before, alpha was applied a second time and soft edges read too dark. Opaque clips are
unchanged. In Continuous, Floyd–Steinberg re-diffuses the whole picture every sweep, so noise in a
clip becomes discs flipping all over the sign.

**Threshold:** 0 to 1, default 0.25. The brightness that lights half the discs. It's a tone
curve through black, (Threshold, one half) and white, for every dither: black stays black and
white stays white whatever it's set to. Lower lights more of a dark clip.

**Light Angle:** 0 to 1, default 0.3. Where the light is, in the horizontal plane: from the viewer
at 0 to 80° off the left at 1, 24° at the default. It's an angle, not a brightness: toward 1 the
flat faces darken, the recess shades the far side of each disc, and a disc turning edge-on catches
the light. Called **Light** in 0.1.0, so a composition saved with it set loses that value.

**Mix:** 0 to 1, default 1. Blends the whole output with the source. The sign is opaque inside
its rectangle (a transparent area of the clip is black discs, not a hole), and the surround a
non-matching shape leaves is transparent.

---

## Presets in Resolume's preset menu

From v0.2.1, Resolume's own preset menu, the dropdown at the top of the effect's panel, has six
presets for SW Flipdot. Flipdot has no Preset control of its own, so all six are Arena-only:

- **Factory Default**: the plugin's defaults. Pick it to get back to the out-of-the-box sign.
- **Slow Swing**: steps 1 and 2 of Start here, without the switch to Manual. Scan Rate 30 lines a
  second, Flip Time about half a second, Rebound at 1 (the full rebound), Light Angle 60°. Every
  change is a slow wipe of slow swings that narrow to a bright edge, land and bounce.
- **Fine Diffused**: step 5's Floyd–Steinberg, swept at 600 lines a second. It doesn't change the
  sign's size, so set Columns 128 and Rows 72 yourself for step 5's finer sign.
- **Worn Sign**: step 6. Stuck and Late at 1, so a fifth of the discs are dead and half the coils
  weak, and Rebound 0.75 (a restitution of 0.45).
- **Shiver Refresh**: steps 3 and 4. Row by Row, Only Changes off, 80 ms swings and the full
  rebound: the picture comes down the sign, and the discs already right shiver in their stops on
  every pass.
- **Station White**: white discs in Offset rows at 0.95 of the pitch, a hard Threshold dither and
  600 lines a second.

`presets/arena.json`, in the source, has the exact names and values; the Sign, Driver, Discs and
Look sections above say what each value does. Every preset keeps Threshold at 0.25, because
Resolume's bundled clips are dark.

There's nothing to install. The first time Arena or Avenue loads Flipdot, it writes them into
`Documents/Resolume Arena/Presets/Video Effects/SW Flipdot/` (Avenue's own folders in Avenue)
before Resolume reads that folder, so they're there on the first launch. Loaded anywhere but
Resolume, it writes nothing. They leave **Columns** and **Rows** alone (the sign's size, so a sign
sized for a wall keeps its size), and **Update** and **Interval** (how your show drives the sign:
a preset that set Manual would freeze it until Update Now), the **Audio** routing, **Mix** and
Arena's own Opacity. **Update Now** and **Refresh All** are buttons, which Arena doesn't list in a
preset. In Interval, Onset and Manual a preset's Dither and Threshold show on the next update,
because the sign holds its picture until then. Flipdot only replaces a preset it wrote and you
haven't changed: edit one and yours stays, delete one and it stays gone. Delete the whole
`SW Flipdot` folder to get them all back, or set the environment variable
`STOATWORKS_ARENA_PRESETS=off` to stop it writing anything.

---

## How it works

1. **Copy** (GPU). The clip into a mipmapped buffer.
2. **Means** (GPU), when a pass needs a picture (every frame in Continuous, on an update
   otherwise): one value per disc, the mean luma of its cell as the clip arrives (already
   multiplied by alpha), from sixteen taps at a mip level fine enough for the pitch.
3. **Read-back** of that grid to the CPU (192 × 108 values at most).
4. **Dither** the grid to one bit per disc (CPU).
5. **Advance the sign** by the frame's time (CPU, double precision): the lines the driver reaches
   in this frame, at their exact times; each disc evolved to its visit, pulsed if it must change,
   and evolved to the end of the frame. A disc's angle comes from the stated swing: from rest to
   the far stop under a constant pull, then rebounds off it.
6. **Upload** the cosine and sine of every disc's angle, and **draw** each disc (GPU) as a plate
   in a recess, narrowed by its angle and shaded by the light.

The sign is on the CPU because the look is all timing: line L of a pass is reached L ÷ Scan Rate
after the pass began, inside whatever frame that falls in, and Resolume's clock can't be carried
in a GPU float. The dither is on the CPU because Floyd–Steinberg is serial.

A repeat draw of the same moment (see Update, above) skips steps 2 to 5 and the upload, and draws
the sign as it stands. From v0.2.1 the plugin also sets its own drawing state for its passes and
gives Resolume's back exactly as it found it, so Resolume's own blending and pixel settings can't
change the picture, and nothing of the plugin's is left behind for Resolume's next layer.

---

## Performance

Measured by the offline harness on an M4 Max, 60 frames after a 20-frame warm-up, `glFinish` both
sides, the largest sign the controls allow (192 × 108), Continuous with a new picture every frame
(a read-back and a dither every frame), the universal build, on a machine running other work;
the range of four `verify.sh` runs on 2026-09-25 (load average 3 to 6):

| | 1280 × 720 | 1920 × 1080 | 3840 × 2160 |
| --- | --- | --- | --- |
| 192 × 108, Continuous | 1.1–1.3 ms | 1.9–2.3 ms | 3.0–3.8 ms |

In Interval, Onset and Manual the read-back happens only on an update. It runs **on the render
thread**, after a read-back that waits for the GPU to finish everything queued before it, the
host's own layers included. **That stall inside a real Resolume composition hasn't been
measured**; on a busy composition it may cost more than these figures. I haven't timed anything on
Windows.

From v0.2.1, at 1920 × 1080 on the same sign with the picture drifting 3 pixels a frame, drawing
each moment three times, as Resolume does for its previews and outputs, costs 2.03–2.16 ms a
moment (4.02 ms in v0.2.0), because the extra draws read nothing back and step nothing. Moving
Stuck or Late every frame costs 1.92–1.96 ms (3.69 ms in v0.2.0).

---

## If it looks wrong

**The sign is nearly empty, a few dots.** The clip is dark; Resolume's bundled clips mostly are.
Lower Threshold, or lift the clip with a brightness effect ahead of this one.

**The sign doesn't follow the clip.** Update is Manual, Interval or Onset: the sign holds its
picture until an update. Press Update Now, or choose Continuous.

**Onset never fires.** No audio is routed to the effect: choose a source under Audio.

**Onset fires more often than the music, or again on the tail of a hit.** From v0.2.1 it
shouldn't. Resolume draws the same moment again for its previews, thumbnails and outputs, and each
extra draw used to step the onset detector and hear silence, so the next real rise always counted
as an onset. If you still see it, it's a bug worth reporting, with the host and version.

**A wipe or the Interval beat jumps a few frames after the effect is added.** From v0.2.1 it
shouldn't: that was the plugin moving from its own clock to Resolume's (see Update).

**The soft edges of a keyed clip read too dark.** Fixed in v0.2.1: alpha was being applied twice.
A transparent area still reads as black discs, by design.

**Continuous lags, or part of the sign shows an old picture.** At a low Scan Rate a sweep takes a
while, and a column the driver hasn't reached again still shows what was there. Raise Scan Rate.

**The whole sign flickers with Floyd–Steinberg.** Error diffusion spreads a small change in the
clip across the whole sign every sweep. Use Bayer, or a latched Update mode.

**Some dots never change.** Those are the stuck discs; lower Stuck to 0, then press **Refresh All**
to land the ones it freed.

**Some dots land late.** Those are the weak coils; lower Late to 0.

**The discs look dim and brown.** Light Angle is high: the faces are lit from the side. Lower it.

**Resolume stalls for a moment when you add the effect.** From v0.2.1 it shouldn't: creating the
effect used to start a shell command, a few milliseconds' work, and now takes about a hundredth of
a millisecond in the harness. Inside Resolume the first one created also writes the bundled
presets, once.

**SW Flipdot isn't in the effects browser.** Check the folder under Installing, and that Resolume
was restarted.

**The effect does nothing at all.** A shader that won't compile looks just like that, and the
actual message is in the log:

```
macOS    ~/Library/Logs/flipdot/flipdot.YYYY-MM-DD.log
Windows  %LOCALAPPDATA%\flipdot\logs\flipdot.YYYY-MM-DD.log
```

From v0.2.1 the folder and the file are made with the first line logged, and on macOS a log path
with a quote in it (an apostrophe in your home folder's name, say) no longer stops the log being
written.

---

## Known limits

- **In Resolume, only driven through Arena's REST API.** On macOS, v0.2.1 loads in Arena 7.29 and
  its six presets are listed, recalled exactly and drawn as stills on a test picture; nobody has
  watched it moving in Arena's window. The plugin reads its input as premultiplied, which is what
  FFGL hands an effect, and takes Resolume's clock over from its own without a jump, but both are
  proven by the harness, not watched in Arena, and what the read-back costs inside a busy
  composition is untested. v0.2.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (2 skipped).
- **No real audio has reached it in a host.** Onset's constants come from synthetic spectra.
- **The sign's constants are chosen, not measured**: the constant-pull swing, the latch pulling
  back at twice the drive, the restitution, the light, the paint and the recess.
- **Refresh All's shiver** treats a pulse into a disc's own stop as an impact at arrival speed. A
  real disc may not move visibly at all.
- **A pulse mid-swing is queued**, not a reversal: the disc lands and then swings back.
- **Axles are vertical** only: the face narrows sideways. Many signs pivot about a horizontal axle.
- **Stuck discs are always at a stop**, never jammed edge-on.
- **The read-back is a stall once a frame** in Continuous; a one-frame-late read would hide it at a
  frame of latency.
- **Only ever run on an Apple M4 Max**, although the macOS build contains an Intel slice. On
  Windows, see the note at the top of this guide.
- **No Preset control** (the six presets are only in Resolume's own menu), **no OpenFX version**,
  and no clatter, I'm afraid: FFGL has no audio output.
- **There's a browser demo** at [flipdot-demo.stoatworks-labs.com](https://flipdot-demo.stoatworks-labs.com).
  It's a port to a web page rather than the plugin: the shaders run in WebGL2 unedited, and the
  sign, the discs and the dither are rewritten in JavaScript (checked against the C++ frame by
  frame). It has no audio, so Onset never fires there. The page lists what it doesn't reproduce.

---

## About

The last group, **About**, carries the plugin's name, version, licence and maker, and buttons that
open this user guide ([stoatworks-labs.com/software/flipdot/guide/](https://stoatworks-labs.com/software/flipdot/guide/)),
the project page, the source on GitHub and the support page in your browser.

## Reporting something

Open an issue at
[github.com/stoatworks-labs/flipdot/issues](https://github.com/stoatworks-labs/flipdot/issues) and
I'll take a look. A screenshot, the Driver and Discs settings, and the composition's resolution
and frame rate are usually enough. If the effect did nothing, attach the log.
