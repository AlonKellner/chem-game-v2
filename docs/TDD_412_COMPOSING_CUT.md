# TDD 412: an upright vessel's level line read once, a long run hashed by words

GAME_SPEC §19 (the performance budget, R-GPU-5: 120 fps), §12.2 (a body's signature); the roadmap's T-GPU-5. TDD 407
§1 left two experiments whose waiting frames stood at about 12 ms with the governor's budget at its ceiling:
activity series and ammine. This stage asks what those frames are made of and takes what changes no picture.

## 1. The two waiting frames

Each pass waited for (`make pass-times`, the census play, ungoverned), the waiting mark, ms:

| | screen | corners | lean | full | apart | meter | sum | listed pixels |
|---|---|---|---|---|---|---|---|---|
| activity series | 1.23 | 0.63 | 0.84 | 0.43 | 3.83 | 0.80 | 9.59 | 44 |
| ammine | 1.20 | 1.23 | 2.05 | 3.18 | 3.69 | 0.78 | 40.03 | 4,098 |

The governed census (TDD 407 §4.2), activity series' waiting: the rays' budget at its ceiling (300 thousand) at almost
every frame, the frame 11.5 ms (median), its CPU part 0.1 / 4.9 / 0.1 / 0.9 ms (the game's frame, the scene composed,
the pass sent, the list painted). The governor lowers the budget only where a cut shortens the frame (Stage 216's
judge), and a cut did not: the frame is not the rays'. It is the CPU's composing beside a GPU of some 8 ms, the two
overlapping (Stage 293).

Ammine's is another frame: its corrections (4,098 listed pixels, 71 thousand jobs a frame) are what the governor holds,
and its waiting frame is at its budget's. It is not this stage's.

## 2. What composing activity series' waiting does

`chem_tool study compose` (Stage 312) on the census play, the machine's sampler (`sample`, a millisecond) over 60 s,
the samples in composing (`Ui::optics`) by what they were in:

| | share of composing |
|---|---|
| `contents::cut`, from the sediment's search (`settled_made`, `lying`) | 26 % |
| `fnv`, hashing the vessels' rows (with its store's `memcmp` and copies) | 29 % + 6 % |
| `glass::Vessel::level` | 13 % |
| the rest (the scene's bodies, the images, the probes) | 26 % |

At every lab step a test tube's metal dissolves or its copper grows: what lies in it changes, so its sediment's lie is
found again, and its liquid's rows change, so they are hashed again.

- **The sediment's search** finds the peak whose heap holds the sediment's bulk: some fifteen trials, each a heap whose
  flat section is found by 48 cuts, each cut 385 points along the level's line, 80 to find its ends and 97 for its
  area, each reading the section's radius at the point's height. In an upright vessel the line is level: every point is
  at one height.
- **The rows' hash** (FNV-1a, a byte at a time, each byte waiting on the last byte's multiply): a set's rows are 16 KB
  and its long wave's 12 KB, hashed for its signature (`IDS` y) and again for its light's tag (Stage 281). Stage 312's
  store (the bytes each hash was made of, compared and copied) answers only where they stand still.

## 3. The changes

- **The level line read once** (`contents::cut`, class A): upright (the turn's sine exactly 0), the line's height and
  its radius are read once; x goes one way along the line, so the inside is one stretch, whose first and last points
  are found by halving among the same 385 points the walk reads. The same values, to the bit; `cut(…, walked)` reads
  every point, as before, for the tests.
- **A long run hashed by words** (`optics_scene.cpp` `fnv`, class B): a run of 1 KB or more is hashed eight bytes at a
  time in four lanes (xxHash64's round and mix, from the hash it goes on from); shorter runs stay FNV-1a. Stage 312's
  store is gone: hashing now costs less than comparing and copying did. A hash here is asked only to be equal where its
  bytes are (a tag of 20 bits, as before); words are read little-endian on every target, so a run's hash is the same
  on the Mac, Linux and the web.

Composing a frame (`chem_tool study compose --still`, the census play, millions of instructions a frame):

| | waiting | acting |
|---|---|---|
| before | 39.45 | 25.08 |
| the line's radius read once | 31.75 | 24.75 |
| and the run hashed by words | 27.69 | 24.27 |
| and the stretch found by halving | **22.51** | **24.20** |

The host's clock, the same runs (this machine under other sessions' load): the waiting frame's median 4.91 → 2.52 ms.

The other experiments composing most (`--still` reads every share-of-a-frame reader at its most: their waiting is
overstated beside the census's, TDD 401 §5), waiting, millions of instructions a frame: ammine 94.9 → 85.1, ksp 116.4
→ 105.5, redox titration 102.7 → 93.5.

## 4. On the GPU

(to come: activity series, governed, turn about against the build before, `LAB_412_OLD=1`, a switch not kept)

## 5. Tests

- `test_contents.cpp`, "an upright vessel's level line read once is its every point read, bit for bit, in every piece
  of glass" (Stage 412): every offered piece, turns 0 and -0, 205 levels from under its floor to over its brim: every
  field of the cut the same bits as the walk's.
- The pass's digest (`make pass-ab BASE=HEAD WHOLE=1 PICTURE=1`): 228 marks of 13 plays; in double precision every
  mark the same bits. In single precision the bench's marks from its infrared mark on moved (55 of 32,400 pixels, 7
  over 1 on the eye metric, none visible): that mark is not the same from one run to the next of one build (§7).

## 6. Records

No session's, experiment's or verification's record moves: the cut is the same bits, and a tag is read only as equal
or not.

## 7. Open

- **The bench's infrared mark in single precision is not reproducible** (`chem_tool study pass --only bench`): one
  binary of main's source gave two digests over five runs, and another with its environment 5 KB longer; the build
  before's whole tree a third. Double precision is the same at every run. Locals set to a pattern
  (`-ftrivial-auto-var-init=pattern` on `optics_single.cpp`) did not make it so: not a local of the single build left
  unset. Until it is found, a class A change is held to double precision and to single precision's other marks.
- Ammine's waiting frame is its corrections' (§1).
- What is left of activity series' composing: `glass::Vessel::level` (13 %), asked of each vessel by the scene, the
  drawn item, its light and its bubbles.

## 8. Phases

| Phase | What | State |
|---|---|---|
| 412.1 | The two waiting frames, pass by pass | done (§1) |
| 412.2 | What composing activity series' waiting does | done (§2) |
| 412.3 | The level line read once; a long run hashed by words | done (§3, §5) |
| 412.4 | On the GPU, turn about | |
| 412.5 | The user's look | |
