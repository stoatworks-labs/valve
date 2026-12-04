# AGENTS.md — valve

Built 2026-10-04 from Allan's request: "a new resolume plugin which models passing
a video signal through a vacuum tube, it should contain a couple of models of tube,
and the ability to treat the signal as chroma + Luma or RGB, and apply multiple
tubes to each, like running the video signal through a guitar amplifier adding
overdrive/saturation/distortion". Spec: `~/Projects/resolume/specs/SPEC-valve.md`.
Logged in `~/Projects/resolume/IDEAS.md` under "In progress, started 2026-10-04".

Public at github.com/stoatworks-labs/valve, released at **v0.1.0** on 2026-10-04.
**v0.1.1** adds Arena-native presets (six, below), `HostGLState`, a constructor that
runs no shell and the describing-function cache: see "Found for v0.1.1" in the traps.
On macOS Resolume has only driven it through its REST API (the presets);
v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none.

## The idea

A valve's transfer curve is the valve's plate-current law meeting the circuit's
load line. Everything else is consequence: gain μR_L/(R_L + r_p), soft cutoff
against a hard grid-current knee, inversion per stage, even harmonics from one
valve and their cancellation in a pair, crossover at cold bias, hue kept by a
subcarrier and moved by RGB, differential gain in Composite. The plugin solves
the curves; the harness measures the consequences out of the picture.

## Decisions taken (no one was asked; each can be revisited)

- **Name `SW Valve`, id `VA01`** — "valve" is the British word for the tube; both
  free in the fleet on 2026-10-04.
- **One source for every valve: Koren's `Tube.lib`.** It has eight that matter
  for a guitar amp: four preamp triodes and three power pentodes plus the 300B.
  No EL84 or 6V6: Koren never published them, and a second source would mean a
  second fitting method. The article's Table 1 and the 2001 library disagree on
  the 6550's kG2 (4800 / 4200); the 6550 is not used.
- **The grid's diode is ideal**: Koren's RGI, conducting from exactly 0 V. Real
  grid current starts a fraction of a volt early (contact potential). Ideal makes
  the knee a sharp, checkable ratio.
- **Drive is absolute volts, not normalised to each valve's headroom.** So
  swapping a 12AX7 for a 12AU7 at the same Drive cleans the picture up, as it
  does in an amplifier. The cost: the Drive range is four and a half decades.
- **Memoryless.** The picture is a colour transform with physics in it, not a
  scan-order signal: no Miller smear, no coupling-capacitor blocking, no sag, no
  transformer. Each is a mechanism of its own and a check of its own; see "Not
  done". Real values would also be brutal: a 12AX7 into another 12AX7 has a
  Miller pole near 40 kHz, which would smear 8 % of a PAL line per time constant
  and take a 4.43 MHz chroma carrier out entirely. No frame's picture depends on
  an earlier frame's. What is kept between frames is a cache of what the settings
  alone decide: the tables, and from v0.1.1 the describing-function buffer, drawn
  again only when the library's uniforms (`Valve::Library`) or a table row move,
  and after InitGL, DeInitGL or its first allocation (`vatest --cache`). Nothing
  reads a clock or integrates per call, so Resolume's repeated draws of one instant
  are byte-identical and no repeat guard is needed.
- **Chroma as a subcarrier, by its describing function.** For a memoryless chain
  the fundamental of g(A cos θ) has the input's phase, so Y/C scales (U, V) and
  never rotates them. Composite looks up the mean and the fundamental of
  f(Y + A cos θ) in a 256 × 64 table the GPU draws (64 phases, cosines from the
  CPU): every frame until v0.1.1, now only when something it reads moves.
