# TDD 543: CI's builds share what they compiled (Stage 543)

Looked for at the user's "Approved, land 541 and proceed". T-DEV; corrects Stage 392's and 308's caches.
**In short:** no behaviour of the lab changes, and no record does. A build on GitHub starts from the objects of the
builds most like it, the newest trains', its branch's own, a train's branches', where it started from main's of up to
four hours before.

## 1. What was found

- **Every train compiles for 10 to 16 minutes** before its first test, and a branch's gate the same (2026-12-16: 25
  builds read). Four fifths of it was compiled already somewhere: the builds that started from main's cache hit 64 to
  99 objects of some 500, the same 99 for four branches that share nothing.
- **Why:** main's compiler cache is saved once in four hours (Stage 308), the first build of a slot alone. Stage 485
  landed at 12:36 and changed a header that 402 objects include; main's cache was the build's of 12:09 until the next
  slot's. Every build in between compiled the 402 again, its branch having touched none of them.
- **The trains had them, and nobody could read them.** Stage 392 saves a train's compiler cache for "the next train,
  and every branch's gate". GitHub gives a run the caches of its own branch and the default branch's: `land/train`'s
  were read by `land/train` alone, never by `land/train2`, a branch's gate or a remote run.
- **Checked with the recorded includes** (`ninja -t deps`, each object against the files a diff names): 403 objects
  predicted where 402 were compiled, 257 where 257.

## 2. The design

- **An artifact is read from any branch.** Each Linux build of either tree (a gate's, a remote run's) leaves the
  objects it used as `objects-<tree>-<who>` (`tools/ci.py objects-pack`: what ccache stored or hit since the build's
  start, some 190 MB; two days). WHO is `train` for a train's and main's, else the branch, by whichever ref it ran.
- **Each takes the likeliest** (`objects-take`, in `setup-linux`, after main's cache): the two newest trains', its own
  branch's two newest, and on a train the newest of each branch it carries, as that branch's gate has often compiled
  what the train is about to. ccache keys an object by all it is compiled of: another build's is right or not used.
- What cannot be had (GitHub silent, an artifact gone) is left, and the build compiles it as before. Runs of a fork are
  never read.
- **The trains' own cache saves go** (190 MB each in the 10 GB every cache of the repository shares). Main's four-hourly
  saves stay, for what is older than the trains.

## 3. What was checked

- **Replayed** on the builds of 12-15 13:00 to 12-16 15:30 that compiled (73), the minutes fitted to their misses (1.3
  and 0.031 a miss):

  | Builds | Objects compiled | With the trains' two | And its own, its branches' | Minutes |
  |---|---|---|---|---|
  | trains (23) | 291 | 241 | 191 | 10.3 to 7.3 |
  | branch gates (33) | 381 | 285 | 262 | 13.3 to 9.8 |
  | main's (17) | 341 | 180 | 180 | 11.7 to 7.2 |

- **On the runners** (2026-12-16, the whole release tree as two remote runs of this branch): the first, none to take yet,
  built in 884 s (run 49839249045) and left 179 MB; the second took them and built in 25 s (run 49844056671), its
  `setup-linux` no slower. The upload is 7 to 8 s. A branch's second build is the best case; the table is the usual one.
- **The branch's own gate** (run 49844767733) built on its merge with main and took both runs' objects: 504 hits of
  508, the build 46 s; `gate.yml`'s pack and upload ran in it. Main's own save (the cache held to its size first) is
  first run at the land.
- `tools/ci.py --self-test` (`self_test_543`): whose objects a build of each kind of ref takes; the newest, not its own
  run's, an expired one's or a fork's; one that cannot be had left; GitHub silent, none; what is packed is what was
  stored or hit since, not what was taken and unused, nor the flame fields.
- The scripts: `~/Library/Caches/chem-game-v2/wip/stage-543/`.

## Open

- **543.1** After a day of lands: the builds' minutes and misses against §3, and main's cache saves' size.
- **543.2** The Godot extension's tree (`ccache-ext-linux`) is still main's cache alone.
- **543.3** A branch takes this from its own copy of the workflows: one that has not merged main builds as before.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Found: what the builds compile again, and why | done |
| 2 | The sources compared on real builds | done |
| 3 | `objects-take`, `objects-pack`, the workflows | done |
| 4 | Two builds on the runners | done |
| 5 | Docs: WORKFLOW, this TDD, CHANGELOG, ARCHITECTURE | done |
| 6 | After the land: 543.1 | open |
