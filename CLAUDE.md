# valve

The picture through a valve amplifier for Resolume Arena/Avenue: `SW Valve`
(`VA01`, effect). Koren's valve models solved on real load lines, chained like a
guitar amplifier (0–4 preamp triodes, an optional single-ended or push-pull power
stage), fed as RGB, Y/C or Composite. C++/GLSL, CMake MODULE → a universal `.bundle`
(macOS) + Windows `.dll`. MIT. Bundle id `com.stoatworks.ffgl.valve`.

Read `AGENTS.md` before touching the valve table (`Valves.cpp`), the table warp or
the chain (`Chain.cpp`), the library GLSL (`Shaders.cpp`) or the parameter enum.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Build: `cmake --build build`
- Install to Resolume: `cmake --install build` (never from `~/Projects`)
- Render the card: `./build/vatest --out /tmp/valve.png --size 1280x720`
- A frame of a real clip: `ffmpeg -ss 2 -i clip.mov -frames:v 1 -vf "scale=1280:720,format=rgb24,format=rgba" -f rawvideo -pix_fmt rgba /tmp/c.rgba && ./build/vatest --clip /tmp/c.rgba --size 1280x720 --out /tmp/v.png`
- List parameters: `./build/vatest --list`
- Set anything by name: `./build/vatest --set "Stages=4" --set "Drive=0.4"` (options and integers by value, sliders 0..1)
- A clip through the effect: `ffmpeg -i in.mov -f rawvideo -pix_fmt rgba -s WxH - | ./build/vatest --pipe --size WxH | ffmpeg -f rawvideo -pix_fmt rgba -s WxH -r 30 -i - out.mp4`
  A `--script` cue line is `frame  Parameter Name  value` (`#` starts a comment), in
  the same units as `--set`; a standard control is linear between keys, an option,
  boolean or integer steps. An unknown name exits 2 before any frame; a partial
  frame at EOF ends the stream with exit 0; a failed render or a reader that hangs
  up exits 1 (SIGPIPE is ignored), never a silent 141.

## Verify
- Everything: `tools/verify.sh` (~5 min: reserved words, no trig in the GLSL, the
  SDK pin, a fresh universal build with no warnings, glslc, the browser demo's shader
  copies and its port's crosscheck, the offline set with `--construct`, every
  rendered check with `--glstate` and `--cache` at 320x180 and 1280x720, the same on
  Apple's software renderer, the mutants, the `--pipe` contract, the sweep, the
  bench, the bundle, oxbow, the Arena presets).
- The physics: `--gain`, `--knee`, `--harmonics`, `--crossover`, `--hue`, `--dg`.
- The machinery: `--polarity`, `--identity`, `--reference`, `--curve`; no GL:
  `--model`, `--names`.
- The host's habits (v0.1.1), GL: `--glstate` (a dirty host, five ways: bindings on
  four units, unit 3 active, a depth test, then an additive blend, a scissor, both
  faces culled, a pixel-unpack buffer with row skips; RGB and Composite through
  InitGL, two frames and DeInitGL: every item handed back, the picture the clean
  host's to 0), `--cache` (the describing pass runs once over 8 identical frames;
  a 28-step walk through every control is a fresh session's picture; display-only
  steps don't run it). Which pass ran is counted with a GL_SAMPLES_PASSED query,
  no test hook. On the software renderer `--cache` allows one float ulp of 1.0
  (its session drift; AGENTS.md), on a GPU nothing.
- `--construct` (no GL): the process's FIRST constructor, in a child process
  (`--construct-probe DIR`, internal), under a plain and a quoted log folder:
  under 1 ms, no folder made, the first log line makes it. Not in `--offline`, so
  CI is unchanged.
- One raster: add `--size WxH` (`--knee` needs a width divisible by 4,
  `--harmonics` by 40). The software renderer: `VATEST_RENDERER=software ./build/vatest --gain --size 320x180`.
- The checks can fail: `--negative` (seven), `--negative-offline` (one),
  `tools/mutate.sh` (eight mutants; v0.1.1 added the cache key's compare inverted
  and `HostGLState` restoring 2 units). `--perturb BITS` runs any check verbosely
  against a perturbed model (bits in `Valves.h`).
- What CI runs: `--offline` (= `--model --names --negative-offline`),
  `tools/check-shaders.sh`, and the rendered checks but `--glstate` and `--cache`
  with `--allow-no-gl`.
- No dead controls: `python3 tools/sweep.py` (24 parameters).
- Cost: `--bench` (GPU timer queries at 720p/1080p/4K, and a table solve on the CPU;
  from v0.1.1 a "Composite, Rest moving" column, the describing pass drawn every
  frame).
- The Arena presets are current: verify.sh's "Arena presets" step runs the kit's
  `arena_presets.py build . --check` (kit path overridable with `ARENA_PRESETS_KIT`;
  skipped loudly without the backend checkout).

## Arena presets
- SW Valve (`presets/arena/Video Effects/SW Valve/`) has six, all Arena-only (there
  is no Preset control): Warm Tube, High-Gain Fuzz, Crossover Notch, Hue-Kept
  Saturation, Composite Overdrive, Tired Valves. Ledger `VA01`
  (`arena_presets_embed(valve_core … VA01)`).
- **`presets/arena.json` is hand-written.** Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, compiled in by `cmake/ArenaPresets.cmake`. Commit both:
  the build only embeds the XML. Choices are by option NAME, looked up in
  `presets/arena-schema.json`.
- `keep`: Opacity, Rest Level, Mix, Show Curve. The five that aren't Y/C `leave` the
  Chroma group. Every preset sets Output (Fit) and Polarity (Corrected).
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a
  running Arena; redo it when a control changes. `check` and `shots` need Arena
  restarted on the new build.
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the
  kit's `sync.sh`; edit the master. The constructor calls `installBundled`, which
  writes only inside Arena/Avenue, once per process, and never deletes: keep preset
  names stable once shipped. The demo's crosscheck links
  `demo/tools/crosscheck/arena_presets_stub.cpp` in its place.

