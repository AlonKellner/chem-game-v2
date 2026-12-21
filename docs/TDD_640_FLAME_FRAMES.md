# TDD 640: the flame worker's frames off the stack (Stage 640)

**In short:** a flame's field (`flame_field::Field`, and a table's `Rung`) is 86 KB: a grid and its harmonics. Under
ASan every one a function held, a named local or a temporary, kept its own stack slot, so the functions that read a
flame's field had frames of 87 to 259 KB, against a macOS worker thread's 512 KB. They now write into their caller's
field or a thread's own scratch on the heap, and none passes 3 KB. `asan_frames`' cap for a hand-written function in
the units it reads falls from 384 KB to 64 KB.

No behaviour of the lab changes, and no record does: every value is made by the same arithmetic in the same order.

The Inbox's order (request 61, 2026-12-20, after question 59): "shrink their frames (move the large locals to the heap
or to thread-local scratch) to well under 128 KB, and lower the 384 KB cap to match once they're in".

## 1. What was measured

`tools/asan_frames.py run native/build-core` (the asan tree's flags with `-fstack-usage`, five units, about 20 s):

| Function | Before (Stage 638) | After |
|---|---|---|
| `flame_field::at(k, p, gap)` | 253 KB | under 1 KB |
| `table()`'s per-kind lambda | 173 KB | under 1 KB |
| `at_point` | 172 KB | under 1 KB |
| `look`'s `most` lambda | 87 KB | under 1 KB |
| `soot_under` | 87 KB | under 1 KB |
| the largest in the five units | 253 KB (`at`) | 3 KB (`builtin_optics`' `builtin_def`) |

## 2. What changes (`native/game/src/flame_field.cpp`)

- **Written where it is wanted.** `at_rungs`, `mixed` and `at_point` take the field they write (`Field &f`) instead of
  returning one. `at_rungs` clears it first, member by member (a `Field{}` would itself be a temporary of 86 KB);
  `mixed` writes every member. The public `at` overloads keep their signatures: each makes one named field and returns
  it, so the field is made in the caller's (NRVO).
- **Scratch per thread.** `at_point`'s two ladders' fields, and the two levels a field under a floor lies between
  (`at_gap`, `at`'s body), are `static thread_local std::unique_ptr<Field>`: made once a thread, on the heap. The
  levels are swapped by pointer, not moved. `soot_under` reads through `at_gap` into its own.
- **On the heap, once.** `table()`'s tiled rungs (`tiled`'s result made with `new`, then copied in) and `look`'s
  `most` (once a burner's look) hold their field through a `unique_ptr`.

## 3. Verification

| Phase | What | Result |
|---|---|---|
| 1 | `asan_frames` on the change | 2,411 functions; the largest 3 KB; the planted one named |
| 2 | the cap at 64 KB, `--self-test` | ok |
| 3 | the flame files (`test_flame*.cpp`, `test_flames.cpp`), `make check LSF=` | 48 cases pass |
| 4 | `make gate SKIP_GODOT=1` | ok (838 entries) |
| 5 | the train's full gate: every digest and record | on the train |
