# flipdot

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. Every claim below is *measured* off the
> rendered picture by an offline harness that drives the real plugin class in a headless GL
> context, at 640×360 and at 320×180, on this Mac's GPU and again on Apple's software renderer.
> The wipe lands on the frame the scan rate says it should, even on Resolume's 499,000,000 ms
> clock, Only Changes moves only the discs whose target differs, a sign with no update holds bit
> for bit, the stuck discs are the fraction you asked for, and the colour face's width follows
> the stated swing within its **1.1 px** tolerance (0.99 px at worst). Drawing each instant three
> times, as Resolume does, gives the same picture as drawing it once. Fifteen
> negative controls, each of which must fail, all do, every one of the 20 controls is proven to
> change the picture at both rasters, and the bundle registers, instantiates and lights pixels
> under the fleet's oxbow host. In Resolume on macOS it's only been driven through Arena's REST
> API: v0.2.1 loads in Arena 7.29, and its six presets are listed, recalled exactly and drawn
> there as stills on a test picture, never watched moving. On Windows a v0.1.0 build passed the
> fleet's Arena gate, 9 of 9, in Resolume Arena 7.27.1 on software rendering.
> v0.2.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (2 skipped). The numbers are under Status, below.

Your clip on an electromagnetic flip-dot sign, as an FFGL **effect** for Resolume Arena and
Avenue. The discs swing over, bounce off their stops, and on an old sign a few of them have given
up entirely.

![A sign of 64 by 36 yellow discs half way through a change: on the left the discs have turned to a new pattern, a column of discs is caught edge-on as a thin line, and on the right the sign still holds a sphere it kept from the previous clip](docs/hero.png)

<sub>A frame of the project video: Update Now pressed on a Manual sign that kept
the sphere through a clip cut, with the new picture wiping across at 30 columns a
second. Rendered by the plugin's offline harness (`fdtest --pipe`) from one of
Resolume's bundled demo clips rather than captured from Resolume.</sub>