## Notes
- **A stage is a table.** Every valve stage is memoryless, so its plate deviation
  against the open-circuit grid voltage is solved once on the CPU in double
  (`Chain.cpp`), into one R32F row of 4097 nodes per stage kind, chain and channel.
  The GPU looks up, multiplies and adds. Drive, Master, Interstage, Stages and Rest
  Level are uniforms; valve, bias, idle and mismatch re-solve only the rows they touch.
- **The grid is warped**: node i sits at `c + w sinh( ( i - 2048 ) du )`. The centre
  node is the quiescent point and holds exactly 0; `w` is nudged so the
  grid-current knee lands ON a node. `Tables::Evaluate` runs the shader's chain over
  the same float tables in double: the normalisation comes from it.
- **Every read is `texelFetch` and every lerp is written out** in float: a texture
  unit's bilinear weights can be 8-bit.
- **No trig in the GLSL** (verify.sh greps): the subcarrier's cosines are a CPU
  table, and asinh is written out (`asinhSigned`) because the built-in may cancel
  for large negative arguments.
- **Premultiplied in, premultiplied out**: colour is divided by alpha before the
  valves and multiplied back after.
- **The describing pass is a cache** (v0.1.1): in Y/C and Composite it is drawn
  only when `Valve::Library` (every uniform kLibrary reads) differs by memcmp from
  what it was drawn from, or a table row was uploaded; InitGL, DeInitGL and the
  buffer's first allocation mark it stale. A new library uniform goes in `Library`
  (the static_assert on its size fails otherwise), or the cache misses its changes.
- **`HostGLState` (`GLState.h`) is declared first** in InitGL, ProcessOpenGL and
  DeInitGL, so it outlives every `Scoped*` (which clear to 0, never restore). A host's
  bound pixel-unpack buffer turns every CPU-pointer upload into an offset: the
  effect silently draws nothing. A new texture unit beyond 2 needs `kUnits` raised.
- Every host parameter is 0..1 except Stages and Chroma Stages (real integers 0–4).
  An option reads back 0..1 whatever its count: map by element index.
- The About block is LAST. Its `SetTextParameter` returns FF_SUCCESS or no host can
  instantiate the plugin.
- `valve_core` is an OBJECT library: the registration is a file-scope constructor
  nothing references.
- Public repo (`stoatworks-labs/valve`), registered in the fleet: `StoatworksAbout.h`
  and `ATTRIBUTIONS.md` are generated (sync-about.py, sync-attributions.py) -- edit the
  masters in stoatworks-backend, never these. "Commit" = commit **and** push.

## Browser demo
- `demo/` is the page at https://valve-demo.stoatworks-labs.com (Cloudflare Worker
  `valve-demo`, a ROUTE on a proxied AAAA 100:: record -- the zone's custom domains are
  full; deleting the record takes the page dark with a green deploy). `deploy.yml`
  redeploys it on a push to main; by hand: `cf-run npx wrangler deploy`.
- `demo/shaders.js` is GENERATED: after changing `source/Shaders.cpp` run
  `python3 demo/tools/check_shaders.py --write`; verify.sh fails on drift, on a new piece
  the check does not list, and on a change to how pieces are joined.
- `demo/plugin.js`'s PORT block (Valves, Chain, Controls, and Valve.cpp's constructor,
  currentSettings and ProcessOpenGL's uniforms as `Frame()`) is held to the REAL plugin
  class by `demo/tools/crosscheck/crosscheck.sh` (verify.sh runs it; needs node, the
  submodule and a GL context, ~90 s): change the C++ and the port with it. A new uniform
  needs a line in `printer.cpp` and `run.mjs`, or the check never sees it.
- The check replays the plugin's own libm results into the port (`libm_record.c`,
  interposed with DYLD_INSERT_LIBRARIES) and builds the C++ `-ffp-contract=off`; without
  both, V8's Math and arm64's fused multiply-adds move the doubles' last bits.
- Pixels against `vatest`: AGENTS.md, "The browser demo" (`renderer.capture`).
- `demo/vendor/` is the shared kit: never edit it, re-vendor with
  `stoatworks-backend/resolume-demo/sync.sh`.

## Not done yet
- In Resolume on macOS, only driven through Arena 7.29's REST API (v0.1.1: loaded,
  the six presets listed and recalled exactly, a contact sheet of stills), plus the
  oxbow selftest; never watched in Arena's window. On Windows the fleet Arena gate
  passed v0.1.0 9/9 on win-lab (plugin-bench `arena/expect/valve.json`);
  v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none. No OpenFX port.
  The user guide is `docs/USER-GUIDE.md`; the PDF and the site page are
  generated from it by the website's `build_guides.py valve`.
- Time-domain effects (Miller smear, coupling-capacitor blocking, supply sag, the
  output transformer, a tone stack) are not modelled; see AGENTS.md.

## Diagnostics

`source/Diag.{h,cpp}` is a log file only, with no crash handler (this runs
inside Resolume). It records which shader failed to compile and the GL
vendor/renderer. `diag::init()`, which the constructor calls, only switches
logging on: the folder (mkdir(2), never `std::system`), the file and the build
line are made by the first line logged, InitGL's (`vatest --construct`). Don't
add disk or a shell to the constructor; Arena 7.29 deletes the SDK's prototype
mid-instantiateGL behind a slow one. Inside Resolume the constructor does write
the presets (`installBundled`, once per process).

    ~/Library/Logs/valve/valve.YYYY-MM-DD.log