- **Rest Level** (added after rendering Resolume's dark demo clips): with mid-grey
  pinned to the valves' rest, a dark clip lives in cutoff and the defaults
  rendered it nearly black. A real video amplifier's black-level clamp chooses
  where the signal sits; the control is that choice. Default 0.3.
- **Defaults**: two 12AX7 stages, −20 dB between them, into an EL34 pair at 70 %
  idle, Master 0.3, Drive 1.2 V, Rest 0.3, Fit. Picked by eye on the card and on
  `IntoTheGlow_02`; nothing measures "a pleasing default".
- **Mismatch pattern is fixed**: R, G, B valve sets at kG1 × (1 + m, 1, 1 − m),
  pair halves × (1 ± m). There is no "retube" seed.
- **Power stage circuit values** (B+, R_aa, rated watts) are typical, not one
  amplifier's: EL34 450 V / 3.4 k / 25 W, 6L6GC 450 V / 4 k / 30 W, KT88 500 V /
  4 k / 35 W, 300B 400 V / 5 k / 36 W. The single-ended load is B+²/(0.7 P_max),
  the class-A load for the default idle, and does not change when rebiased.
- **The chroma chain has a power stage too.** Symmetry with the luma chain,
  as asked ("multiple tubes to each"); a power pentode amplifying a subcarrier is
  not a thing anyone built.

## Shape of the code

(Interpolation is linear in the warped INDEX, not in volts: any bound on a
lookup's error takes each segment's midpoint in u. `interpBound` does.)


    source/Valves.{h,cpp}   Koren's table and law, the operating points, the three
                            stage solvers (preamp, single-ended, push-pull). Double.
    source/Chain.{h,cpp}    the warped tables, Tables::Update (re-solve only what a
                            setting touches), Evaluate (the shader's chain on the
                            CPU), Normalise.
    source/Shaders.cpp      the library (lookup, chainOut), the describing-function
                            pass, the display pass with Show Curve.
    source/Valve.{h,cpp}    the plugin: parameters, uploads, two passes. `Library`
                            is every uniform kLibrary reads, the describing pass's
                            key, compared with memcmp (a static_assert holds it
                            free of padding).
    source/Controls.*       0..1 host parameters to physical units.
    source/GLState.h        `HostGLState` (v0.1.1): the fleet's, cut to what this
                            plugin touches. Declared first in InitGL, ProcessOpenGL
                            and DeInitGL: units 0-2 and the active unit, program,
                            vertex array, array buffer, both framebuffers, viewport,
                            clear colour, the unpack buffer, alignment, row length
                            and skips put back on every return; blend, depth, cull
                            and scissor off while the passes draw.
    source/Diag.{h,cpp}     the log file. `diag::init()` only switches logging on;
                            the folder (mkdir(2), never a shell), the file and the
                            build line are made by the first line logged, InitGL's.
    source/ArenaPresets.*   the fleet kit's installer, vendored (v0.1.1): Resolume's
                            preset folder, once per process, only inside Arena or
                            Avenue. `cmake/ArenaPresets.cmake` embeds the XML.
    presets/arena.json      the six Arena presets, written by hand (no Preset
                            control to generate them from); presets/arena/ is the
                            XML the kit builds from it, committed.
    tools/vatest/           the harness. It restates Koren, the circuit and the
                            control laws itself and never reads them from the plugin;
                            it reads only the tables' geometry, for its bounds.

## The traps actually hit

- **An index above 2048 rounds twice as coarsely as one below** (float ULP 2^-12
  against 2^-13), so an odd stage looked up at ±d is not exactly odd on the GPU.
  That is the floor `--harmonics` holds a matched pair's H2 under (6e-6; measured
  4e-8).
- **Koren's LOG(1 + EXP(z)), written as he writes it, loses the 1's rounding**
  against a small softplus. The plugin uses log1p; the harness's restatement
  keeps Koren's form, so `--model` holds them together to a bound derived from that
  rounding (X·1.1e-16/L), not to a flat 1e-12 that failed at 1.8e-11 near cutoff.
