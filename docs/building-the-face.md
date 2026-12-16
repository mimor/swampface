# Building the face

Everything runs in throwaway containers; nothing is installed on the host apart from Docker. The
image is `tools/docker/face.Dockerfile`: the UNA SDK's `una-setup` Dockerfile (Arm GNU toolchain,
CMake, Ninja, the packer's Python) plus what the TouchGFX Linux simulator needs (SDL2_image, libjpeg,
Ruby and Nokogiri for the text converter). `tools/face` wraps each step in `docker run --rm`.

## Layout

The face is an UNA `Clockface` app in `face/`, started from the SDK's `ClockfaceRetro` example.
It builds against the [UNA SDK](https://github.com/UNAWatch/una-sdk), pinned as the `una-sdk`
submodule. Fetch it once after cloning (a shallow clone, about 250 MB):

```bash
git submodule update --init
```

`tools/face` uses the submodule. `UNA_SDK_DIR` points it at another SDK clone instead, and
without either it falls back to a clone named `una-sdk` beside this repository. Dependabot
proposes SDK bumps as pull requests that move the submodule to the newest commit on the SDK's
`main`; CI runs the unit tests against it before you merge.

The containers mount the SDK read-only at `/work/una-sdk` and this repository at
`/work/swampface`, which keeps the TouchGFX paths in `face/Software/Apps/TouchGFX-GUI`
(`../../../../../una-sdk/ThirdParty/touchgfx`) right both inside and outside the container.
They run as your own user, with `TZ=Europe/Brussels` (override with `FACE_TZ`).

## Commands

```bash
tools/face image     # build the swampface-face-build image (once; ~2.5 min, 2.6 GB)
tools/face test      # host unit tests: formatting, staleness, stats file parsing
tools/face sim       # TouchGFX simulator; also regenerates texts and fonts in generated/
tools/face uapp      # face/Output/Swampface_<version>.uapp, then the ELF sizes
tools/face screens   # docs/screens/<state>.png for each state in face/sim/states
```

`tools/face sim` must run before `tools/face screens`, and before `tools/face uapp` after a change
to `texts.xml` or the fonts: the `.uapp` build compiles the committed `generated/` code but does
not regenerate it.

The first `tools/face test` clones GoogleTest into `_tmp/fetchcontent` and reuses it after that.

What each one runs, should you want it by hand (from the repository root):

```bash
SDK=../una-sdk
docker build -t swampface-face-build -f tools/docker/face.Dockerfile $SDK/Utilities/Scripts/app_packer

RUN="docker run --rm --user $(id -u):$(id -g) -e HOME=/tmp -e TZ=Europe/Brussels \
  -e UNA_SDK=/work/una-sdk -v $(realpath $SDK):/work/una-sdk:ro -v $PWD:/work/swampface \
  -w /work/swampface/face swampface-face-build"

$RUN bash -c 'cmake -G Ninja -S Tests -B build-tests -DCMAKE_BUILD_TYPE=Debug \
  -DFETCHCONTENT_BASE_DIR=/work/swampface/_tmp/fetchcontent &&
  cmake --build build-tests && ctest --test-dir build-tests --output-on-failure'

$RUN bash -c 'cd Software/Apps/TouchGFX-GUI && make -f simulator/gcc/Makefile -j"$(nproc)"'

$RUN bash -c 'cmake -G Ninja -S Software/Apps/Swampface-CMake -B build && cmake --build build'

# One simulator run, headless, in the watch look; stats.json goes straight into the fs root
$RUN bash -c 'cd Software/Apps/TouchGFX-GUI/build/bin && UNA_SIM_LOOK=watch ./simulator.out \
  --headless --script /work/swampface/_tmp/sim/run.txt --out /work/swampface/_tmp/sim/out \
  --fs-root /work/swampface/_tmp/sim/fs'
```

## Simulator states

Each folder in `face/sim/states` is one simulator run: its `stats.json` (if any) is copied into the
run's file system root, which is the face's folder. A state with an `age` file has its `ts` moved
to that many seconds before now, so `fresh` and `stale` stay fresh and stale whenever they run.

| State | File | Shows |
|---|---|---|
| fresh | the example from [stats-file.md](stats-file.md), 4 minutes old | Rank, ring at 32 %, `T12` |
| stale | the same, 3 h 12 min old | the same dimmed, and `3h` |
| missing | none | `NO STATS` and an empty ring |
| malformed | cut off mid-write | `BAD STATS FILE` and an empty ring |

## What only the watch can show

The simulator always reports a 24-hour clock with the day first, has no 256-byte message limit and
no RAM ceiling, and runs on the PC's clock. Check those on the watch.

## Things that are not obvious

- **No TouchGFX Designer.** Designer and its `tgfx` generator are Windows-only, so
  `generated/gui_generated` (the screen layout in `MainViewBase`) is Retro's and stays so. The face
  reuses its clock and date widgets, hides the rest, and builds everything else in `MainView`.
  Texts, fonts and images are regenerated on Linux by the SDK's own converters during
  `tools/face sim`; commit what they write under `generated/`.
- **Text ids.** The texts the generated base uses keep their Retro ids (`TMP_RETRO_CLOCK` and so
  on); only their typographies changed. Removing them breaks the build.
- **Fonts.** `Orbitron-Bold.ttf` and `Orbitron-Medium.ttf` are the upstream static cuts from
  [theleagueof/orbitron](https://github.com/theleagueof/orbitron), under the SIL Open Font
  License (`assets/fonts/Orbitron-OFL.txt`).
- **New source files** go into both `simulator/gcc/Makefile` and
  `simulator/msvs/Application.vcxproj`, and into `face/Tests/CMakeLists.txt` when tested.
  `libs.cmake` picks them up for the `.uapp` by itself.
- **Version.** The `.uapp` version comes from `apps-v*` git tags; without one, or from a git
  worktree whose main repository is not mounted, it is `0.0.0-dev`.
