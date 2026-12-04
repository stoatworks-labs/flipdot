# flipdot — orientation for another LLM (or a newcomer)

**What it is:** an FFGL 2.1 **effect** for Resolume Arena/Avenue that shows
the clip on an electromagnetic flip-dot sign: a grid of bistable discs, black
on one side and fluorescent on the other, swung by coil pulses from a driver
board that scans a column (or a row) at a time and pulses only what changes.
C++17 + GLSL 4.10, CMake, universal macOS `.bundle` and a Windows `.dll`
(built by release.yml). MIT. Home
`github.com/stoatworks-labs/flipdot`; built 2026-09-25 as a local v0.1.0 in
`~/dev/flipdot`, tranche five, Allan's own pick. Released at v0.2.0 on
2026-10-20. **v0.2.1** adds six Arena-native presets (below) and the fixes
under "Resolume's habits, found for v0.2.1" in the traps. **On macOS Resolume
has only driven it through its REST API** (Arena 7.29: loads, presets listed,
recalled and drawn as stills); v0.1.0 passed the Windows Arena gate (below);
v0.2.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (2 skipped).

`CLAUDE.md` is the command reference. This file is the *why*: the idea, every
number in the harness and where its tolerance comes from, whether each would
hold on another rasteriser, the negative controls, the mutation test, the traps
this build actually hit, the decisions taken without asking, what is verified
and what is assumed.

Built from `specs/SPEC-flipdot.md` with splitflap as the primary template (the
skeleton, the onset detector, the harness and its tools), tinsel for
PassBuffer, the sweep and CI, teletext for the row-scanned update's
discipline (a field index in double), and stencil's copy of repousse's
software-renderer switch.

---

## The one idea

**A disc stays where it is with no power, and the driver reaches it one line
at a time.** Everything about the look falls out of that hardware:

- **The wipe.** A whole-sign change sweeps across at Scan Rate lines a second;
  line L's discs start their swing L / Scan Rate after the pass began.
- **The swing takes time.** Driven from rest by a constant torque, a disc
  arrives at the far stop at its fastest, then rebounds off it; its edge-on
  moment is a thin line, and lit from the side it catches the light.
- **Only what changes moves** — or, with Refresh All, every disc is pulsed and
  those already on their side are driven into their stop and rebound.
- **Bistable.** No update, no change, bit for bit; across a clip trigger too.
- **1-bit**, thresholded or dithered at the pitch.
- **Old signs**: stuck discs, weak coils.

Nothing is animated. The sign is a state machine per disc on the CPU; the
picture is drawn from one angle per disc.

---

