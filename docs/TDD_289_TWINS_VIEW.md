# TDD 289: a11y_twins' syringe case reads a view it holds (Stage 289)

Main's gate after Stage 278 landed (89aee4b71, run 47837758880) failed on Linux's sanitizers. AddressSanitizer
reported a heap-use-after-free in `lab_tests.a11y_twins.3` (`native/tests/game/test_a11y_twins.cpp`).

**Bit:** a test's fix. No behaviour moves: every digest, record and session stays as it was.

## 1. The cause

`Lab::view()` returns a `LabView` by value. The case looked up the syringe's item like this:

```cpp
const lab::ItemView *air = nullptr;
for (const lab::ItemView &v : ui->lab().view().items) {
	air = v.id == "air" ? &v : air;
}
const std::string square = square_of(*ui, air->id);
```

- **The range-for is safe:** it keeps the temporary view alive for the loop's length.
- **The pointer is not:** it outlives the loop, and `air->id` reads the destroyed view's items.

The Mac's release build read the freed string unharmed, so only the sanitizers saw it.

## 2. The fix

The case holds the view in a local (`const lab::LabView view = ui->lab().view();`) and loops over `view.items`.
The file's other loops over `view().items` use what they read inside the loop, so they are safe.

## 3. Tests

`lab_tests.a11y_twins.*` under ASan on Linux (`make remote-check AREA=lab LSF="test_a11y_twins.cpp" ASAN=1`), and the
commit gate.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | The view held; the file's other loops checked | done |
| 2 | ASan on Linux: the file's cases pass (run 47850686255, 76 s) | done |