[![Flipdot — the clip on an electromagnetic flip-dot sign, for Resolume](docs/video-thumb.png)](https://www.youtube.com/watch?v=dSpM8189HsQ)

*[Watch it](https://www.youtube.com/watch?v=dSpM8189HsQ) (73 seconds at 60 fps):
the sphere at the defaults, a Manual sign keeping its picture through a clip cut and Update Now
wiping the new one across, a 32 by 18 sign two times up with half-second swings rebounding off
their stops and then shivering under Refresh All, a row-by-row pass, Onset under a synthetic
spectrum, the three dithers on a 128 by 72 sign, an old sign with a fifth of its discs stuck,
and green and white discs. Rendered through `fdtest --pipe` from Resolume's bundled demo clips
rather than captured from Resolume.*

<!-- downloads:start -->

## Download

**[v0.2.0](https://github.com/stoatworks-labs/flipdot/releases/tag/v0.2.0)** — prebuilt for macOS and Windows. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`flipdot-0.2.0-macos-universal.dmg`](https://github.com/stoatworks-labs/flipdot/releases/download/v0.2.0/flipdot-0.2.0-macos-universal.dmg) | 236 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`flipdot-macos-universal.zip`](https://github.com/stoatworks-labs/flipdot/releases/latest/download/flipdot-macos-universal.zip) | 196 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`flipdot-0.2.0-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/flipdot/releases/download/v0.2.0/flipdot-0.2.0-windows-x86_64-setup.exe) | 229 KB |
| x64 · .zip archive | [`flipdot-windows-x86_64.zip`](https://github.com/stoatworks-labs/flipdot/releases/latest/download/flipdot-windows-x86_64.zip) | 121 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/flipdot/releases](https://github.com/stoatworks-labs/flipdot/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## The one idea

A flip-dot sign is a grid of small discs, black on one side and fluorescent
on the other, each with a magnet in it between the poles of a coil. A pulse
of current one way swings a disc to its colour face, the other way to black,
and **the disc stays where it is with no power**. The driver board scans: it
pulses one column at a time, so a whole-sign change sweeps across the sign at
the scan rate, and it only pulses the discs that need to change. None of it is
animated by hand. The look falls out of the hardware.

### What falls out

- **The wipe.** A new picture arrives line by line at the scan rate, and
  every disc of a line starts its swing the instant the driver reaches it,
  timed to the double, not to the frame.
- **The swing takes time.** A disc is driven from rest to the far stop,
  arriving at its fastest, and rebounds off it a few times. On camera, the
  moment it's edge-on is a thin line, and lit from the side it catches the
  light as it turns.
- **Bistable.** With nothing driving it the sign holds its picture, bit for
  bit, even across a clip trigger: the clip can change under a Manual sign and
  nothing moves until you press Update Now.
- **One bit a dot.** A dot is yellow or black, so the picture is thresholded or
  dithered at the dot pitch: a hard threshold, Bayer, or Floyd–Steinberg.
- **Old signs.** A seeded set of stuck discs that never move, exactly the
  fraction you ask for, and weak coils that swing late.
- **Reflective, not emissive.** Each disc is a painted plate in a recess in a
  black sign face, shaded by a light from the front or grazing from the side,
  with the recess shadowing its far side.

## Controls

- **Sign:** Columns (4–192), Rows (2–108), Layout (Square / Offset: odd rows
  half a pitch across), Disc Size (0.4–1.0 of the pitch), Colour (Yellow /
  Green / White on black). The pitch is square and the sign is centred; a
  surround the sign doesn't cover is transparent.
- **Driver:** Scan (Column by Column / Row by Row), Scan Rate (4 to 4,000
  lines a second), Update (Continuous: the driver sweeps for ever against the
  live clip / Interval / Onset / Manual: each starts one pass over a latched
  picture), Interval, Only Changes (off: Refresh All, every disc pulsed),
  Update Now, Refresh All (one pass that pulses every disc, and lands any freed
  by lowering Stuck), Audio (the host's spectrum, for Onset).
- **Discs:** Flip Time (5 ms to 1 s to reach the far stop), Rebound (the
  stop's restitution, 0–0.6), Stuck (0–20 % of the discs), Late (0–50 % on a
  weak coil, 1.5 to 3 times slower).
- **Look:** Dither (Threshold / Bayer 4x4 / Floyd-Steinberg), Threshold (the
  luma that lights half the discs; black stays black), Light Angle (from the
  viewer to 80° from the left; called Light in 0.1.0), Mix.

The defaults: a 64×36 sign of yellow discs filling a 16:9 frame, swept column by
column at 240 a second and chasing the clip, only what changes pulsed, 40 ms a
swing with a small rebound, a few dead dots and slow coils, Bayer at a
threshold of 0.25 (the bundled demo clips are dark: their mean luma runs from
0 to 56 of 255), lit 24° from the left.

## Presets in Resolume's preset menu

From v0.2.1, Resolume's own preset menu (the dropdown at the top of the effect's
panel) has six presets for SW Flipdot. Flipdot has no Preset control, so all six
are Arena-only:

- **Factory Default**: the plugin's defaults, a way back to the out-of-the-box
  sign.
- **Slow Swing**: the user guide's first two steps, without the switch to Manual.
  30 lines a second, about half a second a swing with the full rebound, lit from
  60°.
- **Fine Diffused**: Floyd–Steinberg at 600 lines a second. It leaves the sign's
  size alone, so for the guide's finer 128 × 72 sign set Columns and Rows yourself.
- **Worn Sign**: an old sign. A fifth of the discs stuck, half on weak coils, and
  a livelier rebound (0.45).
- **Shiver Refresh**: row by row with Only Changes off, so every disc is pulsed
  on every pass; 80 ms swings with the full rebound, so the ones already right
  shiver in their stops.
- **Station White**: white discs in offset rows, 0.95 of the pitch, a hard
  Threshold dither, 600 lines a second.

`presets/arena.json` has the exact names and values; the
[user guide](docs/USER-GUIDE.md) says what each control does. Threshold stays at
0.25 in all six, because Resolume's bundled clips are dark.

There's nothing to install: the first time Arena or Avenue loads Flipdot, it
writes them into `Documents/Resolume Arena/Presets/Video Effects/SW Flipdot/`
(Avenue's own folders in Avenue) before Resolume reads that folder. Loaded
anywhere but Resolume, it writes nothing. No preset touches Columns or Rows (the
sign's size, so a sign sized for a wall keeps its size), Update or Interval (how
your show drives the sign: a preset that set Manual would freeze it until Update
Now), the Audio routing, Mix or Arena's Opacity. Update Now and Refresh All are
buttons, which Arena doesn't list. In Interval, Onset and Manual a preset's
Dither and Threshold show on the next update, because the sign holds its picture
until then. Flipdot only replaces a preset it wrote and you haven't changed:
edit one and yours stays, delete one and it stays gone. Delete the `SW Flipdot`
folder to get them all back, or set `STOATWORKS_ARENA_PRESETS=off` to stop it
writing anything.

## Status

**v0.2.1, and still early days.** v0.2.0 came out on 20 October 2026. v0.2.1
adds the presets above, and:

- **Onset no longer fires extra updates under Resolume.** Resolume draws each
  instant more than once, for its previews, thumbnails and second outputs. Each
  extra draw used to step the sign and see silence, so the next real rise always
  counted as an onset. A repeat draw now draws the sign as it stands and steps
  nothing, and drawing the same frame three times costs about half what it did
  (1920×1080: 4.02 ms → 2.03–2.16 ms).
- **A wipe or an Interval beat in progress a few frames after the effect loads
  is no longer thrown off** when the plugin works out how Resolume counts time.
  On the frame it decided Resolume's clock was in milliseconds, its reading used
  to jump about 499,000 s, which the sign took as a quarter-second lurch: a wipe
  in flight jumped ahead, Interval lost its beat and a small rise fired Onset.
- **Partly transparent clips and soft edges no longer read too dark.** Resolume
  hands an effect premultiplied colour, and the plugin applied alpha a second
  time. Opaque clips give the same bytes as v0.2.0.
- **It gives Resolume's graphics state back exactly as it found it**, and
  Resolume's own blending and pixel settings no longer change its picture.
- **Adding it is quicker.** Creating the effect ran a shell command (4.7 ms in
  the harness); it now takes about 0.01 ms, and the log folder is only made once
  there's something to log. On macOS a log path with a quote in it now works.
  Inside Resolume, the first instance also writes the bundled presets.
- **Moving Stuck or Late is cheaper**: 3.69 ms → 1.92–1.96 ms a frame at
  1920×1080 on the largest sign, with Stuck moving every frame.

**macOS, v0.2.1 in Resolume Arena 7.29**: Resolume has only driven it through
its REST API. It loads, and every one of the six presets is listed under SW
Flipdot and recalls exactly the values `presets/arena.json` asks for, read back
through the API. Each was drawn there as a still on a test picture; none was
watched moving, so the wipe, the swing and the fixes above are proven by the
harness, not in Resolume.

There's a user guide at
[stoatworks-labs.com/software/flipdot/guide/](https://stoatworks-labs.com/software/flipdot/guide/).

What I've verified, by measurement on this Mac (Apple Silicon, macOS 26.4), with
`tools/verify.sh` green:

- **The wipe.** A 16×9 sign, black to white, 25 lines a second (2.4 frames a
  line) and a 6.5-frame swing with no rebound, lit 80° off-axis so the last
  frame before landing is 17 levels off the landed one: every one of the 144
  discs of line L completed on frame ⌈2.4 L + 6.5⌉ after the press, **0 of 144
  wrong** column by column, row by row, and with the host clock in
  milliseconds from 499,000,000, at both rasters and on both renderers.
  Pulsing the whole sign at once, 135 and 128 of 144 are wrong; taking the
  frame delta between two floats of the host clock, 90 of 144.
- **The changes.** 144 discs, a seeded picture to another: Only Changes moved
  73, the 73 whose target differed; Refresh All moved all 144 and the 71
  unchanged came back bit-identical; every disc on its target. Pulsing every
  disc under Only Changes moves 144 and fails.
- **Bistable.** The default sign settled on the test card: 90 frames
  bit-identical under Manual, 60 more with the clip inverted and no update,
  and 90 under Continuous with the driver sweeping a frozen clip.
- **Stuck.** On 576 discs, Stuck 0.1 and 0.2 left 58 and 115 discs that never
  moved through three whole-sign changes, which is round(0.1 × 576) and
  round(0.2 × 576). They were the seeded set, and 0.2's set held all of
  0.1's.
- **The swing.** One-second swings on 72 px and 36 px discs, black to colour
  and back, with Rebound 0.5: the colour face within **0.99 px** of
  2r|cos θ(t)| on all 150 frames of each, θ from the harness's own
  velocity-Verlet integration of the torques (the check's tolerance is
  1.1 px). Constant angular speed is off by
  up to 102 px; a swing 15 % slow by up to 73 px.
- **The state survives.** A 640×360 ↔ 320×180 resize mid-pass: 0 of 144 discs
  changed side and the pass finished on its target; 16 → 32 columns: 0 of 288
  new discs off their parent's side.
- **Frame one.** In Onset mode, all 64 bins at 0.5 from the first frame: no
  onset and no disc moved in 61 frames; a step to 1.0 fired on its frame and
  the whole sign turned; a retrigger into loud audio fired nothing and the
  sign held its picture. Nothing assumes the bins are linear in frequency.
- **Repeat draws** (from v0.2.1). Five films at each raster, drawn once and drawn
  three times an instant (Continuous with the card drifting, Interval at 0.25 s,
  Manual with two presses and a Refresh All, Onset on a swell every 40 frames, a
  regrid): **0 frames differ**, and Onset fired 4 times either way. v0.2.0's
  Onset film differed on 58 of its 160 frames at 640×360 and fired 5 times drawn
  three times. `verify.sh` also films 360 frames through every Update mode once
  and three times an instant: the same bytes.
- **Resolume's clock** (from v0.2.1). SetTime in milliseconds from 499,000,000,
  the unit measured rather than told: decided on frame 4, and from then on every
  step is one frame to within 4.2e-11 s (v0.2.0: a step of 4.99e5 s). A wipe
  pressed across the switch lands within a frame of ⌈2.4 L + 6.5⌉ on all 144
  discs, 117 of them exactly (v0.2.0: all 144 more than two frames off, by up to
  15); Interval at 2 s holds its beat (v0.2.0: off it on 70 frames); a small rise
  after the switch fires nothing.
- **The host's GL state** (from v0.2.1). A host state that is none of the
  defaults (its own program, vertex array, buffer and textures on eight units,
  blending, depth test, culling and scissor on, a pack alignment of 8) comes back
  unchanged from InitGL and 30 frames with a regrid and a dither change: **0**
  items changed over 31 calls (v0.2.0: 162), and the picture byte for byte the
  one drawn under default state.
- **A keyed clip** (from v0.2.1). A 16×9 sign under a hard threshold at 0.5,
  each column white at alpha (c + 0.5)/16, premultiplied: the discs turn exactly
  where alpha ≥ 0.5, **0 of 144** wrong (v0.2.0: 27, read as alpha²). The output
  stays premultiplied at Mix 1 and 0.5, and the surround a square sign leaves
  stays exactly transparent.
- **The constructor** (from v0.2.1): 0.010–0.016 ms against v0.2.0's 4.7 ms. It
  makes no log folder; the first log line makes it, through a path with quotes
  in it.
- **The Arena presets.** `verify.sh`'s "Arena presets" step: the XML compiled
  into the plugin is what `presets/arena.json` says.
- **No dead controls.** All 20 change the picture at 640×360 and 320×180.
- **The pipe.** Three 64×36 frames are 27,648 bytes; a reader that hangs up
  gets exit status 1, not SIGPIPE's 141.
- **The mutation test.** One character of the shipped GLSL (the disc radius
  `0.5 *` → `0.6 *`) fails `--rotation` at both rasters by up to 27 px;
  `tools/mutate.sh`: 5 of 5 mutants behave as expected.
- **Cost**, `fdtest --bench` (60 frames after a 20-frame warm-up, glFinish
  both sides, the largest sign the controls allow, 192×108, Continuous with a
  new picture every frame, the universal build, on a machine running other
  builds): **1.12–1.27 ms at 1280×720, 1.87–2.28 ms at 1920×1080,
  3.04–3.77 ms at 3840×2160**, the range of the four `verify.sh` runs of
  2026-09-25 (load average 3 to 6). A read-back of the grid of means stalls
  the GPU once a frame. From v0.2.1 the bench adds four lines at 1920×1080
  with the card drifting 3 px a frame: three draws an instant take
  2.03–2.16 ms (v0.2.0: 4.02 ms), and Stuck moving every frame 1.92–1.96 ms
  (v0.2.0: 3.69 ms).
- The bundle is universal (`lipo`: x86_64 arm64), exports `plugMain`, ad-hoc
  signs, and probes under oxbow as **SW Flipdot / FD01 / effect**.
- **Looked at, not measured:** ten of Resolume's bundled demo clips through
  the defaults (`tools/clips.sh`): the bright ones read as their picture in
  dots, the dark ones as a sparse sign, the ones with alpha as an opaque sign
  with black where the clip is transparent.

What isn't verified:

- **In Resolume on macOS, only driven through Arena's REST API** (above): it
  loads, and its presets list, recall and draw as stills. Everything else is
  the offline harness driving the real plugin class in a headless GL context.
  The v0.2.1 fixes are proven against the harness's stand-ins for what
  Resolume does (repeat draws, a millisecond clock, a dirtied GL state,
  premultiplied input), not watched in Resolume.
- **No real audio has reached it in a host.** The onset detector is
  splitflap's, with its constants from synthetic spectra.
- **Windows, in Resolume, on software rendering only.** A v0.1.0 build
  loads, registers and renders in Resolume Arena 7.27.1 on win-lab
  (Mesa llvmpipe, no GPU): the fleet's Arena gate, 9 of 9, every parameter
  as declared, 12 controls (with Arena's Opacity) shown moving the picture.
  The seven that act only while discs move (Scan, Scan Rate, Update,
  Interval, Flip Time, Rebound, Late) can't act on the gate's still carrier,
  where the sign settles once, and Audio wasn't tested (no sound device).
  v0.2.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (2 skipped).
- **What the read-back costs inside Resolume** is unmeasured: the means are
  read back to the CPU with a synchronous `glReadPixels`, a stall once a
  frame in Continuous.
- No OpenFX port, and no Preset control: the six presets are only in
  Resolume's own menu.

## Browser demo

**<https://flipdot-demo.stoatworks-labs.com/>**: try it without Resolume. It
isn't the plugin. The four shaders are the plugin's own GLSL in WebGL2,
copied unedited from `source/Shaders.cpp` (held to it by
`demo/tools/check_shaders.py`), and the CPU half (the sign, the driver, the
disc's profile, the dither, the control laws and the frame sequence) is a
**port** to JavaScript in `demo/sign.js`. `demo/tools/check_port.sh` builds
the plugin's own C++ and compares the port with it frame by frame, and on its
cases they agree exactly. No audio reaches a browser, so Onset mode never
fires there, and nothing on the page is a performance claim. Every other gap is
listed at the foot of the page. `tools/verify.sh` runs both checks, and a push to
`main` redeploys the page (`.github/workflows/deploy.yml`).

## Installing

Build it (below) and run `cmake --install build`, which puts `Flipdot.bundle` into
`~/Documents/Resolume Arena/Extra Effects`; for Avenue pass
`--prefix "$HOME/Documents/Resolume Avenue/Extra Effects"`. On macOS, Resolume
has only driven v0.2.1 through Arena's REST API (see Status).

## Building

C++17 + GLSL 4.10, CMake, FFGL 2.1 (SDK vendored as a submodule pinned to
`b1afaf9`). macOS builds are universal (arm64 + x86_64); Windows needs GLEW
via vcpkg.

    git clone --recursive https://github.com/stoatworks-labs/flipdot
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build

## Building and testing

The offline harness renders the real plugin class without a window and reads the
picture back:

    ./build/fdtest --out frame.png                   # the test card, 120 frames in
    ./build/fdtest --out f.png --drift 2             # with the card on the move
    ./build/fdtest --wipe                            # line by line, to the frame
    ./build/fdtest --changes                         # only what differs, or everything
    ./build/fdtest --bistable                        # no update, no change
    ./build/fdtest --stuck                           # exactly the stated fraction
    ./build/fdtest --rotation                        # the swing against the torques
    ./build/fdtest --resize                          # the sign across a resize and a regrid
    ./build/fdtest --prime                           # frame one fires nothing
    ./build/fdtest --repeats                         # three draws an instant draw what one does
    ./build/fdtest --hostclock                       # Resolume's ms clock, measured: no jump
    ./build/fdtest --glstate                         # the host's GL state comes back as it was
    ./build/fdtest --alpha                           # a keyed clip, premultiplied in and out
    ./build/fdtest --construct                       # the constructor: microseconds, no disk
    ./build/fdtest --negative                        # every broken model must fail
    FDTEST_RENDERER=software ./build/fdtest --wipe   # on the software renderer
    ./build/fdtest --bench                           # 720p, 1080p, 4K on a 192 x 108 sign
    python3 tools/sweep.py                           # no control is silently dead
    tools/mutate.sh                                  # one character of the shipped GLSL
    tools/verify.sh                                  # all of it (bash)

Frames for video, in the fleet's format:

    ffmpeg -i in.mov -f rawvideo -pix_fmt rgba - \
      | ./build/fdtest --pipe --size 1920x1080 --fps 60 --script cues.txt \
      | ffmpeg -f rawvideo -pix_fmt rgba -s 1920x1080 -r 60 -i - out.mov

`--repeat 3` with `--out` or `--pipe` draws every frame three times at the same
host time, as Resolume does. With nothing on stdin, `--pipe` films the test card,
moving if you give it `--drift`.

`tools/clips.sh` runs Resolume's bundled demo clips through the defaults and
writes a still of each.

The presets in Resolume's menu are written by hand in `presets/arena.json`.
`arena_presets.py build .`, from the fleet's preset kit
(stoatworks-backend/resolume-presets), turns that into the XML under
`presets/arena/`, which is committed and compiled into the plugin, and
`tools/verify.sh` checks it is current.

## Diagnostics

`source/Diag.{h,cpp}` is a log file only, with no crash handler (this runs inside
Resolume). It records the GL driver, which shader failed if one did, the host
clock's unit, whether audio ever reached the layer, and what the preset installer
did. From v0.2.1 the folder and the file are made with the first line logged,
not up front.

    ~/Library/Logs/flipdot/flipdot.YYYY-MM-DD.log

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->

## Licence

MIT.

The mechanism is the flip-dot sign's own, a bistable disc and a scanning
driver, and the swing is a plate under a constant torque bouncing off a
stop. No manufacturer's firmware, artwork or sound was used, and there's no
clatter, I'm afraid, because FFGL has no audio output.
