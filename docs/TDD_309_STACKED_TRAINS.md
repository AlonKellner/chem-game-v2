# TDD 309: stacked trains (Stage 309)

The user asked on 2026-12-08 for a stage's whole path, done to landed, to be faster ("Let's try all of those ideas"),
and to "prioritize reducing CI resource usage waste and not just merge speed, both are important". This is the fifth
of Stages 305-310.

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. What was found

- **A land queued while a train runs waits for the whole of it.** Over `land/queue.log` and `land/train.log`
  (2026-12-07 and 08, 31 trains): of 33 lands queued, 22 were queued while a train was under way, and those waited
  0 to 65 min (mean 21 min, median 11) before their own train was made; 463 min in all, every minute of it before
  their own gate began.
- **Trains seldom fail.** One of the 31 failed (9ff0a829a, halved); none was refused at its push.

## 2. The design

- **A second train stacked on the first** (`train.conduct_once`, `LAND_STACK=1`): while a train's gates run (on a
  thread, `Gating`), the conductor looks at the queue every `LAND_STACK_POLL_S` (15 s). The branches queued since the
  train was made are made a train on its tip, in its own scratch worktree (`.claude/worktrees/train2`), and gated at
  once on its own branch (`land/train2`: preland.yml's runs are one per ref, so the two run side by side).
- **It lands after the first.** The first lands as before; then the stacked train is settled on main's new tip (the
  first's), its gates waited for, landed or failed (halved) as any train.
- **It is unstacked where the first does not land** (`unstacked`): its gates halted (`gates`' `halt`: CI's wait
  ends), its CI run cancelled, its branches queued again ("queued", with a hint) for the next train. This is the CI
  waste a stack can cost: a run cut short at most once a failed train (one in 31 above).
- **One stacked train at most.** The branches queued while both run wait for the next, as before.
- **CI's states** (`ci.train_states`): a land's gate starts from the newest passed runs of `land/train` and
  `land/train2` both (`TRAIN_REFS`); gate.yml's "the branch's states" leaves out both train refs (their states are
  the trains'). A stacked train's own stages, the first's among them (its commits since main), bring their pre-lands'
  states as before.
- `LAND_STACK=0`: one train at a time, as before.

## 3. Tests

- `tools/train.py --self-test`: a stacked train made while the first runs, gated on `land/train2`, landed after it
  with the first's tip as its base; the first failing, and the first passing but not landing: the stacked train's
  wait halted, its CI run cancelled, its branch queued again, the first settled alone.
- `tools/ci.py --self-test`: train states from both refs, the newest two of them by time.

## 4. Measured

- The waits above are what a stack takes away: a land queued while a train runs is gated within 15 s, not when the
  train ends.

## Open

- A stacked train's local fast tier runs beside the first's: two fast tiers on the host at once, each within the
  slots (`tools/slots.py`).
- `.claude/worktrees/train2` builds cold the first time (the shared compiler cache serves most of it).
- Measure the stacked trains' waits and their cut runs once a few days of lands have gone through.
