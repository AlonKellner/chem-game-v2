# Stage 809: chemsim's follow-ups (T-HEAD-7)

The Inbox, 2026-12-22 (q342 (A); q391: A for the template and Windows). Stacked on Stage 739, whose code it extends (the
words of 717, the folders of 734, the tarball of 739). No behaviour of the lab and no record moves: the lab is driven
through the C API alone. The one new data file, `data/benches/distillation.json`, is the demo's equipment.

## What it does

| Item | What |
|---|---|
| `config set` / `unset` keep comments | The settings file is edited in its text (`folder.cpp`, `edit::setting`): a value replaced in place, a member added before the closing brace (a comma after the last), or a member taken out with its line and its comma. A person's comments and spacing stay. A file not of that shape (not one object of members) is written again as JSON, and that is said. |
| `check SCRIPT --words` | A session said in words (`words.cpp`, `command_to_words`). Each command becomes the first phrase whose words the parser reads back to the same command, else its verb and fields by name, else its JSON on the line (the parser takes a JSON line). A note becomes a `#` comment, and `bench PATH` a line. It is part of `check` and not a verb `words`, because `help words` is the phrases' table. |
| `run --every TIME` | Every reading the instruments give (`cg_lab_readings`, as `read` says them), once as the run begins and at each whole multiple of TIME (1 s to 1 h) on the lab's clock. A wait, and a wait_until's timeout, are cut at those moments (`command_every`). The readings go to stdout as a CSV (`--format` gives the notebook instead), to `readings.csv` in `--out`, and to `readings` in `--json`. |
| The distillation template | `chemsim init --template distillation`: the demo's flask (100 g of water, 0.1 mol of sodium chloride), condenser, a beaker as the receiver, and the burner. Its script (`scripts/distillation.chem`) boils the flask with the condenser on and reads the receiver's water. |
| Windows | `chemsim.yml`'s `windows` job (dispatch-only): LLVM's clang as `release.yml` builds the engine (Stage 212), the C++ runtime linked in (`/MT`), and the same tarball and smoke. `lab.cpp` and `shell.cpp` take `_write` and `_isatty` from `io.h`; the shell's line editing is a plain line there (`line_editor.cpp`, as before); the user's settings folder falls back to `USERPROFILE`. |

## Findings

- **`--every` moves the lab, as a logger does.** A wait cut at its moments ends the lab's steps there (the adaptive
  step, Stage 115, ends where a logger records). The pressure session's end then differs from the plain run's: its
  digest, and the bottle 0.29 C (2.9 times its thermometer's resolution) after it bursts. A burst's moment hangs on
  the steps. So `--every` gives the lab with a logger on, not the plain run read from outside. Reading without moving
  it would need the C API to sample within a wait; that is left for later.
- **The distillation works on the lab as it is; nothing was tuned.** The receiver holds 94 g of water and no sodium or
  chloride. The flask keeps the 5.84 g of salt: 4.97 g crystallised and the rest as ions, the same mass. The test holds
  only that (water in the receiver, and its salt none, the salt in the flask), so the template stays only while the lab
  distils.
- **The Windows job** is the Inbox's MinGW proposal changed to the toolchain the engine already builds with on Windows
  (`release.yml`, LLVM's clang with the MSVC ABI): MinGW would be a second, unproven toolchain for the same engine. It
  is dispatched once to prove it (below).

## Checks

ctest `chemsim_*` (22 entries, all passing):

- `chemsim_config`: set replaces in place and keeps every comment; a set adds after the last member, with its comma;
  unset takes out the member, its comma and its line's comment, and keeps the comments above.
- `chemsim_words`: the demo and pressure sessions said in words, with no command left as JSON, run to their JSON's
  digests; a note becomes its comment; a phrase keeps its units (`wait until flask above 100.3C, at most 900s`);
  refusals.
- `chemsim_every` (new): the columns; a row as it begins, then each minute; `--json`'s rows every 60 s to the end;
  `--out`'s `readings.csv`; 0.5 s and 2 h refused.
- `chemsim_folder`: every template, distillation's too, made and run in its folder; the distillation's receiver holds
  water and no sodium or chloride, and its flask the salt.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | config keeping comments | done |
| 2 | `check --words` | done |
| 3 | `run --every` | done |
| 4 | the distillation template | done |
| 5 | Windows: the job, the `#ifdef`s | done: chemsim.yml run 51257350208 red on one `-Wunused-parameter` (the line editor's completer, unused on Windows), fixed; run 51260716866 green on Windows and Linux. It also mends main's Windows build (Watch's ledger reported:1797998519: 717-739's chemsim files include `unistd.h`/`termios.h`) |
| 6 | Docs | done |
| 7 | Sign-off (the inbox), with its bases named (739, 734, 718, 717) | |