## Shape of the code

    source/Controls.*      parameter ids, 0..1 to engineering units, OptionIndex.
    source/Disc.*          the stated angular profile, closed form: the swing
                           and the rebound train.
    source/Sign.*          the sign: every disc's state, the stuck and late
                           sets, the driver's pass. All CPU, all double.
    source/Dither.*        the tone curve, Threshold / Bayer / Floyd-Steinberg.
    source/Onset.*         splitflap's spectral flux over the 64 bins, primed.
    source/Shaders.cpp     copy (mip chain); means (one fragment per disc, its
                           cell's mean luma, premultiplied as it arrives);
                           board (each disc from its cos and sin, the recess,
                           the rim, the light).
    source/Flipdot.*       the plugin: parameters, the clock, the repeat guard,
                           the update decision, the passes, the read-back, test
                           hooks.
    source/GLState.h       HostGLState (v0.2.1, from splitflap): the host's GL
                           state saved and put back on every return from InitGL
                           and ProcessOpenGL; blend, depth, cull, scissor off,
                           no pixel buffer bound, pack/unpack alignment 4 while
                           the passes run.
    source/PassBuffer.*    tinsel's FFGLFBO with the leak fixed.
    source/{Clock,Diag}    carried from graticule via splitflap. Clock: from
                           v0.2.1 the switch onto the host's time carries on by
                           that frame's host step (mOffset). Diag: init() only
                           marks the log wanted; mkdir(2) and the file wait for
                           the first line.
    source/ArenaPresets.*  the fleet kit's preset installer, vendored (v0.2.1).
    cmake/ArenaPresets.cmake  compiles presets/arena/**.xml in (vendored).
    presets/arena.json     the six Arena presets, by hand; presets/arena/ is the
                           kit's XML, committed; presets/arena-schema.json is
                           the control list harvested from Arena.
    tools/fdtest/main.cpp  the harness: eleven checks, --construct, negatives,
                           --out and --pipe (--repeat N), --bench, --list,
                           --names, --all.
    tools/sweep.py         no control is silently dead, at two rasters.
    tools/verify.sh        all of it, on both renderers. Bash: the pipe step
                           reads PIPESTATUS.
    tools/mutate.sh        one character of the shipped GLSL or the model.
    tools/clips.sh         Resolume's demo clips through the defaults, for a look.

### A frame

0. **`HostGLState`** first (v0.2.1), then the **repeat guard**: a draw whose
   host time moved by less than `kRepeatSeconds` (0.0005 s, in host units
   until the clock's unit is decided) and not backwards, up to `kMaxRepeats`
   (8) in a row, is a repeat. A repeat ticks no clock, runs no onset frame
   and no `decideUpdate`, reads no means back, doesn't `Advance` and uploads
   nothing: it copies the clip and draws the board from the angles it
   uploaded last. A regrid under a repeat still applies (the means are read
   for the new grid and `Advance( 0 )` runs with no update, so the board has
   the grid it is drawn with).
1. **copy** the clip into a mipmapped RGBA8 buffer (MaxUV resolved once).
2. **means**, when a pass needs a target (every frame in Continuous, on an
   update otherwise): one R32F fragment per disc, sixteen taps at a whole mip
   level whose texel is at most an eighth of the pitch; the luma of the
   premultiplied colour as it arrives (from v0.2.1; v0.2.0 took luma × alpha
   and so applied alpha twice). `glReadPixels` to the CPU (192 × 108 × 4
   bytes at most, Columns × 4 a row, so `HostGLState` sets the pack
   alignment to 4).
3. **dither** the grid of means to one bit per disc (`Dither.cpp`).
4. **advance the sign** by the frame's delta (`Sign::Advance`): the driver's
   visits this frame, each disc evolved to each visit, pulsed, evolved to now.
5. **upload** cos φ and sin φ of every disc, RG32F, computed in double.
6. **board** to the host's framebuffer.

### The disc (Sign.h)

    side       0 black face out, 1 colour: the stop it is at or heading for
    commanded  what the driver last wrote -- what Only Changes compares with
    queued     a side to swing to the instant it lands, or -1
    motion     rest, swing, kick (a pulse toward its own stop)
    age        seconds since the motion began, double

φ (radians from the black stop) is `side ? θ : π − θ` mid-swing, with
θ = `disc::SwingAngle( age / (Flip Time × weak) )`.

---

## The stated angular profile (Disc.h)

In flip units u = t / Flip Time, θ from the stop the disc left:

- **driven**: θ″ = 2π from rest, so θ = π u², reaching the far stop at u = 1
  exactly, at θ′ = 2π. Flip Time is the time to *first* reach the far stop.
- **rebound**: restitution e (Rebound) at the stop; the latch pulls back at
  4π, so rebound k leaves at 2π e^k, lasts e^k and rises π e^(2k)/2. The
  train is cut once a rebound would rise less than half a degree; from then
  the disc is at the stop exactly (a settled sign is bit-identical).
- **kick** (Refresh All, a pulse toward the face it already shows): the
  rebound train alone, from s = 0. Invisible at e = 0.

---

## Every number in the harness

All eleven checks read the rendered picture (or, for `--glstate`, the GL state
as well) — never the sign's state — through the real plugin class, at
**640×360 and 320×180**. The seven from v0.1.0 run on a synthetic 60 fps
clock with the plugin's clock forced to seconds (one variant forced to
milliseconds from 499,000,000); `--hostclock` alone leaves the unit to be
measured, as Resolume does. A disc's side is its centre pixel's red (the
colour face is ≥ 76 under any light, the black face ≤ 20; the cut is 50). A
disc "moved" when its cell's pixels changed (FNV-1a over the cell). The
measurement sign: Square, discs 0.9 of the pitch, yellow, Manual, Only
Changes, no rebound, nothing stuck or late, hard threshold, lit from the
viewer, 4,000 lines a second, 50 ms a swing — unless a check says otherwise.
Every one of them also runs on Apple's software renderer in `verify.sh`,
except `--repeats` and `--hostclock`, which run on the GPU only: on the
software renderer the first draw takes 0.465 s and outruns `--hostclock`'s
paced real-time frames, and `--repeats` is CPU logic and slow there.

| Check | The number | Where the tolerance comes from |
| --- | --- | --- |
| `--wipe` | **0 of 144** wrong, 6 runs (column, row, 499 M ms clock × 2 rasters) | A 16×9 sign, black to white, 25 lines/s (2.4 frames a line), a 6.5-frame swing, Rebound 0, lit 80° off-axis. Line L lands 2.4 L + 6.5 frames after the press; its fraction is one of .5 .9 .3 .7 .1, never within **a tenth of a frame** of a whole one, so the landing frame is ⌈2.4 L + 6.5⌉ with nothing to round. The float Scan Rate and Flip Time (a few parts in 10⁷) move it by < 10⁻⁵ frame. "Completed" is the first frame from which the cell is bit-identical to the run's last. The frame before landing is at worst u = 1 − 0.1/6.5, 0.096 rad short of the stop; lit from 80° the face's shade then differs by sin 80° × 0.7 × 0.096 = 0.066, **17 levels**, so it cannot pass for landed. Tolerance: **0 frames**. |
| `--changes` | Only Changes **73 moved = 73 differed**; Refresh All **144 of 144** moved, **71 of 71** unchanged back bit-identical, and the same with the Refresh All button under Only Changes; **0** off target | 144 discs, two seeded pictures. Rebound 0.6 lit from 80°, so a kick rises 0.57 rad: the colour face brightens ~60 levels, the black face's edge moves 16 % of r (1.4 px at r = 9). Exact counts; no tolerance. |
| `--bistable` | **0** of 90, **0** of 60, **0** of 90 frames differed | The default sign on the test card, both rasters: Manual settled (bound: a 0.27 s sweep + a weak disc's 3 × 40 ms swing + its 0.43-flip rebound = 0.4 s; 60 frames given), the clip then inverted with no update, and Continuous sweeping a frozen clip. Bit-identity: no tolerance. |
| `--stuck` | **58** = round(0.1 × 576), **115** = round(0.2 × 576); **0** off the seeded set; **0** of 58 lost at 0.2 | 32×18, three whole-sign changes. The count is exact by construction (the first round(f × N) of a seeded order), so the check asks for it exactly, and that the set seen off the picture is the plugin's. Then Stuck 0.2 lowered to 0 on a still white card: **46** freed discs stay off it through Update Now, **0** after Refresh All. |
| `--rotation` | worst **0.97 / 0.99 px** (r = 72, 640×360), **0.94 / 0.95 px** (r = 36, 320×180); the same on the software renderer | 4×2 (the controls' minimum), one-second swings black→colour and colour→black, Rebound 0.5, 150 frames each; disc (0,0) is on line 0, visited at the press, so frame k is u = k/60 exactly. θ(u) is the harness's **own velocity-Verlet integration** (step 10⁻⁵, impacts solved inside the step) of the torques, not Disc.cpp's closed form. Width = pixels on the centre row at or above half way between the face's own level and 6.1. The shader's coverage is exact on that row, so the count is the pixel centres within ±w: **1 px** for the pixel-centre rule at two edges; + 2 × **0.022 px** for what lies under the edge (rim 9.2 or recess 3.1, against the 6.1 used); + 2 × **0.014 px** for 8-bit rounding of the edge and the centre pixel. Bound 1.07, tolerance **1.1 px**, the same at both rasters because it is about two edges, not r. |
| `--resize` | **0 of 144** changed side across the resize (39 already swung), **0** off target after; **0 of 288** off their parent after 16 → 32 columns | Sides read off centre pixels; exact. |
| `--prime` | fired **0**, moved on **0** of 61 frames; the real onset fired on frame **0** of its step and **144 of 144** turned; after a retrigger fired **0**, changed **0** | All 64 bins at 0.5 from frame 0 (a fire on frame 0 counts: it is the trap). Then 1.0: flux 64(1 − √0.5) = 18.7 against a floor seeded at 64 × 0.707 / 8 = 5.7, × 2.5 = 14.1. Then 0.8 steady across `DeInitGL`/`InitGL`. Every bin gets the same value: nothing assumes the 64 bins are linear, or anything else about them. |
| `--repeats` (v0.2.1) | **0** frames differ in all five films at both rasters; Onset fired **4** drawn once, **4** drawn three times | Five films, each drawn once and then three times an instant at one SetTime: Continuous on the card drifting 3 px a frame (90), Interval 0.25 s (90), Manual with Update Now on 20 and 50 and Refresh All on 70 (90), Onset on a swell every 40 frames (160: a fast rise, then a flux that keeps falling but stays over 2.5 × the floor past the 100 ms refractory, the frames a repeat used to re-fire on), a regrid to 63 × 35 on frame 30 (60). Byte for byte, and the same onset count. v0.2.0: the Onset film 58 / 56 of 160 frames differ, 4 onsets against 5; the other four already passed, because the sign is the identity at a zero delta. |
| `--hostclock` (v0.2.1) | unit decided on frame **4**; worst step from the switch on **4.19e-11 s** (bound 1 µs); wipe **0 of 144** more than two frames off, worst 1, **117** exact; Interval off its latch on **0** frames; a small rise fired **0** | SetTime in ms from 499,000,000, the unit NOT forced, the first 12 frames paced in real time so it is measured. The frames before the switch run on the real clock, so their jitter (3–8 ms measured) carries into the landing frames: the wipe (`--wipe`'s sign) is held to two frames either way, not to the exact frame; the step it catches is 15. Interval 2 s must hold its first latch through frames 30–99. v0.2.0: a step of 4.99e5 s, 144 of 144 discs off (worst 15 frames), off the latch on 70 frames, the small rise fired once and a disc turned on 57 frames. |
| `--glstate` (v0.2.1) | **0** states left changed over 31 calls; **0** bytes differ | A dirtied host before InitGL and before each of 30 frames (textures on units 0–7, active unit 5, its own program, VAO and array buffer, pack alignment 8, unpack 2, a clear and blend colour, blend on with ONE/ONE and MAX, depth test, culling and scissor on), a regrid to 63 columns on frame 12 (odd Columns: 252-byte rows a pack alignment of 8 pads) and Floyd–Steinberg on 20. Every item compared after each call, and each frame against the same run under default state. Exact. v0.2.0: 162 changes (VAO, array buffer, clear colour, program, active unit, units 0, 1 and 5), 27,388,800 bytes different at 640×360. |
| `--alpha` (v0.2.1) | **0 of 144** discs wrong (72 lit, want 72); **0** colour channels above their alpha and **0** surround pixels lit, at Mix 1 and 0.5 | A 16×9 sign under a hard threshold at 0.5, column c white at alpha (c + 0.5)/16, premultiplied (RGB = A): a disc must turn exactly where alpha ≥ 0.5, columns 8–15. The cells are flat, so each tap reads the same value. Then a 9×9 sign on 16:9 over a keyed card: output premultiplied, surround exactly transparent. v0.2.0 turned where alpha² ≥ 0.5: 27 discs (columns 8–10) wrong. Opaque input is byte-identical to v0.2.0 (400 frames through every mode, the fix's own proof). |
| `--construct` (v0.2.1) | first constructor **0.010–0.016 ms** (bound 1 ms); no log folder; the first log line makes a folder with quotes in its path | Its own process, so the construction timed is the process's first; `FLIPDOT_LOG_DIR` points at a plain folder during the constructor and then at one with quotes. Outside Resolume `installBundled` writes nothing. v0.2.0: 4.735 ms, the folder made, and no folder or log under the quoted path. |
| repeat draws (verify.sh) | 360 frames drawn once and three times an instant: **the same SHA-256** | `fdtest --pipe --size 320x180 --frames 360 --drift 2` with no input, a cue sheet through Onset on a scripted swell every 40 frames, Interval at 0.2 s, a regrid to 48 columns, Manual with Update Now and Refresh All, then the same with `--repeat 3`. |
| sweep | **20 of 20** change the picture at both rasters | Two renders per control, low and high of its real range, in a context per control (`tools/sweep.py`). |
| pipe | **27,648** bytes for three 64×36 frames; exit **1** on hang-up | 64 × 36 × 4 × 3. `head -c 1` closes the pipe under a 4.6 MB write. |

## Would this hold on another rasteriser, at another raster?

- **`--wipe`**: bit-identity of a cell against the run's last frame, with a
  17-level margin on the frame before landing and a tenth-of-a-frame margin
  in time. Neither depends on coverage or filtering; the sign's cells are
  whole pixels at both rasters (pitch 40 and 20). Holds anywhere.
- **`--changes`, `--bistable`, `--stuck`, `--resize`**: bit-identity and
  centre-pixel classes 30+ levels either side of the cut. A different
  rasteriser draws different pixels, but draws the *same* pixels for the same
  angle twice, which is all these ask. Holds anywhere GL is deterministic,
  which it must be for the same inputs.
- **`--rotation`**: a fractional edge, and it says so. The count depends only
  on pixel centres (GL puts them at .5 without multisampling) and on the
  shader's own analytic coverage along the centre row, not on the
  rasteriser's. It **did not hold** on the software renderer until the
  shader stopped calling `cos` and `sin` (see the traps); it now matches the
  GPU to the pixel. At 320×180 the 1.1 px is 1.5 % of the disc; the negative
  controls move it 26–102 px.
- **`--prime`**: CPU arithmetic on a synthetic spectrum; no raster involved
  beyond reading sides.
- **`--repeats`** (v0.2.1): byte identity between two films of the same
  plugin on the same context; the guard is on host time, not pixels. Holds
  anywhere GL is deterministic. GPU only in `verify.sh` (slow on the software
  renderer, and nothing in it is a raster question).
- **`--hostclock`** (v0.2.1): the clock's steps are CPU doubles; the wipe is
  `--wipe`'s cells with a two-frame window for the real-clock jitter before
  the switch. **Does not hold on the software renderer**: the first draw
  takes 0.465 s there and outruns the paced frames, so `verify.sh` runs it
  on the GPU only.
- **`--glstate`** (v0.2.1): GL API state, compared by query, plus byte
  identity of the picture; passes on both renderers.
- **`--alpha`** (v0.2.1): flat cells of a single 8-bit alpha each, so every
  tap reads the same value, and alpha (c + 0.5)/16 is at least 1/32 from
  the 0.5 cut (about 7 levels in 8 bits); centre-pixel sides. Holds on both
  renderers.
- **The float Scan Rate and Flip Time**: parameters are floats; the harness
  converts with the same `Controls.cpp` functions and the margins above are
  10⁴ times what the rounding can move.
- **Nothing relies on exact cancellation.** A settled disc is at exactly 0 or
  π because the model returns the stop constant once the rebound train is
  cut, not because two floats cancel; its cos and sin are then the same two
  floats every frame (±1, and 0 or sin π = 1.2e-16).
- **The means** are sixteen taps at a whole mip level; a driver's mip
  generation and 8-bit bilinear weights can move a real picture's mean by a
  level or two and so flip a disc on a threshold. The checks feed flat cells
  of 0 or 255, where every tap reads the same value.

## Negative controls

Shipped in `fdtest --negative`, each through a `FlipdotPlugin::Debug` flag the
harness sets on the real plugin; **15 of 15 caught** (12 before v0.2.1;
`--alpha` and `--construct` have no negative control, their v0.2.0 failures
are recorded in the table above instead):

| Broken model | Check | What failed |
| --- | --- | --- |
| the whole sign pulsed at the update (no scan) | `--wipe` | 135 of 144 (by column), 128 (by row) |
| the frame delta taken between two floats of the host clock | `--wipe` | 90 of 144 on the 499 M ms clock; the seconds clock still passes, as it must |
| every disc pulsed under Only Changes | `--changes` | 144 moved against 73 differing, both rasters |
| every disc pulsed under Only Changes | `--bistable` | Continuous: 85 of 90 frames differed |
| Refresh All forgetting nothing | `--changes` | the button moved 73 of 144, only the differing ones, both rasters |
| Refresh All forgetting nothing | `--stuck` | 46 freed discs still off a white card after Refresh All, both rasters |
| stuck discs obeying their coils | `--stuck` | 0 never moved, against 58 and 115 |
| constant angular speed | `--rotation` | off by up to 102 px |
| the swing 15 % slower than Flip Time | `--rotation` | off by up to 73 px |
| the sign cleared on a picture resize (the photofinish bug) | `--resize` | 39 discs changed side, 83 off target |
| the sign cleared on a regrid | `--resize` | 158 of 288 off their parent |
| the onset detector unprimed | `--prime` | a fire on frame 0 and 58 frames of movement; again after the retrigger |
| every draw advancing, no repeat guard (v0.2.1, `noRepeatGuard`) | `--repeats` | the Onset film: 58 (640×360) and 56 (320×180) of 160 frames differ, 4 onsets once against 5 thrice |
| the clock stepping across at the switch (v0.2.1, `stepAcross`, `Clock::debugStepAcross`) | `--hostclock` | a step of 4.99e5 s; 144 of 144 discs off (worst 15 frames); Interval off its latch on 70 frames; the small rise fired |
| no `HostGLState` (v0.2.1, `noStateGuard`) | `--glstate` | 162 states left changed over 31 calls; 27,388,800 bytes different at 640×360 |

## Mutation test

**By hand, on the committed tree (2026-09-25, 43eefe3), the brief's way.** One
character of the shipped GLSL, in the board shader: `float r = 0.5 * DiscSize
* Pitch;` became `0.6 * DiscSize * Pitch` — every disc drawn 20 % too wide
(clipped at its cell). **`--rotation` failed all four assertions**: worst
26.96 px against r = 72 at 640×360, 13.82 px against r = 36 at 320×180. The
other six checks passed, as they should: they read sides and bit-identity,
and a wider disc is the same wider disc every frame. Reverted with `git
checkout -- source/Shaders.cpp`; `git diff --stat -- source` read empty, and
after the rebuild `--rotation` passed again.

Then `tools/mutate.sh` (re-run on 2026-09-25 after the clock variant joined
`--wipe`), which builds each mutant in its own copy of the tree and never
touches the working tree: **5 of 5 behaved as expected**. The counts are its
`grep -c FAIL`, which includes the check's own summary line: the same radius
mutant (`--rotation`, 4 assertions + 1); `c >= 0.0` → `c <= 0.0` choosing the
face, so a disc shows the side it is not on (`--wipe`, all 6 + 1); the means
shader's cell centre `0.5` → `1.5` in y, each disc's target taken from the
cell below (`--changes`, 4 + 1); `2.0 * kPi` → `3.0 * kPi` in the rebound
depth (`--rotation`, 2 + 1 — only the black→colour swing measures a rebound,
since colour→black rebounds on the black face); and a whitespace-only edit to
`Disc.cpp`, which builds and passes `--rotation`, the control for the
controls.

---

## The traps

Ordered by how much time they cost.

### Resolume's habits, found for v0.2.1

Each was a real defect, and each has a check that fails on v0.2.0's code (the
first three also as a shipped negative control).

**A repeat draw steps nothing.** Resolume draws each instant two or more times
(preview, output, thumbnails) at one SetTime. Up to v0.2.0 every draw stepped
the clock, the onset detector, the update decision, the driver and the discs.
The sign is the identity at a zero delta, so the picture hid it, but the onset
detector compared the spectrum with itself, a flux of 0, and that became the
"last flux" the next real frame's rising-edge test runs against: every frame
counted as rising, and a flux falling but still over the floor fired again
once the refractory had passed, an extra update on the tail of every swell
(splitflap's bug, in the same detector). Continuous also read the means back on
every draw, a GPU stall per draw. **Anything that advances state must sit
inside ProcessOpenGL's `!repeat` branch**: the clock's `Tick`, `mLastSeconds`,
the onset frame, `decideUpdate`, the means and their read-back, Refresh All's
`ForgetCommands`, `Advance` and `uploadAngles`. A repeat is a host time that
moved by less than `kRepeatSeconds` (0.0005 s; in raw host units until the unit
is decided, since a repeat restates the time exactly and a real frame moves far
more in either unit) and not backwards, for at most `kMaxRepeats` (8) in a row;
more is a stopped clock and every draw counts again. A regrid under a repeat
still applies (`Advance( 0 )` with no update, and `ForgetCommands` held for the
next real draw), so the board always has the grid it is drawn with. The demo
ports the guard (`demo/sign.js`, below).

**The clock's unit switch must carry on by the host step, never jump.** `Clock`
runs on the real clock (seconds since the first frame) until four frames agree
on the unit, then reads the host's time. Read raw, the deciding frame stepped
from a fraction of a second to Resolume's ~499,000 s, and the 0.25 s clamp made
that a quarter-second lurch: the driver ran 60 lines ahead at 240 a second,
every disc in the air jumped 0.25 s of its swing, Interval took the step as its
tick, and the onset floor, which follows the flux by the frame's delta, snapped
to that one frame's flux, so a quiet rise afterwards fired. Every other check
forces the unit, so none saw it. On the deciding frame the clock sets
`mOffset = mSeconds + hostDelta × scale − raw × scale`, and from then on the
reading is the host's time plus that fixed offset. A forced unit (the harness)
has no switch and no offset. `--hostclock` paces 12 frames in real time so the
vote happens at all.

**`HostGLState` must be the first thing in InitGL and ProcessOpenGL.** The
passes reset state to the FFGL default, not to the host's (every
`ffglex::Scoped*` clears to 0 on exit): the board pass left units 0 and 1 empty
and unit 0 active, an allocation left its clear colour set, the quad left no
VAO or array buffer bound. The other way round, a host's blend would blend the
clip into the copy, the means into their buffer and the board into the frame; a
host's pack buffer would turn the read-back into a write into it, and an unpack
buffer every upload's pointer into an offset. Constructed first, it is
destroyed last, after every `Scoped*` has unwound, on every return path.
**Pack alignment 4 matters for an odd Columns**: the read-back is one float a
disc, Columns × 4 bytes a row, and at a host pack alignment of 8 an odd Columns
puts every row after the first 4 bytes further on, so the targets are read
skewed and the last rows are written past the end of the buffer. `--glstate`
regrids to 63 columns for this reason.

**The clip arrives premultiplied.** Resolume hands an FFGL effect premultiplied
colour and reads its output premultiplied. The means pass took luma(rgb) ×
alpha, the rule for straight alpha, so a half-covered edge read as a quarter.
The luma of premultiplied colour is already the colour over black; the means
take it as it arrives. Decided in code and held by `--alpha` (opaque clips are
byte-identical to v0.2.0); not watched in Arena's window.

**The constructor must not spawn a shell.** `diag::init` ran
`std::system( "mkdir -p '<folder>'" )`: 4.7 ms in the constructor, which a host
times (Arena 7.29 deinitialises one plugin on another thread while
instantiating the next, and deletes the SDK's prototype mid-instantiateGL behind
a slow constructor), and a quote anywhere in the path ended the shell's
quoting, so no folder and no log. `init()` now only marks the log wanted; the
folder (mkdir(2) on each prefix), the file and its build line wait for the
first line logged, InitGL's. The constructor still touches the disk in one
case: `installBundled` (the presets) writes inside Arena or Avenue, once per
process, and its logger `presetLog` calls `diag::init` itself so its line is not
lost. `--construct` must time the process's first constructor: run it alone
(`--all` leaves it out).

**Stuck and Late re-sorted every disc on every change.** `Sign::seed` built
and sorted a seeded order of all 20,736 discs twice whenever either moved, so a
ramp on Stuck cost two sorts a frame. The orders are cached per grid
(`Sign::seededOrder`, rebuilt only on a regrid), bit-identical; the bench's
"Stuck moving every frame" went from 3.69 to 1.92–1.96 ms.

**Apple's software renderer's `cos` is out by 10⁻³ near edge-on.** The first
software-renderer pass of `--rotation` read 1.05 and 1.07 px against a 1.1 px
tolerance whose own derivation came to 1.07, on the same frames that read
0.97 on the GPU. Dumping the centre row showed the edge pixel's coverage
0.45 where 0.525 was due: a disc width 0.075 px narrow at r = 72, i.e.
|cos φ| off by 0.001 near φ = π/2. GLSL 4.10 leaves the precision of the
trigonometric built-ins to the implementation. The board shader now does no
trigonometry: the CPU hands it cos and sin of every disc's angle, and of the
light's, computed in double, and the two renderers agree to the pixel. Without
the `FDTEST_RENDERER=software` pass this would have surfaced as a flaky CI
job on the GPU-less runner.

**A Threshold that is a bias lights a black clip.** With Bayer centred on
Threshold, at 0.3 the matrix's low entries sat below zero and every cell of a
black background lit its dither pattern: the whole bundled Synth clip came out
as an even grid of dots. Threshold is now the luma that maps to one half on a
curve through (0,0), (T,½), (1,1), for every dither, so black stays black and
white stays white whatever it is set to.

**Resolume's bundled clips are dark.** At 3 s the AV clips' mean luma runs
from 0.0 (Bass 001, Bass 005) to 56 of 255 (Beat 001), and fewer than 8 % of
their pixels are above half. At a threshold of 0.5 most of them were a blank
sign with a handful of dots. The default is 0.25.

**A swing's last frame is invisible from the front.** θ = π u² arrives at
the stop at its fastest, but the face's *width* and its front-lit shade both
go as cos, flat at the stop: the frame before landing differs from the landed
one by under a level. A settle detector would call the landing a frame early
and the "exact" wipe would be exact by luck. `--wipe` and `--changes` light
the sign from 80° off-axis, where the shade is linear in the angle near the
stop (17 levels a tenth of a frame out).

**The demo clips' alpha.** The Shop74 clips carry alpha — Trinity_09 is 95 %
transparent at 3 s, OrganicMotions_06 76 % — and the AV clips are opaque.
The sign reads a transparent pixel as black (the premultiplied luma, read as it
arrives: v0.2.0 multiplied it by alpha again, see the v0.2.1 traps above) and
paints its own face opaque; see the decision below. `tools/clips.sh` writes each still's
alpha range to `alpha.txt`: all ten are 255..255 under the defaults, because
the default 64×36 sign covers a 16:9 frame edge to edge.

**The worktree guard reads the session's directory, not the repo's.** The
session started in a `~/Projects` checkout; `git add` from there, even aimed
at `~/dev/flipdot`, was refused by the hook. `git -C ~/dev/flipdot ...` is
what works (and is the machine's rule anyway).

**What filming found (2026-09-25, the release video).** (1) Switching
Update from Continuous to Manual lets the pass in flight finish, at the scan
rate in force: the video's first cut changed Scan Rate to 30 lines a second
at the switch, so the old pass was still crawling across the right of the
sign when Update Now landed 1.5 s later, and those columns took the new
picture before the new pass reached them. That is the documented "an update
during a pass latches at once" rule, not a defect; the guide now says it, and
the cue sheet changes the rate after the old pass has ended. (2) Lit from 80°
the flat faces fall to ambient plus 0.17 and the sign reads brown; the video
lights its swing beats from 48° and 60°. (3) Onset needs a picture that
changes between passes (Beat 001 barely does); the video's Onset beat is
OrganicMotions_06 under a synthetic spectrum (`fdtest`'s `Spectrum` cue), and
says so. (4) Refresh All's shiver is measurable on film: in the 2x crop, 3x
the frame-to-frame change of Only Changes on the same clip (1.1 % against
0.4 % of pixels a frame).

**zsh's `=word` expansion**, again: `echo =====` as a separator in a one-off
command failed with "===== not found". verify.sh is bash.

**`tools/mutate.sh` built with `-j$(sysctl -n hw.ncpu)`** in splitflap; on a
machine shared with seven other builds that is sixteen compilers at once.
It is `-j4` here.

Inherited from the fleet and honoured without incident: the OBJECT library;
`SetTextParameter` returning success for the About block; the 0..1 clamp on
STANDARD defaults (Columns and Rows are `FF_TYPE_INTEGER`); an option's range
reading back 0..1; `StoatworksAboutParams.h` after the SDK; the viewport
captured before the passes; every `Ensure()` before anything binds a texture;
integer hashing; the reserved GLSL words, `packed` included, and the rest of
4.10's list; the synthetic clock; nothing ever seeing an absolute time; `kPi`
and `<cmath>`, never `M_PI`; no identifier `near` or `far`; `nm | grep -q`
under pipefail avoided by capture.

---

## Decisions taken without asking

**The sign lives on the CPU, not in a float texture.** The spec puts disc
state "in a float texture (side, angle, time since pulse)". The claim the
plugin is built on is timing — line L visited at L / Scan Rate, to the
double, inside a frame — and Resolume's clock cannot be carried in a float,
so the driver and the discs are C++ in double (`Sign.cpp`), at most 20,736
discs. The float texture is the render copy: RG32F, cos and sin of each
disc's angle, uploaded every frame. A picture resize cannot touch the state;
a regrid re-maps it (each new disc takes the old disc at the same place).

**The dither is on the CPU too, after a read-back.** Floyd–Steinberg is
serial. The means pass writes one R32F texel per disc and `glReadPixels`
brings them back — a sync stall once a frame in Continuous, only on an update
otherwise. 3.0 to 3.6 ms a frame at 4K on the largest sign, measured.

**Continuous lags the clip by up to a sweep, by design.** At the default
240 lines a second a column is revisited every 0.27 s, so on Bass 003, which
flashes about twice a second, the sign still shows the last flash in the
columns the driver has not reached again (21 discs lit 10 frames after the
clip went black, 2 — the stuck ones — by 40). That is the driver, not stale
state: a white-then-black test clears to the stuck discs alone.

**The profile is a constant torque to the stop, then damped rebounds.** "Driven
then damped, with a short rebound": driven all the way (θ = π u²), arriving
fastest; the latch pulls back at twice the drive; restitution e; the train cut
below half a degree. Flip Time is the time to first reach the far stop. The
axle is vertical (the face narrows horizontally).

**Refresh All kicks the discs it does not change.** A real pulse toward the
stop a disc already rests on pushes it into the stop, which may move nothing
visible; the spec's check needs "every disc is pulsed" to be seen. The model
treats it as an impact at the arrival speed — the rebound train alone — so it
is honest at e = 0 (invisible) and a shiver otherwise. An open question
below.

**A pulse mid-swing is queued, not a reversal.** The coil cannot turn a disc
round in the air; the command waits and fires the instant the disc lands. A
pulse during a rebound starts the new swing from the stop (a jump of at most
the rebound's depth, 32° at e = 0.6).

**Updates.** Continuous: the driver sweeps for ever, wrapping to line 0,
against the live clip. Interval, Onset, Manual: an update latches the picture
and starts one pass; an update during a pass latches the new picture at once
(the lines not yet visited get it) and queues one more pass on the same
cadence. Interval ticks from the mode's start; a stall gives one update, not
a burst.

**The first frame fires in Continuous and Interval only.** The spec's
`--prime` wants no update on the first frame in Onset mode; Manual likewise
waits for a press. The sign then shows what it held: blank on a new instance.

**Bistable across a clip trigger.** `InitGL` does not reset the sign, only a
new instance starts blank. `--prime` checks it.

**Stuck is exact, seeded, nested.** The stuck set is the first round(f × N)
discs of a seeded order of all N, so the count is the stated fraction to the
disc and raising Stuck only adds discs. Each stuck disc's side is seeded
(roughly half on the colour face). A disc freed by lowering Stuck stays where
it was jammed, and the driver's memory is not corrected (it never knew), so
under Only Changes it is fixed only when its target next changes.

**Late is a weak coil**: 1.5 to 3 times the swing time, seeded, on
round(f × N) discs.

**Output alpha: the sign is opaque.** Inside the sign's rectangle the output
is `mix( source, board, Mix )` with the board's alpha 1, so at Mix 1 the
output is opaque over a transparent clip — a physical sign has no holes — and
a transparent pixel of the clip reads as black to the discs (the premultiplied
luma, read as it arrives; a half-covered edge reads at half its luma).
The surround a non-matching aspect leaves is transparent (board alpha 0), as
splitflap's letterbox is, so a small sign composites over the layers below.

**Square pitch, as large as fits, centred.** Discs are round, so the pitch is
square; the default 64×36 fits 16:9 exactly.

**The light is in the horizontal plane**, from the viewer (Light Angle 0) to 80°
from the left (Light Angle 1), Lambert with ambient 0.3; the recess shades the far
side of each disc from an oblique light, up to 45 % at the edge — the "lit
side". The black face is 0.08, the sign face 0.035, the recess 0.012, the rim
0.12.

**Threshold is a tone curve**, not a bias (see the traps).

**Defaults**, from the demo clips: 64×36, yellow, 240 lines a second (a
0.27 s sweep), Continuous, Only Changes, 40 ms a swing (2.4 frames: a frame
in two catches a disc mid-swing), Rebound 0.3, Stuck 0.3 % (7 dead dots),
Late 2 %, Bayer at 0.25, Light Angle 0.3 (24°).

**Onset is splitflap's detector unchanged**: one detector over all 64 bins,
root magnitude, flux against a one-second floor seeded at an eighth of the
level, 2.5 × and 0.02, 100 ms refractory. No bin is mapped to a frequency.

**The frame delta is clamped to 0.25 s**, so a scrub advances the sign by a
quarter second, not a whole pass.

---

## The browser demo (`demo/`)

<https://flipdot-demo.stoatworks-labs.com/>, built 2026-09-25 from the fleet
kit (`stoatworks-backend/resolume-demo`). **Two halves, not equally
faithful:**

- **The shaders are the plugin's.** `demo/plugin.js` carries the four
  `Shaders.cpp` constants, written by `demo/tools/splice_shaders.py`;
  `demo/tools/check_shaders.py` (in `verify.sh`) fails on one character's
  drift. WebGL2 runs copy → means (R32F, read back) → board, as the plugin
  does.
- **The CPU half is a PORT**, `demo/sign.js`: Sign, Disc, Dither, Controls,
  Onset, and ProcessOpenGL's sequence with decideUpdate and uploadAngles,
  `Math.fround` wherever the C++ holds a float. `demo/tools/check_port.sh`
  (in `verify.sh`) compiles refsign.cpp against Sign/Disc/Dither/Controls/
  Onset/Clock.cpp unchanged plus text **cut** from Flipdot.h/.cpp at run time
  (the constructor, decideUpdate, uploadAngles, ProcessOpenGL,
  SetFloatParameter, SetTime), with GL stood in for by
  `demo/tools/stub/FFGLSDK.h`. Measured 2026-09-25: all 20 declarations
  (name, type, group, default, range, elements) identical to the page's; 22
  laws at 1,012 host values, the profile at 4,001 points for nine
  restitutions, geometryFor at 1,440 sizes identical; **799 frames** over
  eight cases (defaults, the dither edges, Continuous→Manual with Refresh
  All, Interval with stalls and a backwards clock, regrids with Stuck and
  Late at their maximum, 192×108 to 4×2 and a picture unlike the viewport,
  the range ends, Onset on silence) identical in every angle, target bit,
  cos/sin float and uniform. Built a second time with the Release flags
  (`-O3`, clang's default FP contraction, arm64): **0** frames differ. Its
  own mutants: the rebound cut moved by a hair, the frame clamp at 0.26,
  Interval's first-frame fire removed, the pending pass dropped — all caught;
  the swing's 1e-6 s floor raised to 1e-3 s survives, and is equivalent (Flip
  Time's minimum is 5 ms).
- **v0.2.1 (2026-11-29):** the port carries the repeat guard
  (`K_REPEAT_SECONDS` 0.0005, `K_MAX_REPEATS` 8, the regrid exception) and
  the premultiplied means (the shader block is spliced as ever).
  `check_port.sh` now reports **21 declarations** (Refresh All, added in
  v0.2.0, made it 21) and **1,095 frames over ten cases**: the eight above,
  "Stuck at its maximum lowered to 0, then Refresh All in Manual and in
  Continuous" (v0.2.0), and "Repeat draws: every instant three times, a press
  and a regrid between draws, a stopped clock" (v0.2.1). Its mutants: the
  0.5 ms window set to 0 fails 114 of that case's 146 frames, the limit of 8
  set to 7 fails 4. `refsign.cpp` stubs `HostGLState` (no GL to save) and the
  preset installer (`installBundled` and `presetLog` do nothing). The
  millisecond clock's switch is not ported: the page declares seconds, so it
  never arises.
- **What it cannot see:** the means themselves (the script's, not a GPU's),
  the board pass, whether plugin.js's GL calls match the plugin's, and the
  browser's own `Math.pow`/`cos`/`sin` (it ran under Node).
- **Gaps the page states:** no audio (Onset never fires; nothing fakes one);
  Update Now is a button; Columns/Rows are dropdowns; the read-back is
  RGBA/FLOAT (WebGL2's guarantee) keeping red; the browser makes its own mip
  chain; the clock is declared seconds, 0.25 s clamp ported; no retrigger;
  MaxUV (1, 1); no alpha clip (the kit's is premultiplied, which is what the
  means now read, but nobody has looked at it on the page); **no
  performance claim** (the read-back stall inside Resolume is unmeasured); no
  About block.
- **Deploy:** a Worker route on a proxied `AAAA 100::` record made through the
  API (the zone's 100 Workers custom domains are used up); a push to `main`
  deploys (`deploy.yml`, repo secret `CLOUDFLARE_API_TOKEN`, variable
  `CLOUDFLARE_ACCOUNT_ID`) and checks the live `<head>`.

## Arena-native presets (v0.2.1)

Six presets in Resolume's own preset menu, written by the fleet kit
(`~/Projects/infrastructure/stoatworks-backend/resolume-presets/`). Ledger keyed
`FD01`. Every one sets Layout, Disc Size, Colour, Scan, Scan Rate, Only Changes,
Flip Time, Rebound, Stuck, Late, Dither, Threshold and Light Angle:

- **Factory Default**: the plugin's defaults (a way back).
- **Slow Swing**: Start here steps 1–2 without Manual: Scan Rate 0.2917
  (30 lines/s), Flip Time 0.87 (~0.5 s), Rebound 1.0 (e = 0.6), Light Angle 0.75
  (60°).
- **Fine Diffused**: step 5's Floyd–Steinberg at Scan Rate 0.7254 (600
  lines/s); the 128 × 72 of step 5 is the user's (Columns/Rows are kept).
- **Worn Sign**: step 6, Stuck 1.0 (20 %), Late 1.0 (50 %), Rebound 0.75.
- **Shiver Refresh**: steps 3–4, Row by Row, Only Changes off, Flip Time 0.5233
  (80 ms), Rebound 1.0.
- **Station White**: White, Offset, Disc Size 0.9167 (0.95 of the pitch), Dither
  Threshold, Scan Rate 0.7254.

Threshold is 0.25 in all six: the bundled clips are dark.

- **There is no Preset control, so every preset is Arena-only and
  `presets/arena.json` is written by hand.** Edit it, then run
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`,
  which writes `presets/arena/**.xml`. `cmake/ArenaPresets.cmake`
  (`arena_presets_embed(flipdot_core … FD01)`) compiles that in, so commit both:
  the build needs nothing but CMake. verify.sh's "Arena presets" step runs the
  kit's `build . --check` and fails if the XML is stale; it is skipped loudly
  when the kit is missing (`ARENA_PRESETS_KIT` overrides the path).
- **Choices are written by option NAME** ("Column by Column", "Bayer 4x4",
  "Floyd-Steinberg"), looked up in `presets/arena-schema.json`'s stored values,
  never by position.
- **`keep` (no preset touches them):** Columns and Rows (the sign's size, so a
  sign sized for a wall keeps its size), Update and Interval (how the show
  drives the sign: a preset that set Manual would freeze it until Update Now),
  Audio (the source routing), Mix and Arena's Opacity. Update Now and Refresh
  All are `FF_TYPE_EVENT`, which Arena doesn't list. The About block is text
  and buttons: never carried. In Interval, Onset and Manual a preset's Dither
  and Threshold take effect on the next update, since only an update latches a
  new target.
- **Against a running Arena:** `arena_presets.py harvest <worktree>` re-reads the
  control list into `presets/arena-schema.json` (redo it when a control
  changes); `check` and `shots` need Arena restarted on the new build, because
  it reads the preset folder once, at startup.
- **The install:** the constructor calls `installBundled` once per process, only
  inside Arena or Avenue, logging through `presetLog` (which opens the log
  itself, since InitGL hasn't yet). It replaces only a preset it wrote and the
  user hasn't edited, and never deletes one, so a renamed or dropped preset
  stays on users' disks: keep the names stable. `STOATWORKS_ARENA_PRESETS=off`
  stops it. `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are
  vendored by the kit's `sync.sh`: fix the master, never here.
- Names are file names: Arena drops commas from a listed name, and the kit's
  `build` refuses one.
- In Arena 7.29 on macOS all six were listed, recalled exactly and drawn as
  stills, never watched moving.

## What is genuinely verified, and what is assumed

**Verified, by measurement on this machine (M4 Max, macOS 26.4.1),
`tools/verify.sh` green:** everything in the table above, at both rasters, on
the GPU and on Apple's software renderer (`--repeats` and `--hostclock` on the
GPU only); all fifteen negative controls caught (twelve before v0.2.1);
the mutation test, by hand and scripted; 20 of 20 controls alive at both
rasters; the pipe's byte count and hang-up status; the four shaders through
glslc; the bundle universal, exporting `plugMain`, ad-hoc signed, probed under
oxbow as SW Flipdot / FD01 / effect and rendering frames there; the render
cost (README).

**Looked at, not measured:** ten of Resolume's bundled demo clips through the
defaults, and through Bayer and Floyd–Steinberg at 0.25 and 0.3
(`tools/clips.sh`): the bright clips read as their picture in dots, the dark
ones as a sparse sign with the stuck dots showing, and nothing floods.

### Added for v0.2.1 (2026-11-29, same machine)

`tools/verify.sh` green ("all checks passed"), the oxbow step and the "Arena
presets" step included, against a fresh universal build.

- **Repeats.** Five films at both rasters, drawn once and three times an
  instant: 0 frames differ, 4 onsets either way (v0.2.0: the Onset film 58 of
  160 frames differ, 5 onsets thrice). The verify.sh film, 360 frames through
  every Update mode: the same bytes once and thrice.
- **Clock.** The unit measured as ms on frame 4; every step from the switch on
  within 4.2e-11 s of a frame (v0.2.0: 4.99e5 s); the wipe across it 0 of 144
  more than two frames off, 117 exact; Interval on its latch; the small rise
  silent.
- **GL state.** 0 of the host's items changed over 31 calls and 0 bytes of
  the picture different, on both renderers (v0.2.0: 162 changes).
- **Alpha.** 0 of 144 discs wrong on the premultiplied ramp (v0.2.0: 27);
  output premultiplied, surround transparent; opaque input byte-identical to
  v0.2.0 over 400 frames through every mode.
- **Construct.** 0.010–0.016 ms (v0.2.0: 4.735 ms), no log folder; the first
  line makes it through a quoted path.
- **Negative controls.** 15 of 15 caught.
- **Bench**, the four new 1920×1080 lines (the card drifting 3 px a frame):
  three draws an instant 2.03–2.16 ms against v0.2.0's 4.02 ms, Stuck moving
  every frame 1.92–1.96 ms against 3.69 ms, in the fix's own runs (the
  commit's figures). The two `verify.sh` runs of 2026-11-29 read higher across
  the board, the old lines too: one draw 2.20 and 2.43 ms, three draws 2.64
  and 2.94, Stuck 2.24 and 2.31, Late 2.20 and 2.30; three draws still cost
  little more than one.
- **Demo.** `check_port.sh`: 21 declarations and 1,095 frames over ten cases
  identical.
- **Arena presets.** verify.sh's "Arena presets" step: the compiled-in XML is
  what `presets/arena.json` says.
- **In Arena 7.29 on macOS**, through its REST API: the plugin loaded, all six
  presets are listed and each recalls exactly (`arena_presets.py check`), and
  each was drawn there as a still on a test picture (`arena_presets.py
  shots`). None was checked moving.

**CI does not run the v0.2.1 checks.** `ci.yml` runs `--wipe --changes
--bistable --stuck --rotation --resize --prime --negative --names` and the
sweep at 320×180; `--negative` includes the three new negative controls, but
`--repeats`, `--hostclock`, `--glstate`, `--alpha`, `--construct`, the
repeat-draws film and the Arena presets step run only in `verify.sh`.

**Assumed, or not done:**

- **In Resolume, only driven through REST, and through the Windows gate's
  still.** On macOS, v0.2.1's presets were checked in Arena 7.29 (above); the
  repeat guard, the clock switch, `HostGLState`, the premultiplied means and
  the quiet constructor are proven by the harness against what Arena does,
  not watched in Arena. On Windows, v0.1.0 met Arena: the fleet's Arena gate
  (plugin-bench `arena/expect/flipdot.json`) passed 9 of 9 on Resolume Arena
  7.27.1, software rendering, 2026-09-25: 26 controls match, 12 live, the
  seven that act only while discs move (Scan, Scan Rate, Update, Interval,
  Flip Time, Rebound, Late) annotated `inert` because the gate's still
  carrier settles the sign once and a settled sign is the same picture at any
  timing, Audio skipped (no sound device).
  v0.2.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (2 skipped).
- **No real audio.** The detector's constants are splitflap's, from
  synthetic spectra; the bins' law is unmeasured and nothing assumes one.
- **Premultiplied input is decided in code, not watched.** FFGL hands an
  effect premultiplied colour and v0.2.1 reads it so (`--alpha`); nobody has
  watched a keyed clip through it in Arena's window.
- **The read-back's stall inside Resolume** is unmeasured (a synchronous
  `glReadPixels` once a frame in Continuous).
- No OpenFX port, and no Preset control: the six presets are Arena-only (see
  *Arena-native presets*).

## Open questions

1. **Refresh All's kick.** A real disc driven into its own stop may not move
   visibly at all. Is the shiver wanted, or should Refresh All be visible only
   in timing?
2. **Mid-swing commands** are queued; a stronger model would reverse the disc
   in the air with the new torque.
3. **The read-back** is a sync stall a frame. A PBO read one frame late would
   hide it, at a frame of latency on the target.
4. **Horizontal axles.** Many signs pivot their discs about a horizontal
   diameter; an option would be cheap.
5. **Stuck discs half-turned.** Real dead dots are sometimes jammed edge-on;
   these are always at a stop.
6. **Floyd–Steinberg in Continuous** re-diffuses the whole picture every frame,
   so noise in a clip becomes discs flipping all over the sign. Authentic, but
   a temporal hysteresis on the target might be kinder.
7. **The onset constants** want programme material through Resolume's FFT.
