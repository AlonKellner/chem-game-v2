# TDD 251: The web build, at OFF (Stage 251)

The community area's T-COM-DEPLOY, third part (`docs/roadmap/COMMUNITY.md` §6, `docs/roadmap/TEACHING.md` §8;
R-TEACH-7). The user's order (2026-12-06): installers (Stage 239), the GPU-off tier (Stage 244), then the web build
at OFF. A browser has no compute shaders: the page draws the room flat (Stage 244), and its instruments read on the
CPU. **Artifacts only**, as for the desktops: nothing is published (no Pages) until the user chooses.

**No behaviour of the game moves**: every digest, record and session is as it was. The host prints, rather than
reports as an error, that it has no RenderingDevice (since Stage 244 that is a tier, OFF), and its `--smoke` line
says that a malformed bench was refused.

## The design

- **The extension as a side module of Godot's threaded web template** (`web_dlink_release.zip`: Emscripten 4.0.20,
  wasm32, shared memory up to 2 GB). Read from the template itself (its main module's memory import: shared,
  32-bit). The game runs threads (the stepper, a supply's picture captured apart, the tutorial's tester), so the
  threaded template, and the page must be cross-origin isolated.
- **The build** (`native/CMakeLists.txt`, `if(EMSCRIPTEN)`):
  - every object with `-pthread` (shared memory is all or none);
  - **wasm's exceptions** (`-fwasm-exceptions`): the lab catches exceptions wherever a JSON's shape is refused
    (about 60 places, the C API's included). JavaScript's exceptions cannot sit beside godot-cpp's setjmp, which is
    wasm's (`SUPPORT_LONGJMP=wasm`, Emscripten refuses the two together);
  - **the extension carries its own exceptions' runtime**. The template's main module has none: no `__cxa_throw`,
    no `__cxa_begin_catch`, no personality (it is built without exceptions). CMake builds a throwaway main module
    with the same flags once, so Emscripten's cache holds the PIC `libc++abi` and `libunwind` for wasm's
    exceptions, and links them into the extension (`CHEM_WEB_EH_LIBS`). They are the release's: the debug's import
    `__throw_exception_with_stack_trace` and `__assert_fail`, which the template lacks;
  - the generators (`chem_datagen`, `chem_glassgen`) run on the machine that builds: `CHEM_HOST_TOOLS`, a native
    tree's, built first;
  - a notebook entry's offset is the platform's `ptrdiff_t` (wasm32's is 32-bit: the one narrowing the tree had).
- **`chem.gdextension`**: `web.release.threads.wasm32`.
- **The Web preset** (`export_presets.cfg`): extensions and threads on, the textures for desktops, the PWA on with
  its cross-origin isolation service worker (a host that cannot set the headers, GitHub Pages among them, has the
  page's own worker set them).
- **`tools/package.py --os web`**: the export to a folder, its `.zip`, then two checks:
  - **the imports**: every function the extension imports is exported by the template's modules or by itself
    (`web_unresolved`, reading the modules' import and export sections). A missing one stops a page at its first
    call with "resolved is not a function" (Emscripten's lazy stub finding nothing); the check names it instead;
  - **the smoke**: the page served cross-origin isolated (`serve`), opened in a headless Chromium (playwright,
    WebGL 2 by SwiftShader) with `-- --smoke` given through `GODOT_CONFIG.args`; its console must say the lab
    opened, 30 frames were made, and a malformed bench was refused (an exception thrown and caught: where exceptions
    do not work, the page stops before the line). A picture of the page is kept (`smoke.png`).
- **`release.yml`'s `web` job** (Linux): Emscripten 4.0.20, the generators natively, the extension, Godot's Linux
  editor exporting, the smoke; the artifact `chem-game-web` (the `.zip`, the smoke's log and picture). The workflow
  takes `os` (`macos`, `windows`, `linux`, `web`, or `all`) when run by hand.
- **A tutorial holding the clock shows no kept speed** (found in the page's picture, a fix for every host): the
  readout of the speed the frame's budget keeps (Stage 36) read "keeping 1/infkx" while a tutorial's step waited for
  a gesture, the clock's speed decaying to none. It is not shown while the clock is held, and a speed of none reads
  "0x".
- **`make web-serve`** (`package.py --serve latest --open`): the branch's newest web page fetched, served on this
  machine cross-origin isolated, and opened in the browser; `WEB=` another zip or folder.

## Measured

| What | Value |
|---|---|
| The web job (warm compiler cache) | 2 min: the extension's build, the export, the smoke |
| `chem-game-0.247.1-web.zip` | 15.2 MB (the extension 11.2 MB, Godot's engine 43 MB, both before compression) |
| The page in a headless Chromium (SwiftShader) | the lab opened and 30 frames made about 11 s after the page was asked for; cross-origin isolated |

The bring-up's runs, each fixed in turn:
1. `SUPPORT_LONGJMP=wasm cannot be used with DISABLE_EXCEPTION_CATCHING=0`: wasm's exceptions, not JavaScript's.
2. The PIC exceptions' libraries are named `legacyexcept` in 4.0.20.
3. One narrowing on wasm32 (`lab_commands.cpp`, a notebook entry's offset).
4. The page stopped with "resolved is not a function": the debug libc++abi imported two functions the template
   lacks; the release's, and the imports' check.
5. The smoke's own line names a parse error (the refusal it caught): no error.

## Tests

- ctest `package_self_test`: the Web preset (extensions, threads, isolation), its library's entry, the smoke's
  arguments put into a page's `GODOT_CONFIG`, and a small wasm module's imports and exports read back.
- The release workflow's `web` job: the imports' check and the smoke in a browser, on every run.
- The desktops' smoke lines name the refusal too (a caught exception on each OS).
- `test_flat.cpp`: a tutorial holding the clock, with a frame's budget, shows no "keeping" (it did without the fix).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The extension for the web (CMake), the preset, `chem.gdextension` | done |
| 2 | `package.py --os web`, the imports' check, the smoke in Chromium, `--serve`; `release.yml`'s `web` job | done |
| 3 | The bring-up green on CI; every desktop's package still green | done |
| 4 | Docs | done |

## Open

- **Publishing**: the page is an artifact. GitHub Pages (or another host) is the user's choice; the page's service
  worker makes it cross-origin isolated there.
- **Safari and Firefox** are untested (the smoke is Chromium's). Safari's WebGL 2 and its shared memory are the
  ones to check.
- **A phone**: the page opens, but the screen is laid out for a mouse and 1920 by 1080.
- **The player's files** (`user://`: settings, journals, saves, kept pictures) are the browser's IndexedDB for the
  page's address; exporting a file downloads it.
- **Same bits as the desktops** (R-CORE-3): the web build's sessions are not yet compared with the Mac's records.
- **`dynamic linking + pthreads is experimental`** (Emscripten's warning at the link): Godot's threaded template
  is built that way; it held in the smoke.
