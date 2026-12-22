# Stage 710: chemsim's command surface (T-HEAD-1, for the user's approval)

**Stage:** 710 (2026-12-22; the inbox, question 190: A, a separate binary named `chemsim` for now, macOS and Linux
first, Windows later; R-HEAD-1). A document alone: no code, no behaviour of the lab and no record moves. **Approved by
the user (2026-12-22, inbox question 195: "chemsim as recommended")**: as written, the four choices of §7 as recommended,
with the inbox's one change (§2: a conservation law that moves exits 3, not 1). It is built in the stages of §6.

## 1. Who it is for, and what it is not

Anyone who wants a realistic chemical simulation from a shell: a student, a teacher writing an exercise, a researcher
scripting a parameter sweep, a program calling it. No game, no pictures, no screen: a bench, the commands done to it,
time, and what the instruments read. `chem_tool` stays the makers' tool (records, studies, gates); `chemsim` is built on
the same library (`chem_lab`, `chem_capi`) and shares none of its command line.

## 2. Principles

- **Verb first, one word**: `chemsim run`, `chemsim read`. `chemsim help VERB` and `VERB --help` say the same; every
  verb's help ends with an example that runs as written.
- **Data to stdout, everything else to stderr.** `--json` on every verb that prints gives one JSON document (or JSON
  Lines for a stream), its format named (`chemsim-readings/1`...), so a program never parses text.
- **Quantities carry units**: `90s`, `15m`, `2h`; `95C`, `368K`; `50mL`, `2g`, `0.1mol`. A bare number is refused where a
  unit could be meant, with the units it takes named.
- **Every file says its format** (`"format": "chem-bench/2"` ...) and `chemsim check` holds any of them to its JSON
  Schema (the schemas exist: `data/schema`), each refusal with its path and line.
- **Same inputs, same lab**: a run's digest is printed with `--digest`; two machines give the same (R-CORE-3).
- **Exit codes**: 0 done; 1 the lab refused a command (said which); 2 a usage or file error; 3 a conservation law moved
  (said which: the engine's fault, not the command's; the inbox's change, q195); 130 interrupted (a run interrupted
  saves where it stood when `--save` was given).
- **Quiet by default, colour only on a terminal** (`NO_COLOR` and `--no-color` honoured), progress on stderr past 2 s.

## 3. The files

| File | Format | What it is |
|---|---|---|
| bench | `chem-bench/2` (exists) | what is on the table and in each vessel |
| script | `.chem` text (new) or `chem-session/1` (exists) | commands in order, with waits |
| save | `chem-save/2` (exists) | a lab at a moment: resumed exactly as it would have gone on |
| notebook | `chem-notebook/1`, CSV (exist) | every reading taken, with its instrument and resolution |
| config | `chemsim.json` (new; JSON with comments) | defaults: data folder, output folder, formats, threads |

**A lab folder** (optional): `chemsim init [DIR]` writes `chemsim.json` and `benches/`, `scripts/`, `saves/`, `runs/`.
Inside one, a run's outputs go to `runs/<date>-<time>-<script>/` (`notebook.json`, `notebook.csv`, `final.save.json`,
`log.txt`, `run.json`: the inputs' hashes, the binary's version and the digest), and `chemsim runs` lists them. Outside
one, nothing is written that was not asked for (`--out DIR`).

## 4. The commands

