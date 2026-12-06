# TDD 245: Level packs (Stage 245)

The roadmap's T-ED-5 (`docs/roadmap/COMMUNITY.md` §5, simplified 2026-12-06; R-ED-6); GAME_SPEC §13.15 Level packs,
§18 D24 (D23 is Stage 243's). After Stage 236 (a level's identity), Stage 240 (T-ED-4 done) and beside Stage 243 (the
replay library, fe's).

**Bit:** no lab behaviour moves; every digest, session record and golden record stays as it was. Added: packs read
from `user://packs/`, "import a pack", "make a pack", `chem_tool pack`.

## 1. What was there (the survey, 2026-12-06)

- **The list** (`Ui::Impl::Experiment`, `builtin` and `yours`, `join_catalogue`): the game's catalogue (`Ui::experiments`,
  `data/experiments.json`), then the player's own (`Ui::authored`, `user://authored/experiments.json`, "Yours"), a
  `yours` one whose id the game holds left out. Each entry's bench and tutorial read through a `read(path)` the host
  gives, its identity made (`level_sha256`, Stage 236) and its `from` kept.
- **A zip** (`lab/zip.hpp`, Stage 205 for Word's file): `stored` writes stored entries with fixed times (the same bytes
  from the same entries); `read` takes any zip of stored entries, each CRC-checked; another method is refused.
- **The host** (`chem_lab.cpp`) reads `user://authored/experiments.json` at start and writes what "keep" made
  (`take_authored`). A screen request to the host is a `take_*` the host polls (`take_replay_asked`, `take_exports`).
- **Replays** (Stage 200; Stage 243 in its pre-land): the library lists journals through `Ui::set_journals` (`[name,
  label, source]`) and reads one through `Ui::read_journal`; the host's `ChemLab::list_journals` builds the list.

## 2. The user's choices (2026-12-06)

| Question | Chosen |
|---|---|
| How a pack reaches the player | `user://packs/` read at start, a group a pack; and "import a pack" copying a chosen zip there |
| How a pack is made | "make a pack" in the list from the player's own levels (ticked), optionally with their replays, named; `chem_tool pack` the same headless |
| A compressed zip | Refused, saying why: stored entries only (no inflate) |
| A pack's id that meets another's | The pack's levels named by it in the game, `<pack>/<id>`; identities unchanged |

## 3. Design

### 3.1 The pack (`lab/pack.hpp`, `src/pack.cpp`)

- `struct Pack { std::string name; nlohmann::json catalogue; std::map<std::string, std::string> files; std::vector<std::string> replays; }`:
  its catalogue as the zip holds it, every entry by its path, its replays' paths (`replays/*.jsonl`).
