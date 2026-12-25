# Stage 1394: a refused GitHub request fails no step

Tooling; no behaviour, no record moves. Found by Watch, 2026-12-25: from 14:06 to about 14:11 UTC GitHub refused the
runners' own token ("API rate limit exceeded for installation"). Six branches' gates failed in `decide` (1173, 1326,
1346, 1367, 1374, 1382) and three compile parts of a train (5757f3040, optional: its build went on without them).

What was refused was optional each time. The refusal's text was not: it went into the step's output file, and GitHub fails
a step whose file holds a line that is not name=value, whatever `|| true` follows the command.

- `stage.yml`: `gh api` prints the error's JSON on stdout, inside `echo "sha=$(...)"`.
- `gate.yml`: `split_build.py due` calls `ci.py`, which prints "objects-take: the train's stages not read" on stdout.

## The change

- `tools/ci/outputs.sh COMMAND...`: the command's name=value lines to the outputs, every other line to stderr, its exit
  kept. Every workflow step that sent a program's print to the file goes by way of it (`stage.yml`, `gate.yml`,
  `main.yml`, `remote.yml`), whatever that program prints next.
- `tools/ci/main_sha.sh`: main's commit by `git ls-remote`, one request fewer a gate. 40 hex digits, or empty.

## Test

ctest `ci_outputs` (`tools/ci/outputs_test.py`): a `gh` that refuses every request as GitHub did; the train's compile parts and a
branch's `decide` are run, GitHub was asked, each exits 0 and leaves only name=value lines, `decide` says go=true; the
filter keeps a failure's exit. And no workflow writes a program's print past the script; that check fires on both lines
that failed.
