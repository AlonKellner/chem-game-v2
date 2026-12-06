# TDD 239: Packages for macOS, Windows and Linux (Stage 239)

The community area's T-COM-DEPLOY, first part (`docs/roadmap/COMMUNITY.md` §6, `docs/roadmap/TEACHING.md` §8;
R-TEACH-7). Until now the game ran only from a checkout: `make run` in Godot's editor binary, on the extension's
debug template. A player had nothing to install. The user, 2026-12-06, chose this track next and decided:

- **Unsigned now, signing ready**: no paid identity yet. The Mac's app is signed ad hoc, and the workflow's signing
  steps turn on when their secrets are set.
- **The order**: installers first (this stage), then the GPU-off tier (T-GPU-1), then a web build at OFF.
- **Artifacts only**: the packages are a workflow run's artifacts. Nothing is published (no GitHub Release, no Pages)
  until the user chooses.

**No behaviour of the game changes**, except one host argument: `-- --smoke` (below), which nothing passes in play.

## The design

- **Export presets** (`engines/godot/export_presets.cfg`), one for each desktop:
  - **macOS**: universal (Godot's macOS template is universal only, and an arm64 preset asks for a binary it does
    not have), macOS 13.3 or later, a `.dmg`, the app ad hoc signed (Godot's built-in codesign without a
    certificate). The extension is built universal too (`CMAKE_OSX_ARCHITECTURES="arm64;x86_64"`), and
    `chem.gdextension` names it once, as `macos.release`: the export took no library for a universal preset from the
    per-architecture entries, and the app opened without its classes;
  - **Windows Desktop**: x86_64, the game's data inside the `.exe`;
  - **Linux**: x86_64, the data inside the binary.

  Each takes every file Godot does not import (`data/*`, `pictures/*`, `shaders/*.glslinc`) and leaves out the GUT
  suite, its addon and the host's tools.
- **The extension as the release template loads it**: `GODOTCPP_TARGET=template_release`, `Release`, in
  `native/build-release`. The editor that exports loads the debug library, which a package's job does not build: its
  "Can't open dynamic library" lines at the import and the export are expected, and the export needs no class of it.
- **The project imports ETC2/ASTC textures**: the Mac's export refuses an arm64 or universal app without them.
- **`tools/package.py`** (Python: Windows' runner has no make or rsync):
  - it copies `data/` and the shader in (`make godot-data`'s steps);
  - it fetches the platform's export template once: Godot's archive is about a gigabyte, and only the platform's
    files are kept, in a cache;
  - it stamps GAME_SPEC's version into the presets for the export and puts them back;
  - it exports and packages: a `.dmg`; a `.zip` and an `.msi` (WiX 5: per machine, Program Files, a Start menu entry,
    one upgrade code so a new version replaces the old); a `.tar.gz`;
  - on Windows it carries the C++ runtime's DLLs beside the game (the extension takes the runtime as a DLL, Stage
    212), and refuses a package whose binaries name a DLL that is neither the system's nor carried;
  - it **starts the packaged game** headless with `-- --smoke`, from the mounted `.dmg` on the Mac. The host then
    makes 30 frames, says `ChemLab: smoke: <build> opened res://data/benches/lab.json ...` and quits. A package
    whose game does not say so within three minutes, or logs an error, fails.
- **`.github/workflows/release.yml`**: on `workflow_dispatch` and on a push to `package/**`.
  - One Linux job makes the supplies' pictures (`tools/pictures.py`, keyed by the renderer).
  - A job for each desktop builds the extension, exports, packages, smoke-runs and uploads its package as an
    artifact (30 days).
  - Each job keeps its own compiler cache (`ccache-release-<os>-`; the Mac's through `setup-mac`'s tree `release`)
    and the platform's templates.
- **The MSI's version**: an MSI holds 255.255.65535, so x.y.z becomes x.(y / 100).((y % 100) × 100 + z). For
  example 0.239.0 becomes 0.2.3900, and the order holds while z < 100.

## Measured

| What | Value |
|---|---|
| The release workflow's run (47646200496, green) | 26 min: the pictures 2 min, then beside each other macOS 24 min (the universal extension's first build, its cache cold), Windows 6, Linux 3 |
| `chem-game-0.237.1-macos.dmg` | 76.6 MB; its extension universal (x86_64, arm64), the app ad hoc signed |
| `chem-game-0.237.1-windows-x86_64.zip`, `.msi` | 43.7 MB, 36.0 MB |
| `chem-game-0.237.1-linux-x86_64.tar.gz` | 33.4 MB |
| The `.dmg`'s app opened with a window on the user's Mac (M3 Pro, `-- --smoke`, time-limited) | the lab opened and the optical pass opened on the GPU |

The bring-up's runs, each fixed in turn:
1. **The Mac**: its export refused arm64 without ETC2/ASTC textures.
   **Windows**: the package check took Windows' own DLLs (DWrite, SHCORE, msvcrt, uiautomationcore) for missing
   ones; a DLL in System32 is now the system's, the C++ runtime apart.
2. **The Mac**: Godot's template has no arm64-only binary; the preset became universal.
3. **The Mac**: the app had no extension (an empty `Frameworks`), and its game never quit (no lab, no `--smoke`): a
   universal library under `macos.release`, and the smoke run bounded at three minutes.
4. Green on each.

## Tests

- ctest `package_self_test` (`tools/package.py --self-test`):
  - every `res://` file the host and the scenes read, of a kind Godot does not import, is in each preset's
    `include_filter`;
  - the tests, GUT and the tools are excluded;
  - `chem.gdextension` has the release library for each preset's architecture;
  - the MSI's version mapping and the stamped presets;
  - the installer's description is the same for the same files (its components' GUIDs stay fixed).
- The release workflow: each package is made and its game opens its lab (`--smoke`), on each OS's runner.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Presets, `tools/package.py`, `release.yml`, the host's `--smoke` | done |
| 2 | The workflow green on each OS (bring-up on `package/239`) | done (run 47646200496) |
| 3 | Docs | done |

## Open

- **Signing is untested** until the identities exist. Godot's macOS export reads `GODOT_MACOS_CODESIGN_*` and its
  notarization variables, per Godot's docs. The Windows names (`GODOT_WINDOWS_CODESIGN_*`) are unverified. The
  `.msi` is not signed.
- **Intel Macs**: the app and its extension are universal, but only Apple silicon starts it (the runner's).
- **Older Linux**: the package is built on the runner's Ubuntu (glibc 2.39). An older base, or an AppImage, would
  reach older distributions.
- **The GPU-off tier** (T-GPU-1, the next part): a machine without Vulkan or D3D12 still shows a blank bench.
- **The game's build name says 0.23.0** (`chem::SPEC_VERSION`, `chem/version.hpp`, unchanged since Stage 23): the
  packages carry GAME_SPEC's version, but the game's own name for its build, which its files may record, does not.
  Keeping it with GAME_SPEC's version may move records: a stage of its own.
