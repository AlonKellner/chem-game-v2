# TDD 1950: what a gate left out is told, after a second attempt and with no map

Tooling only. Found by Artifact, 2027-01-02: `tools/ci.py left RUN` said "limit: 0, cover: 0" for two gates of stage-1887, and both had left tests out, `pass_limits` among them.
A stage was so told that its gate had run everything. Two causes, one for each gate.

**A run asked again (53285725696).** Its first attempt failed in the quick checks at 10:50, before any shard; asked again under the same number, it passed at 11:26. What `run_failures` keeps of a finished
run was the first attempt's, so the run was read as failed, with nothing run and nothing left, for good.

- What is kept says its attempt. One that did not pass is asked of GitHub once more each time it is read, and read anew where a later attempt stands. One that passed is final and is not asked again.
- GitHub not answering: what was kept.
- The same run now tells 626 over the limit and 654 by the cover.

**A gate with no map (53278032316).** It had no map of what each test reaches, and left 747 tests over the time limit to the full gates. Its log said so; its results did not, for a test was put on the
list only where the map said that the change reached it. With no map, all of them are told. They may be more than the change reaches: nothing knows which. That gate's own kept results stay as they are.

Tests: `tools/ci.py --self-test` (failed, asked again, passed, offline), `tools/test_gate_cache.py` ("left out (Stage 1950)": fails without the mend).
