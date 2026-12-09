# TDD 335: O2 reads a flame's field only from a cone (Stage 335)

Main's verification at 1efd910b1 (run 48130621444), its first to cover Stage 313, failed on Linux's sanitizers in
`lab_tests.refraction.8` and `lab_tests.optics.11.0`. Session Pan found and reported both.

**Bit:** a check's and a test support's fix. No behaviour moves: every digest, record and session stays as it was.

## 1. The causes

- **AddressSanitizer, heap-buffer-overflow** (`optics_reference.cpp`, `check_O2`'s `emitted`).
  - Stage 313 had O2's bound read a flame's field wherever a body's `MORE.y` passed 2.5.
  - `MORE` is each body's own: a bar keeps its ends there, so its `MORE.y` is a pixel row. Such a bar's `MORE.x`, a
    column, was then read as the field's first cell in the images, past their end.
  - The pass was right all along: its `field` is a cone's alone (`more.y > 2.5 && form.x > 4.5`). Only the check's
    copy left the cone out.
  - The Mac's release build read memory past the images unharmed, so only the sanitizers saw it. A bar on the screen
    with a flame is the demo's tripod (`refraction.8`) and the probe's handle and cable (`optics.11`).
- **UndefinedBehaviorSanitizer** (`tests/support/scene_file.hpp:54`): a vector of none read back called `memcpy` with
  its null data.

## 2. The fixes

- `check_O2` reads a field where the pass does: a cone (`FORM.x` over 4.5) whose `MORE.y` passes 2.5.
- The scene file copies a vector's bytes only where it has some.

## 3. Tests

`lab_tests.optics.11.*`, `lab_tests.refraction.8` and the flame files' cases under ASan and UBSan on Linux
(`make remote-check ASAN=1 AREA=lab RE='lab_tests\.(optics\.11|refraction\.8|flame)'`), and the commit gate.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | The check's flame read a cone's alone; the scene file's empty vector | done |
| 2 | ASan and UBSan on Linux: the failing entries and the flame files pass | done (27 entries, run 48151507492) |
