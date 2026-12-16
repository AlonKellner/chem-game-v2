# TDD 392: a train saves its build's compiler cache (Stage 392)

**Replaced by Stage 543:** GitHub gives a run its own branch's caches and main's alone, so what is saved here was read by
`land/train` and never by a stacked train or a branch's gate. The objects go by artifacts now.

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): a train's CI beyond its floor. This stage
changes only the tools. Every digest, record and session is as it was.

## 1. What was found

A train's build is on its critical path: every shard waits for it. Most of a game train's compiles missed the
compiler cache:

| Train (run) | Restored cache | Build | ccache hits of compiles |
|---|---|---|---|
| 12-09 23:03 (48426621702) | `ccache-linux-20261209-5` | 9 min | 156 / 423 |
| 12-10 01:07 (48445792392) | `ccache-linux-20261210-0` | 11 min | 57 / 428 |
| 12-10 08:33, 383 (48505681241) | `ccache-linux-20261210-0` | 8 min | 57 / 428 |
| 12-10 08:20, 384, tooling (48503669168) | `ccache-linux-20261210-0` | 8 min | 57 / 428 |

- **Why trains miss.** Since Stage 308, main saves its compiler cache once in four hours a tree, not at every land
  (1.4 to 1.9 GB a save; the repo's caches hold 10 GB). A train restores the newest save. A land since that save,
  and the train's own stages, compile again.
- **The tooling train is the clearest case.** It ran from 08:20, and its tree's `native/` was 370's train's (01:07),
  which had compiled all of it. That train saved nothing, and the next save of the bucket after 00:00 was made
  before 370 landed. So 384's train compiled 371 files again.

## 2. The design (`.github/workflows/gate.yml`, the build job)

- **A train saves its compiler cache, its build's alone.** This applies to a `land/train*` ref, the release tree,
  and a build that ran: not a kit taken (Stage 384) and not main's own save.
  - The build step notes when it started.
  - "the train's compiler cache, its build's alone" evicts every entry older than the build (`ccache
    --evict-older-than`). ccache touches what a build hits, and checked on 4.14 here: an entry hit is kept, one not
    hit is evicted.
  - What is left is one build's objects (some 650 MB before ccache's compression; main's tree's 413 objects).
  - It is saved as `ccache-linux-train-<run>-<attempt>`.
- **Everyone takes the newest.** `setup-linux`'s restore-keys (`ccache-linux-`) take the most recently created
  match. The next train, every branch's gate merged with main (Stage 372), and main's gates then build what main is
  now, from what the last train compiled.
- **Main's four-hourly save stays as it was.** It restores the newest too, so it carries a train's objects into
  main's full cache.
- **The cost: one compressed save per train,** some 0.3 to 0.4 GB against the 10 GB limit. The caches held 8.5 GB in
  40 entries at 09:25. GitHub evicts the least recently used: the older train saves, and main's buckets already
  replaced.

## 3. Tests

The workflow is not run by a test here. Its parts:

- `--evict-older-than` keeps what a build hit and evicts the rest (ccache 4.14 on this Mac: two objects compiled,
  both backdated, one hit again, evicted older than an hour: the hit one stays, the other misses);
- the step's condition, read back from the workflow's YAML.

The check is the next trains (this stage's own train builds it first, on the tooling lane).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 392.1 | gate.yml: the build's start; the trimmed cache saved on a train | done |
| 392.2 | after the land: the next train's ccache hits and build minutes against the table above | after the land |
