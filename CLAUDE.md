# flipdot

The picture on an electromagnetic flip-dot sign, as an FFGL **effect** for
Resolume Arena/Avenue. C++/GLSL, CMake MODULE → universal `.bundle` (macOS) +
Windows `.dll`. MIT. Home `github.com/stoatworks-labs/flipdot`.

Read `AGENTS.md` before changing the driver, the disc model, the dither or the
parameter list.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64` (use a different
  directory, e.g. `build-dev`; `tools/verify.sh` deletes and rebuilds `build`)
- Build: `cmake --build build`
- Install into Arena: `cmake --install build` → `~/Documents/Resolume Arena/Extra Effects`
  (untested; never run by this repo's own workflow)
- Render a frame offline: `./build/fdtest --out f.png --size 1920x1080 --frames 120`
  (`--drift 2` walks the test card sideways so the sign has something to chase)
- Set anything by name: `--set "Columns=96" --set "Dither=2" --set "Light Angle=1"`
  (options by index: Layout 0 Square, 1 Offset; Colour 0 Yellow, 1 Green,
  2 White; Scan 0 Column by Column, 1 Row by Row; Update 0 Continuous,
  1 Interval, 2 Onset, 3 Manual; Dither 0 Threshold, 1 Bayer 4x4,
  2 Floyd-Steinberg)
- Frames for video: `./build/fdtest --pipe --size 1920x1080 --fps 60 --script cues.txt | ffmpeg -f rawvideo -pix_fmt rgba -s 1920x1080 -r 60 -i - out.mov`
  — a cue script is `frame  Parameter Name  value`; standard parameters ramp
  between keys, options/booleans/integers/events STEP. A reader that hangs up
  gets exit 1 (SIGPIPE is ignored). With nothing on stdin and `--frames N` it
  films the test card, moving under `--drift PX`.
- `--repeat N` (with `--out` or `--pipe`) draws every frame N times at one
  SetTime, as Resolume does
- List parameters: `./build/fdtest --list` (prints the real range of an option)
- Demo clips: `tools/clips.sh [out-dir]` (needs ffmpeg and a Resolume install)

## Verify
- Everything: `tools/verify.sh` (fresh universal build + the eleven checks on
  the GPU and nine of them on the software renderer + the negatives +
  `--construct` + the repeat-draws film + two sweeps + the bundle and oxbow +
  the bench + the Arena presets; bash, not zsh). Logs go to
  `$TMPDIR/flipdot-verify` (or `$FLIPDOT_LOGS`). It ends "all checks passed".
- **What CI runs** (`ci.yml`): `--wipe --changes --bistable --stuck --rotation
  --resize --prime --negative --names` and the sweep at 320x180. Not the v0.2.1
  checks (`--repeats --hostclock --glstate --alpha --construct`), the
  repeat-draws film or the Arena presets step: run `verify.sh`.
- **The checks, each read off the rendered picture at 640x360 and 320x180:**
  - `./build/fdtest --wipe` — line L of a whole-sign change lands on frame ceil(2.4 L + 6.5), exactly; by column, by row, and on Resolume's 499,000,000 ms clock
  - `./build/fdtest --changes` — Only Changes moves exactly the discs whose target differs; Refresh All (Only Changes off, or the button) moves every disc and the unchanged ones come back bit-identical
  - `./build/fdtest --bistable` — no update, no change: the settled sign bit-identical, with the clip frozen, inverted, or the driver sweeping it
  - `./build/fdtest --stuck` — exactly round(f × N) discs never move, they are the seeded set, and 0.2's set holds 0.1's; lowered to 0, the freed discs hold through Update Now and Refresh All lands them
  - `./build/fdtest --rotation` — the colour face's width against 2r|cos θ| from the harness's own integration of the torques, within 1.1 px
  - `./build/fdtest --resize` — a picture resize mid-pass and a 16 → 32 column regrid keep every disc's side
  - `./build/fdtest --prime` — loud audio on frame one, and after a retrigger, fires nothing; a real onset fires
  - `./build/fdtest --repeats` — five films (every Update mode, an Onset swell, a regrid) drawn three times an instant are byte for byte the films drawn once, with the same onset count (v0.2.1)
  - `./build/fdtest --hostclock` — SetTime in ms from 499,000,000, the unit measured, not forced: from the switch every step is one frame within 1 µs; a wipe across it within two frames; Interval keeps its beat; a small rise fires nothing (v0.2.1)
  - `./build/fdtest --glstate` — a dirtied host state (eight texture units, program, VAO, blend/depth/cull/scissor on, pack alignment 8) comes back unchanged from InitGL and 30 frames with a regrid to 63 columns, and the picture is the one under default state (v0.2.1)
  - `./build/fdtest --alpha` — a premultiplied alpha ramp under a hard threshold turns exactly the discs at alpha ≥ 0.5; the output stays premultiplied and the surround transparent (v0.2.1)
  - `./build/fdtest --negative` — every check against its broken model; each must fail (15: 12, plus `noRepeatGuard`, `stepAcross`, `noStateGuard` in v0.2.1)
  - `./build/fdtest --names` — no name over 16 characters, none duplicated
  - `./build/fdtest --all` — every check but `--construct`
  - `FDTEST_RENDERER=software ./build/fdtest --wipe` — any check on Apple's software renderer (CI's fallback). `verify.sh` runs `--repeats` and `--hostclock` on the GPU only: there the first draw takes 0.465 s and outruns `--hostclock`'s paced clock
- `./build/fdtest --construct` (its own process, so run it alone): the process's first constructor under 1 ms and no log folder; then InitGL's first log line makes it, through a path with quotes in it
- The repeat-draws film (verify.sh): `--pipe --size 320x180 --frames 360 --drift 2` with no input through every Update mode, once and with `--repeat 3`: the same SHA-256
- Cost: `./build/fdtest --bench` (from v0.2.1 four more lines at 1920x1080, the card drifting 3 px a frame: one draw, three draws an instant, Stuck and Late moving every frame)
- No dead controls: `python3 tools/sweep.py` (`--size WxH`, `--jobs N`, `--binary PATH`)
- The mutation test: `tools/mutate.sh` (one character of the shipped GLSL or the model; a few minutes)
- The Arena presets are current: verify.sh's "Arena presets" step runs the kit's
  `arena_presets.py build . --check` (kit path overridable with `ARENA_PRESETS_KIT`;
  skipped loudly without the backend checkout)

## Arena presets
- SW Flipdot (`presets/arena/Video Effects/SW Flipdot/`) has six, all Arena-only
  (there is no Preset control): Factory Default, Slow Swing, Fine Diffused, Worn
  Sign, Shiver Refresh, Station White. Ledger `FD01`
  (`arena_presets_embed(flipdot_core … FD01)`).
- **`presets/arena.json` is hand-written.** Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, compiled in by `cmake/ArenaPresets.cmake`. Commit both:
  the build only embeds the XML. Choices are by option NAME, looked up in
  `presets/arena-schema.json`.
- `keep`: Columns, Rows, Update, Interval, Audio, Mix, Opacity. Update Now and
  Refresh All are events Arena doesn't list; the About block is never carried.
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a
  running Arena; redo it when a control changes. `check` and `shots` need Arena
  restarted on the new build.
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the
  kit's `sync.sh`; edit the master. The constructor calls `installBundled`, which
  writes only inside Arena/Avenue, once per process, and never deletes: keep preset
  names stable once shipped.

## Notes
- **The sign lives on the CPU** (`Sign.cpp`): every disc's side, motion and
  age, the driver's pass, in double. The GPU copies the clip, takes each
  disc's mean luma (read back), and draws each disc from its cos and sin. A
  wrong count or a wrong frame is a `Sign.cpp` fix; a wrong pixel is a
  board-shader fix.
- **Time never reaches anything as an absolute.** The `Clock` settles the
  host's unit; only the frame's delta, clamped to 0.25 s, goes into the sign.
  Line L of a pass is visited L / Scan Rate after it started, to the double,
  inside whatever frame that falls in.
- **A repeat draw steps nothing.** Resolume draws every instant 2+ times at one
  SetTime. A draw whose host time moved < `kRepeatSeconds` (0.0005 s; raw units
  until the unit is decided), not backwards, up to `kMaxRepeats` (8) in a row,
  is a repeat: it copies the clip and draws the board from the last angles.
  **Anything that advances state must sit inside ProcessOpenGL's `!repeat`
  branch** (clock tick, onset frame, `decideUpdate`, means read-back,
  `ForgetCommands`, `Advance`, `uploadAngles`). A regrid under a repeat still
  applies (`Advance( 0 )`, no update). `demo/sign.js` ports it.
- **The clock's unit switch carries on by the host step, never jumps.** On the
  frame the unit is decided, `Clock` sets an offset so the reading moves by
  that frame's host step from where the real clock left it; read raw, it
  jumped ~499,000 s. Every check but `--hostclock` forces the unit and never
  meets the switch.
- **`HostGLState` (`GLState.h`) is the first thing in InitGL and
  ProcessOpenGL**: the host's state saved and put back on every return
  (viewport, clear and blend colour, blend/depth/cull/scissor, program, VAO,
  array buffer, pack/unpack buffers, framebuffers, alignment, units 0-7), and
  blend, depth, cull and scissor off, no pixel buffer bound, pack/unpack
  alignment 4 for the passes. **Alignment 4 matters for an odd Columns**: the
  read-back is Columns × 4 bytes a row, and at a host alignment of 8 the rows
  skew and the last ones write past the buffer.
- **The input is premultiplied.** The means pass takes the luma of the colour
  as it arrives, never × alpha (v0.2.0 did, and darkened soft edges twice).
- **The constructor must not spawn a shell.** `diag::init` only marks the log
  wanted; the folder (mkdir(2), never `system()`) and the file wait for the
  first line logged, InitGL's. Inside Arena/Avenue the constructor still writes
  the presets (`installBundled`), and its logger `presetLog` calls
  `diag::init` itself.
- **Stuck and Late orders are cached per grid** (`Sign::seededOrder`); only a
  regrid rebuilds them.
- **The shader does no trigonometry.** cos and sin of each disc's angle and of
  the light are computed on the CPU in double: Apple's software renderer's
  `cos` is out by 1e-3 near edge-on.
- **The disc profile is stated, in `Disc.h`**: θ = π u² to the far stop, then
  rebounds of e^k flip units rising π e^(2k)/2, cut below half a degree.
  `--rotation` integrates the same torques itself rather than reading the
  closed form.
- **Threshold is the luma that lights half the discs**, a tone curve through
  (0,0), (T,0.5), (1,1), for all three dithers; black stays black.
- **The sign is bistable across a clip trigger.** `InitGL` does not reset it;
  only a new instance starts blank.
- **Onset and Manual do not fire on the first frame**; Continuous and Interval
  pick the clip up at once. The onset detector primes on frame one.
- **Options map by index in `Controls.cpp` (`OptionIndex`)**; the SDK's range
  for an option reads back 0..1 whatever the element count, and `--list`
  prints the real one for the sweep.
- **GLSL reserved words**: `patch sample input output filter common active half
  layout flat packed`, and GLSL 4.10's reserved list (`external`, `interface`,
  `fixed`...). The Layout control is `OffsetRows` in the shaders.
- `SetParamInfo` clamps a STANDARD default into 0..1; Columns and Rows are
  `FF_TYPE_INTEGER`, which is exempt.
- Override `SetTextParameter` to return `FF_SUCCESS` for the About block, or no
  host can instantiate the plugin.
- `flipdot_core` is an OBJECT library, not STATIC.
- macOS build must be universal. Verify with `lipo`, never the build log.
- FFGL id is `FD01`. Display name `SW Flipdot`. Bundle id `com.stoatworks.ffgl.flipdot`.
- `StoatworksAbout.h` and `ATTRIBUTIONS.md` are GENERATED by
  stoatworks-backend's `sync-about.py` and `sync-attributions.py`; never edit
  them here. The About block is five entries (text plus User guide, Project
  page, Source on GitHub, Support the work) and `Flipdot.cpp`'s
  `static_assert` holds `PT_ABOUT_*` to `about::kParamCount`.

## Browser demo
- `demo/` is the page at <https://flipdot-demo.stoatworks-labs.com/>: the
  shared kit vendored into `demo/vendor/` by
  `stoatworks-backend/resolume-demo/sync.sh` (never edit `vendor/`),
  `demo/plugin.js` (the GL passes, the controls), `demo/sign.js` (the CPU half,
  ported).
- After touching `source/Shaders.cpp`: `python3 demo/tools/splice_shaders.py`,
  then `python3 demo/tools/check_shaders.py`. Never edit the shader block in
  plugin.js by hand.
- After touching Sign, Disc, Dither, Controls, Onset, or Flipdot.cpp's
  constructor, decideUpdate, uploadAngles or ProcessOpenGL: change
  `demo/sign.js` to match and run `demo/tools/check_port.sh` (needs node and
  c++). It cuts text out of Flipdot.h/.cpp by marker; a moved marker fails it.
  `demo/tools/refsign.cpp` stubs `HostGLState` and the preset installer
  (`installBundled`, `presetLog`), so anything new the constructor or
  ProcessOpenGL calls needs a stub there too. From v0.2.1: 21 declarations,
  1,095 frames over ten cases, a "Repeat draws" case among them.
- Deploy: a push to `main` runs `.github/workflows/deploy.yml`; by hand,
  `cf-run npx wrangler deploy`. The host is a Worker ROUTE on a proxied
  `AAAA 100::` DNS record (the zone's custom domains are full); see
  `wrangler.toml`. Verify by content:
  `curl -s 'https://flipdot-demo.stoatworks-labs.com/?cb=1' | grep -o '<title>[^<]*'`.

## Not done yet
- **In Resolume on macOS, only driven through REST**: v0.2.1 loaded in Arena 7.29,
  all six presets listed and recalled exactly (`arena_presets.py check`) and drawn
  as stills (`shots`), never checked moving. The v0.2.1 fixes are proven by the
  harness, not watched in Arena. On Windows v0.1.0 passed the Arena gate 9 of 9
  (software rendering); v0.2.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (2 skipped). No real audio has
  reached it in a host.
- No OpenFX port, no Preset control (the six presets are Arena-only).
- Released v0.2.0 (2026-10-20); v0.2.1 next (the Arena presets and the host
  fixes).

## Diagnostics

`source/Diag.{h,cpp}` — log file only, no crash handler (this runs inside
Resolume). It records the GL driver, which shader failed, whether audio
reached the layer, and what the preset installer did. The folder and file are
made on the first line logged, never by `diag::init`.

    ~/Library/Logs/flipdot/flipdot.YYYY-MM-DD.log
