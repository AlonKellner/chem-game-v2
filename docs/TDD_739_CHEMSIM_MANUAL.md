# Stage 739: chemsim's manual and tarballs (T-HEAD-6)

T-HEAD-6, R-HEAD-1; after Stage 734 (stacked on it). No behaviour of the lab and no record moves. Nothing published.

## What

- **`chemsim help --man`**: the manual page in roff, from the same verbs' table as `help` (usage, what it says, its
  options, its example), with NAME, SYNOPSIS, DESCRIPTION, COMMANDS IN WORDS, SETTINGS, FILES, EXIT STATUS, SEE ALSO.
  One source: a verb added to the table is in both.
- **`tools/chemsim_dist.py`** (`make chemsim-dist`): `chemsim-<version>-<os>-<arch>.tar.gz` (GAME_SPEC's version) holding
  `bin/chemsim` (symbols stripped), `share/man/man1/chemsim.1`, `share/chemsim/completions/` (bash, zsh, fish), a
  README, and the notices `tools/package.py` gives the game's packages: the code's licence, third parties', the data's
  licence and credits (the data is built into the binary), the smell table's where the copy has it. Owner and group
  blank in the tarball. `--smoke`: unpacked in an empty folder with an empty home, it says its version, makes a lab
  folder from the titration template and runs its script there (one run kept in `runs/`), and reads its manual.
- **`.github/workflows/chemsim.yml`**: Linux x64's tarball on a runner (the system's libstdc++, linked in statically: no
  libc++ needed where it runs), smoked there, kept as the run's artifact 14 days. Asked from the Actions tab alone,
  never on a push (no runner spent unasked).

## Said, not done

- **The Mac's tarball on CI**: the user's rule (Stage 263) keeps macOS on CI to main's smoke; `make chemsim-dist` makes
  it on a Mac (14.6 MB, arm64). No deployment target is set: the binary wants a macOS as new as the one that built it,
  for the release's own build to set.
- **Publishing** (a GitHub Release, a Homebrew tap): the user's to ask; nothing here publishes.
- **Windows**: later (T-HEAD-6's row).

## Checks

- ctest `chemsim_man`: `help --man` starts with `.TH CHEMSIM 1`, has every verb `help` lists, and `mandoc -T lint -W
  error` finds nothing (where mandoc is).
- ctest `chemsim_dist`: the tarball made from this build and smoked; `chemsim_dist_self_test` (the version, the
  notices, a copy without the smell table asks none of its notices).
- All 21 chemsim entries pass; `workflow_imports` passes with the new workflow.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `help --man` | done |
| 2 | The tarball, its smoke, the Linux workflow | done |
| 3 | Tests, docs | done |
| 4 | Sign-off (the inbox) and land (after 718, 734) | |