- `bool read_pack(std::string_view name, std::string_view bytes, Pack &, std::string &why)`: the name a pack's
  (`[A-Za-z0-9_-]{1,40}`); the zip read (stored only: a compressed entry "is compressed: a pack is zipped stored (`zip
  -0`)"); no path absolute or with `..`, no two entries of one path; `experiments.json` there and chem-experiments/1
  by its schema; every bench and tutorial it names by path there; at most 4 MB of entries and 500 of them.
- `std::string make_pack(const std::vector<PackLevel> &levels, std::string &why)` (`PackLevel`: the entry's id, title,
  summary, rules, seed, `from`, its bench and tutorial texts, its journals' texts): the catalogue with each level's
  files at `<id>/bench.json` and `<id>/tutorial.json`, its replays at `replays/<id>-<n>.jsonl`; entries in a fixed
  order, so the same levels make the same bytes.
- `std::string pack_id(name, id)`: `<name>/<id>`.

### 3.2 The list

- `Ui::pack(std::string_view name, std::string_view bytes, std::string &why)`: read and parsed as a catalogue is
  (`parse_catalogue`, its `read` the pack's files), each entry's id `<name>/<id>` and its `pack` its name; a pack of
  the same name replaced; refused whole, nothing listed. `Ui::packs()`: the names listed. `join_catalogue`: the
  game's, "yours", then each pack in name order; a row marked "pack: <name>" where "yours" marks the author's (the list
  has no group headers), its pack's name among its search words. `Experiment` keeps its entry and its bench as kept
  (`entry`, `bench_file`: its bench before its rules are joined) for "make a pack".
- A pack's level is a published challenge (`judge_level`: as the game's); "edit a copy" on it as on the game's.
- `list:import_pack` ("import a pack"): `take_import_asked()` true once; the host shows its file dialog, reads the zip,
  calls `Ui::pack`; accepted, copies it to `user://packs/<name>.zip`; refused, the message says why.
- `list:make_pack` (under "yours", where it has levels): a panel in the list's place: each of the player's levels a
  toggle `pack:level:<id>`, `pack:replays` ("with my replays"), `pack:name` (typed), `pack:make`, `pack:close`. Made:
  `Ui::pack` of it first (refused: said, nothing written), then `take_packs()` gives `<name>.zip` for the host to write
  under `user://packs/`.
- With replays: each ticked level's journals the screen lists (Stage 243's `set_journals`, read by `read_journal`)
  whose level is that level by its identity. Until 243 lands, without replays (phase 245.4 waits for it).

### 3.3 The host and the C API

- `cg_ui_pack(ui, name, bytes, size)`, `cg_ui_packs`, `cg_ui_take_import_asked`, `cg_ui_take_packs` (as
  `cg_ui_take_authored`'s set of files).
- `ChemLab`: at start each `user://packs/*.zip` given to `cg_ui_pack` (a refused one warned); "import a pack" through
  `DisplayServer::file_dialog_show` (native, `*.zip`), its file read and given, then copied; packs made written to
  `user://packs/`. No `res://` read added (Stage 239's `package_self_test`).

### 3.4 `chem_tool pack`

- `chem_tool pack make DIR NAME [ID ...]`: from a catalogue folder (`DIR/experiments.json` and its paths), every level
  or those named, `NAME.zip` written in the working folder.
- `chem_tool pack check FILE.zip`: read as the game does; a line a level: its id in the game, its identity, its title;
  its replays; exit 1 with why where refused.

## 4. Tests (`native/tests/game/test_packs.cpp`, `lab_tests.packs`)

- **D24, round trip**: every level of the game's catalogue made into one pack and read back: the same ids (named by
  it), titles, identities and `from`; made again, the same bytes.
- **D24, refusals**: a compressed entry, a `..` path, an absolute path, a missing tutorial, a level whose bench does not
  open, a name with a space: each refused whole, saying why. Self-test: a bench changed after the pack was made reads
  back with another identity.
- **The list**: a pack given to the screen is a group under its name; its level opens and plays as the game's would
  (the demo's first step); "edit a copy" of it; two packs with the same level ids both listed.
- **Make a pack** on the screen: two of the player's levels ticked, named, made: `take_packs` gives the zip, read back
  it is those levels; a name refused; "import a pack" asks the host once.
- **`chem_tool pack`**: make then check, the same identities as `chem_tool levels`.
- **At a person's pace**: `data/plays/packs.json`.
- **The host**: a GUT test that a pack in `user://packs/` is listed.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 245.0 | The spec (GAME_SPEC §13.15, D24), this TDD | Done |
| 245.1 | `lab/pack.hpp`: read and make; D24's round trip and refusals | Done |
| 245.2 | The list: `Ui::pack`, a pack's levels named and marked, played and copied; every level's identity the game's | Done |
| 245.3 | "make a pack" and "import a pack" on the screen; the C API; the host | |
| 245.4 | Replays in a pack (after Stage 243 lands); `chem_tool pack` | |
| 245.5 | The screen's tests, the person-paced play; docs; the gate, the pre-land, the user's sign-off | |

## Open