- **An EL34 at 450 V idling at its full rating is a few volts above Koren's
  cutoff knee**, where gm is still convex: one valve driven hard out-steepens the
  idling pair. The first `--crossover` claimed a hot pair "peaks at the centre"
  and failed; it was the claim that was wrong. The check now measures the notch's
  depth (centre slope over its neighbours') at five biases against the model, and
  that the notch fills monotonically.
- **A tolerance as big as the thing measured passes anything.** At 0.1 V of grid
  swing, H3/H1 was 5.7e-5 with a tolerance of 8.5e-5. Drive went to 0.3 V and
  `--harmonics` now refuses any tolerance over a quarter of its value.
- **A units slip made `--dg` 100× looser than intended** (an extra 1/Drive in the
  table term). After the fix its tolerance is dominated by a conservative float
  term — 64 ULPs of 1.0 per channel over a 0.01 carrier — and the measured error
  is ~1 % of it; the check is still 300× tighter than the 48 % effect, and the
  bypass control fails it 241×.
- **A wall clock over 60 identical frames measured 36 µs at 4K**, which no GPU can
  shade; the driver was overlapping or eliding them. `--bench` now times each
  frame with a GL_TIME_ELAPSED query and reads a pixel back between frames.
- **An unbound sampler is a warning on every frame in Apple's GL** ("unit 2 ...
  unloadable"). The describing-function buffer is allocated in every mode (66 KB)
  so the display's `Tables` sampler always has a real texture.
- **Show Curve draws over its own border**, so a curve crushed to black lights row
  0. `--curve` first ignored the border rows and reported 56 px of disagreement.
- **Re-solving the tables cost 28 ms**, a visible stall while dragging Bias. Each
  node's Newton now starts from its neighbour's answer, solving outward from rest:
  9.6 ms for a whole chain, ~3 ms a row, and only the rows a setting touches.
- **This shell's `grep` and `head` are ugrep** in the interactive profile; scripts
  under `/bin/sh` are unaffected. Use `/usr/bin/grep` in one-off commands.
- mutate.sh needs each target to occur exactly once: the lerp `l + t * ( r - l )`
  is in two functions, so the GLSL lookup mutant is the `2048.0` instead.

### Found for v0.1.1

Each was a real defect, and each has a check that fails on v0.1.0's code.

- **A host's bound pixel-unpack buffer makes the effect draw nothing.** With one
  bound, every CPU pointer handed to `glTex*Image` is an offset into the host's
  buffer: InitGL's table allocation and every row upload failed, the
  describing-function buffer could not be made, and nothing was drawn, silently.
  Its row length and skips would shift the tables too. **`HostGLState`
  (`GLState.h`) wraps InitGL, ProcessOpenGL and DeInitGL**: no unpack buffer,
  alignment 4 and no row length or skips while drawing, the host's put back after.
- **The rest of the host's state was left changed.** Every `ffglex::Scoped*`
  clears its binding to 0 rather than restoring it, so a frame left no program, no
  texture on units 0-2, unit 0 active (the host had 3) and no vertex array, and
  binding the host's FBO for the display left its READ framebuffer at the host's
  draw target. InitGL's quad left no vertex array or array buffer; the table upload
  left GL_UNPACK_ALIGNMENT at 4; `PassBuffer::Clear` left the clear colour at
  transparent black. And a host's additive blend added the describing-function
  table to the last one (Composite moved by 0.135), its scissor clipped the
  picture, and both faces culled drew nothing. `--glstate` dirties all of it and
  compares state and picture: v0.1.0 failed 18 of its 20 checks.
- **The constructor ran a shell.** `diag::init()` ran `mkdir -p '<path>'` through
  `std::system()` on the process's first constructor: 4.0-6.0 ms, and a quote in
  `$HOME` or `VALVE_LOG_DIR` ended the shell's quoting, so no folder and nothing
  logged, ever. Arena 7.29 instantiates the next plugin while it deinitialises the
  last on another thread, and deletes the SDK's prototype mid-instantiateGL behind
  a slow constructor. Now `init()` only switches logging on and the first line
  logged (InitGL's) makes the folder with mkdir(2), names the file and writes the
  build line. The one thing the constructor may still do to the disk is
  `installBundled` (the presets), only inside Arena or Avenue; its logger
  (`presetLog`) calls `diag::init()` itself so its line is not lost. `--construct`
  times the FIRST constructor in a child process (`--construct-probe`, internal),
  under a plain folder and a quoted one: 12-35 µs against a 1 ms budget.
- **The describing-function pass ran on every draw**: 64 chain evaluations on each
  of 256 × 65 texels, as much as the rest of a Composite frame several times over,
  and ~150 ms a draw on Apple's software renderer, for a result that only moves
  with the settings. It is now keyed on `Library` (every uniform kLibrary reads) and
  marked stale by a row upload, InitGL, DeInitGL and its buffer's first
  allocation. The key is compared bit for bit with memcmp: a -0 against a +0 costs
  one redraw, a NaN would redraw every frame, and padding would be read as
  garbage, so a static_assert holds `Library` to its members' sizes.
- **`GL_SAMPLES_PASSED` tells the passes apart with no test hook.** The display
  draws W × H fragments and the tables pass 256 × 65, so one sample query round
  ProcessOpenGL says whether the pass ran. `--cache` counts it; nothing in the
  plugin knows it is being watched.
- **Apple's software renderer drifts one float ulp over a session.** It shades a
  15 × 9 px block at the origin, colour only, up to 5.96e-8 differently in a
  long-lived session than in a fresh one at the same settings, with the cache or
  without it (the pre-cache plugin gave the same 11 steps at the same value). So
  `--cache` allows one ulp of 1.0 there, and only there; a stale table is 1e-2 or
  more (its two trial mutants: 0.0214 and 0.559).

## Verified (2026-10-04, M4 Max, macOS 26.4.1)

`tools/verify.sh` passes: see README "Status" for the numbers. In short: gains to
five figures against small-signal theory for 4 preamp and 8 power configurations;
the knee ratio and position; H2/H1 and H3/H1 against Taylor; matched-pair H2
cancellation and mismatch linearity; crossover's centre slope and notch depth;
Y/C hue and describing function; Composite DG and luma shift; polarity; identity;
the GPU against the CPU's run of the tables, and the tables against the harness's
independent valves; the overlay; the model offline; 8 negative controls; 8
mutants (6 before v0.1.1); 24 live controls; universal bundle; oxbow probe and
selftest.

### Added for v0.1.1 (2026-11-29, same machine)

`tools/verify.sh` green against a fresh universal build, the oxbow and Arena presets
steps included. Run with v0.1.0's code, each new check fails.

- **Construct** (offline, no GL): the first constructor 12-35 µs (budget 1 ms), no
  log folder after two constructors; the first line logged makes it after the build line,
  under `logs` and under `it's a "log" folder` (v0.1.0: 4.0-6.0 ms, 4 of 6 failed,
  the quoted folder never logged).
- **GL state**, at both rasters and on the software renderer: RGB and Composite,
  five dirty hosts each, InitGL, two frames and DeInitGL hand every item back and
  both frames are the clean host's to 0 (v0.1.0: 18 of 20 failed).
- **Cache**, same three runs: the pass runs once over 8 identical frames in Y/C and
  in Composite (v0.1.0: 8 of 8); a 28-step walk through every control is a fresh
  session's picture at every step (bit for bit on the GPU, one ulp on the software
  renderer); the 6 display-only steps don't run the pass (it ran on 22 of 28).
- **Mutants**: 8 of 8 caught.
- **Bench**: Composite 0.06 / 0.06-0.16 / 0.31 ms at 720p / 1080p / 4K (v0.1.0:
  0.40 / 0.50 / 0.53), Y/C with four chroma stages 0.10 / 0.10-0.25 / 0.38 (v0.1.0:
  0.39 / 0.66 / 0.64): held still, both now cost less than RGB's defaults
  (0.18 / 0.13 / 0.72 in the same run). The new "Composite, Rest moving" column is
  the pass drawn every frame: 0.40 / 0.43 / 0.64.
- **Arena presets**: verify.sh's step, the compiled-in XML is what `arena.json` says.
- **In Arena 7.29 on macOS**, through its REST API: the plugin loaded, all six
  presets are listed and each recalls exactly (`arena_presets.py check`), and each
  was drawn there as a still on a test picture (`arena_presets.py shots`). None was
  checked moving.

### Mutation record (tools/mutate.sh)

| mutant | caught by |
| --- | --- |
| GLSL `2048.0` → `2047.0` in the lookup | `--reference` |
| GLSL `y + c.x / kU` → `y - c.x / kU` (U back into blue) | `--hue` |
| GLSL the Composite table's upper-row lerp `a11 - a01` → `a11 + a01` | `--dg` |
| C++ push-pull `c1.ip - c2.ip` → `c1.ip + c2.ip` | `--crossover` |
| C++ grid divider `rgi + source` → `rgi - source` | `--knee` |
| C++ the knee alignment `knee / sinh` → `knee * sinh` | `--model` |
| C++ the describing pass's key `memcmp( ... ) == 0` → `!= 0` (v0.1.1) | `--cache` |
| C++ `HostGLState`'s `kUnits = 3` → `2`: the host's texture on unit 2 not given back (v0.1.1) | `--glstate` |

## Would this hold on another rasteriser, at another raster?

Every lookup is `texelFetch` at integer coordinates with the interpolation in
float in the shader; no check depends on where a rasteriser's interpolated uv
lands or on a texture unit's filtering. Each tolerance is derived, and every
rendered check runs at 320×180 and 1280×720 and on Apple's software renderer.

- `--gain`: central difference over ±(m + ½) px, m chosen so h ≈ 1 % of the swing
  at any width; tolerance = the model's own curvature over that h + the tables'
  interpolation (from the harness's valves) + the float walked per lookup.
  Raster-independent by construction.
- `--knee`: the knee is put between two pixel centres at ¾ of any width divisible
  by 4; one-pixel slopes, so the curvature term scales with 1/W and is computed,
  not fitted. Holds at both rasters (0.0285 at both).
- `--harmonics`: 40 px a cycle at any width divisible by 40, so the DFT sees the
  same samples per cycle at every raster. The matched-pair floor is the index's
  float rounding (2^-12) times the largest node step, a property of float, not of
  a GPU.
- `--crossover`: one-pixel centre slope and twentieth-of-the-ramp neighbours,
  both against the model at the same pixel positions.
- `--hue`, `--dg`, `--polarity`: patch centres, far from any edge; the hue bound
  is 64 float ULPs per channel through the colour conversions; the amplitude
  bounds are the model's quadrature (64 vs 4096 taps), its 256-node table and the
  stage tables.
- `--identity`: float ULP bounds; the 64-tap sums in Y/C and Composite carry the
  float cosines' own rounding (Σcos ≠ 0 exactly), counted as 96 ULPs.
- `--reference`: a per-pixel bound walked lookup by lookup from the GLSL spec's
  allowance for log (counted generously as 2^-20 (1 + |u|)) and the index's float
  rounding; the tables against the model with the interpolation bound carried
  through each later stage's slope.
- `--curve`: integer box geometry from the viewport; the lit span compared to
  ±1 px (measured 0).
- `--glstate` (v0.1.1): state is compared item by item through the API, which no
  raster changes; the picture against a clean session's at the raster given, to 0.
- `--cache` (v0.1.1): which pass ran is a fragment count, W × H against W × H +
  256 × 65, exact at any raster; the walk compares against a fresh session at the
  same raster, to 0 on a GPU and one ulp of 1.0 on Apple's software renderer (its
  session drift, a trap above).
- `--construct` (v0.1.1): no GL. A wall-clock budget (1 ms, a third of the
  fastest shell `mkdir -p` the fleet measured) against 12-35 µs.
- Not yet run on Mesa llvmpipe (the fleet's Arena gate) or any non-Apple GPU.
  GLSL 4.10 reserved words are grepped for; glslc compiles all three shaders.

## Assumed, not verified

- That Resolume hands FFGL premultiplied colour (the fleet's finding on DXV clips;
  the plugin un-premultiplies and re-premultiplies).
- That Koren's fits are close enough to real valves for the look; they are fits to
  published curves, a few per cent off in places (his 12AX7 gives 0.95 mA at 250 V,
  −2 V where RCA's sheet says 1.2 mA).
- That a 10 ms table solve while dragging Bias is acceptable in Arena.
- That 64 phase taps are enough: for a chain driven into hard clipping, harmonics
  above the 63rd alias into the describing function. `--hue` bounds the 64-tap
  error against 4096 taps at its drive; a fuzz-level chroma chain is not bounded.

## The browser demo (2026-10-28)

`demo/` is <https://valve-demo.stoatworks-labs.com>, built to the fleet's `resolume-demo`
kit rules (`~/Projects/resolume/specs/DEMO-BRIEF.md`) in the 2026-10-28 demo sweep. What a
reader of it must know:

- **The shaders are the plugin's**, all six pieces (kVertex, kLibrary, the tables pass's
  head and body, the display's head and body), spliced by
  `demo/tools/check_shaders.py --write` into `demo/shaders.js` and compared character for
  character. It also fails on a piece it does not list and on a change to the JOIN on
  either side (`TablesSource()`/`DisplaySource()`, InitGL's two stages, plugin.js's copy).
  Both programs compile and link in WebGL2 as spliced (ANGLE on Metal, M4 Max; and
  SwiftShader). Every uniform the plugin sets is active in both.
- **The CPU half is a port, held to the C++ to the bit.** `demo/plugin.js`'s PORT block is
  Valves.cpp, Chain.cpp, Controls.cpp, and Valve.cpp's constructor (names, groups,
  defaults), `currentSettings` and ProcessOpenGL's CPU half, written as `Frame()`, which
  RETURNS each pass's uniforms so the GL code only binds them. `demo/tools/crosscheck/`
  drives the REAL `Valve` class in a CGL context through `scenario.mjs`'s 102 settings
  (every menu entry, sliders across their range and back, the chroma chain in Y/C,
  chains with no preamp, a second raster, ten seeded random settings; the ORDER exercises
  Update's re-solve-only-what-moved keys) and prints the declarations, the settings, every
  operating point, every table row (in full whenever it changes), the normalisation, the
  chain at fixed points, and every uniform of both programs read back with glGetUniform.
  `run.mjs` runs the PORT block through the same. With the plugin's libm calls recorded
  (`libm_record.c`, DYLD_INSERT_LIBRARIES) and replayed into the port (23.5 million; the
  64 cosines of the subcarrier table are folded at build time, fall back to V8 and still
  agree) and the C++ built `-ffp-contract=off`, all 36,611 lines are identical. On V8's
  own Math every table float, warp and uniform is still identical; the CPU's doubles
  drift by a few ulps, or a few thousand where a Newton solve stops at its 1e-13. The
  arm64 build (fused multiply-adds) hands the GPU the same floats too here; reported, not
  required. About 90 s and ~1.3 GB of node heap.
- **The checks can fail.** Port mutants, each caught by the crosscheck: the input stopper
  68 k → 68.1 k (3,637 lines), the lookup's `trunc` → `round` (1,881), the push-pull
  `c1.ip - c2.ip` → `+` (9,478), BT.601's V 0.877283 → 0.877284 (284), the second preamp
  table built only from three stages (36,317). `left + right` → `right + left` in Slope
  survives, as it must: IEEE addition commutes. One shader character changed in
  `demo/shaders.js` fails check_shaders.
- **Pixels, once, by hand** (not in verify.sh: it needs Chrome). `window.valveDemo.renderer
  .capture = cb` hands `cb` the next frame's input and output as RGBA8, rows bottom-up;
  the input flipped to top-down goes to `vatest --clip`. At 320 × 180, thirteen cases
  (defaults on the scene; Y/C, Composite, mismatch into a single-ended 300B, a cold pair,
  Plate as wired, Unity on a 6DJ8, four stages with Show Curve, Y/C with a chroma power
  pair, Composite with Show Curve, the alpha clip three ways) on headless Chrome's
  SwiftShader: twelve identical in every pixel, the thirteenth (the alpha clip at
  defaults) one pixel one level off on its premultiplied edge. Four of them again on the
  M4 Max through ANGLE Metal: identical. No other GPU or browser has run it.
- **What the page cannot do the plugin's way**, and says: Stages and Chroma Stages are
  FF_TYPE_INTEGER, here dropdowns of 0–4 (the element index IS the integer); the About
  block is not on the panel; the Presets menu is the page's (after the README's curves
  figure); the perturbation hooks are not ported and `Perturb` is sent as 0. It needs
  `EXT_color_buffer_float` (the 256 × 65 RGBA32F describing-function target) and
  MAX_TEXTURE_SIZE ≥ 4097, and stops with a GLError naming either rather than shrink
  anything. A table solve here took 11–22 ms for the defaults' four rows on the M4 Max.
- The status line under the picture is the port's own operating point: the 12AX7's stage
  gain reads −58.9 and the 12AU7's −13.1, the README's `--gain` figures.
- Traps: in this shell's interactive profile `cc` is a shell function (crosscheck.sh
  defaults CC/CXX to /usr/bin); clang turns `std::pow( 10.0, x )` into `__exp10` on
  Darwin, so the recorder interposes it; `log1p( -0 )` is -0, so the replay keys -0 apart
  from +0.
- `stoatworks-backend/resolume-demo/sync.sh` did not list valve when this was written;
  the sweep's coordinator adds it. Re-vendor from there, never edit `demo/vendor/`.
- **v0.1.1's describing-function cache is not ported.** The page still draws the
  tables pass on every frame (`if (frame.needTables)` in plugin.js). Its checks don't
  care: the crosscheck compares the tables, the chain and every uniform the pass is
  given, not when it runs, and still reports all 36,611 lines identical. Nor is
  `HostGLState` (the page owns its context) or the Arena presets (Resolume's menu,
  not a control; the page keeps its own). The crosscheck links
  `demo/tools/crosscheck/arena_presets_stub.cpp` in place of the installer: Valve.cpp's
  constructor calls `installBundled`, and the real one carries CMake's embedded XML.

## Not done

- In Resolume on macOS, only driven through its REST API: v0.1.1 in Arena 7.29,
  loaded, the six presets listed and recalled exactly, a contact sheet of stills
  drawn (`arena_presets.py check` and `shots`). Nobody has watched it in Arena's
  window; `HostGLState`, the quiet constructor and the cache are proven by the
  harness, not in Arena. On Windows the fleet Arena gate passed v0.1.0 9/9 on
  win-lab (Arena 7.27.1, llvmpipe, 2026-10-04); its first run was 8/9 with the
  truncation check SKIPPED until the expectation recorded the two names at exactly
  16 characters as `declared`. The renamed chroma controls (`Chroma Pwr ...`) exist
  because a host gets only 16 characters of a parameter's name.
  v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none.
- No OpenFX port; not in scope for 0.1.1 either. (Released as v0.1.0 on 2026-10-04 with a user guide;
  `StoatworksAbout.h` and `ATTRIBUTIONS.md` are generated by the backend now. The browser
  demo came later, on 2026-10-28: see below.)
- The time-domain mechanisms, each the obvious next version: the **Miller pole**
  (C_in = C_gk + (1 + A) C_gp: a 12AX7 smears to the right, a 12AU7 barely, and
  colour dies first — a blocked linear scan per stage, as clamp does its RC);
  **blocking** (grid current charging the coupling capacitor: a bright object
  darkens what follows it, recovering over the grid leak's time constant);
  **supply sag** with APL; the **output transformer**; a **tone stack** between
  stages (a horizontal EQ).

## Arena-native presets (v0.1.1)

Six presets in Resolume's own preset menu, written by the fleet kit
(`~/Projects/infrastructure/stoatworks-backend/resolume-presets/`): Warm Tube (the
defaults at 0.6 V), High-Gain Fuzz (four 12AX7s at 0.3 V), Crossover Notch (no
preamp, 70 V into the EL34 pair at 5 % idle), Hue-Kept Saturation (Y/C, the chroma
through two 12AX7s at 3 V, no chroma power stage), Composite Overdrive (Composite at
2 V) and Tired Valves (Mismatch 25 %, 3 V). Every one sets Signal, Interstage,
Mismatch, the Luma / RGB group, Output (Fit) and Polarity (Corrected). Ledger keyed
`VA01`.

- **There is no Preset control, so every preset is Arena-only and
  `presets/arena.json` is written by hand.** Edit it, then run
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`,
  which writes `presets/arena/**.xml`. `cmake/ArenaPresets.cmake`
  (`arena_presets_embed(valve_core … VA01)`) compiles that in, so commit both: the
  build needs nothing but CMake. verify.sh's "Arena presets" step runs the kit's
  `build . --check` and fails if the XML is stale; it is skipped loudly when the
  kit is missing (`ARENA_PRESETS_KIT` overrides the path).
- **Choices are written by option NAME** ("Y/C", "12AX7", "Push-pull"), looked up
  in `presets/arena-schema.json`'s stored values, never by position.
- **`keep` (no preset touches them):** Rest Level (a property of the clip: dark
  footage wants 0.15-0.25), Mix, Show Curve and Arena's Opacity. The five that
  aren't Y/C also `leave` the eight Chroma controls, which act only in Y/C. The
  About block is text and buttons: never carried.
- **Crossover Notch's flat step sits at Rest Level**, so at the default 0.3 it
  reads dark. That is the cost of keeping Rest Level out of the presets; the
  page's own "Cold EL34 pair" preset sets Rest 0.5 instead.
- **Against a running Arena:** `arena_presets.py harvest <worktree>` re-reads the
  control list into `presets/arena-schema.json` (redo it when a control
  changes); `check` and `shots` need Arena restarted on the new build, because it
  reads the preset folder once, at startup.
- **The install:** the constructor calls `installBundled` once per process, only
  inside Arena or Avenue. It replaces only a preset it wrote and the user hasn't
  edited, and never deletes one, so a renamed or dropped preset stays on users'
  disks: keep the names stable. `STOATWORKS_ARENA_PRESETS=off` stops it.
  `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the
  kit's `sync.sh`: fix the master, never here.
- In Arena 7.29 on macOS all six were listed, recalled exactly and drawn as
  stills, never watched moving.

## Open design questions

- Should the chroma chain lose its power stage (eight controls instead of six)?
- Should Drive be relative to the first valve's headroom, at the cost of the
  12AU7 swap?
- Is a per-composition "retube" (seeded mismatch pattern) wanted?
- Default Rest Level 0.3 was chosen on one dark clip and the card.
