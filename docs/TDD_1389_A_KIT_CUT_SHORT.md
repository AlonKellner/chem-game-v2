# TDD 1389: a kit that arrives cut short is fetched once more

Tooling only: no behaviour of the lab, no test and no limit moves.

Main's run 51782841788 (1ccca2135, 2026-12-25) failed on shard 7 with no test run: `gzip: stdin: unexpected end of file`, unpacking the
kit. Shards 0, 1, 2, 3 and 5 unpacked the same artifact, and in shard 7's log the download said it began and nothing more (Watch). So it
is taken for a download cut short; that is not proved.

It is rare. Of 3,202 shards of the trains' and main's runs from 12-21 to 12-25 11:36, one other ended so: shard 5 of run 51084538327, a
train of 12-22, which then read as "CI failed". A failure at this step is not taken for the runner's (`ci.py` `SETUP_STEPS`), since a kit
bad at its source fails there too, so such a train is not run again by itself.

Now `tools/ci/kit_unpack.sh NAME` unpacks the kit in the four workflows that read one (gate, remote, impact, samples). Where that
fails, the kit is fetched once more from the same run, through `tools/ci.py gh`, with a warning on the run's page, and unpacked again. A
second failure fails the job as before, and is still not taken for the runner's. A whole kit costs nothing more.

Test: ctest `kit_unpack_self_test`: a whole kit is not fetched again; a short one is fetched once and is whole; short twice, or not had
again, fails. Not shown: the second fetch on a runner, which only a real short kit makes.
