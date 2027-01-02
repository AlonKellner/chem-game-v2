# TDD 1896: main's walk is judged whole

Tooling only: no behaviour of the lab, no digest and no golden moves. `smooth.yml` walks every experiment for what changes at once (SM1) and was
red in every run that ended from 12-29 to 01-01 (fourteen), whatever it saw. Three causes, found by joining its shards by hand since 12-29:

| Cause | Mend |
|---|---|
| Each shard judged its own files. A walk in parts (Stages 1688, 1748) has parts in other shards, and each was called "no walk" | The shards only walk; one job, `judged`, reads their files as one walk |
| A row "NEW" is one not in `bench/smooth/`, which is made again by hand: rows days old were read as new, and a stage was blamed for them | `judged` says of each row over the record whether main's earlier walks (ten at most, their artifacts) had it as large |
| A shard stopped by its job's limit left files with nothing in them, or none, and only the first was said | Each experiment not seen to its end is named, with why |

**What is red.** `judged`: anything over the record, or not seen to its end. No limit moved: it is what each shard asked. `new-since-the-last-walks`:
what none of main's earlier walks had, "as large" by the record's own measure of worse, and an experiment seen to its end in all of them and not now. The
ledger (`tools/errors.py`) takes a walk where `judged` alone failed as the row it noted; anything else is a new look.

**Found with it: shard 4 was stopped in every walk since 12-31**, at its 150 minutes, with two to five walks under way: boyle and freezing_ideal on 01-01,
beer, carbonate, soap, copper_ore and a part of triiodide before, boyle, carbonate, neutralisation and spectra before that. Nobody had read it, since the
run was red anyway. The shares were dealt by what the walks took on 12-27; they take a third more now (shard 4: 627 minutes of walking for 600 minutes of
its four threads), and twenty walks were cut by limits made from the same numbers.

- `tools/ci/walk_seconds.json` is written again of the walks of 12-31 02:40, 12-31 08:40 and 01-01 14:40Z: the mean; for a walk its limit cut, 1.35 times what it
  was let.
- 26 walks are now past 75 minutes (ten before), so seven long shards and six others (three and eight before), four jobs at once as before.
  By those numbers the longest job takes 180 of its 200 minutes and the others 101 of 150; on a runner a third slower, 180 and 134.
- `judged` names the walks that took over 1.3 times their measure, and `smooth_blame.py seconds judged.json...` writes the measure from what it kept.

**What it costs.** About 1,650 runner-minutes a walk of every experiment, where the last took 1,360: what was cut runs to its end.

**Not mended.** `ksp`'s step 21 takes over three hours by itself (`LIMIT_MOST_S`) and stays cut: its row is in the ledger.

| Phase | What | Test |
|---|---|---|
| 1 | `smooth_blame.py judged`, `fresh` | `--self-test`: a row new, standing, grown, gone for a walk and back; no file, an empty one, a cut one; parts over two shards |
| 2 | the shares dealt again; `seconds` | `smooth_record.py --self-test`: every experiment once, four long walks a shard at most, every shard a job |
| 3 | `smooth.yml`'s jobs; the ledger's cause | `errors.py --self-test` |

On the three walks kept here: run 53153225912's 140 files give 122 rows over the record, 115 of them in the walk of 12-31 08:40Z alone, and seven experiments not
seen to the end, as by hand. What the workflow itself does on GitHub is read at its first walk after the landing.
