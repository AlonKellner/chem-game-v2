# TDD 1385: a plan works a source out once, and GitHub is asked through one reader

Tooling only: no behaviour of the lab, no test and no limit moves. No key of the result cache moves.

## The plan

A gate's build job makes the plan (which entries run, on which shard) before any shard starts, so each second of it is a second of
the gate. By the hour, the plan step's median went from about 1.0 min (until 2026-12-23 07:00 UTC) to 2.0 to 2.8 min (since 12:00). In
the game train of 12-25 (run 51773735485) two stretches of it said nothing: 86 s choosing the entries and 26 s dealing them out.

A profile of the plan on the Mac (3,903 entries, on `build-core`) found the same work done again and again:

- **A source's closure** (`impact.py Deps.closure`: the hash over its headers' contents) was asked for 537,673 times, once for each
  source of each entry's key, and worked out each time: 472 of the profile's 641 s. It is now kept by source, and by whether the
  source's own text is in it (Stage 919). A `Deps` lives for one plan, whose tree does not change under it.
- **The libraries a binary links** (`gate_cache.py linked_libs`: `otool` or `ldd`, then a search of the build tree) were asked for
  3,430 times, once an entry, for the few binaries there are: 145 of the 641 s. Now once a binary, by its path, time and size.

(The profile's own cost inflates both; the measured times are below.)

Measured on the Mac, the same tree and the same 3,903 entries, one after the other with no profiler: 388 s before, 27 s after. The two
plans are the same in entries, shards, order, costs and binaries. Of their 3,589 keys three differ (`references`,
`references_self_test`, `workflow_imports`): their `reads:` labels take in `tools/`, whose two changed files were put in the tree for the
second plan. Every other key is the same.

On a runner the two stretches were 112 s, so that is the most the plan step can win there. To be read off the first gates after the
land.

## GitHub through one reader

On 2026-12-25 at 11:47 UTC GitHub refused the Mac's reads, and every session and the conductor stood off until 12:03. Two minutes
before, a session's own measuring script had read about 390 job lists straight from GitHub, past `tools/ci.py`, whose pace and cache
every session shares (Stage 626). The hourly quota was not used up (4,216 of 5,000 left), so the cause is probably GitHub's limit on
bursts; it is not proved. GitHub's first refusal set a wait of
60 s; the conductor, which asks on in a wait, was refused five times more by 11:48:16, and each doubled the wait, to its cap of 15
minutes (Watch's finding, mended in Stage 1383). Meanwhile a train's verdict was not read, and a gate that had been asked was not seen.

`tools/gh_direct.py check` (ctest `gh_direct`, its self-test first) fails on a Python or shell script of the repository, or the
Makefile, that calls `gh` or GitHub's API address outside `tools/ci.py`. `ALLOWED` holds the eight kinds that stood before it, all
downloads or changes; one no longer used fails too, so the list only shrinks. The three reads it found (`impact.py`'s fetch,
`smooth_blame.py`, `package.py`) go through `ci.py` now.

Not covered: the workflows, which ask with a runner's own token; and a script outside the repository, which is what caused this.
`gh_direct.py check FILE...` judges such a script before it is run, but nothing makes a session ask.
