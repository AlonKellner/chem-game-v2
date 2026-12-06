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
  by its schema; at least one level; every bench and tutorial it names by path there; at most 16 MB of entries and 2000
  of them (`PACK_MOST_BYTES`, `PACK_MOST_ENTRIES`).
- `bool make_pack(const std::vector<PackLevel> &levels, std::string &bytes, std::string &why)` (`PackLevel`: the
  catalogue's entry as it was kept, its bench's and tutorial's texts, its replays' texts): `experiments.json`, then each
  level's files at `<id>/bench.json` and `<id>/tutorial.json`, then its replays at `replays/<id>-<n>.jsonl`; entries in
  a fixed order, so the same levels make the same bytes. No level, or two of one id, refused.
- `std::string pack_id(name, id)`: `<name>/<id>`.

### 3.2 The list

- `Ui::pack(std::string_view name, std::string_view bytes, std::string &why)`: read and parsed as a catalogue is
  (`parse_catalogue`, its `read` the pack's files), each entry's id `<name>/<id>` and its `pack` its name; a pack of
  the same name replaced; refused whole, nothing listed. `Ui::packs()`: the names listed. `join_catalogue`: the
  game's, "yours", then each pack in name order; a row marked "pack: <name>" where "yours" marks the author's (the list
  has no group headers), its pack's name among its search words. `Experiment` keeps its entry and its bench as kept
  (`entry`, `bench_file`: its bench before its rules are joined) for "make a pack".
- A pack's level is a published challenge (`judge_level`: as the game's); "edit a copy" on it as on the game's.
- `menu:packs` (the list's "packs (N)" button, beside "settings"; pressed again, "the list"): the packs panel
  (`src/ui_packs.cpp`) in the list's place: the packs listed ("name: N levels, R replays", or "No packs yet"),
  `packs:import` ("import a pack"), and "Make a pack of your own levels": each of the player's levels a toggle
  `packs:level:<id>` (twelve at most in sight), `packs:replays` ("with my replays"), `packs:name` (typed: a name's
  characters only), `packs:make`.
- "import a pack": `take_import_asked()` true once; the host shows its file dialog, reads the zip, calls `Ui::pack`;
  accepted, copies it to `user://packs/<name>.zip`; refused, the host warns why.
- Made: `Ui::pack` of it first (refused: said, nothing written; a name missing or no level ticked said), then
  `take_packs()` gives `<name>.zip` for the host to write under `user://packs/`.
- With replays (245.4, on Stage 243's library): `Ui::read_journal` keeps the text of a journal of the player's own (no
  source: not a folder of others', not a pack's) that played a level not the game's by identity (`journal_texts`,
  `kept_for_packs`; the game's levels' journals are most and are never packed, so their texts are not held);
  `replays_of` gives a ticked level's, newest first, each journal once (the first ticked level it played has it).
- A pack's replays in the library: `pack_list` summarizes each (`pack_summaries`, named `pack:<pack>/<path>`; one that
  does not read listed by its name alone); `library_rows` lists them after the host's journals, their source
  "pack: <name>", their label the file's name. Chosen, `take_replay_asked()` says the name and the host takes its text
  from `Ui::pack_journal` (`cg_ui_pack_journal`); a pack of the same name forgets the old one's.

### 3.3 The host and the C API

- `cg_ui_pack(ui, name, bytes, size)`, `cg_ui_take_import_asked`, `cg_ui_take_packs` (a `cg_exports` set, as
  `cg_ui_take_authored`'s), `cg_ui_pack_journal(ui, name)` (a pack's replay's text, borrowed). (The packs listed are
  the screen's to draw: no call for them.) `ChemLab::open_replay` opens a `pack:` name from that text.
- `ChemLab`: at start each `user://packs/*.zip` given to `cg_ui_pack` (a refused one warned); "import a pack" through
  `DisplayServer::file_dialog_show` (native, `*.zip`), its file read and given, then copied; packs made written to
  `user://packs/`. The folder is the `packs_folder` property (the GUT test's its own); a folder not there yet is no
  packs, and no engine error. No `res://` read added (Stage 239's `package_self_test`).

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
- **`chem_tool pack`** (ctest `chem_tool_pack`): the demo and dilution made into a pack, then checked: the same
  identities as `chem_tool levels`, each named by the pack; a file that is not a zip refused.
- **With replays**: the player's own journal of their own level goes in, the game's level's and a friend's do not;
  "1 level, 1 replay"; on another screen it is a library row "from pack: <name>", the published challenge, opened by
  its text; a pack of the same name without replays takes it away.
- **At a person's pace** (`data/plays/packs.json`): the panel opened, one of the player's levels ticked, the pack
  named "mine" and made; the list searched for it and its level chosen: the same identity as the player's own.
- **The host** (`test_host_smoke.gd`): `engines/godot/tests/fixtures/sample.zip` (the demo and dilution, made by
  `chem_tool pack`) in the `packs_folder` is listed: `sample/dilution` chosen, `sample/kettle` not there.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 245.0 | The spec (GAME_SPEC §13.15, D24), this TDD | Done |
| 245.1 | `lab/pack.hpp`: read and make; D24's round trip and refusals | Done |
| 245.2 | The list: `Ui::pack`, a pack's levels named and marked, played and copied; every level's identity the game's | Done |
| 245.3 | "make a pack" and "import a pack" on the screen; the C API; the host; `chem_tool pack` | Done |
| 245.4 | Replays in a pack (on Stage 243's library) | Done |
| 245.5 | The screen's tests, the person-paced play; docs; the gate, the pre-land, the user's sign-off | |

## Open
