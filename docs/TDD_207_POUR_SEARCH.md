# TDD 207: A hand's pour asks its vessel's law at a few tilts, not forty (Stage 207)

The roadmap's T-LIQ track, the cost of a strong pour that Stage 174 left open (`docs/TDD_174_DROPS.md`, Open: "A
strong pour is dear on the GPU"). **No behaviour changes**: the lab's law, its steps and every digest as they were; a
hand's pour as Stage 174's to within a ten-thousandth of a degree of its tilt.

## The request

The user, 2026-12-05, at Stage 174's sign-off: "GPU cost after landing"; then "Proceed with the GPU cost stage".

## What was found

| Phase | Work | State |
|-------|------|-------|
| 207.1 | The cost measured on main: where a pouring frame's time goes | done |
| 207.2 | A hand's search for its tilt from where it was a moment ago, closed in on by false position | done |
| 207.3 | Its test: the tables a frame of a hand's pour builds | done |
| 207.4 | Docs; the commit gate, the pre-land; the user's look | done: signed off by the user (2026-12-05: "Approved, land when appropriate, and proceed with layered pouring"); the hand's cases under the sanitizers (6 of 6); the uncached lab check left to main's verification (the machine at a load of 40: 120 of 1,076 entries in 45 minutes; CI's full gate on the pre-land sat 31 minutes queued behind 14 runs) |

- **It was not the GPU's.** `make pass-cost` on main (Apple M3 Pro, the machine at a load of 50): the pour 39.2 ms a
  frame, the 90 frames after it 39.4, settled 5.4. The headless run, which draws nothing, took 36 ms a frame there
  too. On the CPU alone (the cost play through `Ui::frame`, timed by mark): the lab's frame 31 ms while poured and 28
  after, 0.7 settled; the scene's composing 3 ms throughout. The pass's own frames (`OpticsFrames` over the screen,
  every twelfth pixel): no pixel's history started again, some 150 of the 14,400 sampled traced their beams again a
  frame (the stream and what it lands in), as before Stage 174.
- **What the time was**: a profile of the frame (`sample`, 15 s): 7,150 of its samples in one path, `Ui::Impl::
  hand_frame` → `Lab::pour_tilt` → `contents::plain_pour` → `contents::below`. A hand's pour asks the tilt its
  vessel's law gives the rate it means, every frame (Stage 174); `pour_tilt` halved its way there forty times, and
  each tilt asked built the vessel's volumes at that tilt afresh (`plain_pour`'s table, the volume under 129 levels,
  each an integral of the turned vessel; kept for the last four tilts asked): some 5,300 integrals, 30 ms, a frame.
  `pour_starts` did the same once, at the press. The lab's own law at the vessel's tilt, one table a frame as the
  hand turns it, is the pour's and stays.

## What was done

- **`Lab::pour_tilt(id, ml_s, near)`**: the rate rises with the tilt, so the tilt that gives it lies between one that
  lets no more run and one that lets more. From `near` (the tilt it gave a moment ago: a hand's plan changes little
  in a frame) it steps out to such a pair, then closes in by false position (Illinois's rule: the end kept twice has
  its value halved; a halving where a cut would not move), to a millionth of the full tilt (Stage 174's forty
  halvings: a trillionth). The same law asked, at four or five tilts a frame. The hand keeps what it was given
  (`Ui::Impl::aim_tilt`) for the next frame.
- **`Lab::pour_starts`**: sixteen halvings (a 65,536th of the full tilt, a seventh of a thousandth of a degree), and
  the tilt on the side at which nothing leaves yet: given the other side, a hand at its pouring place let its first
  liquid go at once, where its plan should (the test that lets go there before anything runs found it).
- **`plain_pour`** keeps its last eight tables, not four, so the step's own at the vessel's tilt and the tilt the
  search began from stay while it looks; `contents::pour_tables_built()` counts the tables built.

## What was measured

- `ui: a hand pouring asks its vessel's law at a few tilts a frame ...` (new): a full bottle poured by hand, five
  seconds and let go: 18 tables at the press, 4.4 a frame held (9 at the most), 5 at the most let go. With Stage
  174's search put back for the run: 42 at the press, 32.3 a frame held, 42 at the most; the case fails there.
- `ui: a hand's pour takes five seconds ...` and `ui: a hand goes to its pouring place ...`: as at Stage 174: 240.9
  mL, the first out at 0.53 s, the most 99.5 mL/s at 2.56 s; 30 mL, 12.15 at 2.56 s; turning and moving as smooth.
- **The CPU** (the cost play through `Ui::frame`, the machine at a load of 52 to 57: settled 1.2 to 1.3 ms a frame
  there, 0.7 at the first measure): the lab's frame while poured 63 ms before (on the same loaded machine), 17.5 with
  the search from `near` to a billionth, 13.3 to a millionth; after it 58.7, then 13.5. A profile: the hand's share
  of the frame 1,470 samples where it was 7,150; what is left is the lab's own law at the vessel's new tilt (its view
  and its step) and the screen's.
- **The GPU** (`make pass-cost`, the window, a load of 53): poured 14.7 ms a frame (39.2 on main), the 90 after 14.3
  (39.4), settled 5.1 (5.4), stirred 8.9; Stage 174 measured 14.1 for the pour of the stage before it, at a third of
  its rate. **A command's hold at one tilt** (Stage 174's 92 to 115 ms, on a build before Stage 187): 13.3 to 14.1 ms
  a frame now, settled 5.2 (`build/zz/steady.json`, the play of TDD 174's Open, not kept); its CPU 1.8 ms a frame,
  its scene 6 to 7.5. What a pour costs on the GPU now is its own pixels': the stream and the liquid it lands in.

## Open

- **A frame that turns a vessel builds one table at its new tilt** (129 integrals, about 0.7 ms on a quiet machine),
  in the lab's view and its step: the law's, at every tilt a hand gives it. A table over tilts as well as levels,
  built ahead, would make it a lookup, but its levels would be read between tilts as well: the lab's law, every
  digest of a pour at a tilt, would move by that much. Not taken here.
- **The search's tilts are each a table built for one question**: a one-off level for a volume (some ten integrals,
  not 129) would make each a tenth as dear, but would be the law worked out a second way, not read from the table
  the step reads. Not taken: the frame is the pour's own now.