```
chemsim init [DIR] [--template NAME]        a lab folder; templates: empty, demo, titration, distillation
chemsim new bench FILE [--template NAME]    a bench to edit, from a template
chemsim new script FILE [--bench FILE]      a script to edit, its bench named

chemsim run SCRIPT [--bench FILE] [--from SAVE] [--until TIME] [--save FILE] [--out DIR]
                   [--every TIME] [--format json|csv|wide] [--digest]
                                            the script on its bench (or on a save, from where it stood); the
                                            notebook out; --every: a reading of every instrument at that interval
chemsim step SAVE --for TIME [--save FILE]  a save left to itself for TIME
chemsim do SAVE 'COMMAND' [--save FILE]     one command done to a save ('heat flask with burner')
chemsim shell [BENCH|SAVE]                  commands one by one, the clock moved by hand (§5); history, completion,
                                            `save FILE`, `undo`, `quit`

chemsim read SAVE [ITEM...] [--json]        what the instruments read now (an item's own, or all)
chemsim show SAVE [ITEM] [--json]           the whole state: each vessel's phases, species, temperature, pressure
chemsim export SAVE|RUN --format json|csv|wide [--out FILE]
chemsim diff SAVE SAVE [--json]             what differs between two labs, item by item

chemsim species [QUERY] [--json]            the built-in species (formula, name, phase, the data's source)
chemsim reactions [QUERY] [--json]          the built-in reactions (equation, rate law, source)
chemsim data check DIR                      a table set of one's own checked, as `--data DIR` would read it
chemsim check FILE...                       any chemsim file held to its format

chemsim runs [--json]                       the lab folder's runs, newest first
chemsim config list|get KEY|set KEY VALUE|unset KEY|path|edit
chemsim version [--json]                    version, the C API's, the data's hash, the build
chemsim completion bash|zsh|fish            the shell's completion script
chemsim help [VERB]
```

**Global flags:** `-C DIR` (as if started in DIR), `--data DIR` (a table set in place of the built-in data), `--config
FILE`, `-q` / `-v`, `--no-color`, `--threads N`. **Order of settings:** a flag, then `CHEMSIM_*` in the environment, then
the lab folder's `chemsim.json`, then the user's (`~/.config/chemsim/config.json`, `XDG_CONFIG_HOME` honoured), then the
built-in default. `chemsim config list` shows each value with where it came from.

## 5. The text commands (scripts, `do`, `shell`)

One line a command, `#` a comment; each is the lab's own JSON command (`cg_lab_command`) in words, and `--json` on
`check` prints the JSON it means. The words are the C API's verbs (place, stow, heat, unheat, valve, stir, pour, tip,
attach, detach, under, collar, cap, submit, wait, wait until).

```
# heat the demo's flask until it boils, then a minute more
heat flask with burner
valve burner 1
wait until flask above 95C, at most 15m
wait 60s
pour beaker into flask 50mL
read flask
```

A `chem-session/1` file runs the same; `chemsim check --json SCRIPT.chem` turns one into the other.

## 6. The stages that build it (once approved)

| Stage | What |
|---|---|
| T-HEAD-2 | the `chemsim` binary (a build of `chem_lab` with no host, `-DCHEM_BUILD_EXTENSION=OFF`): `version`, `help`, `species`, `reactions`, `check`, `run` on JSON sessions with `--out`, `--format`, `--digest`; exit codes; `--json` |
| T-HEAD-3 | the text commands (§5) for scripts and `do`; `step`, `read`, `show`, `export`, `diff`; `run --from SAVE` (resuming: new, `cg_lab_load` then the script) |
| T-HEAD-4 | `shell` (history, completion, undo by save) |
| T-HEAD-5 | lab folders, `runs`, `new`, templates; `config` and its order; `completion`; `data check` |
| T-HEAD-6 | the manual (`chemsim help` and a man page from one source), the CI build on macOS arm64 and Linux x64, a tarball each (publishing asked of the user first) |
| later | Windows |

Each is held by tests in `native/tests/headless/` that run the binary as a person would (its output and exit code), and
the help's examples are run as tests.

## 7. The choices (the user took each recommendation, q195)

1. **Config format**: JSON with comments, as every other file of the project, read by the parser the game already has
   (recommended); or TOML, more usual for a CLI's config, a parser to add.
2. **Scripts in words** (§5, recommended), JSON sessions still read; or JSON sessions alone.
3. **Lab folders** (`init`, `runs/`, recommended), plain files still work outside one; or plain files alone.
4. **The name** stays a build variable (`CHEMSIM_NAME`), so renaming later is one line and the files' format names
   (`chem-*`) do not change.

## Phases

| Phase | Status |
|---|---|
| The surface, for the user's approval (inbox) | approved (q195, 2026-12-22) |
| Roadmap rows T-HEAD-2..6 | done |
