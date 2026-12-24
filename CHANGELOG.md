# GAME_SPEC version history

## Unreleased (2026-12-24, Stage 1250; puzzles 3 and 5, what water takes and what it leaves)

- `docs/TDD_1250_WHAT_WATER_TAKES.md`. Two puzzles in the game's catalogue, a new section: "Two in one cup" (salt and
  saltpetre into one cup of water, which cools) and "What nothing takes" (salt to water, chalk to acid, sand handed in).
  Puzzle 4 waits for a kernel fix (a pour that runs over fails X3). No record moves.

## Unreleased (2026-12-24, Stage 1242; puzzle 22, one burner and a little water)

- `docs/TDD_1242_ONE_BURNER.md`. Puzzle 22 in the game's catalogue, in a new section "Heat makes room": two cups clamped
  to the bench, salt and saltpetre, 10 mL of water more and one burner; the water is for the salt, the fire for the
  saltpetre. No record moves.

## Unreleased (2026-12-24, Stage 1106; a failure is forgiven only by main's known failure of the same tree)

- `docs/TDD_1106_KNOWN_BY_TREE.md`. Tooling only: no behaviour of the lab and no record moves.
- A train's release failure is no longer passed as main's known failure because main's asan run failed the same name:
  each tree's failures are held to that tree's known ones (182 asan-only known failures tonight).

## Unreleased (2026-12-23, Stage 980; the glass strikes on the physical scale)

- `docs/TDD_980_STRIKES_PHYSICAL.md`. The sound alone changed: no record moves.
- A vessel set down knocks: its own stop's acceleration noise (Koss and Alfredson), an empty 250 mL beaker 1.06 Pa at
  0.5 m; its glass rings after it as loud as the knock's peak at its first swing, within four CC0 recordings' spread.
  Every blow on glass (set-downs, bursts, the grains' rings) is some 57 dB louder than Stage 745's by-ear tune, on the
  one physical scale every other sound has (the inbox's q634).

## Unreleased (2026-12-23, Stage 959; a stopper pops)

- `docs/TDD_959_STOPPER_POPS.md`. The sound alone changed (a stopper's view now gives its mass, read only by the
  sound): no record moves.
- A pressurised flask's stopper giving way is heard: the gas let out (adiabatic), over the time the stopper takes to
  clear its 1.5 cm grip, a monopole pulse into the flask's column; a 250 mL flask at 138 kPa lets out 62 mL over
  2.8 ms, 9.3 Pa at 0.5 m, five times the burner's roar under it. A peak limiter at -1 dBFS (the inbox's q634 B).

## Unreleased (2026-12-23, Stage 965; a grain landing on glass ticks)

- `docs/TDD_965_GRAIN_TICKS.md`. The sound alone changed: no record moves.
- A grain landing on glass is heard by its own tick: the glass's near field (Heckl's infinite plate, under its
  coincidence), its pressure as the blow's force, rho0 J / (2 pi r m''). 2 g of salt-sized grains tipped into a dry
  beaker -54 dBFS (it was -95), a fine powder -76: the inbox's request 633 (a dry tip known wrong in 956).

## Unreleased (2026-12-22, Stage 772; the impact map whole again, an experiment's replay keyed by what it plays)

- `docs/TDD_772_THE_MAP_WHOLE.md`. No behaviour of the lab and no record moves.
- No impact map had been made since 12-19 (the coverage build solved the flame fields until its limit; one late shard threw
  seven others' maps away), so gates ran again every entry whose test file had changed since. The map takes the gates'
  flame fields, keeps what each shard mapped, and by day maps its stale entries again every three hours.
- The golden replays, the keyboard's and the carry's are in the map, and `chem_tool verify ID` opens ID's files alone: a
  new experiment no longer runs the other hundred's replays again.

## Unreleased (2026-12-22, Stage 808; the Godot suite's step on CI bounded near its own time)

- `docs/TDD_808_SUITE_STEP_BOUND.md`. Tooling only: no behaviour of the lab and no record moves.
- CI stops the Godot suite after 120 s, and its step after 4 minutes; it takes some 20 s.

## Unreleased (2026-12-22, Stage 787; a stage gates what it reaches, briefly; the rest is main's)

- `docs/TDD_787_LESS_BEFORE_A_LAND.md` (the user, 2026-12-22). Tooling only: no behaviour of the lab and no record moves.
- A train whose every branch passed its own gate runs the commit gate's entries (to 10 s, and 1,200 s of the longer ones the
  change reaches) and starts from its branches' passes; main's gate runs the rest after the land.
- No stage walks every experiment before it lands (`AGAIN='why'` still does); main walks them every six hours. A red main
  starts its sanitizers two hours apart at least, not at every land.

## Unreleased (2026-12-21, Stage 675; water's and air's properties from open sources)

- `docs/TDD_675_WATER_AND_AIR.md` (R-LIC-1). Water's property rows and air's are computed by `tools/water_air.py`: water's by the
  IAPWS releases, air's by Lemmon and Jacobsen 2004 and NASA Glenn's heat capacities, in place of a textbook's tables whose
  terms do not let the game pass them on. Air's are within 0.3 %; water's conductivity is up to 1 % lower near freezing.

## 0.1226.3 (2026-12-24, Stage 1193; hidden is minimised, GAME_SPEC §13.23)

- `docs/TDD_1193_HIDDEN_IS_MINIMISED.md`. The user: "I minimise but nothing pops up." On macOS a window minimised by its
  button was asked of as Stage 1124 meant; one hidden (Cmd+H) was not seen at all: its mode stays as it was. The Godot
  host now takes a window it cannot draw as minimised: hidden, the game pauses and asks once shown again; behind
  another app, still drawn, it runs on. `make minimise-probe` holds the three on macOS, in windows.

## 0.1226.2 (2026-12-24, Stage 1189; held past 60x, GAME_SPEC §13.22)

- `docs/TDD_1189_HELD_PAST_60X.md`. The user chose q1104's B with A's slow motion ("they're all good"): past 60x a
  vessel's events are heard as at 60x, neither denser nor louder; in slow motion each at its own pitch, only rarer
  (as Stage 1182 built them). Person-paced tests hold both; the spec says it chosen. No behaviour or record moves.

## 0.1226.1 (2026-12-24, Stage 1199; a clamped vessel is never lifted or moved)

- `docs/TDD_1199_CLAMPED.md`. A bench vessel may be `"clamped": true` (puzzle system 6, walkthrough 22's fixed cups):
  every command that lifts or moves it is refused with the reason; it is poured from and into, heated and stirred
  where it stands, and the screen chooses it at a click without taking it in hand. The bench's schema gains the
  optional key (a golden: the inbox's 1112, for the user after landing). No record moves (no bench clamps a vessel).

## 0.1226.0 (2026-12-24, Stage 1226; of two remade sets, the older goes first)

- `docs/TDD_1226_OLDER_FIRST.md`. Tooling only: no behaviour of the lab and no record moves. Two trains made again, each over the
  other's files, no longer hold each other: the older goes first and the younger waits for it.

## 0.1224.2 (2026-12-22, Stage 703; the walls' vapour step cheaper)

- A dry wall knot above its air's dew point is passed without reading its saturation, and a wall's face is visited
  once rather than once a knot. No digest, record or session moves (`docs/TDD_703_WALL_VAPOUR_PACE.md`).
- specific_heat's dearest frame at 100x: 1.62 of its cost before Stage 591 (692: 1.78). A step there costs what it did
  under 680. 692 takes more steps, following dew in the empty measuring cylinder more accurately than 680 did. Its
  pace ceiling is raised to 1.62 (the user, 2026-12-22). gravimetric 0.99, activity_series 1.05.
- The 29 other experiments owed since Stage 591 have their pace ceilings made again; none is owed now.

## 0.1224.1 (2026-12-24, Stage 1221; a remade set holds what a branch itself changes)

- `docs/TDD_1221_ITS_OWN_CHANGE.md`. Tooling only: no behaviour of the lab and no record moves. While a train is made again, a branch
  of another lane is held for its own change alone, not for what main has landed since the train was first made.

## 0.1224.0 (2026-12-24, Stage 1224; make land-out withdraws a branch the train put out)

- `docs/TDD_1224_WITHDRAWN.md`. Tooling only: no behaviour of the lab and no record moves. A branch left out of the
  queue (a conflict, a failure) is withdrawn by `make land-out`: its state "withdrawn", its hourly alarm ended.
  stage-1053 so (q1162): Stage 1202 carried its change to main.

## 0.1217.0 (2026-12-24, Stage 1217; a train that rode stacked is guarded as any)

- `docs/TDD_1217_STACKED_GUARDED.md`. Tooling only: no behaviour of the lab and no record moves. A stacked train made again after the
  one below it landed is guarded from the other lane's lands, as any train made again.

## 0.1214.2 (2026-12-24, Stage 1182; sound at the lab's rate, GAME_SPEC §13.22)

- `docs/TDD_1182_EVENTS_AT_THE_LABS_RATE.md`. The user: "Slowdown or speedup don't affect sound, but they should." A
  vessel's bubbles, drops and grains are heard as often as the clock makes them (at 10x ten times as many, at 1/10x a
  tenth), its steady sounds as they are; past 60x as at 60x until the user chooses among q1104's four. No record moves.

## 0.1214.1 (2026-12-22, Stage 692; a wall's vapour in the heat step)

- `docs/TDD_692_WALL_VAPOUR_HEAT.md` (GAME_SPEC §11 "Inside the step", §18 T1; T-CORE-17, the entropy fault).
  - **A wall's vapour is a link of the heat solve**, about each cell's mean over the step, not a change after it: a
    wet wall in open air waited on an hour at a time dries as it does in short steps, and the world's entropy no longer
    falls (T2). Stage 441's balance with a liquid is one of the links, not a second path.
  - T1 reads a cell's end with its vapour's heat, and the dew points among its network's extremes.
  - A day in one-hour waits: the dew bench and nine others in the long tier; all 104 benches held every law by hand.
  - The centrifuge's windage read in waits of 10 s, where its hour no longer depends on the step: 0.582 W (0.52).
    The guide's own steps still warm its tubes 13 % more: T-CORE-19.

## 0.1214.0 (2026-12-24, Stage 1214; a stopped train ends its records at once)

- `docs/TDD_1214_STOPPED_AT_ONCE.md`. Tooling only: no behaviour of the lab and no record moves. A train given up no longer runs
  its records on to their end, nor begins the next step of them.

## 0.1212.7 (2026-12-24, Stage 1202; a cell's rated reactions read its solution worked out once)

- `docs/TDD_1202_SOLUTION_READ_ONCE.md`: Stage 1053 (signed, the inbox's request 946) on main alone; its bases, Stages 830
  and 890, are not on main yet. No behaviour of the lab changes and no digest moves.
- `ExcessRest`: what a rated reaction's affinity probe works out of its cell's solution at no extent (its excess at 25 C
  and at the cell's temperature) is kept, and read again by the next probe that reads the same solution to the bit.
  On main: divider 3.0 % cheaper over its run, metal_unknown 0.6 % (2.2 % its worst sample); with 890's iron(II)
  oxidations it takes back their debt (q879).

## 0.1212.6 (2026-12-24, Stage 1201; the player by name can hold a button down)

- `docs/TDD_1201_HELD_BY_NAME.md`. The text player alone: no behaviour of the lab and no record moves.
- `hold NAME SECONDS`: a pour by hand could not be made by name, only by the player by hand (press, wait, release).

## 0.1212.5 (2026-12-24, Stage 1187; a cell dried by its solve is never left at less entropy than it stood)

- `docs/TDD_1187_DRIED_BELOW_THE_CELL.md`. No reading of any experiment moves.
- The solve's dried shortcut (Stage 562) takes the cell without its liquid only where that answer has no less entropy
  than the cell: a film that holds dissolved ions keeps its last water. Alum's acid liquor dried at 447 C no longer
  crystallizes KHSO4 against 19 kJ/mol (invariant T1, main's sanitizer failure `residue_dries.3`).

## 0.1212.4 (2026-12-24, Stage 1180; the puzzles' own list on the screen)

- `docs/TDD_1180_PUZZLES_LISTED.md`. The list's "puzzles (N)" button shows the puzzles in the journey's order: each
  one's kind and section, the next marked, one solved a quiet mark kept as progress; `cg_ui_puzzles`; the host reads
  `puzzles.json`.

## 0.1212.3 (2026-12-24, Stage 1174; the puzzles' catalogue: sections, each puzzle's kind, section, hints and walk-through)

- `docs/TDD_1174_PUZZLES_CATALOGUE.md`. `data/puzzles.json`, the puzzles' own catalogue, in sections, with puzzles 1 and
  2 on their benches (`data/puzzles/`), each solved by its walkthrough's steps; `Ui::puzzles`, `sections`, `puzzle_list`.

## 0.1212.2 (2026-12-24, Stage 1100; O9 at a liquid surface's edge)

- `docs/TDD_1100_O9_MENISCUS.md`. The pass's tracer only (the truth's rays unchanged): no record moves.
- A ray leaving a liquid surface's edge starts from its own side of the edge's bracket, so the pass's rays at grazing
  turns go the truth's way. O9 excuses a ray whose passing and chords are magnified past any tracer only as far as the
  truth's own ray moves a millionth of a pixel aside (Stage 530's rule for its landing; the user's q1062), and counts
  such rays.

## 0.1212.1 (2026-12-24, Stage 1152; a flame's colour is named as a light's, a burner not yet burning says so)

- `docs/TDD_1152_FLAME_NAMES.md`. What the screen says alone changed: no record of the lab's state moves.
- A burner lit while the clock stands (a tutorial waiting for a gesture, or paused) says "lit, not yet burning: it burns
  as the clock runs", not its zone's room temperature as its flame's.
- A flame's colour is named by Kelly's names for lights (NBS 1943): sodium "orange", lithium, strontium and potassium
  "red", calcium "reddish orange", barium "green", copper "yellowish green"; lithium was "yellowish pink". The flames tutorial's cards
  say the same.

## 0.1212.0 (2026-12-24, Stage 1212; a passed train is not held for one whose land voids it)

- `docs/TDD_1212_DEARER_FIRST.md`. Tooling only: no behaviour of the lab and no record moves. Where a passed train and the set
  it would wait for change the same records, the one with more of them to make again lands first.

## 0.1211.1 (2026-12-24, Stage 1210; what failed under the sanitizers runs again until it passes)

- `docs/TDD_1210_A_FAILURE_IS_ASKED_AGAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- Main's sanitizer runs between the whole ones leave out what others cover, but no longer an entry that failed when last run.

## 0.1211.0 (2026-12-24, Stage 1211; a shown window opens behind and out of focus)

- `docs/TDD_1211_SHOWN_BEHIND.md`. Tooling only: no behaviour of the lab and no record moves. The user: "I don't want
  routine tests which pop up windows into focus." `GPU_WINDOW=1` now shows a GPU run's window behind every other one,
  never in focus; `GPU_WINDOW=front` is the old window in front, for a person watching.

## 0.1204.1 (2026-12-22, Stage 780; each gas flows at its own viscosity, effusion through a pinhole)

- `docs/TDD_780_EFFUSION.md`. A gas crossing a conduit flows at its own viscosity (the NIST WebBook's for 13 gases,
  helium new; a mixture's by Wilke's rule), where every gas took air's.
- Effusion held to Buckingham and Edwards (NBS Sci. Paper 359, 1920): through their orifice No. 28, hydrogen's (their
  commercial gas, 1.6 % oxygen) and carbon dioxide's times over air's within 3 % at four heads.
- A gas syringe's pinhole plate (`pinhole`: `pinhole_28`, `pinhole_31`) and a weight on its plunger (`weight_g`); a
  vessel filled with a gas of its own (`fill`); the palette's `gas_syringe_pinhole`.
- An edge with a conduit is made with it (`World::connect` with a conduit): a syringe's pinhole uncapped, a syringe taken
  from the supplies, a nozzle in a liquid or a neck, a bell jar's stopcock opened. A pumped-down bell jar's air now
  comes back through its stopcock, not a plain hole: `torricelli`'s record moves (step 3, the jar 61.5 C where it was 56.4).

## 0.1204.0 (2026-12-24, Stage 1204; engines and models apart, designed)

- `docs/TDD_1204_MODEL_VERSIONS.md`. Docs only: no behaviour of the lab and no record moves.
- `docs/roadmap/MODELS.md`, track T-MODEL (the user's of 2026-12-24): the engine the chemical laws and their
  assumptions, `MAJOR.MINOR`; a model the data and code that reproduce experiments within them, a date and a counter
  and a hash of its files; three version lines (the build, the engine, the model). An official model and a dev model
  (aluminium's heat capacity +20 %, by the specific heat experiment's highest temperature, some 0.75 K higher),
  switched on the screen by a fresh open of the bench. R-MODEL-1 to 5; T-MODEL-0 to 5 in the roadmap.

## 0.1203.0 (2026-12-24, Stage 1203; a land writes the files made from data where a merge left them behind)

- `docs/TDD_1203_LAND_WRITES_THEM.md`. Tooling only: no behaviour of the lab and no record moves. `make land` writes and commits
  `data/CREDITS.md` and GAME_SPEC §20 where they are not what the data writes.

## 0.1198.5 (2026-12-24, Stage 1172; the hour-long two-layer test runs in the ordinary build alone)

- `docs/TDD_1172_THE_HOUR_UNSANITIZED.md`. Tests only: no behaviour of the lab and no record moves.
- `test_column_lab.cpp`: under the sanitizers the case of an hour plays nothing; the ten-minute case of the same code runs there as before.

## 0.1198.4 (2026-12-24, Stage 1146; a light drop's plume)

- `docs/TDD_1146_LIGHT_DROP_PLUME.md`. The screen alone: no record moves.
- A drop lighter than the liquid it lands in now draws its plume: in by its momentum, then up to lie under the surface.
  18 more runs solved (g' under nought). A drop of a liquid that does not mix draws none until the bead's stage.

## 0.1198.3 (2026-12-24, Stage 1166; clay stays up in clean water)

- `docs/TDD_1166_CLAY_STAYS_UP.md`. A new substance, kaolinite (white clay), inert, in the cabinet as its own fine grains.
- Its grains stay up in clean water, falling a few millimetres an hour; a pinch of salt clumps them and they settle in
  minutes: from 0.6 mM of sodium chloride or some 0.04 mM of calcium chloride, as measured for a kaolin. Every other
  solid clumps as it did.

## 0.1198.2 (2026-12-24, Stage 1188; the longest experiments' two plays are held side by side)

- `docs/TDD_1188_PERSON_BESIDE.md`. Tests' registration only: no behaviour of the lab, no limit and no record moves.
- `native/CMakeLists.txt`: an experiment of 5,000 steps or more by its pace record has `verify_golden.ID.person` apart from `verify_golden.ID`.

## 0.1198.1 (2026-12-24, Stage 1151; what lies under an open panel is not told as there to press)

- `docs/TDD_1151_WHAT_LIES_OVER_IT.md`. No behaviour of the lab and no record moves; nothing drawn changes.
- The element tree leaves out what stands on the bench under the open notices, notebook, debug view, scan or editor. It was told as
  if it could be pressed, and a player by text clicked a stopper under the notices and was told nothing.
- The text player says what lies over a thing it is asked to press.

## 0.1198.0 (2026-12-24, Stage 1198; the queue follows its owner past the signed commit)

- `docs/TDD_1198_FOLLOWED.md`. Tooling only: no behaviour of the lab and no record moves. A queued branch moves to its owner's
  newer commit where all that came after the signed one is main merged or generated files made again, judged by the files.

## 0.1197.0 (2026-12-24, Stage 1197; a branch queued behind its own newer commits is told)

- `docs/TDD_1197_QUEUED_BEHIND.md`. Tooling only: no behaviour of the lab and no record moves. The error ledger names a queued
  branch whose owner has pushed past the commit it was queued at.

## 0.1194.0 (2026-12-24, Stage 1194; a remade set guards only while it lives)

- `docs/TDD_1194_A_LIVE_RECORD.md`. Tooling only: no behaviour of the lab and no record moves. The land train's record of a set
  made again goes when a branch of it leaves the queue or is queued anew, and goes along to the lane that boards the set. A
  records' making stopped before it began ends without an error.

## 0.1184.6 (2026-12-24, Stage 1169; a goal on a bench vessel, held for a time: puzzles' jugs and held-for goals)

- `docs/TDD_1169_GOALS_HELD.md`. A game goal may judge a vessel of the bench where it stands (`"item"`), and be met only
  once its terms have held for `"for_s"` seconds of the lab's clock; no record moves (goals are history).

## 0.1184.5 (2026-12-24, Stage 1155; a walk's replays unchecked)

- `docs/TDD_1155_REPLAYS_UNCHECKED.md`. The SM1 walk (`chem_tool smooth`) plays its frames again to follow a change
  down; the screen it plays again now has its lab unchecked (`Lab::set_unchecked`): each of those steps was checked as
  the playing screen first played it, and a lab's state is the same checked or not (D1). Extraction's walk 2,179 s ->
  1,906 s on this Mac (-12.5 %), its result the same but its seconds. No behaviour of the lab changes; no record moves.

## 0.1184.4 (2026-12-24, Stage 1181; the four longest waits held daily)

- `docs/TDD_1181_LONGEST_WAITS_DAILY.md`. ethanol_rises, isopycnic, sedimentation_equilibrium and spin_a_solution, whose
  pace records Stage 923 took from `chem_tool verify --pace-out` (`pace` ends a wait at 20,000 s), are held with the long
  experiments once a day on main (`tools/pace_daily.py`), played as their records were made (`verify --modes strict
  --pace-out`), and no longer by a land's hold, where they never completed. `tools/check_pace.py` imports `time`, which
  Stage 1159's `played` asked of it. No behaviour of the lab changes; no record moves.

## 0.1184.3 (2026-12-24, Stage 1162; two bugs on the plume bench)

- `docs/TDD_1162_PLUME_BENCH_BUGS.md`. The screen alone changed: no behaviour of the lab and no record moves.
- A reset leaves no vessel drawn with the last run's colour (the permanganate and the indicator stayed pink).
- What a drop precipitates (iron(III) chloride's hydroxide in water) comes in as the drop is blended, so its plume is
  seen, and grains that grow no longer brighten the cloud for a moment.

## 0.1184.2 (2026-12-24, Stage 1135; a trace of a third liquid moves nothing by more than a trace)

- `docs/TDD_1135_THIRD_LIQUID.md`; GAME_SPEC §10 "Salts in mixed solvents". Found by Pack.
- The dielectric constant of any number of liquids is one formula: their mean, and each measured pair's deviation from it
  by the square of the pair's share (Kohler's rule). Ethanol and water's measured curve was dropped wherever any acetone
  was, and 0.09 ug of its vapour was enough in `ammine`.
- `ammine`'s yield 75.6 to 96.2 %, its salt 1.860 to 2.366 g (540 readings beyond their resolution). No other
  experiment's reading moves beyond its own.

## 0.1184.1 (2026-12-24, Stage 1176; check_pace imports time: main's pace hold played again)

- `docs/TDD_1176_PACE_HOLD_TIME.md`. Stage 1159's timing of each experiment a hold plays raised NameError (no `import
  time`); its self-test now calls `played` on a stand-in tool. Tooling only: no behaviour of the lab and no record moves.

## 0.1184.0 (2026-12-24, Stage 1184; a branch behind main is not failed for what main cited since)

- `docs/TDD_1184_BEHIND_MAIN.md`. Tooling only: no behaviour of the lab and no record moves. `tools/references.py` warns a
  branch behind main of an entry main has cited since; a train and main itself are held in full, as before.

## 0.1161.10 (2026-12-24, Stage 1137; triiodide's liquids flash for less)

- `docs/TDD_1137_FLASH_ONCE_A_ROUND.md`. The flash of liquids that will not mix (GAME_SPEC §10, Stage 99), 61 % of
  triiodide's run, makes each round's exponentials once (its Newton steps and their halvings asked the same ones again
  and again) and keeps the last 32 mixtures asked (was 8). Its results are bit for bit: no digest moves. Triiodide's
  work, most in a frame 267.6 -> 188.6 G instructions, all 515.8 -> 377.4 G; its pace record made again.

## 0.1161.9 (2026-12-23, Stage 1028; the right button brings up the chosen item's controls)

- `docs/TDD_1028_RIGHT_CLICK_CONTROLS.md`. The right button on an item on the bench pins the details open on its
  controls (Playtest: standard_addition 2, job 2, henry 3, where every player stopped); a chosen report answer is painted
  and read as a toggle on; a burner's refusals say how a vessel is heated (the burner clicked onto it). The element tree tells every row the details read
  (`readout:rows`), so who reads the screen hears what the right button opened. No record moves.

## 0.1161.8 (2026-12-23, Stage 1026; the black card at the alkaline earths' hydroxide step and in the free lab; metal_unknown's stir)

- `docs/TDD_1026_PLAYTEST_CARD_STIR.md`. Three playtest faults.
- The alkaline earths' hydroxide step refused the black card its text asks for, and passed before a look: after the four
  pours the Ca2+ tube is now stood on the card, and the step checks it (a new condition key, `held_by`).
- The free lab's supplies hold the black card.
- metal_unknown's last step takes its stir, and checks it.

## 0.1161.7 (2026-12-24, Stage 1124; asked whether it should pause when minimised)

- `docs/TDD_1124_ASKED_WHEN_MINIMISED.md`, GAME_SPEC §13.23. The window minimised, the game sleeps or runs on as the
  new setting `minimised` says (chem-settings/1: "ask", the default; "pause"; "run"). Asked: it sleeps, and once shown
  again a card asks "Should the game pause when minimised? Yes / No" with a "Don't ask again" box; ticked, the answer is
  kept as the setting, shown and stepped in the settings beside "sleep now". C API: `cg_ui_minimised`,
  `cg_ui_asking_minimised`. No behaviour of the lab changes and no digest moves.

## 0.1161.6 (2026-12-23, Stage 1037; potassium chlorate comes apart without a catalyst too, far hotter)

- `docs/TDD_1037_POTASSIUM_CHLORATE_ALONE.md`. Past some 480 °C the chlorate alone gives a third of its oxygen, and potassium perchlorate (new)
  forms beside the chloride, at the rate of two reports of 1967 and 1968. The perchlorate itself does not come apart yet.
- A first-order law may go with its own solid's share too (`share_order`).

## 0.1161.5 (2026-12-24, Stage 1130; what covers the bench hides all of it alike)

- `docs/TDD_1130_TOP_BAR_ALIKE.md` (GAME_SPEC §13 the screen, §18 SM1). While the view is closer, what is in hand is
  hidden over the top bar as all else (`hidden_at`; over the panels it is shown, as before); at 1x a tall thing's top over
  the top bar is drawn whether a panel is open or not (Stage 679 cut it while one was). The burettes' and pipettes' rows
  of main's walk: carbonate_curve 3 and 5, titration and titration_curve 5 and 6, vinegar 4, 6, 8, 9 and 10, antacid 13,
  partial_molar_volume 5 gone; carbonate_curve 4 by 99.4 to 11.7, vinegar 9 by 97.3 to 9.7 (the level filling, not the bar).

## 0.1161.4 (2026-12-24, Stage 1158; each quantity a check row shows in its own unit)

- `docs/TDD_1158_OWN_UNITS.md`. The screen's words alone: no behaviour of the lab and no record moves.
- A check row shows a flame's load in umol ("now 2.00 umol", not "2.00 mL"), a liquid head in mm and a share suspended
  in %: each quantity the lab reads itself is shown in the unit it is named in (Playtest, the inbox's q1073).

## 0.1161.3 (2026-12-24, Stage 1160; Windows configures again: no tutorial, no free play)

- `docs/TDD_1160_NO_TUTORIAL_NO_FREE_PLAY.md`. Build files only: no behaviour of the lab, no test and no record moves.
- The free plays' list (Stage 1066) read `data/` itself for an experiment whose tutorial is null: nothing on Linux and
  macOS, the end of the configure on Windows (main's `smoke / windows`, 208c20929).

## 0.1161.2 (2026-12-24, Stage 1096; a spirit flame heats by the Bunsen's law)

- `docs/TDD_1096_SPIRIT_HEAT_BY_ITS_PLUME.md`. A spirit flame heats what stands over it by a gas burner's rising-gas law, at
  the bench's gap, over its floor and up its walls. 100 g of water takes 43 % of the fuel's heat (the Open University: 56 %;
  17 % before), and is 20 K warmer in some three minutes, not seven and a half.
- `combustion` and `combustion_ideal` moved beyond resolution, listed for the user.

## 0.1161.1 (2026-12-24, Stage 1159; a pace hold takes the slots its longest experiment leaves busy, not five: the same wall, fewer slots)

- `docs/TDD_1159_HOLD_SLOTS.md`. Tooling only: no behaviour of the lab and no record moves.
- `make pace-hold` takes as many of this Mac's slots as its experiments keep busy, by their last seconds (four of five
  today, triiodide's 263 s the whole hold's), the same wall; the full width where an experiment is new.

## 0.1161.0 (2026-12-24, Stage 1161; the gate's pace job on GitHub counts only the experiments a branch changed)

- `docs/TDD_1161_ARM_PACE_OWNED.md`. Tooling only: no behaviour of the lab and no record moves.
- Where a branch changes experiments' own files alone, `tools/pace_arm.py` holds those experiments, as a land on the Mac does since Stage 1153.

## 0.1157.0 (2026-12-24, Stage 1157; main's whole sanitizer run has machines enough to end)

- `docs/TDD_1157_SANITIZERS_TO_THEIR_END.md`. Tooling only: no behaviour of the lab and no record moves.
- `verify-main.yml` splits the sanitizers' entries over sixteen shards at most, not ten.

## 0.1154.0 (2026-12-24, Stage 1154; a new test no longer takes the time limit of the one that had its number)

- `docs/TDD_1154_A_COST_IS_ITS_CASES.md`. Tooling only: no behaviour of the lab and no record moves.
- The gates' limits and plans read a test case's seconds by the case alone, not by ctest's name, which moves when a case is put in.

## 0.1153.4 (2026-12-24, Stage 1139; a tube on a rotor's way eases onto the whole pixel)

- `docs/TDD_1139_ROTOR_EASE.md`. The screen alone changed: no digest moves.
- A tube carried into a centrifuge's rotor, or lifted out of it, is on its way as a vessel a hand lets go is (Stage
  547): its axis goes from each end's whole pixel to the other's by the way's own ease, and no longer steps by a whole
  pixel of the layout (1 to 3 of the screen's at Stage 679's first view): the 12 SM1 rows of spin_law, emulsion, soap,
  settle_or_spin, isopycnic and ethanol_rises (`docs/SM1_SEP_CAUSES.md`, cause 1).

## 0.1153.3 (2026-12-23, Stage 911; potassium chlorate gives off its oxygen beside manganese dioxide)

- `docs/TDD_911_POTASSIUM_CHLORATE.md`. Potassium chlorate and manganese dioxide are on the shelf; heated together, the chlorate gives
  up its oxygen, potassium chloride stays and the dioxide is not used up. The rate is one thesis's, 260 to 339 °C, and within a factor
  of two; the chlorate alone does not come apart (no two sources agree on it).
- A first-order law may name a solid catalyst, whose share of the moles sets its pace up to a full share.

## 0.1153.2 (2026-12-24, Stage 1136; ksp and triiodide are walked to their end)

- `docs/TDD_1136_LONG_WALKS_WHOLE.md`. Tooling only: no behaviour of the lab and no record moves.
- The smooth walk has a ninth shard for the two walks its 75 minutes cut short, each with a limit of its own.

## 0.1153.1 (2026-12-24, Stage 1143; the plume bench's test at its cost)

- Tests only: Stage 1080's plume bench test no longer traces an unchecked picture (871 s of main's 900 s limit); what it holds is unchanged (`docs/TDD_1143_PLUME_BENCH_TEST_AT_ITS_COST.md`).

## 0.1153.0 (2026-12-24, Stage 1153; a land's pace hold counts only the experiments whose own bench or tutorial a data-only branch changes)

- `docs/TDD_1153_PACE_OWNED.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch that changes only its experiments' own benches, tutorials or entries holds those experiments' pace alone on
  the Mac, not all 88 (1080 held them all for 57 minutes on 5 slots).

## 0.1150.1 (2026-12-24, Stage 1149; an own gate red on the sessions' digests alone boards on 'records'; the train makes the sessions on its tip)

- `docs/TDD_1149_SESSIONS_BOARD.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch whose own gate fails only on the sessions' digests (main's session moved under it) boards and has its sessions
  re-recorded on the train's build, within their instruments' resolution; beyond it, left out and listed as before.

## 0.1150.0 (2026-12-24, Stage 1150; a train main moved past whose early run already failed is settled failed, not kept; an unproven set protected once)

- `docs/TDD_1150_MOVED_FAILED.md`. Tooling only: no behaviour of the lab and no record moves.
- A train whose early run had already failed when main moved past it is judged failed, its culprit out, rather than kept
  and protected as passed (692 at 08:49); a set with no verdict is protected once, not at every remake.

## 0.1148.0 (2026-12-24, Stage 1148; a remade train's hold over another lane's land judges reach, as its void does, not shared files alone)

- `docs/TDD_1148_HOLD_BY_REACH.md`. Tooling only: no behaviour of the lab and no record moves.
- Another lane's train no longer lands over a remade game train it would void by reach alone (six remakes from 07:05 to
  08:30 on 12-24, none sharing a file).

## 0.1145.2 (2026-12-23, Stage 1033; the cards' verbs match the lab's gestures, and wording slips the playtests found)

- `docs/TDD_1033_CARD_VERBS.md`. No behaviour of the kernel or the lab moves.
- 67 cards of 19 tutorials say pick up and click where they said drag, held by a test; magnesium oxide's burner, the
  copper cycle's magnesium and its acid rows, and the buffer's water are said right; the free lab has water in Supplies.
- Henry's law, step 2, shows the syringe's temperature it waits for and says to click 60x.

## 0.1145.1 (2026-12-24, Stage 1144; an accepted cost survives a merge where main only measured it again)

- `docs/TDD_1144_MEASURED_AGAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- A merge of `data/pace.json` keeps a branch's accepted work ceiling where main's differs from the base by a measurement's
  noise alone (0.5 %): 830 and 946 had lost approvals so.
- The merge drivers every worktree shares are main's: a `make` in an older branch no longer puts its own back.

## 0.1145.0 (2026-12-24, Stage 1145; a stage carried below is said once a carrier, and one on main already is settled landed, not carried again)

- `docs/TDD_1145_CARRIED_ONCE.md`. Tooling only: no behaviour of the lab and no record moves.
- The conductor's log says each stage carried below once a carrier (48 lines at 08:10 were one fact), and a stage that
  rode another's land is settled landed rather than carried again.

## 0.1142.3 (2026-12-24, Stage 1087; a falling drop drawn)

A drop falling from a burette, a pipette or a lip is now seen on its way to the surface: a mask along its path (a
coloured liquid's darkened at 3 times its absorbance, a clear one's a small lens), in place of the 4.6 mm clear ball
that could hardly be seen. It is gone in the frame the liquid takes it. No record moves; the optical pass is unchanged.
GAME_SPEC §11 A falling drop seen; docs/TDD_1087_EVERY_LANDING_DRAWN.md.

## 0.1142.2 (2026-12-24, Stage 1133; a lane held for a set made again is no error)

- `docs/TDD_1133_HELD_IS_NOT_IDLE.md`. Tooling only: no behaviour of the lab and no record moves.
- The errors' ledger no longer calls a lane idle that the conductor holds for another lane's set made again, and one test's
  message no longer hangs where passing checks are printed.

## 0.1142.1 (2026-12-24, Stage 1120; what a control is for, told)

- `docs/TDD_1120_TOLD_CONTROLS.md`. No behaviour of the lab changes and no record moves.
- The element tree names a control by what it is for (Playtest's q991, q1013): a report's fields by question and unit, and
  what the check says; jacks and clips by name, and the lead on them or in the hand; a monitor's port and sensor; record
  buttons by their own word. The notebook and the notices are buttons. No record button while a hand carries the thing;
  a multimeter on its mA input says that reading alone.

## 0.1142.0 (2026-12-24, Stage 1142; make land CARRIES=stage-N: a signed stage below, stopped for what the top mends, carried by name)

- `docs/TDD_1142_CARRIES_NAMED.md`. Tooling only: no behaviour of the lab and no record moves.
- `make land CARRIES=stage-N` on a stage made on a signed one that was taken out for what this one mends: the one below
  rides within it, named, its tip held whole (946 carrying 924).

## 0.1141.2 (2026-12-24, Stage 1138; a worktree is dated by its last move)

- `docs/TDD_1138_DATED_BY_ITS_LAST_MOVE.md`. Tooling only: no behaviour of the lab and no record moves.
- `tools/worktrees.py` reads when a tree last moved from its reflog's last line, not from the file's time, which git's
  maintenance renews: every tree read as fresh, and none could be pruned.

## 0.1141.1 (2026-12-24, Stage 1115; the cards say what the lab does: right-click the multimeter, water open to the air below pH 7)

- `docs/TDD_1115_CARDS_SAY_WHAT_THE_LAB_DOES.md`. galvanic_cell's card says right-click to record the multimeter; dilution's says why its water reads near pH 5.6.

## 0.1141.0 (2026-12-24, Stage 1141; a branch whose train passed at its tip boards though its own gate failed there)

- `docs/TDD_1141_TRAIN_ANSWERS.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch a passed train carried at its tip is no longer taken out at its next boarding for its own gate's red there.

## 0.1134.2 (2026-12-23, Stage 1045; two reactants that lie apart react on their overlap)

- `docs/TDD_1045_REACTIONS_ON_THE_OVERLAP.md` (the user, 2026-12-23). Where two layers have met, a rated reaction in solution goes on the overlap of its two species' profiles,
  not through the whole of each layer they reached: persulfate over iodide gives 1.02 of the closed form in five minutes, where it gave 1.35. The link keeps what has reacted in
  each of its layers, and a save with it. Within 6 % of a fine grid over 24 cases; 0.2 % of a step on a bench with a reacting front. It moves no
  experiment's record.

## 0.1134.1 (2026-12-24, Stage 1102; a head between the ears)

- `docs/TDD_1102_A_HEAD_BETWEEN.md` (the user, through the Inbox). The sound alone changed: no record moves.
- The listener's ears are 17.5 cm apart about a head, Brown and Duda's sphere: a source the head hides from an ear reaches
  it round the head (Woodworth's path), later and quieter, and the shadow's angle is taken at the head's middle.

## 0.1134.0 (2026-12-24, Stage 1134; the validation headline is 1 of 22, the two cases held by the game's data shown apart)

- `docs/TDD_1134_VALIDATION_HEADLINE.md`. Documents only: no behaviour of the lab and no record moves.

## 0.1132.1 (2026-12-24, Stage 1127; a land's pace hold asks main before it blames the branch)

- `docs/TDD_1127_MAINS_OR_THE_BRANCHS.md`. Tooling only: no behaviour of the lab and no record moves.
- An experiment dearer than its record at a land is played on the main the branch has merged where main's own figures are
  not known yet, and held again beside them: a branch is no longer refused, or taken off its train, for main's slowdown.

## 0.1132.0 (2026-12-24, Stage 1132; a train made again for a rider taken out keeps its rest first, as one main moved past does)

- `docs/TDD_1132_OUT_KEEPS.md`. Tooling only: no behaviour of the lab and no record moves.
- A train given up because a branch it carried was taken out keeps the rest first: its lane's next train, and no other
  lane boards or lands over it meanwhile (as for a train main moved past).

## 0.1131.4 (2026-12-23, Stage 1079; the game sleeps when left)

- `docs/TDD_1079_SLEEP.md`, GAME_SPEC §13.23 (new). Left alone for the settings' minutes (`sleep_min`, default 5; 0
  never), or by Z or the settings' "sleep now", or minimised, the game dozes (a veil over half a second, the sound
  gliding to silence) and sleeps: its frames do nothing, the lab's clock stands, the Godot host rests in low-processor
  mode. Any input wakes it and does nothing else; nothing on the bench has moved. Measured (`make sleep-cost`): asleep
  0 frames and 0.5 % of a core (awake 153 %), a key waking it in 21 ms.
- C API: `cg_ui_watch_idle`, `cg_ui_sleep`, `cg_ui_asleep`. No behaviour of the lab changes and no digest moves.

## 0.1131.3 (2026-12-23, Stage 1075; a lag longer than its trial tuned as the integrator it tends to)

- `docs/TDD_1075_A_LAG_PAST_ITS_TRIAL.md`. A controller whose trial is fitted as a lag longer than the trial is tuned as
  the integrating process it tends to (SIMC's integrator is its first-order process with tau -> infinity, Skogestad
  2003 Table 1): the closed loop's time no longer jumps when the fit tips from one to the other, so a flask held at 60 C
  settles within its degree however its trial is fitted. No experiment holds a controller: no record moves.

## 0.1131.2 (2026-12-23, Stage 1080; a bench for trying the plumes)

- `docs/TDD_1080_PLUME_BENCH.md`. No behaviour of the lab and no record moves.
- A new experiment, "Drop plumes, to try": eight burettes already over their vessels (copper sulfate, potassium
  permanganate, iron(III) chloride and a base over phenolphthalein, still, stirred and deep; ethanol and cyclohexane for
  what draws no plume yet). Open a tap a little and it drips.

## 0.1131.1 (2026-12-24, Stage 1112; three validation cases run on Stage 827's species)

- `docs/TDD_1112_VALIDATION_827_CASES.md`. No behaviour of the lab and no record moves.
- Lead chloride's solubility (E +0.85) and silver iodate's in water (E +0.42) are reproduced, cream of tartar's pH is not
  (3.528 against 3.555, E -1.34): 3 of 24, though the first two are held by the game's data already. Silver iodate in
  nitric acid, not scored, is 18 to 48 % low.

## 0.1131.0 (2026-12-24, Stage 1131; the git upkeep waits for its slots, and is watched)

- `docs/TDD_1131_THE_UPKEEP_WAITS.md`. Tooling only: no behaviour of the lab and no record moves.
- The one maintenance of the shared repository waits for this Mac's slots where it was refused them, and the errors' ledger
  tells of a repository not tidied, or of many maintenances at once.

## 0.1129.15 (2026-12-24, Stage 1085; no black bar at the jump back to the whole bench)

- `docs/TDD_1085_NO_BAR_AT_THE_JUMP.md` (Watch, the Inbox; SM1). No record moves.
- As the view starts to move, the pixels it had not traced yet are no longer folded into the room's picture at 1×: at the
  first jump from a zoomed view back to the whole bench they showed, for a frame, as a black bar over it.

## 0.1129.14 (2026-12-24, Stage 1104; the text players say no more than they know)

- `docs/TDD_1104_NO_MORE_THAN_IT_KNOWS.md`. No behaviour of the lab and no record moves.
- After a gesture with nothing to tell, the text players say that nothing that can be told changed, in place of "Nothing on
  the screen changed"; the player by hand says that a place is a thing's middle.

## 0.1129.13 (2026-12-24, Stage 1094; battery's pace record as Stage 909 recorded it)

- `data/pace.json`: battery's entry as Stage 909 recorded it, approved in inbox request 624: 16.35 G instructions, 4.01 G at 100×. 909's train merge had taken main's side, a record from before Stage 704 (10.57 G), so main read battery 1.63× dear. Main stands at 1.05× of the restored record. The bisect, with Stage 704's 3.11× and 909's halving: docs/TDD_1094_BATTERY_RECORD.md.

## 0.1129.12 (2026-12-23, Stage 1077; a layered vessel boils by each layer's own temperature and depth)

- `docs/TDD_1077_LAYERS_BOIL.md` (GAME_SPEC §11 "A layered vessel"; the user's bug "Two layers, burner lit, no bubbles";
  Sep's Stage 1051 test its fail-first).
- A vessel of two or more layers boils from its floor by its lowest layer's temperature and water activity, under the
  whole column's depth; its bubbles rise through the layers above, each layer's own temperature their subcooling there.
  A vessel of one layer is drawn as before, to the bit. No record moves.

## 0.1129.11 (2026-12-23, Stage 1070; a coat's change traced again as far as it is drawn)

- `docs/TDD_1070_COAT_CHANGE_AS_DRAWN.md`. `coat::changed` tells the heights to a changed ring's neighbours' far ends
  and middles (as `coat_face` and `coat::heights` draw it), so a ray kept through a change of dew is traced again.
  No record moves.

## 0.1129.10 (2026-12-23, Stage 944; a heated liquor dries to its salts: anhydrous aluminium sulfate and burnt alum come out of a solution)

- `docs/TDD_944_RESIDUE_DRIES.md`. Alum's liquor heated in a crucible kept liquid water at 447 C: no solid in the tables
  took its aluminium, and past an ionic strength of 20 water leaves only as ions crystallize.
- New: anhydrous Al2(SO4)3(s) (NBS 1982; density from COD 1545122) and two rated crystallizations out of solution,
  `aluminium_sulfate_crystallization` and `burnt_alum_crystallization`, their rates estimated (KHSO4's).
- Declared: its heat of solution by the tables' ions, 0.34 % from NBS's (`aluminium_sulfate_heat_of_solution`).
- A liquor of potassium and acid alone still keeps its water at the edge (ROADMAP T-CORE-PSC).

## 0.1129.9 (2026-12-24, Stage 1121; citations batch 3: the 40 entries added since 1040 cited before its grace ends)

- `docs/TDD_1121_CITATIONS_BATCH_3.md`. No number in data/ changes, no behaviour of the lab, and no record moves.
- 40 entries from Stages 827, 800, 880 and six others cited (31 cite works, 9 none); 32 works added (262); no entry
  warns, so nothing fails on 12-26 01:00 UTC; 564 left to migrate.

## 0.1129.8 (2026-12-24, Stage 1101; a debug check of the kept temperatures asks for the temperature, not for a revision)

- `docs/TDD_1101_THE_KEPT_TEMPERATURE.md`. No behaviour of the lab and no record moves: the check is in debug builds alone.
- Stage 1016's assertion stopped main's sanitizers at 173 entries. No temperature was stale: a layer's weighed head marks its cell as
  written, and no temperature is derived from a head. It now derives the temperature again there and compares the two exactly.

## 0.1129.7 (2026-12-24, Stage 1105; notices counted by how often they were told)

- `docs/TDD_1105_NOTICES_COUNTED_BY_THEIR_TIMES.md`. Tests only: no behaviour of the lab and no record moves. Main's
  `controller.4` after Stage 1029: a second tuning's notice folds into the first, so tests count `lab::notice_times`,
  not lines (the controller's, and the warnings of ideal volumes, instant reactions and volumes mixing).

## 0.1129.6 (2026-12-23, Stage 1071; a node with no slope is closed alone, and Newton goes on)

- `docs/TDD_1071_A_FLAT_NODE_ALONE.md`. Main's pace hold failed on `syringes` at 100x: one step's pressures, a hose giving all it holds to both its syringes,
  were left to the nested solve after nine vain stages. 283.5 to 202.2 M instructions in its dearest minute; no limit raised. One record made again (`thermometer_ideal`), within its resolution.

## 0.1129.5 (2026-12-23, Stage 1027; a reading's check names its sample)

- `docs/TDD_1027_READING_OF_ITS_SAMPLE.md`. A tutorial's check ticked on a reading of the wrong cuvette (the last step's,
  still in the spectrophotometer). A condition's `recorded_of` names the sample; the tutorials whose cards ask for one
  name it. `flames` step 3 passed with the probe on the burner's body, and step 4 then refused the sodium:
  `probe_in_flame` asks for the probe in the flame.

## 0.1129.4 (2026-12-24, Stage 1125; one maintenance of the shared git repository at a time)

- `docs/TDD_1125_ONE_GIT_UPKEEP.md`. Tooling only: no behaviour of the lab and no record moves.
- A land's refresh starts git's maintenance where it is due (`tools/git_upkeep.py`), one at a time and in the machine's
  slots, in place of git's automatic one, which ran 110 at once and starved this Mac.

## 0.1129.3 (2026-12-24, Stage 1118; a branch's pace can be held in its gate, off for now)

- `docs/TDD_1118_PACE_IN_THE_GATE.md`. Tooling only: no behaviour of the lab and no record moves.
- `gate.yml`'s `pace` job counts a branch's short experiments on an ARM runner, main's own beside them; `CI_PACE_ARM=1` turns it on.

## 0.1129.2 (2026-12-24, Stage 1113; a remote check of nearly every test samples as the gates do)

- `docs/TDD_1113_WHOLE_CHECKS_SAMPLE.md`. Tooling only: no behaviour of the lab and no record moves.
- `make remote-check` of over 1000 entries takes a third of their samples and says so; SPARSE=1 or THOROUGH=1: every one.

## 0.1129.1 (2026-12-24, Stage 1126; a stage queued with a top that has landed boards)

- `docs/TDD_1126_A_TOP_THAT_LANDED.md`. Tooling only: no behaviour of the lab and no record moves.
- A stage queued to board beside another boards once that one is on main, and its hold is said by the queue and the ledger.

## 0.1129.0 (2026-12-24, Stage 1129; main's own holds after a land go ahead in the slots, as the train's records do)

- `docs/TDD_1129_MAIN_HOLDS_FIRST.md`. Tooling only: no behaviour of the lab and no record moves.
- main's holds after a land wait first in the Mac's slots (SLOTS_TRAIN), so the branches' own holds find main's figures
  beside them (69 minutes' wait at 05:36 on 12-24).

## 0.1128.0 (2026-12-24, Stage 1128; a recheck's failure names the entries that failed, not the first four run)

- `docs/TDD_1128_FAILED_NAMED.md`. Tooling only: no behaviour of the lab and no record moves.
- A train's recheck, and a direct land refused by it, name the entries that failed (ctest's own list).

## 0.1123.0 (2026-12-24, Stage 1123; a train.py stage's self-test sits beside its code, run by a registry, not a shared list)

- `docs/TDD_1123_TESTS_BESIDE.md`. Tooling only: no behaviour of the lab and no record moves.
- `tools/train.py`: a stage's self-test is marked `@beside` where its code is, and `--self-test` runs them all; no stage
  adds to the list of calls, so two tooling stages no longer conflict with main over it.

## 0.1122.1 (2026-12-24, Stage 1110; a boiling vessel's swell read from a table made with its glass)

- `docs/TDD_1110_SWELL_SLICES_TABLED.md`. No behaviour of the lab moves: every digest as it was.
- Stage 768's walk up a boiling vessel asked its glass for each of 64 slices' volume and radius at every step; they are
  made once, at build time. Mountain's busiest window 16 % cheaper (1.24 of its record to 1.04), boiling's 12 %.

## 0.1122.0 (2026-12-24, Stage 1122; while a remade set is made again, no other lane boards a branch over it)

- `docs/TDD_1122_REMADE_FIRST.md`. Tooling only: no behaviour of the lab and no record moves.
- A train made again because main moved goes first: until it lands (90 minutes at most), the other lanes and the direct
  lands board only branches apart from it (LAND_REMADE_FIRST=0: as before).

## 0.1119.9 (2026-12-24, Stage 1116; a queued tip whose branch moved on by its empty sign-off commit alone is asked and carried at that commit)

- `docs/TDD_1116_SIGNED_ON.md`. Tooling only: no behaviour of the lab and no record moves.
- A signed stage whose sign-off commit was pushed after the inbox queued it no longer waits for its owner's land: the
  queue takes the pushed head where it changes no file, and its gate is asked there (713 refusals tonight).

## 0.1119.8 (2026-12-24, Stage 1111; GAME_SPEC §20 written again when simplifications merge from both sides)

- `docs/TDD_1111_SPEC_20_WRITTEN_AGAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- A merge that takes `data/simplifications.json` from both sides marks GAME_SPEC.md, and the train (or `make budgets`)
  writes §20 again on the merged data: the two can no longer take the rows in different orders (train a394b34df).

## 0.1119.7 (2026-12-24, Stage 1108; a stacked train main moved past ends before CI's verdict, as the lane's own train does)

- `docs/TDD_1108_STACKED_MOVED.md`. Tooling only: no behaviour of the lab and no record moves.
- A stacked train whose train below has landed, and which main then moved past with records to make again (another
  lane's land), is made again at once rather than after its full CI (e96250876 tonight, ended by hand).

## 0.1119.6 (2026-12-24, Stage 1109; a pace just over its limit is played again, and the least held)

- `docs/TDD_1109_THE_LEAST_OF_THREE.md`. Tooling only: no behaviour of the lab, no record and no limit moves.
- An experiment's count of instructions differs by some 2 % from run to run of one build. One found over its limit by no
  more than 5 % is played again, three runs at most, and the least is held to the same limit.

## 0.1119.5 (2026-12-23, Stage 1090; a train one of whose branches was taken out ends at the conductor's next look)

- `docs/TDD_1090_OUT_ENDS.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch taken out of the queue while its train is made or gated stops that train's records and its CI wait at once:
  the rest are made a train again without it (4733d31cc was pushed to CI with two branches already out). A train
  halved or made again without its culprit takes only the branches still queued at the tip that rode.

## 0.1119.4 (2026-12-23, Stage 1089; a train whose early run fails an entry no record explains stops its records and is judged at once)

- `docs/TDD_1089_EARLY_FATAL.md`. Tooling only: no behaviour of the lab and no record moves.
- A train's records, times and paces stop where its early CI run has already failed a test no record explains:
  it is judged on that run at once, not after its records and a second CI round (a995738ba, 951's phase_family.1).

## 0.1119.3 (2026-12-24, Stage 1093; a train's sessions re-recorded the same commit nothing; a lane's SystemExit is said)

- `docs/TDD_1093_SESSIONS_SAME.md`. Tooling only: no behaviour of the lab and no record moves.
- A train whose merge marks the sessions, played again to the same records, no longer fails on an empty commit. That
  failure made the game lane remake the same train every 18 s from 00:37, unsaid.
- A lane's round ended by SystemExit is logged and counted like any other error (Stage 318).

## 0.1119.2 (2026-12-24, Stage 1103; a branch whose own gate failed on a pace ceiling does not board on 'records')

- `docs/TDD_1103_CEILINGS_NOT_RECORDS.md`. Tooling only: no behaviour of the lab and no record moves.
- A golden record's failure that is a pace ceiling (check_pace's "the record's N and a M% margin") keeps its branch out
  rather than boarding on 'records': the train cannot make a ceiling, and its full gate would fail on it (1026 tonight).

## 0.1119.1 (2026-12-24, Stage 1092; pace_points counts with the golden records at a branch's own gate)

- `docs/TDD_1092_PACE_POINTS_BOARD.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch whose own gate fails on pace_points alone, or with golden records alone, boards on 'records': its parted
  experiments are made on the train's tip, parts and all, and checked there (four stages out of the queue tonight).

## 0.1119.0 (2026-12-24, Stage 1119; a train self-test never touches the conductor's real scratches)

- `docs/TDD_1119_SELF_TEST_SCRATCHES.md`. Tooling only: no behaviour of the lab and no record moves.
- `train.py --self-test` of a tooling branch checked its own HEAD out in the conductor's `train-tools-3`, under a running
  recheck: 1099's trains were rechecked on other trees. Its conductor case lands nothing alone now, and a self-test's
  scratches are in a temporary folder.

## 0.1117.0 (2026-12-24, Stage 1117; a train lane standing idle is an error; a conductor at work in silence is not down)

- `docs/TDD_1117_AN_IDLE_LANE.md`. Tooling only: no behaviour of the lab and no record moves.
- `make errors` tells a kind of lane with branches ready and no train for 15 minutes, and tells the conductor down only
  when its process is gone, or after an hour of silence.

## 0.1114.0 (2026-12-24, Stage 1114; the nightly impact map gives way to trains)

- `docs/TDD_1114_THE_MAP_GIVES_WAY.md`. Tooling only: no behaviour of the lab and no record moves.
- The map's shards start after the trains' waiting jobs (ten minutes at most), four of them at once, not eight.

## 0.1107.14 (2026-12-23, Stage 1011; a stopper pulled out is heard)

- `docs/TDD_1011_STOPPER_PULLED.md`. The sound alone changed: no record moves.
- A stopper taken off a flask by hand is heard: the air under it, drawn down as it slid out, rushing in as it clears
  (a 250 mL flask: 3 mL over 3 ms, 86 dB SPL at 0.5 m), its column ringing after; a cap unscrewed is not.

## 0.1107.13 (2026-12-23, Stage 1052; citations batch 2: glassware and reactions cited by id)

- `docs/TDD_1052_CITATIONS_BATCH_2.md`. No number in data/ changes, no behaviour of the lab, and no record moves.
- 90 entries migrated (57 cite works, 33 none), 74 works added, 565 left; two held back, their works not named fully.

## 0.1107.12 (2026-12-23, Stage 1046; citations batch 1: liquids, solutions, walls and instruments cited by id)

- `docs/TDD_1046_CITATIONS_BATCH_1.md`. No number in data/ changes, no behaviour of the lab, and no record moves.
- 108 entries migrated (89 cite works, 19 none); 153 works added (75 with a Crossref-checked DOI); 655 entries left.
- A work must be findable (a DOI or URL; a journal with volume or pages; a publisher or number; or the work it was read
  through), its id's year its own; access may be "unstated".

## 0.1107.11 (2026-12-23, Stage 1040; the works the game cites, in one registry)

- `docs/TDD_1040_REFERENCES.md`. No number in data/ changes, no behaviour of the lab, and no record moves.
- `data/references.json` (CSL-JSON) holds each work once, by a stable id. sources.json entries cite them in `refs`,
  docs and code as `[@id]`. The ctest `references` holds every id resolved, every work cited and whole, and every entry
  cited or on `data/references_todo.json`, which only shrinks (763 left).
- `data/CREDITS.md` gains a References section (`tools/credits.py`); `make efficiency` shows the count left to migrate;
  `CITATION.cff` says how to cite the game.
- New sources.json entries cite their works from the start (`"refs"`; docs/WORKFLOW.md). Entries from stages made
  before this one, still queued, WARN, naming their stage, until 2026-12-26 01:00 UTC, and fail after it (the inbox and
  Watch, the user's warn-don't-refuse rule). Stage 881's foam entry cites Thakore et al. 2021.

## 0.1107.10 (2026-12-23, Stage 1054; what the element tree does not tell, listed and held)

- `docs/TDD_1054_WHAT_THE_TREE_DOES_NOT_TELL.md`. No behaviour of the lab and no record moves.
- The screen as painted is compared with what a screen reader is told: unnamed elements, sliders with no value, words in no
  element. What four tutorials show is held as a list that only falls. The largest gap: the report's questions and units.

## 0.1107.9 (2026-12-23, Stage 880; the lab warns where a salt is past the range its dissolving was tested in)

- `docs/TDD_880_TESTED_RANGE.md`. A salt's row says where its dissolving was held to measurements (`tested`); a vessel past it is
  told so once, a warning, and nothing is refused: lead chloride (0 to 80 °C, 0.5 mol/kg of acid), silver iodate (10 to 45 °C) and
  cream of tartar (0 to 50 °C).

## 0.1107.8 (2026-12-23, Stage 1066; titration's free run stops at the end point, and free mode is checked)

- `docs/TDD_1066_TITRATION_FREE.md`. titration's clock is set to 10x, not 60x, at "Open the tap", on its card
  and in its play: at 60x a frame is 20 s of the lab's, some 10 mL with the tap open, and a free screen does not hold the
  clock as a step passes, so the base ran past the end point.
- ctest `lab_verify_free.ID` plays free every experiment with a tap and an answered report row.

## 0.1107.7 (2026-12-24, Stage 1099; a train's merges skip a branch taken out of the queue since it boarded)

- `docs/TDD_1099_SKIP_OUT.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch taken out of the queue after its train boarded it is no longer merged and recorded for a train that 1035
  then ends; the train is made without it (951 at 00:22, 830 at 01:47 tonight).

## 0.1107.6 (2026-12-24, Stage 1098; the sessions' results merged as their records, never a conflict)

- `docs/TDD_1098_SESSION_RESULTS_MERGED.md`. Tooling only: no behaviour of the lab and no record moves.
- `bench/sessions/*.results.txt` merge as the records beside them (`merge=golden`): ours kept, marked, played again on
  the merged build. They were in nearly every hold of the sessions in the train's log.

## 0.1107.5 (2026-12-24, Stage 1097; data/CREDITS.md never a conflict: written again on the merged data)

- `docs/TDD_1097_CREDITS_WRITTEN_AGAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- `data/CREDITS.md` merges as the shader's budgets do (`tools/merge_budget.sh`): ours kept and marked, written again by
  `tools/credits.py --write` on the merged data (the train, or `make budgets` in a worktree). Its conflicts said nothing
  the data does not, yet held branches out of trains (693 and nine stages, 2026-12-24).

## 0.1107.4 (2026-12-24, Stage 1095; an accepted cost survives a merge)

- `docs/TDD_1095_APPROVED_PACE_KEPT.md`. Tooling only: no behaviour of the lab and no record moves.
- Where a branch and main both changed an experiment's pace, its work ceilings and why they were accepted stay with the
  side that alone changed them. Stage 909's accepted `battery` had been put back to main's old one by a merge.

## 0.1107.3 (2026-12-23, Stage 1083; a signed stage its land did not queue is told at once, with why)

- `docs/TDD_1083_SIGNED_REFUSED_TOLD.md`. Tooling only: no behaviour of the lab and no record moves.
- `make errors` names a signed stage whose own land refused it five minutes after its sign-off, with the reason (an hour
  after before, and without it), and looks at branches such as `stage-914-alone` too.

## 0.1107.2 (2026-12-23, Stage 1084; a tooling train whose scratch has moved on lists its entries from a tree of its own tip)

- `docs/TDD_1084_LIST_APART.md`. Tooling only: no behaviour of the lab and no record moves.
- A passed tooling train held past its lane's next train keeps its verdict where main's move reaches none of its
  entries: they are listed from a worktree of its tip (about 4 s), not gated again in full (seven on 12-23).

## 0.1107.1 (2026-12-23, Stage 978; the ears follow the zoom)

- `docs/TDD_978_EARS_FOLLOW_THE_ZOOM.md`. The sound alone changed: no record moves.
- Zoomed from the experiment's opening view (where the ears stand at the user's 2 m), the sound is heard nearer or
  farther as a camera of a fixed angle would stand: 1 m at twice the opening zoom, 0.5 m at four times and closer, up
  to 4 m zoomed out (the inbox's q670 A, provisional, and request 672), gliding, never a step.

## 0.1107.0 (2026-12-24, Stage 1107; points the recorder chose again are kept where the old ones do not hold)

- `docs/TDD_1107_POINTS_THAT_DO_NOT_HOLD.md`. Tooling only: no behaviour of the lab and no record moves.
- `make records` put an experiment's points back where its digests did not move, even where the record's run had just said
  the old ones do not hold on this build; its pace parts were then refused as two or three times dearer, for good.

## 0.1088.14 (2026-12-22, Stage 800; sulfur and sulfur dioxide join the tables)

- `docs/TDD_800_SULFUR_FAMILY.md`. Behaviour: new substances only, which no bench uses. Two records move by digest
  alone, 0 readings (pressure and demo: the three listed equilibria come before the generated ones, which move down).
- **Sulfur** (`sulfur`, rhombic) and **sulfur dioxide** (`sulfur_dioxide`; in solution `sulfur_dioxide_aq`,
  `bisulfite_ion`, `sulfite_ion`), on Goldberg and Parker 1985's one consistent set (J. Res. NBS 90, 341): Henry's law
  and sulfurous acid's two steps, fast equilibria at the constants the rows give (1.229 mol/kg/bar, pKa 1.857 and
  7.173 against their 1.23, 1.86 and 7.17). OBIGT's volumes; the Handbook of Mineralogy's density (2.07 g/cm3) and
  grains' index (2.080); a pale sulfur-yellow placed by eye; SO2 in air Tang, Cox and Kalberer's. The cabinet gives a
  jar of sulfur, as every solid with a thermodynamic row. GAME_SPEC §20 `sulfur_dioxide_species`, `sulfur_unchanged`.
  The first of three stages for the thiosulfate and acid experiment.

## 0.1088.13 (2026-12-23, Stage 1014; a spirit flame calm in still air)

- `docs/TDD_1014_A_STILL_SPIRIT_FLAME.md` (the user's look at Stage 783; T-BURN; GAME_SPEC §12.5). A spirit burner's
  flame is solved steady (it flickered at 12 Hz with nothing in the room to cause it) in a box its soot ends in (it was
  cut flat above the default wick); its drawn temperature eases in at kindling by the screen's time (two SM1 rows when a
  match was struck on the bench). The Bunsen's flames unchanged.

## 0.1088.12 (2026-12-23, Stage 1047; the screen tells the truth)

- `docs/TDD_1047_SCREEN_TELLS_THE_TRUTH.md`. A taken square in a step that asks a free one names what stands there (not
  "Not now"); a volume's measure button is named "volume" (it was "purity"); no record button is in the element tree
  under a report; a burner's flame coloured by its metals is named in words. No record moves.

## 0.1088.11 (2026-12-23, Stage 1068; every experiment played in free mode, once a day on main)

- `docs/TDD_1068_FREE_PLAY_DAILY.md`. Tooling only: no behaviour of the lab and no record moves.
- `samples.yml`'s job `free play`: a wrong answer in free play, which no gate holds for every experiment, is named within a day.

## 0.1088.10 (2026-12-23, Stage 956; a solid tipped or poured is heard landing)

- `docs/TDD_956_GRAINS_LAND.md`. The sound alone changed: no record moves.
- A heap tipped out (Stage 720) or a powder poured lands heard: into a liquid its splash; on glass its grains' blows,
  each its momentum over a set-down's (a fine powder all but silent on glass, coarse grains louder by their mass).
- A stream's speed into the vessel it lands in is its fall's alone: the lab's aloft `cm_s` of a stream is its rate, read
  as a speed since Stage 725 (some 1e-5 cm/s: nothing heard changes).

## 0.1088.9 (2026-12-23, Stage 1034; a game train's long build compiled on four runners side by side)

- `docs/TDD_1034_COMPILED_SIDE_BY_SIDE.md`. Tooling only: no behaviour of the lab and no record moves.
- Where a game train must compile 150 sources or more, three more runners each compile a quarter and hand their objects on.
- A remote run's kit holds the compile commands: ctest `asan_frames` failed in every one that named it.

## 0.1088.8 (2026-12-23, Stage 1039; the game played by hand, by text)

- `docs/TDD_1039_PLAYED_BY_HAND.md`. No behaviour of the lab and no record moves.
- `chem_tool play ID --hand` and `tools/play.py open ID --hand` take what a hand does, at places of the screen (move,
  press, release, click, wheel, pan, keys), and tell what a screen reader would, each thing with its place. No internal
  name is taken or told: what a player cannot do this way is a gap in what the screen tells.

## 0.1088.7 (2026-12-23, Stage 1032; the end cards show the pupil's own figures)

- `docs/TDD_1032_END_CARDS_PUPILS_FIGURES.md`. No behaviour of the lab moves.
- The titration's and Henry's end cards give the readings the pupil recorded, not the burette empty or the syringe as the
  bench first stood; the calorimeter's gives the water the reaction made, the report's own figure, not half of it.

## 0.1088.6 (2026-12-23, Stage 1029; a notice told again folds into one line)

- `docs/TDD_1029_NOTICES_FOLD.md`. A notice of one item at one level in the same words, its figures aside, folds into
  the one before it: the latest, last, with how often ("(180 times)"). A playtest's dry-boiling beaker wrote over 180
  "bumped at" lines; now one.

## 0.1088.5 (2026-12-23, Stage 1031; the census's plays are silent)

- `docs/TDD_1031_PLAYS_SILENT.md`. Tooling only: no behaviour of the lab and no record.
- `tools/pass_times.py` (and so `tools/census.py`) starts every Godot with `--audio-driver Dummy`: an automated play never
  reaches the speakers (the user).
- `data/pace.json`: ammine's, iodine_clock's, activity_series' and crystal_violet's `owed` taken out (back under their
  records; Watch's daily hold).

## 0.1088.4 (2026-12-23, Stage 955; a front between two layers drawn)

- `docs/TDD_955_FRONT_DRAWN.md`. GAME_SPEC §12.1 "A front drawn".
- A front between two layers that mix (Stage 909's, on their column's link) is drawn as its profile: each layer's colour
  runs on into the other's by 0.5 erfc(|z - b| / l) about their boundary, l = 2 sqrt(D t) as the gradient across a split
  vessel's (Stage 112). Its half-width is capped at an eighth of the thinner layer. A boundary of liquids that do not
  mix, or a settled link, stays a step. `LayerView::front_mm` gives the half-width.
- Pictures move; no digest moves. The shader's budgets rose by 32 instructions a pass.

## 0.1088.3 (2026-12-23, Stage 951; cream of tartar crystallises at a rate, on crystals or by a first one, not at once)

- `docs/TDD_951_TARTAR_AT_A_RATE.md`. A solution of it a little past saturation stays clear; well past it, first crystals come at
  Gerbaud's 1996 times. Its growth is copper sulfate's, assumed.
- Known wrong: a second study's crystals come 40 to 160 times sooner than the law gives.
- Named: the other 25 salts entered by their solubility product come out at once.

## 0.1088.2 (2026-12-23, Stage 997; the pace counted on GitHub's ARM runners, reported only)

- `docs/TDD_997_PACE_ON_ARM.md`. No behaviour of the lab and no record moves.
- After a land the short experiments' instructions are counted on an ARM runner and held to `data/pace.json` by each
  experiment's measured ratio to the Mac's. It refuses nothing yet.

## 0.1088.1 (2026-12-23, Stage 914; hot copper oxide gives its oxygen to hydrogen)

- `docs/TDD_914_COPPER_OXIDE_AND_HYDROGEN.md`. CuO + H2 -> Cu + H2O at the rate Bond and Clark measured (ORNL-2815, 1960), slow at
  first, then faster as copper spreads through the oxide. A new rate law, `autocatalytic`. No bench shows it yet.

## 0.1088.0 (2026-12-23, Stage 1088; main's counted paces are kept at once)

- `docs/TDD_1088_PACES_KEPT_AT_ONCE.md`. Tooling only: no behaviour of the lab and no record moves.
- After a land that moves the game, main's own costs are kept as soon as they are counted, not after the pictures' holds:
  a branch is let through sooner where only main is dear (Stage 1074).

## 0.1082.9 (2026-12-23, Stage 939; lead chloride in strong acid: the search for its constants, parked)

- `docs/TDD_939_LEAD_IN_ACID_PARKED.md`. Documents only: no behaviour of the lab and no record moves.

## 0.1082.8 (2026-12-22, Stage 827; lead chloride, silver iodate and cream of tartar dissolve and come out as measured)

- `docs/TDD_827_LEAD_CHLORIDE_IODATE_TARTAR.md`. Three sparingly soluble salts and their ions, each by its source: lead chloride with
  its chloro complexes (Hagemann 1999's set), silver iodate (the IUPAC series), cream of tartar with tartaric acid's two steps.
- A solid whose metal makes a complex with its own anion dissolves as its bare ions.
- Known wrong: lead chloride in hydrochloric acid past 0.5 N dissolves too much (2.5 times at 2 N, over 12 at 5 N).

## 0.1082.7 (2026-12-23, Stage 941; a flame as one body at the old redraw cost)

- `docs/TDD_941_A_FLAME_AT_ITS_OLD_COST.md` (the follow-up of Stage 648, question 438). Stage 648's flame as one body
  cost a full redraw some 1.4 ms more (by the compiler's layout, not more work): the field's channel picked by a dot
  again, the flame's parts read in one loop the compiler does not write out, the tracer's cover-only reads reading no
  parts, the rows read in their old order. The full redraw back at parity on the play (15.85 ms against main's 15.99,
  648's 17.42); the same picture to the bit; the shader's and the passes' budgets lower.

## 0.1082.6 (2026-12-23, Stage 998; the air beside a boil held by the gas's measure)

- `docs/TDD_998_AIR_BESIDE_A_BOIL.md`. The step guide held the air a boil sweeps out to 6 % of itself a step all the way
  down; beside a vapour over its own liquid that is most of the gas, it is held as a share of the whole gas. mountain at
  100x 102 to 74 steps, vapour's worst minute 47 to 22 steps (48 M instructions). An exact washout was tried and dropped:
  the steam is held at its saturation, and the air's share with it.

## 0.1082.5 (2026-12-23, Stage 999; the threaded lab is compared once the kept time has run)

- `docs/TDD_999_THE_LAST_FRAME_WAITS.md`. No behaviour of the lab and no record moves.
- `lab_tests.threaded.13` failed now and then on a slow runner: it compared two screens while a frame's time was still owed
  to the next frame. Its last frame now waits; what it compares is unchanged.

## 0.1082.4 (2026-12-23, Stage 973; the smooth walk plays a piece of a frame once for all its tiles)

- `docs/TDD_973_A_PIECE_PLAYED_ONCE.md`. The checker alone: no behaviour of the lab or the screen changes and no record moves.
- A frame halved for several tiles is no longer played again for each two of them: 21 % less time over six experiments, the same findings.
- Four walks at once on a runner, a thread each (two before): 29 % less, the same findings.

## 0.1082.3 (2026-12-23, Stage 985; a thermometer's stem lands as it stands)

- `docs/TDD_985_STEM_LANDS_AS_IT_STANDS.md`. The screen's picture only: no digest moves.
- A thermometer standing in a beaker was drawn unlifted, as in hand, while a click on it was held, and at its landing's
  end it was lifted to its layer at once (SM1, `thermometer` 3 and 5 on main). A click that does not move it draws it
  as it stands; on its way in it is lifted by as much of its foot as is in the vessel.

## 0.1082.2 (2026-12-23, Stage 909; a front between two layers held on their link)

- `docs/TDD_909_FRONT_PROFILE.md`. Two layers that meet at a sharp step stay two cells: what crosses between them, matter
  and heat, is the closed form of two media meeting at their front's age, coming to the middles' law as it ages.
- A steep step is no longer split into thin layers; a parcel landing between two such layers mixes into the nearer and
  thickens the front (`battery` had grown 6 to 7 cells on its left, at 3.07 times its recorded instructions).
- A knob's ideal limit is in effect on the step a pour lands. A save from before goes on with its columns as they were.
- Invariant FP1 holds every front's age. The bands are still drawn sharp at a front.

## 0.1082.1 (2026-12-23, Stage 1078; a train's failure takes a branch out only at the tip that rode)

- `docs/TDD_1078_FAILED_AT_ITS_TIP.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch mended and queued again while its failed train still ran stays queued at its new tip (1074 was taken out
  at 22:00 by its old train's verdict).

## 0.1082.0 (2026-12-23, Stage 1082; a train's records on its tip made side by side)

- `docs/TDD_1082_TRAIN_RECORDS_FANNED.md`. Tooling only: no behaviour of the lab and no record moves.
- The golden records and times a train makes again on its tip run three at a time, the longest first, as
  `make verify-record` runs a branch's: they ran one after another (1,153 s for the game train of 20:43).

## 0.1076.1 (2026-12-23, Stage 1074; a branch's own pace hold refuses it for what it adds, not for main's slowdown)

- `docs/TDD_1074_A_BRANCH_HELD_FOR_WHAT_IT_ADDS.md`. Tooling only: no behaviour of the lab and no record moves.
- A land's pace hold lets an experiment through where the main it merged was measured over the record too and the branch is
  within 5 % of it, and says so with main's tip and owner; `LAND_PACE_BESIDE=0` holds to the record alone.

## 0.1076.0 (2026-12-23, Stage 1076; a train main has moved past is made again before CI's run, not after it)

- `docs/TDD_1076_MOVED_PAST_ENDS.md`. Tooling only: no behaviour of the lab and no record moves.
- The train's settle test over main is asked before its push and while CI runs, each time main moves: where it would
  make the train again, it is made again there and then, and its run cancelled (87b195dad: 37 min and 227
  runner-minutes after main had already moved past it).

## 0.1073.1 (2026-12-23, Stage 1067; a failed train's CI run ends once it is made again)

- `docs/TDD_1067_FAILED_RUN_ENDS.md`. Tooling only: no behaviour of the lab and no record moves.
- A failed train made again without its culprit, or halved, has its CI run cancelled at once: its runners go to the
  trains waiting (01533319c's run held 15 jobs for 15 minutes after it was made again).

## 0.1073.0 (2026-12-23, Stage 1073; a stage made on a signed stage waiting in the queue carries it)

- `docs/TDD_1073_SIGNED_BELOW_QUEUED_CARRIED.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch holding a signed stage's signed tip whole is no longer held while that stage waits in the queue (its own gate
  on a merge of main): it carries it (959, 978, 980, 1011 lost 65ac2e08d over 956).

## 0.1065.1 (2026-12-23, Stage 1062; a passed game train's verdict carries over append-only registries)

- `docs/TDD_1062_REGISTRIES_CARRY.md`. Tooling only: no behaviour of the lab and no record moves.
- Main moved by another game land that shares only append-only registries with a passed train (data/sources.json, the
  credits, the simplifications, test lines of native/CMakeLists.txt) no longer gates the train again on CI: merged
  again, the registries' own checks run here.

## 0.1065.0 (2026-12-23, Stage 1065; test lines alone in native/CMakeLists.txt hold no pace)

- `docs/TDD_1065_TEST_LINES_HOLD_NO_PACE.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch whose native/CMakeLists.txt change is added test lines alone (add_test, its properties, comments) no longer
  builds chem_tool and holds the pace at its land.

## 0.1064.4 (2026-12-23, Stage 992; a wall is cut at its liquid's line without a sliver)

- `docs/TDD_992_NO_SLIVER_AT_THE_SPLIT.md`. Rounding could leave some 4e-14 m of glass between where a stretch of wall ends
  and the split of its two cells: it stood in one cell with the other's surroundings, and made the junction's glass
  pass 7e9 W/K instead of 0.04, which undid Stage 663's smoothing there. A split within a picometre of an end is that end.

## 0.1064.3 (2026-12-23, Stage 1016; a current's heat is in the temperatures the heat solve begins from)

- `docs/TDD_1016_THE_CURRENTS_HEAT_IS_SEEN.md`. A circuit's step changed its cells without their temperatures being derived
  again, so the heat it gave was conducted on a step late, in every electrolysis and battery. Mended (T-CORE-18); no limit moves.

## 0.1064.2 (2026-12-23, Stage 1024; the spectrophotometer is in Supplies, not Storage)

- `docs/TDD_1024_SUPPLIES_NOT_STORAGE.md`. Three cards (standard_addition, job, kc) send the player to Supplies, where it is.

## 0.1064.1 (2026-12-23, Stage 1025; the text player sets a plunger by its play's own name)

- `docs/TDD_1025_PLUNGER_BY_NAME.md`. No behaviour of the lab changes and no record moves.
- `chem_tool play` (and `tools/play.py`) takes `drag plunger:co2 to plunger:co2@65`, the name henry's own play uses, and
  says so in `look` and `help`: a text player can finish henry.

## 0.1064.0 (2026-12-23, Stage 1064; a lane boards only branches still queued when its train is made)

- `docs/TDD_1064_STILL_QUEUED.md`. Tooling only: no behaviour of the lab and no record moves.
- A lane's train is made of the branches still queued at their tip just before it is made: stage-1063, landed alone,
  no longer rides a tooling train 14 seconds after.

## 0.1063.0 (2026-12-23, Stage 1063; a run of some experiments alone is estimated as its own)

- `docs/TDD_1063_ONLY_ITS_OWN_ESTIMATE.md`. Tooling only: no behaviour of the lab and no record moves.
- `make pace-hold ONLY='a b'` (and pace-work, pace-parts, study pass) is no longer refused on the whole catalogue's
  estimate: the slots key it by how many experiments it names.

## 0.1060.1 (2026-12-23, Stage 1059; a land after the inbox queued the signed tip waits for it)

- `docs/TDD_1059_SIGNED_RIDES_ONCE.md`. Tooling only: no behaviour of the lab and no record moves.
- `make ask-wait COMMIT=1 && make land` after the inbox has queued the signed tip (Stage 1018) waits for that entry; the
  sign-off commit no longer moves the queued tip, asks a new gate or makes a second train.

## 0.1060.0 (2026-12-23, Stage 1060; a stage made on a signed stage that left by conflict carries it)

- `docs/TDD_1060_SIGNED_BELOW_CARRIED.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch holding whole the tip of a signed stage below it that left the queue by a conflict carries that stage, not
  held for it (959, 978, 980, 1011 lost a train they were on).

## 0.1058.1 (2026-12-23, Stage 1057; a branch is behind only one queued ahead of it)

- `docs/TDD_1057_BEHIND_ONLY_AHEAD.md`. Tooling only: no behaviour of the lab and no record moves.
- The queue's "behind" holds a branch only behind one queued ahead of it: 780 and 880, each behind the other, no longer
  wait for ever.

## 0.1058.0 (2026-12-23, Stage 1058; a circle in the queue is told as the conductor holds it now)

- `docs/TDD_1058_CIRCLES_AS_THE_CONDUCTOR_HOLDS.md`. Tooling only: no behaviour of the lab and no record moves.
- `make errors`: a branch behind one that is made on it is no part of a circle (the conductor drops that hold, Stage 1043),
  and a failed gate is not told again once its branch is queued at a newer tip.

## 0.1056.0 (2026-12-23, Stage 1056; a branch left out of a train on golden records boards again with them made before CI)

- `docs/TDD_1056_LEFT_OUT_RECORDS_KEPT.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch a train leaves out on golden records keeps their ids for its tip; queued again at that tip, the next train
  makes them before its CI instead of failing on them again (827: 49 minutes).

## 0.1055.0 (2026-12-23, Stage 1055; pace_held's build waits for its slot; citation files never hold a pace)

- `docs/TDD_1055_PACE_BUILD_WAITS_ITS_SLOT.md`. Tooling only: no behaviour of the lab and no record moves.
- A land's pace hold builds chem_tool with LOCAL=only (a busy Mac no longer reads as a failed build), and the
  citation registry (data/references*.json) no longer triggers it.

## 0.1050.3 (2026-12-23, Stage 995; the sampled tests at every sample, once a day on main)

- `docs/TDD_995_EVERY_SAMPLE.md`. Tooling only: no behaviour of the lab and no record moves.
- `samples.yml`: the 22 test files that hold every third ray or pixel to the truth hold them all, daily, outside every land.

## 0.1050.2 (2026-12-23, Stage 1048; the cells-and-profiles rule written where every kernel session reads it)

- `docs/TDD_1048_CELLS_AND_PROFILES.md`. No behaviour of the lab and no record moves.
- GAME_SPEC §6 "Cells and profiles: one model, everywhere" and REDESIGN §3, in the user's words (2026-12-23): a cell is
  its bounds, its whole numbers and a few-parameter profile of a known shape; a link carries the gradient; a cell splits
  only where its shape cannot hold its state, by a measured test; no stored fine grid; no path special to a field.

## 0.1050.1 (2026-12-23, Stage 1043; a branch is never behind one made on it; a held behind is said)

- `docs/TDD_1043_NEVER_BEHIND_ITS_OWN.md`. Tooling only: no behaviour of the lab and no record moves.
- The queue's "behind" never holds a branch behind one made on it (827 and 880 each waited for the other), and a
  branch held behind is said in the log and by land-status.

## 0.1050.0 (2026-12-23, Stage 1050; main_tool's diff no longer crashes pace-parts RECUT once main moved)

- `docs/TDD_1050_MAIN_TOOL_DIFF.md`. Tooling only: no behaviour of the lab and no record moves.
- `make pace-parts RECUT=1` (and the train's measures on main's build) no longer die of a TypeError once main moved.

## 0.1044.1 (2026-12-23, Stage 1013; the trains' waiting jobs get the runners first)

- `docs/TDD_1013_TRAINS_FIRST.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch's gate, a remote run and main's gates and smooth walk hold their shards while a train's job waits for a runner,
  10 minutes at most.

## 0.1044.0 (2026-12-23, Stage 1044; branches that hold each other in the queue are an alarm)

- `docs/TDD_1044_HOLDS_IN_A_CIRCLE.md`. Tooling only: no behaviour of the lab and no record moves.
- Queued branches that wait for each other, at any depth and by any kinds of hold, are an error in `make errors` and an alarm
  to the Inbox at the next `make`, with the branches, the holds between them and what ends it.

## 0.1038.4 (2026-12-23, Stage 1036; a branch boarding on its records verdict has them made on the train's tip before CI)

- `docs/TDD_1036_RECORDS_VERDICT_MARKED_AT_BOARDING.md`. Tooling only: no behaviour of the lab and no record moves.
- The golden records a branch's own gate failed on (it boarded on 'records', Stage 757) are made on the train's tip
  before its CI, not after a CI failure on them.

## 0.1038.3 (2026-12-23, Stage 881; foam: a soap's foam on a boiling liquid, over its brim)

- `docs/TDD_881_FOAM.md`. A soap (sodium dodecyl sulfate) in a boiling liquid holds its steam up as a foam: toward the
  steam's flow times the foam's lifetime (Bikerman's foaminess; Thakore et al. 2021's half-life of 1 wt% SDS at 100 C,
  as far as the soap reaches its CMC), collapsing at that rate; what passes the brim runs over as a boil-over, warned of
  before it boils, near its brim and when it foams over; drawn white. No shipped experiment boils a soap: no record moves.

## 0.1038.2 (2026-12-23, Stage 1005; the shared ccache gets room)

- `docs/TDD_1005_CCACHE_ROOM.md`. Tooling only: no behaviour of the lab and no record moves.
- The worktrees' shared ccache is 80G, not 40G (it was full, about 230 cleanups a day), and its size is set in its own
  ccache.conf rather than on every compile's line.

## 0.1038.1 (2026-12-23, Stage 1006; a slimmer CLAUDE.md, the session rules in docs/SESSIONS.md)

- `docs/TDD_1006_SLIM_CLAUDE_MD.md`. Docs only: no behaviour of the lab and no record moves.
- CLAUDE.md 42 % smaller (the user's change, question 713); the Stage Workflow and the long Testing rules verbatim in
  `docs/SESSIONS.md`, with the target.

## 0.1038.0 (2026-12-23, Stage 1038; a stage queued with its top boards only beside it)

- `docs/TDD_1038_WITH_ITS_TOP.md`. Tooling only: no behaviour of the lab and no record moves.
- `make land WITH=stage-M`: the stage boards a train only beside its top, never alone; a train split by a failure
  leaves the whole group out of the queue together.

## 0.1035.2 (2026-12-23, Stage 1020; routine tooling stages signed by rule)

- `docs/TDD_1020_SIGNED_BY_RULE.md`. Tooling only: no behaviour of the lab and no record moves.
- A sign-off asked for a tooling-only branch (no game code, data, records or approvals; its tools' self-tests pass; its
  cited runs reached the goldens) is signed by rule at once; every 5th, and any touching the train, the gate's workflow
  or the inbox, stays for the inbox's hand (AUTO_SIGN=0: off; auto_signed.log).

## 0.1035.1 (2026-12-23, Stage 1023; a game branch's pace held on the Mac before it boards)

- `docs/TDD_1023_PACE_HELD_BEFORE_BOARDING.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch that can move an experiment's cost has its instructions held at its land again (make pace-hold), until
  Gate's ARM pace job holds them in the branch gate (LAND_PACE_BRANCH=0, the swap).

## 0.1035.0 (2026-12-23, Stage 1035; a branch taken out is not landed by the train still carrying it)

- `docs/TDD_1035_TAKEN_OUT_IS_NOT_LANDED.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch taken out of the queue while its train rides (make land-out) is never landed by it: the train ends before its
  push, the rest made a train again; a train whose every branch was taken out stops waiting and its run is cancelled.

## 0.1030.2 (2026-12-23, Stage 996; a build takes the objects of the builds nearest to it, not the newest)

- `docs/TDD_996_THE_NEAREST_BUILDS_OBJECTS.md`. Tooling only: no behaviour of the lab changes and no record moves.
- A gate's build starts from the compiled objects of the builds whose files are most like its own; a train compiled 468 files again beside its own twin's.

## 0.1030.1 (2026-12-23, Stage 1018; the inbox's sign-off queues the signed tip itself)

- `docs/TDD_1018_SIGNED_IS_QUEUED.md`. Tooling only: no behaviour of the lab and no record moves.
- A stage signed by the inbox (or the user through it) is queued at the tip asked, no session's worktree touched
  (`land.py queue-signed`; the queue entry carries the sign-off); one still signed and not queued after 30 min is an
  alarm to its owner. A branch's own alarms write to a scratch inbox, never the live one.

## 0.1030.0 (2026-12-23, Stage 1030; a Godot run with no player plays no sound)

- `docs/TDD_1030_HIDDEN_RUNS_SILENT.md`. Tooling only: no behaviour of the lab and no record moves.
- Every run under `tools/slots.py gpu` starts Godot with `--audio-driver Dummy`, as its window is hidden: no sound on the
  speakers (`GPU_AUDIO=1` or `GPU_WINDOW=1`: heard); `make run` keeps its sound.

## 0.1022.2 (2026-12-23, Stage 1015; a gate run an ask cites is checked)

- `docs/TDD_1015_CITED_RUNS_CHECKED.md`. Tooling only: no behaviour of the lab and no record moves.
- `make ask` reads every CI run the ask cites and writes into it what each reached (the golden comparison finished,
  shards failed, or stopped before any golden); a sign-off citing one that compared no golden is refused (RUNS_SAID=1:
  asked anyway, said).

## 0.1022.1 (2026-12-23, Stage 1012; the early run cancelled once the moved tip's run has planned)

- `docs/TDD_1012_EARLY_RUN_ENDS_AT_THE_PLAN.md`. Tooling only: no behaviour of the lab and no record moves.
- Once a moved tip's run has planned (Stage 1010), its early run is cancelled: its runners go to the moved run's shards.

## 0.1022.0 (2026-12-23, Stage 1022; main's own failures, found by a train's search, are owned)

- `docs/TDD_1022_MAINS_OWN_FAILURES_OWNED.md`. Tooling only: no behaviour of the lab and no record moves.
- `make errors` reads `land/main_fails.jsonl` (Stage 1021): each entry that fails on main alone is an error with an owner,
  open until it is closed by hand, and opened again by a later failure.

## 0.1021.1 (2026-12-23, Stage 1017; the ledger tells failures from waits, and how fast it closes them)

- `docs/TDD_1017_FAILURES_AND_WAITS.md`. Tooling only: no behaviour of the lab and no record moves.
- `make errors` counts failures and waits apart, says what was opened and closed in six hours, lists first what holds the
  most landings, and sends a failure twelve hours old to the Inbox with a proposal instead of asking its owner again.

## 0.1021.0 (2026-12-23, Stage 1021; main probed before the first merge is blamed)

- `docs/TDD_1021_MAIN_PROBED_BEFORE_THE_FIRST_MERGE_IS_BLAMED.md`. Tooling only: no behaviour of the lab and no record moves.
- A failed train's search that ends at its first merge runs main alone first: a failure main has too is main's, told,
  and no branch is left out for it.

## 0.1010.1 (2026-12-23, Stage 1001; a sign-off is asked complete)

- `docs/TDD_1001_ASKS_COME_COMPLETE.md`. Tooling only: no behaviour of the lab and no record moves.
- `make ask` (a sign-off) refuses a behaviour stage whose every short experiment's pace was not held on what is asked
  (`make pace-hold`, stamped), and a screen stage without a test at a person's pace that its branch adds or changes;
  `INCOMPLETE='why'` asks anyway, said in the request.

## 0.1010.0 (2026-12-23, Stage 1010; a train's tip moved by its records is pushed at once, starting from the early run's passes)

- `docs/TDD_1010_MOVED_TIP_AT_ONCE.md`. Tooling only: no behaviour of the lab and no record moves.
- A game train's tip that its records moved is pushed at once to land/train-moved*, beside its early run. Its plan
  starts from what that run's shards have finished (`ci.py early-results`), with no 20-25 minute wait for its end.

## 0.1009.10 (2026-12-23, Stage 966; the black card in the alkaline earths' supplies)

- `docs/TDD_966_CARD_IN_ALKALINE_EARTHS.md`. The alkaline earths' cabinet holds a black card, and its hydroxide card says to
  stand a faint tube on it. Its records made again: its time about 4 minutes (was 3).

## 0.1009.9 (2026-12-23, Stage 968; a new species recompiles what names one, not the whole lab)

- `docs/TDD_968_A_SPECIES_RECOMPILES_LESS.md`. No behaviour of the lab changes and no record moves.
- The lab's internal headers no longer include the generated list of species: adding one compiles 61 sources fewer again.

## 0.1009.8 (2026-12-23, Stage 945; a black card in the supplies, stood behind test tubes so faint precipitates show)

- `docs/TDD_945_BLACK_CARD.md`. No bench changes and no record moves.
- A new item in the supplies, `black_card`: a black matte card on a foot with six places before it, as a rack's. The
  card is a body of the optical pass behind its tubes (a flat black paint's measured reflectance), so a faint white
  precipitate in a tube on it shows against black.

## 0.1009.7 (2026-12-23, Stage 948; the lab heard by two ears at the cursor, two metres out in the room)

- `docs/TDD_948_TWO_EARS.md`. The sound alone changed: no record moves.
- The screen's sound is heard by two ears 0.15 m apart at the cursor, 2 m in front of the bench: each source by its
  distance to each ear, its delay and the head's shadow (Brown and Duda), the room's reverberation 0.6 s (ANSI S12.60).
  Everything is quieter than at the 0.5 m it was made for (a source ahead 2 m away 12 dB down), and moves between the
  ears as the cursor crosses the bench.
- A burner under a vessel is heard from under it (it was heard from its own squares).
- A half-open pour, held to two CC0 recordings (analysis only): its spectrum's balance, its bubbles' pulses and its
  column's resonance as theirs; it was too loud for its distance, not wrong in kind, and is left as it was.

## 0.1009.6 (2026-12-23, Stage 898; bromine and chlorine water, and a halogen that displaces another)

- `docs/TDD_898_BROMINE_AND_CHLORINE_WATER.md`. Chlorine and bromine dissolve, react with water to their weak acids, and colour it; chlorine turns
  bromide to bromine, bromine iodide to iodine. Every balance by the NBS tables; chlorine's solubility within 5 % from 10 to 60 °C,
  bromine's in potassium bromide within 9 % to 1 mol/L.
- No liquid bromine, and no experiment with them, yet.

## 0.1009.5 (2026-12-23, Stage 936; data/times.json remade whole, and held by its seconds)

- `docs/TDD_936_TIMES_BY_SECONDS.md`. No behaviour of the lab changes and no digest moves.
- The times kept were stale since Stage 679 lengthened every person run (the median 13 %): made again, the minutes
  shown move up by one in 34 experiments.
- `verify --times-check` holds the seconds within a tenth, not the minutes, so the next such change asks for it.

## 0.1009.4 (2026-12-23, Stage 1008; records main moved are the train's: a branch is not made to remake them)

- `docs/TDD_1008_RECORDS_MAIN_MOVED_ARE_THE_TRAINS.md`. Tooling only: no behaviour of the lab and no record moves.
- A record both sides made no longer fails a branch's gate, and a branch's own records made before main's game files
  moved are made once on the train's tip before its CI (at most ten; a larger set is CI's): no remake after a merge.

## 0.1009.3 (2026-12-23, Stage 1007; a compiler cache a newer one replaced is deleted)

- `docs/TDD_1007_CACHES_REPLACED.md`. Tooling only: no behaviour of the lab changes and no record moves.
- GitHub's 10 GB of caches held two generations of the Linux ones, and dropped Windows'.

## 0.1009.2 (2026-12-23, Stage 1003; a stage held behind a base nobody queued, told to the base's owner and the inbox)

- `docs/TDD_1003_HELD_BEHIND_UNQUEUED.md`. Tooling only: no behaviour of the lab and no record moves.
- A queued stage held over an hour behind a base not queued is an alarm to the inbox and the base's owner (then
  daily); the hold's time is kept across the conductor's restarts. Six signed stages waited 4 to 23 h so today.

## 0.1009.1 (2026-12-23, Stage 1002; the flame store is checked, not remembered)

- `docs/TDD_1002_THE_STORE_IS_CHECKED.md`. Tooling only: no behaviour of the lab and no record moves.
- Main's Windows build was cut at 100 minutes: the flames it takes ready made had been dropped from their store, and this
  Mac's note still called them shared. A gate now looks for them there and shares them again; older branches' tools can no
  longer empty the store.

## 0.1009.0 (2026-12-23, Stage 1009; the target written down, and make efficiency)

- `docs/TDD_1009_THE_TARGET.md`. Tooling only: no behaviour of the lab and no record moves.
- `docs/WORKFLOW.md` opens with the target every session maximises (landings per usage week); `make efficiency` shows it
  now (`tools/efficiency.py`, the inbox's measure).

## 0.1004.0 (2026-12-23, Stage 1004; a failed train finds its culprit without remaking every merge)

- `docs/TDD_1004_CULPRIT_WITHOUT_THE_WHOLE_SEARCH.md`. Tooling only: no behaviour of the lab and no record moves.
- A train whose tip's records do not hold is bisected (about log2(N) checks, 3 for 8 stages, not 8); a CI failure
  whose entries one stage's change alone reaches by the impact map leaves that stage out with no search.

## 0.1000.0 (2026-12-23, Stage 1000; make records times only what the stage can move)

- `docs/TDD_1000_TIMES_IN_SCOPE.md`. Tooling only: no behaviour of the lab and no record moves.
- `make records` runs `times-record` over the stage's own experiments and those whose tutorial changed (every one where
  the screen's person run or the catalogue changed), not all 101: 11.2 Mac slot-hours a day; every time is still held by
  `verify_golden.*` at the train and on main.

## 0.994.3 (2026-12-23, Stage 989; a cool vessel's boil-over warning walked once, not every step)

- `docs/TDD_989_COOL_SWELL_COST.md`. No behaviour of the lab and no record moves.
- Stage 768's warning walked a cool vessel's swell every step it took any heat (beer and kc at 100x, 1.22 and 1.24 of
  their records): it keeps a liquid and a heat under which the vessel does not run over, walked again only past either.
  `beer` 1002 M to 878 M instructions at 100x, `kc` 600 M to 525 M.

## 0.994.2 (2026-12-23, Stage 993; a passed train is not held for another lane's over the documents both change)

- `docs/TDD_993_NOT_HELD_FOR_DOCUMENTS.md`. Tooling only: no behaviour of the lab and no record moves.
- Stage 892's hold of a passed train for another lane's remade train no longer counts docs/ (ARCHITECTURE.md above
  all) or data/CREDITS.md, which merge apart: 230 of the day's 478 held train-minutes were for docs/ARCHITECTURE.md.

## 0.994.1 (2026-12-23, Stage 991; a pace alarm on main is over when main is back to the tip before it)

- `docs/TDD_991_WON_BACK_WHOLE.md`. Tooling only: no behaviour of the lab and no record moves.
- main's pace holds keep the experiments' figures of the tip before an alarm; once main holds again, the alarm stays
  open ("fixed forward in part", told once) until each is within 3 % of that tip, not only under its record's margin
  (768 cost 26.5 %, its fix won 5 % back, and the rest stayed unseen).

## 0.994.0 (2026-12-23, Stage 994; a branch is matched whole in the approvals' lists)

- `docs/TDD_994_BRANCH_MATCHED_WHOLE.md`. Tooling only: no behaviour of the lab and no record moves.
- A sign-off's request takes its own branch's lists alone (stage-9 took every stage-9xx's), and the inbox's self-test, over
  200 s for it, takes 6 s and reads none of the machine's lists.

## 0.988.0 (2026-12-23, Stage 988; the user's own build keeps its jobs and goes alone)

- `docs/TDD_988_USER_BUILDS_WHOLE.md`. Tooling only: no behaviour of the lab and no record moves.
- `make run` and `make play-ready` (SLOTS_USER) build with every job they ask for, and no other run starts while they
  run (16:05: the user's `make run` built at -j 1 for ten minutes). `make ask` with a LOOK of `make run` starts
  play-ready in a stale worktree itself.

## 0.987.1 (2026-12-23, Stage 967; a branch held behind another is looked at again: a merge now clean drops it)

- `docs/TDD_967_BEHIND_LOOKED_AT_AGAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- Stage 859's "behind" is merged again each round (once a tip pair and main); one now clean is dropped (827 waited behind
  800 from 09:17, clean by 12:13 after Stage 947).

## 0.987.0 (2026-12-23, Stage 987; make land-out: a queued branch taken out of the queue by its owner)

- `docs/TDD_987_LAND_OUT.md`. Tooling only: no behaviour of the lab and no record moves.
- `make land-out B=stage-N WHY='...'` takes a queued branch out of the queue, its state "stopped" with the why; no
  more editing queue.json by hand or waiting for a train to fail on a branch that should wait.

## 0.984.2 (2026-12-21, Stage 648; what a flame meets on the bench)

- `docs/TDD_648_WHAT_A_FLAME_MEETS.md` (T-BURN-11b, Stage 616b; GAME_SPEC §12.5 "What a flame meets"; R-BURN-1).
  - **One gap on the bench**: a vessel over a burner stands on its tripod's gauze, a crucible in its triangle, either's
    bottom 54.45 mm over a gas burner's mouth and 51.05 mm over a spirit burner's wick (`bench_gap_mm`).
  - **Solved under it**: each rung whose free flame reaches that gap is solved again under a 250 mL beaker on a wire
    gauze and under a crucible, each as drawn (the crucible sloping out to its rim, open air over it). The flame
    spreads under the bottom, curls up the crucible's sides and is held under the gauze beside the beaker, its gas
    passing it. 84 new rungs, on the runners; one whose light reaches its domain's top is solved again open over it.
  - **Seen to what stands there** (question 116, after the look at request 110): over a vessel the light in front of
    it alone is drawn; the light behind it is hidden (it was drawn through the crucible). No flat top, no band moving
    up the crucible as the collar turns.
  - **The gauze**: a pressure loss by Azizi's fit for woven screens (2019), a laboratory gauze of 10 mesh, 24 SWG iron
    wire (`bench/wire_gauze`).
  - **Retired**: Stage 320's floors at four shares of the free flame (312 rungs). No free rung moved and no rung was
    re-keyed. The warm floor was not made: no readable source.
  - **Read at the gap**: a vessel set down onto its tripod mixes the free flame into the one under it by the gap,
    smoothly, eased in over the first 10 mm its tip passes the bottom.
  - **Soot up a vessel's side**: the gas that left its base's edge; a crucible over a yellow flame blackens up its sides.
  - **The shimmer under a vessel**: the hot layer under its bottom bends what is seen past it more (a lens at high zoom).
  - **A guard**: `Ui::flame_floor` lets the tests hold every glass over a Bunsen, and a beaker and a crucible over every
    other burner, to the bench's gap.
  - **The soot a sooty flame lays on its glass** is read under that glass at the bench's gap.
  - **What is given up**: one vessel width, one height, the four floors (TDD §6).
  - **A flame is one optical body** (request 331's pale crucible; question 359 A): its soot and inner cone its parts, combined at each wavelength as the three stacked bodies were (equal to rounding), so a flame takes one of a pixel's four bodies; a crucible over a lazy Bunsen with its soot film is whole at every air. `lab::optics_dropped` counts pixels past four (tested to none). The full redraw costs some 1 ms more (question 438).

## 0.984.1 (2026-12-23, Stage 982; a land's refresh forgets only branches' records, never the train's files)

- `docs/TDD_982_REFRESH_KEEPS_TRAIN_FILES.md`. Tooling only: no behaviour of the lab and no record moves.
- A land's refresh no longer unlinks main's pace measures (main-parts, main-floors) a train is about to read, nor the
  cache's alarms, known failures, smooth blame and timeouts; a measure whose file is gone is made again.

## 0.984.0 (2026-12-23, Stage 984; a crash of check_pace is the tool's, run once more, never a search for whose)

- `docs/TDD_984_TOOL_CRASH_NOT_A_STAGE.md`. Tooling only: no behaviour of the lab and no record moves.
- A traceback from the train's pace parts check is said as the tool's, run once more, then without main's figures
  beside; it is no longer read as a stage's refusal that starts the search for whose.

## 0.981.0 (2026-12-23, Stage 981; the train's slots asked first, its waits said, main's build kept over tooling lands)

- `docs/TDD_981_TRAIN_SLOTS_FIRST.md`. Tooling only: no behaviour of the lab and no record moves.
- The train's records steps ask the machine's slots ahead of other waiting runs (not of the user's own), say their
  waits in the train's log, and main's build for its pace parts is kept where main moved by tooling and docs alone.

## 0.979.0 (2026-12-23, Stage 979; a passed train settled over main carries its own records commit)

- `docs/TDD_979_RECORDS_CARRIED_OVER.md`. Tooling only: no behaviour of the lab and no record moves.
- A passed train settled over a main moved by none of its records' files carries its records commit over instead of
  making them again (d462fd97b's, made again for 592 s, differed in one pace figure and was gated again).

## 0.976.5 (2026-12-22, Stage 716; a drop's plume where it lands, solved as the flames are)

- A drop that lands in a liquid it sinks in (a burette's, a pipette's) is drawn as its plume: solved ahead about its
  axis as the flames are (`chem_plumegen`, `data/drop_plume.json`: 18 runs over its buoyant Reynolds number, its
  ring's start and its floor, 19 cells a drop radius), each drop played by its age, scaled by its radius and time,
  coming in smoothly, sinking as a ring and fading as the vessel blends it (Stage 697's time, by its stirrer or by the
  landing's own power), a vessel's drops overlapping: a base's drops sink pink into an acid with phenolphthalein and
  are gone once blended (GAME_SPEC §11 What it brings, where it lands; the user's look, q241; the inbox's q257, q273,
  q277). Its colour is the kernel's solve of each mix (`Lab::mixed`, changing nothing). The drawing alone changed: no
  digest moves.
- The runs are solved once on the runners and shared as the flames' rungs (`make plume-fields`; `tools/flame_fields.py
  --kind plume`, `refs/store/plume-rungs`).
- The roadmap's T-SEP-15 met; T-SEP-17, what lands held apart by the kernel, a row of its own.

## 0.976.4 (2026-12-23, Stage 923; the four longest waits paced)

- `docs/TDD_923_LONGEST_WAITS_PACED.md`. No behaviour of the lab changes and no golden record moves.
- `ethanol_rises`, `isopycnic`, `sedimentation_equilibrium` and `spin_a_solution` get pace records, taken from their
  golden runs (`chem_tool verify --pace-out`), which wait as long as their tutorials do. Every experiment with a golden
  record is now paced.
- `check_pace.py --update` keeps `data/pace.json`'s `"unpaced"`.

## 0.976.3 (2026-12-23, Stage 921; every experiment with a golden record has a pace record, or says why not)

- `docs/TDD_921_EVERY_RECORD_PACED.md`. No behaviour of the lab changes and no golden record moves.
- 24 experiments without a pace record get one (`data/pace.json`). Four whose tutorial waits past the pace tool's
  20 000 lab seconds have their reason written instead (`"unpaced"`).
- ctest `pace_covered` fails where an experiment with a golden record has neither.

## 0.976.2 (2026-12-23, Stage 975; pace --split: main plays the whole experiment, its samples split at the cut)

- `docs/TDD_975_PACE_SPLIT.md`. Tooling only: no behaviour of the lab and no record moves.
- `chem_tool pace ID --split`: the whole play's samples split at the cut, a line a part; the re-cut and train checks
  use it where a build cannot resume a cut's points (753's new saved field), so the user's re-cut rule stays exact.

## 0.976.1 (2026-12-23, Stage 974; a merge's pace floor as dear as main's is main's own)

- `docs/TDD_974_MAIN_OWN_FLOORS.md`. Tooling only: no behaviour of the lab and no record moves.
- A train's pace floor over its record where main's tip is as dear (within the record's margin) is main's own: said,
  the old ceiling kept, not refused (Stage 873's rule for parts, now for whole experiments: 800 left out for battery
  and vapour, main as dear). A floor refused names each experiment with its figures first, and its hint asks no
  approval.

## 0.976.0 (2026-12-23, Stage 976; a train made again at each merge starts from main as it is then)

- `docs/TDD_976_REMADE_ON_MAIN_AS_IT_IS.md`. Tooling only: no behaviour of the lab and no record moves.
- A train whose points' check failed is made again on main as it is, not the base it was formed on (17a6d49bb was
  remade at 12:04 on 11:20's main, five lands behind, and blamed 800 and 921 for what main had mended).

## 0.972.2 (2026-12-23, Stage 970; make pace-parts RECUT=1 says why main's parts were not measured)

- `docs/TDD_970_RECUT_SAYS_WHY.md`. Tooling only: no behaviour of the lab and no record moves.
- A failure to measure main's pace parts names its step and what it said, each failing part with its code.

## 0.972.1 (2026-12-23, Stage 969; a pace hold names what it did not compare)

- `docs/TDD_969_HOLD_SAYS_UNCOMPARED.md`. Tooling only: no behaviour of the lab and no record moves.
- `make pace-hold`: a part played from other points than its record's (or with no samples at 100x's cap) is named,
  not counted as held, and fails the hold; it said "ok" before (Sep's alum:0, 1.40 times its record).

## 0.972.0 (2026-12-23, Stage 972; a branch left out while its train is made is said at once)

- `docs/TDD_972_LEFT_OUT_SAID_AT_ONCE.md`. Tooling only: no behaviour of the lab and no record moves.
- The train's per-entry search says each branch it leaves out, with why, in the log and the branch's state at once
  (800 left at 12:39, said nowhere until the train was formed).

## 0.964.2 (2026-12-23, Stage 900; a membrane between two vessels: the thistle funnel osmometer)

- `docs/TDD_900_MEMBRANE_BETWEEN_VESSELS.md` (GAME_SPEC §6 "A membrane between two vessels"; T-Y1-3, the inbox's request 541).
  - **A vessel's mouth tied over with a membrane** and stood in another's liquid joins the two by membrane edges: water and
    solutes cross by the split vessel's own law, between the inner's lowest layer and the outer's at the mouth's height,
    each column's head by its own field. L3 holds the link's structure.
  - **The thistle funnel** (glassware), `tie`/`untie`, `stand`'s `at_mm`; `data/benches/osmosis.json`: sugar solution
    behind Visking rises up the stem, then falls back as the sugar leaks.
  - Split vessels the same to the bit (the crossing moved to `membrane.cpp`, pinned).

## 0.964.1 (2026-12-23, Stage 961; CI's gates run four entries at once on a runner's four cores)

- `docs/TDD_961_FOUR_AT_ONCE.md`. Tooling only: no behaviour of the lab and no record moves.
- CI's gates run four entries at once, not three (a tenth sooner on the same runner); the commit tier's limits grow by the tenth each entry then takes longer.

## 0.964.0 (2026-12-23, Stage 964; a passed train held is seen in 20 minutes)

- `docs/TDD_964_HELD_TRAINS_SEEN.md`. Tooling only: no behaviour of the lab and no record moves.
- `make errors`: `land_held`, a train that passed and is held for another lane's longer than 20 minutes.
- The alarms fetch no commit that is not here (their self-test reached its limit on a runner).

## 0.963.2 (2026-12-23, Stage 962; a case that needs the lab's checks keeps them under the sanitizers)

- `docs/TDD_962_CHECKS_KEPT.md`. Tooling only: no behaviour of the lab and no record moves.
- `// ctest: checks` before a case: `LAB_CHECK=1` in every tree. Stage 822's `failure_named` case, whose subject is a
  failed invariant, failed under ASan, where no lab checks one (`LAB_CHECK=0`, Stage 68).

## 0.963.1 (2026-12-23, Stage 957; no second pace run where the CPU is a note)

- `docs/TDD_957_NO_SECOND_PACE_RUN.md`. Tooling only: no behaviour of the lab and no record moves.
- `check_pace.py`: on CI (`CHEM_PACE_CPU=off`) a pace short in its CPU alone is a note and is not run again; a second
  run of a verify-played pace plays verify again, not `chem_tool pace`, which stops the longest waits short.

## 0.963.0 (2026-12-23, Stage 963; a passed train is never held by its own branches' protection)

- `docs/TDD_963_NOT_HELD_BY_ITS_OWN.md`. Tooling only: no behaviour of the lab and no record moves.
- Stage 892's hold skips a remade train's record whose branches the passed train carries itself (957, boarded in
  another lane, held itself and three passed trains 40 min).

## 0.960.2 (2026-12-23, Stage 952; the records on the runners made side by side, not one at a time)

- `docs/TDD_952_RECORDS_SIDE_BY_SIDE_ON_RUNNERS.md`. Tooling only: no behaviour of the lab and no record moves.
- `make verify-record` plays four experiments at once on each runner, dealt by their cost: half the runner-minutes, the same bytes.

## 0.960.1 (2026-12-23, Stage 953; a vessel's floor and boil read once a step)

- `docs/TDD_953_BUMP_READ_ONCE.md`. A fix forward of Stage 802's cost: bumping takes the floor and boil the boil-over
  read this step (`Item::boil_read_step`), not reading them again. `vapour` at 100x from 1.63 of its record to 1.43 (its
  known row, Stage 591's). No behaviour changes and no record moves.

## 0.960.0 (2026-12-23, Stage 960; a prune takes no worktree still in use)

- `docs/TDD_960_PRUNE_CAREFULLY.md`. Tooling only: no behaviour of the lab and no record moves.
- `tools/worktrees.py prune`: a landed stage's tree is kept for three hours, and one that a session's status line or a running
  command names, or that holds files of its own; each is judged again just before it goes.

## 0.958.0 (2026-12-23, Stage 958; a shard ends itself before its job is cut, its times kept)

- `docs/TDD_958_A_SHARD_ENDS_ITSELF.md`. Tooling only: no behaviour of the lab and no record moves.
- A shard of CI's gates ends itself after 105 minutes, before its job's two hours, and still fails; what it measured reaches the next plan.

## 0.954.0 (2026-12-23, Stage 954; the ledger knows a held branch again)

- `docs/TDD_954_HELD_AGAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- `make errors`: a held branch whose mark goes for a round of the conductor's and comes back keeps its acknowledgement.

## 0.949.6 (2026-12-22, Stage 738; what a thing in hand can do with what it is over, as chips in a ring about it)

- Carried over a vessel, or anything it can act on, the pair's chips are held in space in a ring about it (the user's
  look, inbox request 354): they stay while the pointer is anywhere in their zone, the ways from the element to each chip
  included, and go as it leaves the zone, at Escape, or at a choice; over the element where the screen's foot is near.
  The chips: pour (a click all of it, held
  a pour by hand counted as it goes), pour gently, tip each solid, to the mark, salt bridge, stand it in, on its mouth,
  upside down. One rule, `lab::actions`, for the chips, a drop and every player; the pour menu is the same chips, pinned
  by the right button, about the vessel instead of in the screen's middle. (GAME_SPEC §13 "What the pair can do"; R-UI-8)

## 0.949.5 (2026-12-23, Stage 933; a vessel whose liquid froze through is not drawn emptied)

- `docs/TDD_933_FROZEN_NOT_EMPTIED.md`, a fix forward of Stage 764 (main's `freezing_lab.4`, Watch). A vessel's liquid
  gone at once is drawn emptying only where its mass left it. One frozen through by a wait (a block, ice) is drawn as it
  is, not as the liquid it was for 0.3 s. And nothing eases in from a view no frame showed: commands before a screen's
  first frame are drawn as they leave it (the frozen block eased in from the empty tube the screen opened with). No
  record moves.

## 0.949.4 (2026-12-23, Stage 882; a membrane's own solutes: Visking, sucrose leaking)

- `docs/TDD_882_MEMBRANE_SOLUTES.md` (GAME_SPEC §6 "A membrane's own solutes"; T-Y1-3, the inbox's q518).
  - **Kedem and Katchalsky in full**: a membrane lists solutes, each at its own permeability and reflection, and every
    crossing solute is carried with the water at 1 − σ.
  - **Visking dialysis tubing** (`data/walls.json`): Ginzburg and Katchalsky's L_p and sucrose's σ 0.163 and ω, so a
    sugar solution behind it draws water and then lets it go as the sugar comes through. Starch held whole.
  - BW30 (Stage 785) the same to the bit.

## 0.949.3 (2026-12-22, Stage 785; a membrane between a split vessel's sides)

- `docs/TDD_785_MEMBRANE.md`. A membrane passes water by its chemical potential (Kedem and Katchalsky, as an affinity),
  the levels either side free: water runs to the side with more dissolved until its head is the osmotic pressure; what
  is heavier than its cut-off is held back. `bw30` (a polyamide RO membrane) from its maker's sheet. A bench's
  `"sides": {"membrane": "bw30"}`, the lab's `divider {vessel, on, membrane}`, the knob `mixing.osmosis` (M13). No record
  moves.

## 0.949.2 (2026-12-22, Stage 786; magnesium oxide dissolves in acid)

- `docs/TDD_786_MGO_IN_ACID.md` (Hess by MgO, Year1's Stage 784). Behaviour: magnesium oxide dissolves in acid at its
  surface, `magnesium_oxide_dissolution` (MgO + 2 H+ -> Mg2+ + H2O), half order in the hydrogen ions: Segall, Smart and
  Turner's 1.2e-4 mol/m2/s at pH 1 and 30 C, 57 kJ/mol (Bugajski and Gamsjager), both second-hand. Its heat is the
  tables' (some -151 kJ/mol). In water it barely goes: magnesium_oxide's wet step reads pH 5.56 (was 5.46) and 1.20
  uS/cm (was 1.33), its masses and its answer as they were.

## 0.949.1 (2026-12-23, Stage 940; make pace-parts RECUT=1: a re-cut's part ceilings made again, held to main's build on that cut)

- `docs/TDD_940_RECUT_PARTS.md`. Tooling only: no behaviour of the lab and no record moves.
- The user's re-cut rule (inbox q529): `make pace-parts RECUT=1 ONLY='ids' WHY='...'` makes a re-cut's part ceilings
  again, each within 25 % of main's build played on the same cut, the user's words beside them.

## 0.949.0 (2026-12-23, Stage 949; the blame of smooth rows keeps what it narrowed)

- `docs/TDD_949_BLAME_KEPT.md`. Tooling only: no behaviour of the lab and no record moves.
- `tools/smooth_blame.py` writes what it knows after every probe, names the stages left, and leaves an experiment that no probe can judge.

## 0.947.9 (2026-12-23, Stage 925; carry_record and carry_record_over mapped under coverage)

- `docs/TDD_925_CARRY_MAPPED.md`. No behaviour of the lab changes and no record moves.
- In the coverage tree alone the two carry studies run on one thread (four threads' shared counters: not done in
  3 300 s, against 1 398 s on one), so they get a map and stop running on every change and in every ASan run.

## 0.947.8 (2026-12-22, Stage 720; a tip falls over time)

- `docs/TDD_720_A_TIP_FALLS.md` (GAME_SPEC §12.3, §18 SM1; the inbox's q213 B). The drawing alone changed.
  - **A heap tipped out leaves its vessel and lands in the other over 0.4 s**, not in a frame: each species by what moved,
    what it holds up and its strata with it; a heap from or to nothing by its height.
  - **Its grains are seen falling**, a short powder's stream over the mouth of the vessel it lands in, in its colour.
  - **Only a tip's heap is eased**: a vessel's solids that came or went at once are a tip's only where another vessel lost
    or gained the same solid at that step; a precipitate, a deposit or a crop stays as the lab has it.
  - **A reaction's gas comes as its heap arrives** (fizz's carbon dioxide over the acid as the malachite lands in it).
  - **What goes lies as it lay while it goes**: a vessel emptied by a tip draws what it had as it was (its grains, its
    strata, its packing, the liquid in its pores and how it wet the glass), less what has gone: a tray of wet ice stays
    a wet bed seen through, not a white heap at the tip's first frame (heating_curve 4).

## 0.947.7 (2026-12-23, Stage 943; the ledger lists a run that holds the Mac far past its estimate)

- `docs/TDD_943_RUNS_OVER.md`. Tooling only: no behaviour of the lab and no record moves.
- `make errors` lists `local_overrun`: a run 15 minutes past its estimate and five times it, with its worktree.

## 0.947.6 (2026-12-23, Stage 930; owed pace ceilings taken out where no longer dearer)

- `docs/TDD_930_OWED_TAKEN_OUT.md`. No behaviour of the lab changes and no golden record moves.
- Twenty experiments that main's hold says are no longer dearer than their record lose their lifted (`owed`) ceiling,
  and their instruction ceilings fall to today's; the ten still owed keep theirs.

## 0.947.5 (2026-12-23, Stage 922; what is read aloud is told as it settles, and is what is read)

- `docs/TDD_922_TOLD_AS_IT_SETTLES.md` (GAME_SPEC §13.18, D29; Watch's find on fizz by ear, its clock running).
  - **A focused thing's readings are told part by part**: its colour, once it settles, is told even while its temperature
    and pH still move (nothing was said for 24 s of a reacting flask); a reading that never holds is told as it reads every
    ten seconds.
  - **The colour reader reads the bench alone**: a panel open over a vessel (Storage) was read and said as its colour
    ("white, lightness 87"); and the colour last read settled is kept, and told, while it reads again.

## 0.947.4 (2026-12-23, Stage 912; a golden record's readings are held too where its digests are the same)

- `docs/TDD_912_BOTH_FILES_HELD.md`. No behaviour of the lab changes.
- `verify --check` compares a record's readings even where its digests are the same: a merge can leave the two files from two builds.

## 0.947.3 (2026-12-22, Stage 842; every gas burner roars by its jet)

- `docs/TDD_842_BURNERS_ROAR.md` (GAME_SPEC §13.22; T-SOUND-1, R-SOUND-1). No record moves.
- **A Meker sounds its own**: softer and higher than a Bunsen, its many small flames quiet; a Bunsen turned down falls
  quieter faster.

## 0.947.2 (2026-12-22, Stage 836; each first-year experiment's tests in a file of its own)

- `docs/TDD_836_FIRST_YEAR_FILES.md` (inbox q439). Tooling only: no behaviour of the lab and no record moves.
- `native/tests/game/test_first_year_<id>.cpp` for each experiment, their helpers in `first_year.hpp`: first-year
  stages no longer meet in one test file, and each experiment's tests are a ctest entry of their own.

## 0.947.1 (2026-12-23, Stage 942; no gate runs its shards in single file on forty runners)

- `docs/TDD_942_NO_GATE_IN_SINGLE_FILE.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch's gate runs at least three of its shards at once on forty runners, however busy they were when its build ended.

## 0.947.0 (2026-12-23, Stage 947; the shared documents merged by both sides' added lines)

- `docs/TDD_947_ADDED_SHARED_DOCS.md`. Tooling only: no behaviour of the lab and no record moves.
- docs/DATA_SOURCES.md, docs/roadmap/ROADMAP.md, data/CREDITS.md and GAME_SPEC.md merge by the `added` driver: rows
  both sides added kept (the two written from data theirs first, as their data merges); a row both edited still stops.

## 0.938.3 (2026-12-22, Stage 850; a neutral solute's own activity: sucrose)

- `docs/TDD_850_NEUTRAL_SOLUTE.md` (GAME_SPEC §10 "A neutral solute"; T-Y1-3, the inbox's q348 choice 4).
  - **Sucrose is no longer ideal**: its own Pitzer terms (λ 0.1182, μ −0.00286), fitted to water's activity over its
    solutions at 25 °C and held to three sets it was not fitted to (within 0.0021 in a_w). At 1 mol/kg water's
    osmotic coefficient is 1.11, not 1: a sugar solution's osmotic pressure 11 % above van 't Hoff's.
  - A model of its own (`chem::excess::neutral`), the last asked: every other table's excess the same to the bit.
  - The knob S1 off leaves it out.

## 0.938.2 (2026-12-23, Stage 875; main's pace parts played on the train's own cut points)

- `docs/TDD_875_MAIN_ON_TRAINS_CUT.md`. Tooling only: no behaviour of the lab and no record moves.
- Stage 873's comparison holds the same samples on both sides: main's build plays the merged tree's cut points.

## 0.938.1 (2026-12-23, Stage 937; a gate's merge that died is tried again, and never called a conflict)

- `docs/TDD_937_A_MERGE_TRIED_AGAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch gate's merge with main that dies on a fetch is tried again. It was said to be a conflict, and the branch gated
  without what main had mended.

## 0.938.0 (2026-12-23, Stage 938; a branch gate's quick checks before its shards)

- `docs/TDD_938_QUICK_CHECKS_FIRST.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch's gate runs its short checks of lists, records and tools first, and starts no shard where one fails.

## 0.935.0 (2026-12-23, Stage 935; the ledger lists main's own gate that judges no land)

- `docs/TDD_935_LANDS_UNJUDGED.md`. Tooling only: no behaviour of the lab and no record moves.
- `make errors` lists `main_unverified:main`: a land that no finished run of main's own gate has judged for two hours.

## 0.934.1 (2026-12-23, Stage 931; an acknowledged red of main that gets a new cause is due again)

- `docs/TDD_931_NEW_CAUSE_DUE.md`. Tooling only: no behaviour of the lab and no record moves.
- `make errors`: an acknowledgement holds for the causes known at it; one more under the same key (main's holds, main's runs) is due.

## 0.934.0 (2026-12-23, Stage 934; main's gate ends within the hour)

- `docs/TDD_934_MAIN_WITHIN_THE_HOUR.md`. Tooling only: no behaviour of the lab and no record moves.
- Main's gate runs at least four of its shards at once beside a train. Told one, it ran two and a half hours, and a test
  that broke with a land went unsaid.

## 0.932.0 (2026-12-23, Stage 932; an entry said to be main's by hand counts as main's known failure)

- `docs/TDD_932_KNOWN_BY_HAND.md`. Tooling only: no behaviour of the lab and no record moves.
- `train.py known ENTRY MAIN_SHA WHO WHY`: one entry seen failing on main counts as main's known failure (Stage 337)
  before main's verification runs it; dropped by itself once main's own run passes it.

## 0.926.0 (2026-12-23, Stage 926; the data's sources checked by looking up, not scanning)

- `docs/TDD_926_SOURCES_LOOKED_UP.md`. Tooling only: no behaviour of the lab and no record moves.
- `tools/check_sources.py` gives the same answers in a fraction of the time: its self-test held up every tooling gate.

## 0.920.8 (2026-12-23, Stage 837; a precipitate a pour makes comes in with the pour)

- `docs/TDD_837_BLENDS_AS_IT_LANDS.md`. The screen alone: no behaviour of the lab and no record moves.
- A solid too little to raise the level, but clouding its liquid, is eased in as Stage 764's solids are: Stage 828's nine tubes
  no longer turn cloudy in one frame.
- The smoothness walker no longer reports a click's own pour as a screen it could not place.
- `docs/TDD_764_EVERYTHING_ARRIVES.md` (GAME_SPEC §12, §18 SM1; the user: exceptions to smoothness "rare and deliberate,
  never by mistake"). The drawing alone changed.
  - **A solid tipped in rises from the vessel's floor over 0.3 s**, and one taken out sinks to it, as Stage 666's layers
    of liquid come: a lump, a powder, a crystal, a filter's cake.
  - **Known wrong** (inbox q547): seen at the first view's 2x, a heap's first frame still whitens the vessel's whole floor
    (the sediment's sheet comes with its first grain; `heap_first_grain`, GAME_SPEC §20): printed by its check, not held,
    until the renderer draws a thin sediment as thin. An emptied vessel no longer keeps a residue in its drawn volume.
  - **A vessel emptied at once is drawn emptying** over the same time, from what it last held.
  - **A liquid whose colour turns at once turns over the same time**: an indicator, a starch stirred in, the iodine
    clock (triiodide 29, copper_cycle 7). A law that takes its own time (the blend) is drawn as it goes.

## 0.920.7 (2026-12-22, Stage 764; everything a vessel gains or loses at once is drawn coming or going)

- `docs/TDD_764_EVERYTHING_ARRIVES.md` (GAME_SPEC §12, §18 SM1; the user: exceptions to smoothness "rare and deliberate,
  never by mistake"). The drawing alone changed.
  - **A solid tipped in rises from the vessel's floor over 0.3 s**, and one taken out sinks to it, as Stage 666's layers
    of liquid come: a lump, a powder, a crystal, a filter's cake.
  - **Known wrong** (inbox q547): seen at the first view's 2x, a heap's first frame still whitens the vessel's whole floor
    (the sediment's sheet comes with its first grain; `heap_first_grain`, GAME_SPEC §20): printed by its check, not held,
    until the renderer draws a thin sediment as thin. An emptied vessel no longer keeps a residue in its drawn volume.
  - **A vessel emptied at once is drawn emptying** over the same time, from what it last held.
  - **A liquid whose colour turns at once turns over the same time**: an indicator, a starch stirred in, the iodine
    clock (triiodide 29, copper_cycle 7). A law that takes its own time (the blend) is drawn as it goes.

## 0.920.6 (2026-12-22, Stage 802; bumping)

- `docs/TDD_802_BUMPING.md` (GAME_SPEC §11 "Bumping", §4.7; T-MISHAP-3, R-MISHAP-1; the inbox's q378, A in all five,
  its hold taken from measurements).
  - **Water boiled and cooled bumps.** Heated again with nothing to start a bubble (its air stripped by the boil, no
    fresh boiling chip, not stirred) it is held from boiling in its bulk to 7 K over its boil (Chang's degassed water in
    glass), and then boils at once: its superheat's steam lifts it, past its brim where it reaches.
  - **Cures**: a fresh boiling chip (spent once boiled and cooled), a stirrer; a chip dropped into water standing over
    its boil sets it off at once.
  - **Warned of, never refused**: before it boils, as it stands over, and as it bumps.
  - Boiling over's swell past a brim no longer runs over twice what passes it.
  - The save keeps a vessel's air, its solids' freshness and its hold: its format grows.

## 0.920.5 (2026-12-22, Stage 809; chemsim's follow-ups: words back, readings at an interval, distillation, Windows)

- `docs/TDD_809_CHEMSIM_FOLLOW_UPS.md` (T-HEAD-7). No behaviour of the lab and no record moves.
- `chemsim config set` and `unset` keep a person's comments in the settings file.
- `chemsim check SCRIPT --words` says a JSON session in words: the same lab, its notes as comments.
- `chemsim run --every TIME` reads every instrument at that interval (stdout's CSV, `readings.csv`, `--json`). A wait
  is cut at those moments, as a logger's steps are.
- `chemsim init --template distillation`: salt water boiled, the steam condensed into a receiver, the salt left behind
  (`data/benches/distillation.json`, the demo's equipment).
- Windows x64: a dispatch-only job in `chemsim.yml` (clang, the runtime linked in), the same tarball and smoke.

## 0.920.4 (2026-12-23, Stage 896; main builds on Windows and on the web again)

- `docs/TDD_896_MAIN_BUILDS_EVERYWHERE.md`. No behaviour of the lab changes and no record moves.
- (chemsim's Windows build is Stage 809's: Stages 717-739 since reworked chemsim.)
- `walls.cpp`'s memo hash is mixed in 64 bits and cast to `size_t` explicitly, which has 32 bits on the web's wasm.
- wasm's `chem_tool` starts with 64 MB of memory: its static data and stack had passed the 16 MB default.

## 0.920.3 (2026-12-23, Stage 919; a test keeps its map while its own text is unchanged)

- `docs/TDD_919_A_TESTS_OWN_TEXT.md`. Tooling only: no behaviour of the lab and no record moves.
- A test case changed no longer makes the gates run every other case of its file again at each change to the game.
- Fixed: the map filed the lab's tests of six files under the core's file of the same name.

## 0.920.2 (2026-12-23, Stage 894; glass that cracks is heard)

- `docs/TDD_894_GLASS_CRACKING_HEARD.md` (GAME_SPEC §13.22; T-SOUND-1, R-SOUND-1). No record moves.
- **A cracking beaker is heard**: a sharp crack and its glass's ring where it cracked, then its crack ticking as it
  runs.

## 0.920.1 (2026-12-22, Stage 832; a set-down drums the floor)

- `docs/TDD_832_FLOOR_DRUMS.md` (GAME_SPEC §13.22; T-SOUND-2, R-SOUND-1). No record moves.
- **Glass set down drums its floor**: a beaker, a flask or a cylinder set down rings its floor's own note; a test tube,
  light and without a floor to drum, only ticks; a burette rings along its length.

## 0.920.0 (2026-12-23, Stage 920; a landed branch's own gates cancelled by the conductor at its land)

- `docs/TDD_920_GATES_CANCELLED_AT_LAND.md`. Tooling only: no behaviour of the lab and no record moves.
- Right after a land's push the conductor cancels the landed branches' own gates (857's main.yml job stays the net).

## 0.918.4 (2026-12-23, Stage 908; the alarms' self-test reads no real state)

- `docs/TDD_908_ALARMS_ALONE.md`. Tooling only: no behaviour of the lab and no record moves.
- `alarms_self_test` failed on this Mac while a real pace alarm stood, and with it every tooling train checked here.
- A pace alarm says how many lands it does not name.

## 0.918.3 (2026-12-23, Stage 901; a remote check of a few tests compiles their files alone)

- `docs/TDD_901_FILES_OF_A_FILTER.md`. Tooling only: no behaviour of the lab and no record moves.
- `make remote-check` with `TC=`, `LTC=` or `LSF=` builds the test files that hold a test the filter names, not every one.

## 0.918.2 (2026-12-22, Stage 828; the alkaline earths by test tubes)

- `docs/TDD_828_ALKALINE_EARTHS.md`. A first-year experiment (T-Y1-6, R-Y1-2): a new experiment on main's data, no
  kernel or lab change.
- **`alkaline_earths`**: Mg, Ca, Sr and Ba with sulfate, carbonate and hydroxide: the sulfates' solubility falls down
  the group and the hydroxides' rises; an unknown by its pattern.

## 0.918.1 (2026-12-23, Stage 888; short cases for the lines only long cases ran)

- `docs/TDD_888_HELD_LINES.md`. Tests only: no behaviour of the lab changes and no record moves.
- Five short cases (`test_held_lines.cpp`) reach the few lines five long cases alone ran (ghost.1, cabinet_tabs.13,
  controller.4, knobs_rates.9, verify.10), so main's sanitizer cover leaves those out of its six-hourly runs
  (about 10,400 s a run). They still run in the backstop runs and every release gate.

## 0.918.0 (2026-12-23, Stage 918; a golden entry failed on its pace alone is not made again as a record)

- `docs/TDD_918_PACE_NOT_A_RECORD.md`. Tooling only: no behaviour of the lab and no record moves.
- Where CI's log says a golden record is the same and its pace failed, the train makes no record again (Stage 618's
  remake is for moved records).

## 0.917.0 (2026-12-23, Stage 917; a train made again once for its records stays once across a handover)

- `docs/TDD_917_ONCE_ACROSS_A_HANDOVER.md`. Tooling only: no behaviour of the lab and no record moves.
- Stage 618's "made again once" is kept on disk, so a conductor that takes over does not make the train a third time.

## 0.916.3 (2026-12-23, Stage 903; a branch's gate starts from the newest trains' passes)

- `docs/TDD_903_TRAINS_PASSES.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch's gate no longer runs again what a train passed at the same inputs.

## 0.916.2 (2026-12-23, Stage 906; no branch on two trains at once; land-status through the hook)

- `docs/TDD_906_ONE_TRAIN_A_BRANCH.md`. Tooling only: no behaviour of the lab and no record moves.
- A stacked train's branches are held from a conductor that takes over; a passed train whose branches all landed
  meanwhile lands nothing; the land-status target is no longer refused in the foreground.

## 0.916.1 (2026-12-23, Stage 915; a branch held below is said held in the queue and its state)

- `docs/TDD_915_HELD_SAID.md`. Tooling only: no behaviour of the lab and no record moves.
- The queue's listing and the branch's state say a branch held on a stage below (`train_held`, `train_held_at`).

## 0.916.0 (2026-12-23, Stage 916; the ledger lists a branch held in the queue)

- `docs/TDD_916_HELD_IN_QUEUE.md`. Tooling only: no behaviour of the lab and no record moves.
- `make errors` lists `held_in_queue`: a queued branch the conductor holds for a stage under it that is not queued itself.

## 0.910.0 (2026-12-23, Stage 910; the long experiments held after a land that changes the simulation)

- `docs/TDD_910_HELD_AFTER_A_LAND.md`. Tooling only: no behaviour of the lab and no record moves. No limit changes.
- The long experiments' cost on main is held two hours after the last hold at the soonest when a land changed the simulation, not a day.
- Where several lands may be to blame, the middle one is held next, until one is left; the alarm names that one.

## 0.905.1 (2026-12-23, Stage 902; a crack drawn growing on the screen's clock)

- `docs/TDD_902_CRACK_ON_THE_SCREEN.md`. A fix forward of Stage 714 (Sound's finding, Stage 894): a crack is drawn growing
  over the screen's 0.3 s from the frame it is first shown, not the lab's (the lab runs ahead of the screen: a pour's
  command runs its own time, so the crack was drawn whole at once); one in a lab opened or loaded so is whole. The screen
  only: no record moves.

## 0.905.0 (2026-12-23, Stage 905; a remade train's hold, files only by default)

- `docs/TDD_905_PROTECT_FILES_ONLY.md`. Tooling only: no behaviour of the lab and no record moves.
- Stage 892's hold covers only lands over the remade train's files (LAND_PROTECT_ALL=1: every land, as before).

## 0.904.7 (2026-12-22, Stage 812; a set-down's blow as its momentum)

- `docs/TDD_812_SET_DOWN_MOMENTUM.md` (GAME_SPEC §13.22; T-SOUND-2, R-SOUND-1). No record moves.
- **Glass set down strikes as hard as it is heavy**: a test tube's blow a quarter of a beaker's, a full beaker's three
  times an empty one's.

## 0.904.6 (2026-12-22, Stage 747; a wait sent off with & is refused)

- `docs/TDD_747_WAITS_WAKE.md`. Tooling only: no behaviour of the lab and no record moves.
- **"In the background" is run_in_background, never `&`**: a background session's `make land`, `make ask-wait`,
  `remote.py wait` sent off with `&` or `nohup` is refused by the PreToolUse hook (`tools/session_hooks.py`): its end
  would wake nobody.

## 0.904.5 (2026-12-22, Stage 781; slender glass's clink)

- `docs/TDD_781_SLENDER_GLASS.md` (GAME_SPEC §13.22; T-SOUND-2, R-SOUND-1). No record moves.
- **Slender glass is heard**: a test tube, a burette, a pipette or a measuring cylinder set down or knocked rings at
  its own pitch, the vessel bent whole, where its wall alone rang too high to hear.

## 0.904.4 (2026-12-22, Stage 769; a Bunsen heard)

- `docs/TDD_769_BUNSEN_HEARD.md` (GAME_SPEC §13.22; T-SOUND-1, R-SOUND-1). No record moves.
- **A burner's flame is heard**: its roar from its heat release, higher as its collar opens and its flame shortens, a
  yellow flame's flicker thumping in it, its gas's hiss, a hollow tone struck back, and a pop as it lights, strikes back
  or blows out.

## 0.904.3 (2026-12-22, Stage 739; chemsim's manual and tarballs)

- `docs/TDD_739_CHEMSIM_MANUAL.md` (T-HEAD-6, R-HEAD-1). No behaviour of the lab and no record moves; nothing published.
- **`chemsim help --man`**: the manual page (roff), from the same table as `help`.
- **`make chemsim-dist`** (`tools/chemsim_dist.py`): `chemsim-<version>-<os>-<arch>.tar.gz` with the binary, its manual,
  the three shells' completions, a README and the licences (the data is built in, so its licence and credits go
  too), unpacked and used away from the repository. **`chemsim.yml`** builds Linux x64's on a runner, asked by hand.

## 0.904.2 (2026-12-22, Stage 734; chemsim's lab folders, settings and completion)

- `docs/TDD_734_CHEMSIM_FOLDERS.md` (T-HEAD-5, R-HEAD-1). No behaviour of the lab and no record moves.
- **`chemsim init [DIR] [--template empty|demo|pressure|titration]`**: a lab folder (`chemsim.json`, `benches/`,
  `scripts/`, `saves/`, `runs/`); a run in one keeps its outputs in `runs/<date>-<time>-<script>/` (the notebook in
  each format, the final save, `log.txt`, `run.json` with its inputs' hashes), and **`chemsim runs`** lists them.
  **`chemsim new bench|script FILE`** starts a file from a template.
- **`chemsim config list|get|set|unset|path|edit`**: the settings `data` and `notebook`, in their order: a flag, then
  `CHEMSIM_<SETTING>`, then the lab folder's `chemsim.json`, then the user's (`~/.config/chemsim/config.json`, or
  `--config FILE`); `config list` says where each came from.
- **`chemsim completion bash|zsh|fish`** and **`chemsim data check DIR`**.

## 0.904.1 (2026-12-23, Stage 899; a tooling change's gate leaves main the tests earlier lands left)

- `docs/TDD_899_THE_CHANGE_ALONE.md`. Tooling only: no behaviour of the lab and no record moves.
- A gate whose tree differs from main's in nothing of the game no longer runs the long tests main has yet to run.

## 0.904.0 (2026-12-23, Stage 904; a lone branch's train failed on a golden entry whose records come out the same is not run again)

- `docs/TDD_904_SAME_RECORDS_NOT_AGAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch made again for the golden records its CI failed on, whose records come out the same, is left out with
  the why (the entry's pace or time) instead of riding CI a second time.

## 0.893.11 (2026-12-22, Stage 741; the sessions' hooks)

- `docs/TDD_741_SESSION_HOOKS.md`. Tooling only: no behaviour of the lab and no record moves.
- **A background session never sits idle with nothing to wake it, nor in a long foreground wait** (the user, 2026-12-22,
  Flow's proposal B): `.claude/settings.json`'s Stop hook tells a session once when its status line names a wait and
  nothing is in flight to wake it; its PreToolUse hook refuses foreground sleeps of 240 s or more, polling loops and
  foreground `make land`/`ask-wait`/`remote.py wait` (`tools/session_hooks.py`). Never the Inbox; never a loop. Lost
  wake-ups were 14 % of the sessions' waits.

## 0.893.10 (2026-12-22, Stage 766; a solid melts where it touches a hot floor)

- `docs/TDD_766_MELTS_WHERE_IT_TOUCHES.md` (GAME_SPEC §11 "A powder bed"; Mishap's finding, the inbox's question 345 A).
  Only what lies is a floor's bed: ice its melt bears floats, and the floor under it is its melt's. A solid touching a
  floor over its melting point melts there, through its melt (convection, and the solvent's boiling). heating_curve's
  ice beaker: its floor's glass at most 204 °C under its ice (was 810 °C), no hotter than under its boiling water (250 °C);
  the first melt at 40.7 s (was 166.5 s).

## 0.893.9 (2026-12-22, Stage 718; chemsim shell)

- `docs/TDD_718_CHEMSIM_SHELL.md` (T-HEAD-4, R-HEAD-1; line editing the inbox's q207 A). No behaviour of the lab and no
  record moves.
  - **`chemsim shell BENCH|SAVE`**: a lab kept open, commands in words one by one, `read`, `show`, `export`, `digest`,
    `clock`, `save FILE`, `undo`; on a terminal, chemsim's own line editor: arrows, home and end, the history, Tab
    completing commands, the lab's items and fields.

## 0.893.8 (2026-12-22, Stage 717; chemsim in words, and a save's state)

- `docs/TDD_717_CHEMSIM_WORDS.md` (T-HEAD-3, R-HEAD-1; the inbox's q202 A). No behaviour of the lab and no record moves.
  - **Scripts and commands in words**: `heat flask with burner`, `wait until flask above 95C, at most 15m`, `pour beaker
    into flask 50mL`; any command as its verb and its fields by name (`heat burner burner vessel flask`); units turned
    into each field's own, a bare number refused where a unit is meant. `chemsim help words` lists the phrases,
    `check --json SCRIPT.chem` the JSON each line means.
  - **On a save**: `step SAVE --for 60s`, `do SAVE 'valve burner 0'`, `read`, `show`, `export`, `diff`; `run --from
    SAVE` goes on from where a save stood, `run --until 15m` stops the lab's clock there.

## 0.893.7 (2026-12-22, Stage 758; a split vessel's sides seen as they run across)

- `docs/TDD_758_SIDES_SEEN.md` (GAME_SPEC §6 Side by side; SM1; the user's q293 and the inbox's q344 B). Clears the
  sides row Stage 704 left standing (82.2 by eye).
  - **The clock at half time at most while open sides run across**, two lab seconds at most: the exchange, over in
    0.3 lab s, plays over some 0.6 s of the screen's.
  - **The layer new at a side's end grows**: drawn in from the side's own colour over 0.3 s, each layer the lab's
    thickness.
  - **A split side's surface stays drawn** once a layer is graded under it (its empty film is in no band).

## 0.893.6 (2026-12-22, Stage 698; Stage 588's rows recorded as standing)

- `docs/TDD_698_588_ROWS_STANDING.md` (GAME_SPEC §18 SM1). Records only.
  - **Three of main's SM1 rows from Stage 588's merge recorded as standing**, owner Smooth (the user, inbox request 179):
    alum 18 (crucible, 19.1), quota 6 (beaker, 53.5), iodine_clock 12 (c2, 7.0). specific_heat 6 is gone since Stage
    666. All are fixed forward in Smooth's stage after Stage 679.

## 0.893.5 (2026-12-22, Stage 745; glass on the bench)

- `docs/TDD_745_GLASS_ON_THE_BENCH.md` (GAME_SPEC §13.22; T-SOUND-1, R-SOUND-1). No record moves.
- **Glass rings in its own modes**: every glassware size solved at build time as a thin shell of its own outline
  (`data/glass_modes.json`, `chem_tool glass-modes`, ctest `glass_modes_drift`). Set down on the bench, over a burner,
  into another vessel (both ring), stoppered or burst, a vessel clinks at its own pitches, lower and shorter as it fills.

## 0.893.4 (2026-12-22, Stage 733; the boil heard, held to recordings)

- `docs/TDD_733_BOIL_HEARD.md` (GAME_SPEC §13.22; T-SOUND-1, R-SOUND-1). No record moves.
- **The boil is heard again**, reworked against reference recordings of kettles and open pans (analysed, never
  shipped). It starts quiet, sings loudest as the bulk passes 60 °C, and falls lower into the rolling boil's rumble,
  which comes from the bubbly liquid's own resonance as the steam fills it and from big bubbles bursting one by one
  at the open surface, as an open pan's boil sounds rather than a kettle's.
- **A glass vessel's wall rings** in its own modes, lower as it fills.

## 0.893.3 (2026-12-21, Stage 683; what stands behind a vessel's dew and frost is drawn)

- `docs/TDD_683_FOUR_ALONG_A_LINE.md` (GAME_SPEC §12.3 "Four along a line"). Only the picture changes: every digest,
  record and session is as it was.
- **A flat band of the wall no longer shows through an ice bath's pile.** A line of sight keeps four things. Since Stage
  591 four coats of dew and frost can overlap at one height of the glass, too thin to see, and what stood behind them was
  not drawn. Now what shows least gives way, fading out before it does (`lab_tests.ghost.1`, main's failure since 591).

## 0.893.2 (2026-12-21, Stage 665; an opaque thing before a vessel)

- `docs/TDD_665_OPAQUE_BEFORE_A_VESSEL.md` (R-SMOOTH-1; GAME_SPEC §12.3, §18 O50). The drawing alone changed.
  - **An instrument or a burner held before a vessel is whole as it moves.** It was cut into columns of the vessel behind
    it, and left pieces of itself on the glass (the user's report). A pixel it wholly covers ends its view on it; one its
    edge crosses, or it has just left, waits for no turn. Torn of what a move changed, on the GPU: the thermal camera 4.8 %
    -> 0.1 %, the burner 8.1 % -> 0.6 %; O50 failed in 76 frames of the two moves, in none now.
  - `data/plays/carried_opaque.json`, `bench/carry/carried_opaque_gpu.json` (new); `lab::optics_refractor`.

## 0.893.1 (2026-12-22, Stage 803; standard addition against a matrix)

- `docs/TDD_803_STANDARD_ADDITION.md`. A first-year experiment (R-Y1-2): a new experiment, no kernel or lab change.
- **`standard_addition`**: iron(III) in a salty sample by its thiocyanate complex; plain standards read it 31 % low,
  standard addition in the sample itself within 2 %: the matrix's ionic strength, from the engine's own activities.

## 0.893.0 (2026-12-23, Stage 893; Windows and the web built on a schedule of their own)

- `docs/TDD_893_PLATFORMS_ALONE.md`. Tooling only: no behaviour of the lab and no record moves.
- `platforms.yml` builds and tries main on Windows, Linux and the web every six hours; a failure is told.

## 0.892.0 (2026-12-23, Stage 892; a train made again because main moved lands before other lanes land)

- `docs/TDD_892_REMADE_TRAIN_FIRST.md`. Tooling only: no behaviour of the lab and no record moves.
- Other lanes' lands wait while a train made again because main moved has not landed (90 min at most).

## 0.889.1 (2026-12-23, Stage 884; carry_record runs alone under ASan)

- `docs/TDD_884_CARRY_ALONE_UNDER_ASAN.md`. Tooling only: no behaviour of the lab and no record moves.
- In a sanitized build, `carry_record` runs with the machine to itself (`RUN_SERIAL`). It passes alone and timed out
  only beside other entries' load. Its time limit is unchanged.

## 0.889.0 (2026-12-23, Stage 889; a branch's gate runs every record check and script)

- `docs/TDD_889_RECORDS_ALWAYS_RUN.md`. Tooling only, a fix of Stage 870: no behaviour of the lab and no record moves.
- The cover a branch's gate runs is chosen among the C++ test cases alone.

## 0.887.2 (2026-12-22, Stage 714; glass that cracks from sudden heat or cold)

- `docs/TDD_714_GLASS_CRACKS.md` (GAME_SPEC §6 "Glass that cracks", §18 CR1; T-MISHAP-1, R-MISHAP-1; the inbox's q201,
  A in all five).
  - **A vessel's glass cracks from sudden heat or cold.** Each step its wall's thermal stress is read from its cells:
    the heat through its glass, a sudden contact (cold water on hot glass), and the glass along its wall held by the
    glass about it. At its strength, its maker's rated 100 K quench step (DURAN), it cracks where the stress peaked.
  - **A cracked vessel leaks.** A hairline slit lets the liquid over it out onto the floor, into the puddle under the
    vessel; it keeps the rest and its uses. The crack is drawn growing over 0.3 s; the readout says where it leaks.
  - **Warned, never refused.** At half its strength a warning names the vessel and the cause; a pour into hot glass is
    warned of before it begins. With W3 off its glass does not crack.
  - Soda-lime glass and fused silica are in the data for a later stage; no shelf item is made of them.

## 0.887.1 (2026-12-23, Stage 886; a train's refused pace parts told as pace, not as readings to approve)

- `docs/TDD_886_PARTS_TOLD_AS_PACE.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch a train leaves out because its pace parts were over the record's is told so, with the remedies (merge main
  and make the step cheaper, or ask the inbox about a re-cut), and no longer told to approve moved readings.

## 0.887.0 (2026-12-23, Stage 887; a train CI passed, made again on a moved main, keeps its set)

- `docs/TDD_887_PROVEN_SET_KEPT.md`. Tooling only: no behaviour of the lab and no record moves.
- A train that passed CI and is made again because main moved takes its own branches again alone, not newcomers.

## 0.885.0 (2026-12-23, Stage 885; the error ledger: a claim signed by the folder names no session)

- `docs/TDD_885_CLAIM_BY_FOLDER.md`. Tooling only: no behaviour of the lab and no record moves.
- `make errors` no longer gives the session Chem the errors of stages claimed in the main checkout (786, 800): "?".

## 0.883.0 (2026-12-23, Stage 883; a refusal that asking again cannot change says so plainly)

- `docs/TDD_883_REFUSED_PLAINLY.md`. Tooling only: no behaviour of the lab and no record moves. No limit changes.
- When a run alone is over `LOCAL_MOST_S`, or the same run has been refused three times in ten minutes, the slots'
  refusal says that asking again does not help, and gives only the GitHub line to run instead.

## 0.879.3 (2026-12-22, Stage 752; a metal unknown)

- `docs/TDD_752_METAL_UNKNOWN.md`. A first-year experiment (T-Y1-2, R-Y1-2): a new experiment, no kernel or lab change.
- **`metal_unknown`**: two metal lumps weighed and read in a measuring cylinder; each density too coarse to tell it
  from iron, so a second property settles it: copper gives no gas in dilute acid, zinc takes iron out of iron(II)
  sulfate.

## 0.879.2 (2026-12-21, Stage 679; the lab across the screen, its panels behind booknotes)

- `docs/TDD_679_SCREEN_UX.md`, GAME_SPEC §13.1 "The lab across the screen, its panels behind booknotes"; the roadmap's
  T-UI-1, R-UI-1 (the user's screen tracks, 2026-12-21). No behaviour of the lab moves: no session's digest. Every
  record of the screen does (the smooth walk's, the carries', O4's): made again at the stage's end, for approval.
- **The room is all of the screen under the top bar** (1920 x 1016, the user's size, inbox question 154), the bench in
  its middle; **Supplies, Storage and the details shut behind booknotes** on the screen's edges, open under the
  pointer, shut as it leaves, pinned by a press; the debug view keeps the details open. A panel is the screen's in a
  space of its own past the screen's edge; under an open panel nothing of the bench is seen or found.
- **Plays and the keys reach them as a hand does**: over the booknote, or off the panels (`lab::scroll_to`); the
  keyboard's focus opens a panel; the booknotes a tab group of the element tree.

## 0.879.1 (2026-12-22, Stage 822; an invariant's failure named in the export and the log)

- `docs/TDD_822_FAILURE_NAMED.md`. No behaviour of the lab changes and no record moves.
- A lab that stops on an invariant keeps what failed (`Lab::failure`): the catalogue's id and name, the readout's
  message, the check's text with what it measured, the step, the clock, and the cell, vessel and species it names.
- The debug export (`chem-resume/1`) holds it as `failure`, with the screen's journal from before its last 200 records
  and `before`, the lab as the failing step began: it loads and fails on its next step.
- `cg_ui_failure`; the Godot host writes the failure once to Godot's log.
- `tools/catalogue_names.py` makes `catalogue_names.inc` from GAME_SPEC §18 as the lab builds.

## 0.879.0 (2026-12-23, Stage 879; an entry that gives no map is not run for it every three hours)

- `docs/TDD_879_NO_MAP_TWICE.md`. Tooling only, a fix of Stage 772: no behaviour of the lab and no record moves.
- The map's refresh no longer runs `carry_record` to its stop, 150 minutes, each time.

## 0.878.0 (2026-12-23, Stage 878; records asked of a name the catalogue does not have are refused)

- `docs/TDD_878_RECORDS_ASKED_BY_NAME.md`. Tooling only: no behaviour of the lab and no record moves.
- `make verify-record ID=` with a mistyped name says so and fails; on the Mac it recorded nothing and passed.

## 0.877.5 (2026-12-23, Stage 867; a boil-over's warning for less)

- `docs/TDD_867_BOILOVER_PACE.md` (a fix forward of Stage 768; GAME_SPEC §11 "Boiling over"): a cool vessel's warning
  before it boils read from the heat coming into it, its floor not read; main's pace hold green again (beer, salts_ph, kc
  at 100x within their records). No behaviour change: no digest moves.

## 0.877.4 (2026-12-23, Stage 865; an optics-only scene is verified by its id again)

- `docs/TDD_865_SCENE_ALONE.md`. A fix of Stage 772: no behaviour of the lab and no record moves.
- `chem_tool verify prism` (and tubes), and with it `make times-record`, no longer refused for want of a bench.

## 0.877.3 (2026-12-22, Stage 759; Henry's law against pressure)

- `docs/TDD_759_HENRY.md`. A first-year experiment (T-Y1-2, R-Y1-2): a new experiment, no kernel or lab change.
- **`henry`**: CO₂ over water in a capped gas syringe, pushed in twice beside an air control: less water's vapour,
  the air's P V stands while the CO₂'s falls as it dissolves; Henry's constant from the pupil's readings (0.0385
  mol/(kg bar)) against Sander's compilation (0.0379) and the engine's (0.0391).

## 0.877.2 (2026-12-22, Stage 740; a screen square lists 31 bodies)

- `docs/TDD_740_SQUARE_SLOTS.md` (GAME_SPEC §12.3; Stage 591's SM1 rows, the user's, inbox request 170). A screen square
  listed at most fifteen bodies, the furthest dropped past them: under a pipette's falling stream the flask behind it lost
  its glass for three seconds (hardness 2), and a tripod's ring under a column a frame (mixtures 11). Now 31; a pixel reads
  only what its square lists, so the frame costs no more (`make pass-cost`, within noise).

## 0.877.1 (2026-12-23, Stage 876; an extension with nothing to rebuild is current, a hold refused is said so)

- `docs/TDD_876_CURRENT_WITH_NOTHING_TO_BUILD.md`. Tooling only: no behaviour of the lab and no record moves.
- After a merge that adds only a ctest line, `make run` and `make carry-gpu` no longer refuse the extension just built.
- A hold on main that a tool refused to play is asked as the tool's error, not as the hold failing.

## 0.877.0 (2026-12-23, Stage 877; a queued tip whose merge changes nothing on main is dropped)

- `docs/TDD_877_EMPTY_MERGE_DROPPED.md`. Tooling only: no behaviour of the lab and no record moves.
- The train drops a queued tip whose merge leaves main's tree as it is (859 landed twice more with no file changed).

## 0.874.3 (2026-12-23, Stage 870; a branch's own gate runs the cover, and leaves Godot to its train)

- `docs/TDD_870_BRANCH_GATE_COVER.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch's own gate runs the tests that between them run every line, and the Godot suite only where the branch changes
  what it tests; its train runs the rest.

## 0.874.2 (2026-12-22, Stage 793; a syringe in a bath keeps its plunger as it is clicked)

- `docs/TDD_793_PRESSED_IN_PLACE.md` (GAME_SPEC §13, what is in hand; SM1; a fix forward of main's rows, the inbox's order).
  - **A syringe standing in its bath, right-clicked to record it, no longer flickers its plunger**: pressed, what stands in a
    vessel was drawn after all else, and its complex, cut in fours, put its plunger in another four than its barrel at once
    (charles 4 and 5, and as it was picked up in 6); now it keeps its place until the hand has it, as one on the bench does.
    charles walks with no row standing (six gone).

## 0.874.1 (2026-12-23, Stage 873; a train blamed for pace parts only beyond main's own tip)

- `docs/TDD_873_PACE_BEYOND_MAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- A train's pace parts refused are checked again beside main's own tip's, played the same way: a part main's tip
  fails too is blamed on a merge only where it is worse than main's by more than the margin; main's own goes to the
  errors ledger, the record's ceiling kept (Stage 337's rule, for pace).

## 0.874.0 (2026-12-23, Stage 874; the error ledger without what is no error)

- `docs/TDD_874_LEDGER_NOISE.md`. Tooling only: no behaviour of the lab and no record moves.
- `make errors` no longer lists a session's own trial run or a train's early run whose tip moved on, and an error reported
  in the same words as an open one is that one.
- It lists a disk with less than 50 GB free (`disk_low`).

## 0.872.0 (2026-12-23, Stage 872; the second game lane takes a train whether apart or not)

- `docs/TDD_872_SECOND_LANE_NOT_APART.md`. Tooling only: no behaviour of the lab and no record moves.
- The second game lane makes a train of its next branches beside the first's, apart or not; it made none since 848
  because no game branch was apart.

## 0.871.2 (2026-12-23, Stage 859; a conflict with a branch ahead held behind it, not refused)

- `docs/TDD_859_HELD_BEHIND.md`. Tooling only: no behaviour of the lab and no record moves.
- `make land` queues a branch that conflicts with a branch queued ahead held behind it; it boards once that one has
  left the queue. A conflict with main is written to the branch's state. native/CMakeLists.txt keeps both sides' added
  add_test lines.

## 0.871.1 (2026-12-22, Stage 849; one ledger of what is red, stuck or wasting)

- `docs/TDD_849_ERRORS_LEDGER.md`. Tooling only: no behaviour of the lab and no record moves.
- `make errors` (`tools/errors.py`): every failed gate or train, run past its time, main red or unverified, branch out of the
  queue, signed stage going nowhere and stalled land, with its owner, its age and what to do next. It is new once, due again
  when nobody answers, closed when its signal is gone.
- Main's known failures are found past any number of cancelled runs (33 hid `lab_tests.ghost.1` on 2026-12-22).

## 0.871.0 (2026-12-23, Stage 871; game branches by a train, not landed alone)

- `docs/TDD_871_GAME_BY_A_TRAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- A game branch lands by a train (of one if need be), never on its own gate alone: its gate will run fewer tests
  (the inbox's option A on q490). Tooling and documents branches land alone as before.

## 0.869.0 (2026-12-23, Stage 869; a branch already on main not landed again)

- `docs/TDD_869_ON_MAIN_NOT_AGAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- A queued branch whose tip main has already is taken out of the queue as landed, not landed again as an empty merge
  (stage-789, 00:56).

## 0.868.0 (2026-12-23, Stage 868; a failed hold on main asked of the inbox once a cause)

- `docs/TDD_868_ONE_ALARM_A_CAUSE.md`. Tooling only: no behaviour of the lab and no record moves.
- `tools/main_holds.py` names the experiments that fail and asks once while they are the same and the error ledger names
  an owner; again where another fails, one gets dearer, or the fix landed and it still fails.

## 0.866.2 (2026-12-23, Stage 858; the silver chloride validation case set up as the paper did)

- `docs/TDD_858_AGCL_SETUP.md` (the inbox, request 456). No behaviour of the lab and no record moves.
- silver-chloride-in-ammonia-25c: its ammonia made up first, a round excess, the flask stoppered, nothing sized from the
  measured solubility (EVALUATION.md §4): E −1.10 → −1.05, not reproduced as before.

## 0.866.1 (2026-12-22, Stage 789; a remote check takes its branch gate's build and passes)

- `docs/TDD_789_REMOTE_REUSES_THE_GATE.md`. Tooling only: no behaviour of the lab and no record moves.
- `make remote-check AREA=/RE=/ENTRIES=` or a filter (`LTC=`, `TC=`, `LSF=`) on a clean, pushed tip runs on its branch
  gate's tree (merged with the main that gate merged). It takes that gate's kit instead of building, and runs only the
  named entries the gate did not pass at the same key, at its sampling (3; `SPARSE=1` asks every sample). `THOROUGH=1`,
  `ASAN=1`, edits not committed, or a tip not pushed run as before.

## 0.866.0 (2026-12-23, Stage 866; short runs' own places beside the slots)

- `docs/TDD_866_SHORT_PLACES.md`. Tooling only: no behaviour of the lab and no record moves.
- Two places beside the slots for short small runs (2 slots or fewer, 30 s or less), taken when the slots and the quick
  places are full: their p90 wait was 139 s in bursts behind records' runs.

## 0.864.0 (2026-12-23, Stage 864; the sign-off commit made by the tool, only where the request is signed)

- `docs/TDD_864_SIGNOFF_BY_THE_TOOL.md`. Tooling only: no behaviour of the lab and no record moves.
- `make ask-wait COMMIT=1` makes the sign-off commit itself; a rejected request makes none, whatever shell follows it.
- `make land` takes a sign-off by the user only where it names its inbox request and that request is signed.

## 0.863.0 (2026-12-23, Stage 863; records_fan, a runner folder with nothing to write)

- `docs/TDD_863_RECORDS_NOTHING_TO_WRITE.md`. Tooling only: no behaviour of the lab and no record moves.
- `make records` no longer fails an experiment whose run on the runners passed, had no record to write and said why
  (12 of 731's); one with a record that wrote none stays an error.

## 0.862.0 (2026-12-23, Stage 862; the two lanes' self-test on a shallow checkout)

- `docs/TDD_862_SHALLOW_SECOND_LANE.md`. Tooling only: no behaviour of the lab and no record moves.
- train_self_test passes on GitHub's runners again: 848's two-lane test read main, which a shallow checkout has not.

## 0.861.10 (2026-12-22, Stage 725; pouring heard)

- `docs/TDD_725_POURING_HEARD.md` (GAME_SPEC §13.22; T-SOUND-1, R-SOUND-1). No record moves.
- **Pouring is heard**: a stream landing in a vessel's liquid takes air down as bubbles that ring, and so do drops.
  Each frame comes from the lab's own state: the receiver, its level, and the stream's flow and speed.
- **A vessel's column rings**: the open air over a vessel's liquid shapes whatever sounds in it, so a filling vessel
  sings higher as it fills.

## 0.861.9 (2026-12-22, Stage 768; a boil-over)

- `docs/TDD_768_BOILING_OVER.md` (GAME_SPEC §11 "Boiling over", §6 Overflow, §18 V1, V2; T-MISHAP-2, R-MISHAP-1; the
  inbox's q222, A in all four).
  - **A boiling liquid swells with its own vapour.** Its vapour's share of its volume by Zuber and Findlay's drift flux
    (its bubbles' drift Harmathy's, a narrow bore's slug's): a beaker of water swells a centimetre on a full flame, a
    test tube's liquid stands twice as high.
  - **A vessel boils over.** What the swell lifts past its brim runs down its outside to the floor (Stage 264's way):
    the kernel's overflow holds a vessel less its swell (`CellMeta::swell`). Built over a bubble's rise, not at once.
  - **Warned of, never refused**: before it boils, within a centimetre of its brim, and as it boils over.
  - The save keeps a vessel's swell (`swell`, `boil_warned`, `boil_near`, `boiled_over`): its format grows.

## 0.861.8 (2026-12-22, Stage 761; a remote run's build restores the generators' outputs)

- `docs/TDD_761_REMOTE_GEN_CACHE.md`. Tooling only: no behaviour of the lab and no record moves.
- `make remote-check ASAN=1` takes the generators' outputs the gate keeps (gen-cache) and keeps what it adds. The
  glassware and flame generators run unsanitized in the sanitizers' tree, and every runner build takes the flame rungs'
  store, which keeps 1500 rungs (300 held less than two of the solver's versions, and main's were pushed out): an ASan
  remote build ran a generator under the sanitizers 85 minutes and was cancelled.

## 0.861.7 (2026-12-22, Stage 782; the thermal camera's display without stripes)

- `docs/TDD_782_THERMAL_DISPLAY_STRIPES.md` (GAME_SPEC §13 thermal, its screen; the user's report, inbox request 169).
  - **A thermal camera set down and on shows its picture, not vertical stripes of red and blue**: its LCD's subpixels,
    a third of an LCD pixel each, were drawn as they are at every view (at 1x and 2.4x stripes of orange, green and
    violet); a sample now takes them over every LCD pixel it reaches, and under eight screen pixels an LCD pixel it shows
    their mean. Seen close (from sixteen, about 8x), its subpixels as before.

## 0.861.6 (2026-12-22, Stage 702; the meniscus stripe)

- `docs/TDD_702_THE_MENISCUS_STRIPE.md` (GAME_SPEC §12.3, the limits the picture is drawn with; inbox question 189 B).
  - **A coloured liquid's surface seen close is its colour**, not a stripe of yellow: a ray the game's limits cut where
    the surface turns it back whole takes that turn and its chord through the liquid, and ends there as it was cut.
    Dichromate's surface at 2.4x is a thin pink and orange edge, as with no limit. No frame cost measured; the limits
    the user chose stay.
  - ctest `meniscus_stripe`: the surface's hue under the game's limits held to the frames with none.
  - Under the game's limits only: at the truth's (the CPU's frames, `FULL=1`) a ray at a limit goes on as it is, the
    truth's rule (O9).

## 0.861.5 (2026-12-22, Stage 697; a stirred vessel blends in its own time)

- `docs/TDD_697_BLEND_TIME.md` (GAME_SPEC §6 Blending, §18 BL1, §20; the blend time's second part, the inbox's q176).
  - **A stirred vessel blends in its own time**: Grenville and Nienow's, from the turning's power, its stir bar and the
    liquid's width and density, no faster than the work pays for. A 250 mL beaker stirred at the game's power blends to
    95 % in about 4 s; the layers bench's two are one in 9 s (they were one in about a second).
  - **A stir bar** turns a stirred vessel: 25 mm, no longer than 0.6 of its floor.
  - **The seven titrations stir their flask** before the burette runs (vinegar, titration, titration_curve,
    carbonate_curve, conductivity, hardness, ksp), as a chemist would.
  - The knob M12 (`mixing.blend`) off, and in the textbook preset: stirring mixes at once as far as its work pays, as
    before. A new invariant, BL1: no stirred column blends faster than its time.

## 0.861.4 (2026-12-22, Stage 706; what an open mouth sends, seen)

- `docs/TDD_706_MOUTH_GAS.md` (GAME_SPEC §12.5 A mouth's gas, §18 SM1; plumes P1, the inbox's q187 and q208). The
  drawing alone changed.
  - **A gas leaving an open vessel bends the light past it by its own index** (each of the lab's gases sourced): a light
    one rising from the vessel's top, a heavy one over its rim and down its sides, one plume with the vessel's heat,
    weaker the nearer its weight to the room's air's (no step through it).
  - **At the lab's rates it is too faint to see**, as a real gas is without schlieren optics: only hot flows show.
  - **An aid, "gases tinted"** (a setting, off): each gas tinted in a colour named as an aid's, where it bends light.

## 0.861.3 (2026-12-22, Stage 742; Job's method)

- `docs/TDD_742_JOB.md`. A first-year experiment (T-Y1-2, R-Y1-2): a new experiment, no kernel or lab change.
- **`job`**: FeSCN²⁺'s formula by continuous variation: nine mixtures of iron(III) and thiocyanate at 2.00 mM total,
  read at 460 nm, the middle one made by the pupil; the two arms cross at 0.497, a 1 : 1 complex, from the engine's
  own constants with no fitting.

## 0.861.2 (2026-12-21, Stage 652; what goes into a vessel goes in all at once, from under its mouth)

- `docs/TDD_652_ONE_LAYER_IN.md` (GAME_SPEC §13.3; a fix forward of Stages 646 and 647, from main's daily SM1 walk).
  - **A vessel stood in another from the panel goes down into it on one layer, its parts with it.** A syringe's glass
    was inside the beaker from the first while its plunger was drawn before the beaker's glass and water for 0.15 s,
    then inside it at once (charles 3 and 6).
  - **It is in the other once its foot is under that one's mouth**, as it rises out the same way back. Wholly over it,
    it was traced inside it on the frame it was let go, and drawn otherwise (lechatelier 8).
  - **A vessel standing in one its bench lists after it is drawn.** Its glass and what it holds went out of sight as its foot passed
    the other's mouth, and stayed so (ammine 9, alum 8): the scene listed the two apart, and no ray met the inner one. In
    the ice baths of ammine and alum the solution now goes down into the ice and shows through the meltwater. Main's fault, from before
    this stage. **O53** (GAME_SPEC §18): what stands before the eye is met by its rays, held on every bench.
  - **A thermometer stood in a beaker goes down into it with its stem over its bulb**: the stem stood at once where it
    would end, beside the bulb still on its way (thermometer 3 and 5).
  - The rows that remain at those gestures are a panel's command moving contents at once (a tip, a fill to the mark),
    seen on the vessel held over the other now that Stage 647 holds it there; they stand with their owner.

## 0.861.1 (2026-12-22, Stage 704; what levels a split vessel lands where its density belongs)

- `docs/TDD_704_LEVELLING_LANDS.md` (GAME_SPEC §6 Side by side; the sides row of Stage 695's walk, the inbox's q182 A).
  - **A split vessel's two halves level without mixing the clear one**: what runs across to bring the two surfaces to
    one level lands where its density belongs. In the sides beaker it went into the water half's whole layer, 0.47 % of
    the copper sulfate in one step, and the clear half turned pale blue in a frame.
  - `docs/roadmap/SEPARATION.md` §9: where the track stands; gas layers to Torch.

## 0.861.0 (2026-12-23, Stage 861; the slots self-test apart from the recheck's SLOTS_FIRST)

- `docs/TDD_861_SLOTS_TEST_APART.md`. Tooling only: no behaviour of the lab and no record moves.
- slots_self_test no longer fails in a direct land's recheck, which runs it with SLOTS_FIRST=1 (five rechecks).

## 0.857.1 (2026-12-23, Stage 856; a slots ticket written whole, and no reader takes a live one)

- `docs/TDD_856_TICKETS_WRITTEN_WHOLE.md`. Tooling only: no behaviour of the lab and no record moves.
- A waiter's queue ticket read while it was being written was empty, and another waiter removed it. A `LOCAL=only`
  run, which nothing refuses, then waited 8 h 39 min outside the queue. Tickets and holders are now written whole.
  An unreadable one is removed only when its process is gone, and a waiter whose ticket is gone puts it back.

## 0.857.0 (2026-12-23, Stage 857; a landed branch's gate is cancelled)

- `docs/TDD_857_SPENT_GATES.md`. Tooling only: no behaviour of the lab and no record moves.
- When main moves, the branch gates still running on what it now holds are cancelled: main's own gate runs their tests.

## 0.855.2 (2026-12-22, Stage 848; two game lanes)

- `docs/TDD_848_TWO_GAME_LANES.md`. Tooling only: no behaviour of the lab and no record moves.
- Two lanes a kind again (LAND_LANES=1: one): while a game train gates, a second game train of the branches apart from
  it, up to ten, is made and gated beside it.

## 0.855.1 (2026-12-22, Stage 844; a validation case's setup may be mended to the paper's, never fitted)

- `docs/TDD_844_KCL_TRACED.md` (the user, 2026-12-22, through the inbox). No behaviour of the lab and no record moves.
- EVALUATION.md §4 quotes the user: a validation case's setup that does not match the paper's, or has a bug, may be mended
  after a reading (`evaluate.py freeze --setup`, both scores logged); never a value set to the experiment's own number.
- The KCl-into-water case, whose stand-in was set by the paper's energy equivalent, is an instrument gap until the lab has
  an electrically calibrated, closed, insulated calorimeter (headline unchanged).

## 0.855.0 (2026-12-23, Stage 855; no branch trained twice over a hand over)

- `docs/TDD_855_READ_LANES_FIRST.md`. Tooling only: no behaviour of the lab and no record moves.
- The conductor reads its lanes before the queue: a train of the conductor before, ending in between, had its branch
  trained again by the new one. train_self_test's self_test_506 no longer fails at random (stage-721's and 846's gates).

## 0.854.1 (2026-12-22, Stage 846; a gate does not run again what has just passed)

- `docs/TDD_846_LANDED_PASSES.md`. Tooling only: no behaviour of the lab and no record moves.
- Gate states joined keep each one's newest passes (only the last one's were left), and a gate starts from the passes of the
  stages that landed alone.

## 0.854.0 (2026-12-22, Stage 854; main's runs freed from a lost job)

- `docs/TDD_854_LOST_JOBS.md`. Tooling only: no behaviour of the lab and no record moves.
- The conductor cancels a verify-main or main.yml run whose job has been in progress 30 minutes past its workflow's
  timeout: GitHub lost one and held verify-main's group for eleven hours (2026-12-22).

## 0.853.0 (2026-12-22, Stage 853; main's sanitizers late are seen to be late)

- `docs/TDD_853_LATE_IS_SEEN.md`. Tooling only: no behaviour of the lab and no record moves.
- Runs cancelled while they waited no longer hide how long ago main's sanitizers finished: a late run gets every shard.

## 0.852.0 (2026-12-22, Stage 852; a branch's gate asked once a tip, across conductors)

- `docs/TDD_852_ASKED_ONCE.md`. Tooling only: no behaviour of the lab and no record moves.
- The tips whose own gate was asked are kept on disk. A new conductor does not ask again within OWN_GATE_WAIT_S, which
  had cancelled the waiting run each time (stage-703: 13 asks on one tip).

## 0.851.0 (2026-12-22, Stage 851; owed entries kept from land's refresh)

- `docs/TDD_851_OWED_KEPT.md`. Tooling only: no behaviour of the lab and no record moves.
- Stage 841's owed entries live in land/train.owed_entries.json, which land's refresh keeps; it forgot owed_entries.json.

## 0.845.2 (2026-12-22, Stage 841; a train's failures run again on the next train carrying its branches)

- `docs/TDD_841_FAILURES_OWED.md`. Tooling only: no behaviour of the lab and no record moves.
- The entries a train failed on are named in the Gate-Must line of the next commit-tier train carrying any of its
  branches, until a train carrying the branch passes: the commit tier no longer leaves a just-failed entry to main.

## 0.845.1 (2026-12-22, Stage 840; a direct land waits for the game train it would void)

- `docs/TDD_840_DIRECT_WAITS_FOR_THE_TRAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- While a game train gates, a game branch whose change is not apart from it waits instead of landing alone and voiding
  the train's verdict; tooling branches still land alone.

## 0.845.0 (2026-12-22, Stage 845; a train of one branch or of tooling takes the commit tier)

- `docs/TDD_845_ONE_BRANCH_TIER.md`. Tooling only: no behaviour of the lab and no record moves.
- A train of one branch, or of tooling and documents alone, runs at the commit tier though no gate of its own was asked:
  its train's commit gate is that gate.

## 0.835.3 (2026-12-22, Stage 820; a part's pace held to its points without a play)

- `docs/TDD_820_PACE_POINTS.md`. Tooling only: no behaviour of the lab and no record moves.
- ctest `pace_points`: a golden record in parts made again without its pace (Stage 670's alum) fails in a second.

## 0.835.2 (2026-12-22, Stage 831; a validation case's harness mendable after its reading)

- `docs/TDD_831_HARNESS_MEND.md`. The engine evaluation's protocol (EVALUATION.md §4; the user, inbox question 421: A):
  a validation case's harness error may be mended after a reading, its working alone (`evaluate.py freeze --harness WHY
  --e-before E`, held by the run's other parts' hashes), both workings and both scores logged; the test set is frozen
  once as before. Silver chloride in ammonia mended (its "before" taken after the dissolving): E −11.59 → −1.10; the
  validation set stays 1 of 24. Tooling and docs: no behaviour of the lab and no record moves.

## 0.835.1 (2026-12-22, Stage 834; the user's run over the cap does not crash)

- `docs/TDD_834_FIRST_OVER_CAP.md`. Tooling only: no behaviour of the lab and no record moves.
- A first run (the user's `make run`, every train's recheck) that finds every slot held runs over the cap as Stage 792
  meant, instead of failing on a division by zero.

## 0.835.0 (2026-12-22, Stage 835; the train's tier lines at its head)

- `docs/TDD_835_TIER_AT_THE_HEAD.md`. Tooling only: no behaviour of the lab and no record moves.
- A train that puts its shares or its records made again on top of its last merge keeps the commit tier: the commit
  carries the merge's Gate-Level and Gate-Must lines, with the records it makes again named. A branch of documents
  alone no longer sends its train to the full tier.

## 0.833.1 (2026-12-22, Stage 797; the Godot suite ends)

- `docs/TDD_797_SUITE_ENDS.md`. No behaviour of the lab, no record and nothing a player hears moves.
- The lab run headless does not play its sound (`LAB_SOUND=1` does): since Stage 715 the Godot suite hung at its end in one
  CI run in six. The suite has a time limit, and fails by it.

## 0.833.0 (2026-12-22, Stage 833; make records makes the digests on the runners)

- `docs/TDD_833_RECORDS_ON_RUNNERS.md`. Tooling only: no behaviour of the lab and no record moves.
- `make records` makes the digest records on GitHub's runners (LOCAL=only: on this Mac), and the points of the stage's
  own parted experiments here; `make verify-record ID=a,b` takes those alone.

## 0.829.1 (2026-12-22, Stage 818; three rules in CLAUDE.md)

- `docs/TDD_818_THREE_RULES.md`. Docs only: no behaviour of the lab and no record moves.
- CLAUDE.md: digest records made on the runners, the long checks on main after the land, and always be working (the user).

## 0.829.0 (2026-12-22, Stage 829; a validation case's misread noted)

- `docs/evaluation/VALIDATION.md`: the silver chloride in ammonia case's harness misreads (its "before" comes after the
  dissolving: the engine dissolves 0.136 mol/L against 0.147); its score stands (EVALUATION.md §4: no mend after a
  reading; the inbox's question 421, with the user). Cases still to be written take a weighed amount from the bench.
  Docs only: no behaviour of the lab and no record moves.

## 0.826.0 (2026-12-22, Stage 826; trains of ten, and records branches on the commit tier)

- `docs/TDD_826_TRAINS_OF_TEN.md`. Tooling only: no behaviour of the lab and no record moves.
- A train carries up to 10 branches (was 6). A train changing the sessions' records or the carry records names their
  ctest entries in its Gate-Must line and keeps the commit tier. The smooth, GPU and screenshot records, which no test
  checks at either tier, no longer make it full.

## 0.825.0 (2026-12-22, Stage 825; short small runs ahead of wide builds)

- `docs/TDD_825_SHORT_RUNS_FIRST.md`. Tooling only: no behaviour of the lab and no record moves.
- A run of 2 slots or fewer expected to take 30 s or less (its history, failed test runs and the same binary's filtered
  runs counted) takes a place beside the slots, or a free slot ahead of wide builds waiting.

## 0.823.2 (2026-12-22, Stage 713; the sealed test set ready to score)

- `docs/TDD_713_SEALED_TEST_RUNS.md` (`docs/EVALUATION.md` §7, §8 step 4). No behaviour of the lab, no picture and no
  record moves.
  - **The 24 test cases written as runs inside the sealed set** and frozen before their first run; the set sealed again
    (`docs/evaluation/sealed.tar.enc`, its new hash in §7).
  - **`.github/workflows/sealed-test.yml`** scores them on main by hand, in the `sealed-test` environment the user
    approves, and prints the total alone.

## 0.823.1 (2026-12-22, Stage 816; a stage's records touch only its own experiments)

- `docs/TDD_816_RECORDS_SCOPE.md`. Tooling only: no behaviour of the lab and no record moves.
- `make records` and `make pace-parts ID=x` touch only the stage's own experiments. Another experiment's points, pace
  or times entry changed on a branch is refused at the sign-off ask and at `make land`, unless REASON names it. A
  change to the gate's own workflows waits for one real gate run before a direct land.

## 0.823.0 (2026-12-22, Stage 823; a stage whose entry is on main holds nothing)

- `docs/TDD_823_ON_MAIN_HOLDS_NOTHING.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch made on a stage whose Unreleased entry is on main already (it rode another's land) is no longer held for it.

## 0.821.0 (2026-12-22, Stage 821; a conductor on older tools makes no new train)

- `docs/TDD_821_OLD_TOOLS_NO_NEW_TRAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- A conductor that handed over to one on main's newer tools ends with the train it has: no train made again, no halves
  and no stacked train on its older tools; their branches wait for the new conductor.

## 0.819.0 (2026-12-22, Stage 819; a game branch lands alone though main's measured shares are applied with it)

- `docs/TDD_819_SHARES_THE_TRAINS.md`. Tooling only: no behaviour of the lab and no record moves.
- The shares measured on main, written into a game train's tip, are the train's own: a direct land and a held train's
  verdict no longer count them as the branch's stray files.

## 0.817.0 (2026-12-22, Stage 817; a repeated alarm answered whenever the inbox looks at it)

- `docs/TDD_817_ALARMS_ANSWERED_WHEN_SEEN.md`. Tooling only: no behaviour of the lab and no record moves.
- An alarm asked again by older tools is answered as the earlier one was when it is asked, shown or decided, not only
  at `make inbox`. The inbox went straight to `show` and `decide` without a list, so 591's SM1 alarm reached it three
  times (requests 392, 399, 402).

## 0.815.1 (2026-12-22, Stage 810; alum's pace parts made again)

- `docs/TDD_810_ALUM_PARTS.md`. A record alone: no behaviour of the lab moves.
- Main's gates pass alum again: its parts' pace is recorded from the points Stage 670 gave it.

## 0.815.0 (2026-12-22, Stage 815; the commit tier runs what its train names)

- `docs/TDD_815_GATE_MUST.md`. Tooling only: no behaviour of the lab and no record moves.
- A train's `Gate-Must` line (the replays and paces of the records it changes) is run by the commit tier whatever its limits.

## 0.814.0 (2026-12-22, Stage 814; a train names the records it changes)

- `docs/TDD_814_GATE_MUST.md`. Tooling only: no behaviour of the lab and no record moves.
- A train at the commit tier names the records its branches change in a `Gate-Must:` line, and Gate's gate always runs
  their entries. Until Gate's gate reads the line, a train that changes a record gets the full gate.

## 0.811.0 (2026-12-22, Stage 811; a direct land says what judged it, records go by a train)

- `docs/TDD_811_DIRECT_LANDS_TOLD.md`. Tooling only: no behaviour of the lab and no record moves.
- A tooling-only branch lands alone on its self-tests, run here, and says "self-tested (tooling)". Any other branch
  waits for its real own gate. A branch that changes a record always goes by a train with the full gate. 670's direct
  land skipped alum's entries and left main red from 19:41.

## 0.807.1 (2026-12-22, Stage 801; the digest records made on GitHub's runners)

- `docs/TDD_801_DIGESTS_ON_RUNNERS.md`. Tooling only: no behaviour of the lab and no record moves.
- `make verify-record` makes the experiments' digest records on GitHub's runners and writes them back here (the user's
  choice, inbox q371). Shown byte for byte the same as the Mac's on 10 experiments. Points, times and pace stay the
  Mac's. `LOCAL=only`: here, as before.

## 0.807.0 (2026-12-22, Stage 807; at most 6 branch gates asked at once)

- `docs/TDD_807_GATES_CAPPED.md`. Tooling only: no behaviour of the lab and no record moves.
- The conductor asks at most 6 branch gates at a time, the first 12 queued by priority, and holds the rest until a
  slot frees. At 20:46, branch gates held 22 runners against the trains' 12.

## 0.805.0 (2026-12-22, Stage 805; a stage versioned goes below the other Unreleased entries)

- `docs/TDD_805_VERSIONED_BELOW_UNRELEASED.md`. Tooling only: no behaviour of the lab and no record moves.
- A train no longer fails a stage because another stage's Unreleased entry is in the changelog: the new version goes
  below it. 717 and 761 were refused for it tonight, and every land would have been once 675 and 693 reached main
  unversioned.

## 0.799.2 (2026-12-21, Stage 680; the pace Stage 591 cost, won back)

- `docs/TDD_680_WALL_PROFILE_PACE.md` (no behaviour, no record moves: every digest as it was).
  - Stage 591 made 31 of the 72 paced experiments over a quarter dearer in instructions, carbonate 3.1 times. Thirty are
    back within a quarter of what they cost before it, most under it; specific heat's stands at 1.42, by its steps, not
    by what a step costs.
  - **A bounded profile reads each height once** (`Profile::bound`), not ten times a ramp tried: 168 us to 22 a wall.
  - **A kept vessel's radii are worked out once** (`glass::Vessel::radius_inside`, `radius_outside`), and the search for a
    height along an outline ends where its turns can no longer change it.

## 0.799.1 (2026-12-21, Stage 670; dew on a vessel's outside dries)

- `docs/TDD_670_OUTSIDE_DEW_DRIES.md` (GAME_SPEC §11 "One side"; the user: "I expect liquid hanging on glass to
  evaporate realistically over time, but it just stays forever").
  - **Each face gives back what lies on its own side** (`Simulation::deposit_on_walls`), whichever side's gas holds the
    more vapour. Before, once the air inside a beaker was wetter than the room's, its outside could never dry.
  - A beaker of ice water's dew: 234 mg at an hour, gone within some two hours and ten minutes (before, 1.5 mg for good).
  - Its rate held to a wetted wall's, measured (Tsuchikawa et al., AIVC 4338).

## 0.799.0 (2026-12-22, Stage 799; a train carries only what it names)

- `docs/TDD_799_LEFT_OUT_LAST.md`. Tooling only: no behaviour of the lab and no record moves.
- A train whose last branch was left out no longer builds its records commit on that branch's merge. Before landing,
  the conductor checks that the train carries no branch it does not name. At 19:13 the train of 665, 698 and 725
  carried 693 and 675 unnamed.

## 0.798.0 (2026-12-22, Stage 798; a train never fails on its own changelog assembly)

- `docs/TDD_798_RELEASED_COPIES.md`. Tooling only: no behaviour of the lab and no record moves.
- When a train versions a stage, an older Unreleased copy of that stage carried by another branch in the same train is
  dropped, not refused. That refusal sent 12 branches out of their trains over two days, 7 at once at 19:14 today.

## 0.796.0 (2026-12-22, Stage 796; a queued branch's bases take its place)

- `docs/TDD_796_BASES_INHERIT.md`. Tooling only: no behaviour of the lab and no record moves.
- The stages a queued branch is made on take its place and priority in the train's order, so the chain boards
  together. At 19:10, 5 of 26 queued branches were held behind their own bases queued later.

## 0.795.1 (2026-12-22, Stage 788; a failure on main is told to the lands that reach it)

- `docs/TDD_788_WHOSE_FAILURE.md`. Tooling only: no behaviour of the lab and no record moves.
- An alarm of main's known failure names, of the stages landed since the entry last passed, those that changed what it
  reaches by the impact map, not every one.

## 0.795.0 (2026-12-22, Stage 795; the train's re-run scripts take the slots first)

- `docs/TDD_795_RECHECK_FIRST.md`. Tooling only: no behaviour of the lab and no record moves.
- The scripts a direct land re-runs here go ahead of the Mac's queue, so a 30 s check no longer sends a branch to a
  train when the Mac is busy, as happened to 787 at 19:06.

## 0.794.1 (2026-12-22, Stage 791; a stacked train keeps its own verdict)

- `docs/TDD_791_STACKED_KEPT.md`. Tooling only: no behaviour of the lab and no record moves.
- A stacked train whose train below passed CI but did not land is no longer dropped. It is settled over main on its own
  verdict, where that carries over. 7 were dropped from 14:00 to 18:30 on 12-22.

## 0.794.0 (2026-12-22, Stage 794; a stage below that is not queued is said so)

- `docs/TDD_794_BELOW_NOT_QUEUED.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch held for a stage below it that has left the queue is said loudly (`!!`), with what to do, not "held until it
  does". At 19:05 it named 692 and 703, held all day behind 670 and 680.

## 0.792.1 (2026-12-22, Stage 790; land-status reads past timeouts.json)

- `docs/TDD_790_STATUS_PAST_LISTS.md`. Tooling only: no behaviour of the lab and no record moves.
- `make land-status` no longer crashes on the conductor's `timeouts.json`, a list beside the branches' states.

## 0.792.0 (2026-12-22, Stage 792; the user's own runs take the slots first)

- `docs/TDD_792_USER_FIRST.md`. Tooling only: no behaviour of the lab and no record moves.
- `make run` and `make play-ready` go ahead of every queued run on the Mac's slots. With no slot free after 10 s they
  run over the cap: the user never waits on a build.

## 0.778.0 (2026-12-22, Stage 778; the slots, fair to the big runs)

- `docs/TDD_778_SLOTS_FAIR.md`. Tooling only: no behaviour of the lab and no record moves.
- A run queued for more than 2 minutes is not backfilled past.
- A run takes half the slots at most where its width can be cut, so two big runs go at once. Before, runs asking 6
  slots waited a median of 101 s (90th percentile 283 s).

## 0.776.4 (2026-12-22, Stage 775; a train of gated branches asks CI for the commit tier)

- `docs/TDD_775_COMMIT_TIER_TRAINS.md`. Tooling only: no behaviour of the lab and no record moves.
- A train whose branches all passed their own gates writes `Gate-Level: commit` on its last merge. Once main's
  preland.yml reads it (Gate's stage), CI applies the commit tier's limits, and main's verification runs the rest.

## 0.776.3 (2026-12-22, Stage 774; bigger trains, one lane a kind)

- `docs/TDD_774_BIGGER_TRAINS.md`. Tooling only: no behaviour of the lab and no record moves.
- A train takes every boarded branch, up to 6, the highest priority first, not the highest priority alone. One lane a
  kind, not two. On 12-22, 57 of 79 trains carried one branch, at 108 runner-minutes a land.

## 0.776.2 (2026-12-22, Stage 771; a branch whose own gate passed lands alone)

- `docs/TDD_771_LANDS_ALONE.md`. Tooling only: no behaviour of the lab and no record moves.
- A queued branch whose own gate passed lands with no train, made on main as a train is, where that verdict holds on
  main as a train's would (no file both change, no entry both reach; the scripts both reach run again here). Main's
  verification is the backstop (the user's yes, 2026-12-22). The trains used 5,343 runner-minutes on 12-22.

## 0.776.1 (2026-12-22, Stage 767; a branch queued two hours rides the priority trains)

- `docs/TDD_767_NONE_STARVES.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch queued two hours counts as priority 1, so it is not held behind a run of priority trains: Year1's 707 waited
  five hours so on 12-22.

## 0.776.0 (2026-12-22, Stage 776; the land's holds move to main)

- `docs/TDD_776_HOLDS_ON_MAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- `make land` no longer runs the pace hold or the GPU carry record, and no longer refuses a smooth record walked on an
  older base. `tools/main_holds.py` runs the two holds on main after a land, and a failure goes to the inbox as an
  ALARM naming the lands (the user: "move them to be on main").

## 0.765.6 (2026-12-22, Stage 763; the remote runs' keeper stays up, on main's code)

- `docs/TDD_763_KEEPER_STAYS.md`. Tooling only: no behaviour of the lab and no record moves.
- The keeper of the remote runs held on this Mac stays up when nothing is held, so a worktree on older tools never starts
  one with its older rules (3 hours' hold, six jobs beside a train).

## 0.765.5 (2026-12-22, Stage 762; main's red is main's in a branch's first run)

- `docs/TDD_762_MAINS_OWN.md`. Tooling only: no behaviour of the lab and no record moves.
- **A branch's gate no longer fails on main's known failures in its first run** (the entries its last gate failed on,
  Stage 410): those main's verifications fail now are left to main. lab_tests.ghost.1 (main's, Stage 683 its fix) held
  the chemsim chain's trains on 2026-12-22.

## 0.765.4 (2026-12-22, Stage 757; a branch whose own gate failed on golden records alone boards)

- `docs/TDD_757_RECORDS_BOARD.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch whose own gate failed on golden records alone (main merged in, say) boards its train, which makes them again
  on its tip and checks them: Pack's 693 was out of the queue three hours for eight such records.

## 0.765.3 (2026-12-22, Stage 756; a tooling train's recheck asks two slots)

- `docs/TDD_756_RECHECK_TWO_SLOTS.md`. Tooling only: no behaviour of the lab and no record moves.
- When main moves under a tooling train, the scripts run again here ask two of the machine's slots, not six: a recheck
  refused behind a record's run sent 750, 751 and 746 through a second full gate on CI (23 min).

## 0.765.2 (2026-12-22, Stage 707; the engine's validation cases scored)

- `docs/TDD_707_VALIDATION_CASES.md` (`docs/EVALUATION.md` §8, step 3). No behaviour of the lab, no picture and no record
  moves.
  - **The 24 validation cases** written as runs from the lab's tables alone, frozen before their first run and scored:
    1 of 24 reproduced (KCl's freezing-point lowering), 5 not, 19 gaps. The report in full, each finding with its
    owner: `docs/evaluation/VALIDATION.md`.
  - **A case written wrong is mended only before any reading of it** (the inbox, request 192): `evaluate.py score` marks a
    validation or test case read, and `freeze --again WHY` refuses one read.

## 0.765.1 (2026-12-22, Stage 727; sand, white quartz)

- `docs/TDD_727_SAND.md` (T-PUZ-4; inbox q218 a). A new substance, no behaviour of what was there: no record moves.
- **Sand** (`quartz`): pure alpha-quartz, SiO2, a solid of its own form beside the glass wall's species (Stage 470).
  JANAF's enthalpy of formation (-910.86 kJ/mol) and its Shomate fit's Cp and S at 298.15 K (44.58, 41.46 J/(mol K));
  the Handbook of Mineralogy's density (2.65 g/cm3) and grains' index (1.547); white as the white powders (0.85).
  Inert: no reaction is listed for it (GAME_SPEC §20 `sand_inert`: its slight solubility and hot bases left out). The
  cabinet gives a jar of it, as every solid with a thermodynamic row.

## 0.765.0 (2026-12-22, Stage 765; a second game lane takes a branch apart from its first lane's train)

- `docs/TDD_765_SECOND_LANE_APART.md`. Tooling only: no behaviour of the lab and no record moves.
- The second game lane takes only a branch whose change is apart from its first lane's train (no file both change, no
  entry both reach), and a second lane's tooling train is listed from its own scratch. Before, trains that passed CI
  were gated again for 35 to 80 minutes: 734 runner-minutes on 12-22 between 13:00 and 15:15.

## 0.760.3 (2026-12-22, Stage 711; chemsim, the lab from a shell: its first verbs)

- `docs/TDD_711_CHEMSIM_BINARY.md` (T-HEAD-2, R-HEAD-1; the surface of Stage 710). No behaviour of the lab and no record
  moves.
  - **`chemsim`**, a binary of its own (`make chemsim`, `native/build-core/chemsim`), on the C API: `run SCRIPT` plays a
    `chem-session/1` script on its bench and writes the notebook (`--format json|csv|wide`, `--out DIR` with the final
    save and `run.json`, `--save FILE`, `--digest`, `--json`, `--bench`, `--data DIR`); `check FILE...` holds each file
    to the format it names; `species` and `reactions` list the built-in data; `version`; `help` and `VERB --help`.
  - **Exit codes**: 0 done, 1 the lab refused a command (which one said), 2 a usage or file error, 3 a conservation law
    moved (which one said), 130 interrupted (the first ^C stops after the command, `--save` keeping where it stood).
  - Held by `native/tests/headless/chemsim.sh` (ctest `chemsim_*`): the binary run as a person runs it, every verb's
    help example run as written.

## 0.760.2 (2026-12-22, Stage 719; how accurate glassware is)

- `docs/TDD_719_GLASSWARE.md`. First-year experiment 1 (T-Y1-1, R-Y1-1): a new experiment, no kernel or lab change.
- **`glassware`**: about 10 mL of water measured by a 50 mL beaker, a 25 mL measuring cylinder, a 50 mL burette and a
  10 mL pipette, each read by its own marks and weighed on the analytical balance; each glass's error against its
  class, an unknown's density by the pipette checked on the density meter, and which glass to trust. Replicates wait
  for T-TOOL-1 and R-TOOL-1 (new row T-Y1-1b).

## 0.760.1 (2026-12-22, Stage 754; mixtures' boiling row given back to its smooth record)

- `docs/TDD_754_MIXTURES_ROW.md`. No behaviour of the lab moves: mixtures' step 11 "The ethanol boils" row, dropped by
  Stage 666's records when its walk named that jump by the bath, given back as it stood (main's daily smooth check
  failed on it as new).

## 0.760.0 (2026-12-22, Stage 760; a hang names itself)

- `docs/TDD_760_HANG_STACKS.md`. Tooling only: no behaviour of the lab and no record moves.
- **An entry still running near its time limit on CI has its threads' stacks taken before ctest kills it** (gdb on the
  runners): in the job's log and the tree's `Testing/hangs/`. smooth_screen.18 was cut at 300 s under the sanitizers
  on 2026-12-22, a hundred times its 3.2 s, with nothing to say where it stood.

## 0.755.0 (2026-12-22, Stage 755; remote runs held 15 minutes at most, in turn, never one shard for life)

- `docs/TDD_755_HOLD_LESS.md`. Tooling only: no behaviour of the lab and no record moves.
- A session's remote run waits on this Mac 15 minutes at most for the trains (3 hours before: 95 minutes at the median on
  12-22). At most 16 jobs are pushed a minute, and each run starts at least 3 shards at once (1 before, for its whole life,
  where many went together). The runs' keeper runs main's code.

## 0.751.2 (2026-12-22, Stage 715; the lab's sound: fizzing)

- `docs/TDD_715_SOUND_PATH.md` (GAME_SPEC §13.22, §18 AU1; T-SOUND-1, R-SOUND-1). No record moves.
- **The lab is heard**: a vessel's bubbles are made into sound at runtime from the state. A reaction's gas fizzes, each
  bubble ringing at Minnaert's pitch for its size. The mixer holds a boil's model too (steam bubbles collapsing under
  the boiling point, the rolling boil at it), not heard yet: the user's ear gave the boil its own stage. At any speed of the clock it is
  what a person there would hear at that moment; paused, it falls silent; each vessel placed left to right by the bench.
- **Volume and mute**: the settings' − and + (a tenth each, default a half) and mute, or M on the keyboard; kept.
- `cg_ui_sound` (C API); the Godot host plays it through an `AudioStreamGenerator`. `chem_tool sound` writes the
  mixer's sound of key-framed scenes as a WAV.

## 0.751.1 (2026-12-22, Stage 746; a game train's verdict over another game land)

- `docs/TDD_746_GAME_CARRY.md`. Tooling only: no behaviour of the lab and no record moves.
- **A game train landing beside another is not gated again where nothing reaches both** (design C (b)): documents both
  changed merge apart, and game files main changed meanwhile hold the verdict where no entry of the impact map reads
  both changes (a header, CMake, data or an unmapped test: gated again). `LAND_GAME_CARRY=0`: as before.

## 0.751.0 (2026-12-22, Stage 751; documents over a failed gate are gated again)

- `docs/TDD_751_DOCUMENTS_OVER_RED.md`. Tooling only: no behaviour of the lab and no record moves.
- A branch's documents-only fix over its failed gate (a CHANGELOG for `changelog_form`) is gated again, not refused its
  land on the failure below it (`commit_gate.judged`).

## 0.750.0 (2026-12-22, Stage 750; an alarm asked again is answered as it was)

- `docs/TDD_750_ALARMS_ANSWERED_AGAIN.md`. Tooling only: no behaviour of the lab and no record moves.
- **The inbox is not asked the same alarm twice in a day** (`make inbox`): an alarm question that a worktree on older
  tools asks again is answered at once from the first one's answer (requests 261, 270, 274: the same SM1 rows).

## 0.749.3 (2026-12-21, Stage 691; a right click opens the pour menu wherever the vessel stands)

- `docs/TDD_691_THE_BUTTON_THE_CARD_NAMES.md` (GAME_SPEC §13.2, §13.3). No reading and no record moves.
- **With a vessel in hand, a right click on a crucible or a funnel standing in a flask opens the pour menu.** Before, it did
  nothing, in 31 steps of nine tutorials (`alum`, `ammine`, `copper_cycle`, `gravimetric`, `ksp`, `quota`, `separate`,
  `sulfate`, `yield`). One rule says what a hand could pour into, for both buttons and wherever the vessel stands.
- **The tests press the button the card names**, read from the step's text, so a card and the game cannot part again
  unseen. Three cards said "click" where the game takes a right click (`density_column`, `settle_or_spin`,
  `size_by_settling`); they say "right-click" now.

## 0.749.2 (2026-12-22, Stage 724; one full smooth walk a stage, held)

- `docs/TDD_724_ONE_WALK.md`. Tooling only: no behaviour of the lab and no record moves.
- **A stage's second full SM1 walk is refused** (the user's rule, Stage 678: one a stage, on its final commit; until now
  only warned): it names what the stage changed since its last walk that a walk runs (the experiments its files name,
  the code that may reach any, or nothing), and `AGAIN='why'` walks all again with the reason noted. In 34 hours to
  2026-12-22, five stages walked fully again (652 three times, 666 and 665 twice): about 23 runner-hours.

## 0.749.1 (2026-12-22, Stage 743; a second lane of each kind)

- `docs/TDD_743_PARALLEL_LANES.md`. Tooling only: no behaviour of the lab and no record moves.
- **A branch no longer waits for the train before it** (design C (a), the user's yes 2026-12-22): while a lane's train
  runs, a second lane of its kind (`land/train-2`, `land/train-tools-2`; `LAND_LANES`, 2) takes the oldest boarding
  branch alone, gated in full beside it (12 shards). Over the other's land it carries over or is gated again, as the
  lanes already did. 91 of the last 120 trains rode alone; sign-off to merge was 144 min at the median.

## 0.749.0 (2026-12-22, Stage 749; .claude/ rides the tooling lane)

- `docs/TDD_749_CLAUDE_TOOLING_LANE.md`. Tooling only: no behaviour of the lab and no record moves.
- A change to `.claude/` (the sessions' hooks and settings) rides the tooling lane, not the game's.

## 0.748.2 (2026-12-22, Stage 735; the train's gate in 24 shards on 40 runners)

- `docs/TDD_735_TRAIN_IN_24.md`. Tooling only: no behaviour of the lab and no record moves.
- **A train's CI gate runs in 24 shards where `CI_RUNNERS` is 40** (12 on 20): about 14 minutes a train with no wait for
  runners, from 22. The runs beside a train leave it its 26 jobs.

## 0.748.1 (2026-12-22, Stage 729; CI's runner count from a repository variable)

- `docs/TDD_729_RUNNERS_FROM_A_VARIABLE.md`. Tooling only: no behaviour of the lab and no record moves.
- **CI's caps follow the repository variable `CI_RUNNERS`** (20 where unset): Stage 722's caps for 40 apply once it says
  40. On 2026-12-22 GitHub still ran 20 jobs at once with 30 waiting, though the account shows Pro.

## 0.748.0 (2026-12-22, Stage 748; walk shards dealt by seconds)

- `docs/TDD_748_WALK_SECONDS.md`. Tooling only: no behaviour of the lab and no record moves.
- **A full SM1 walk's shards are even** (`smooth_record.costs_of`): dealt by each walk's seconds on a runner
  (`tools/ci/walk_seconds.json`, and the walks brought back since), not its samples: the slowest of eight shards holds
  56 minutes of walks, not 76.

## 0.737.1 (2026-12-22, Stage 732; two walks at once on a runner)

- `docs/TDD_732_WALKS_TOGETHER.md`. Tooling only: no behaviour of the lab and no record moves.
- **A runner walks two SM1 walks at once** (`remote.py` `together_of`, `--together K`; `smooth.yml` `xargs -P 2`): a
  walk keeps 1.3 to 1.8 of a runner's four cores busy; three walks took 286 s two at once against 562 s one after
  another, their findings the same. Walk shards are dealt by the walks' kept costs (`deal`, `--costs`).

## 0.737.0 (2026-12-22, Stage 737; escalated requests go on provisionally)

- `docs/TDD_737_PROVISIONAL.md`. Workflow and tooling only: no behaviour of the lab and no record moves.
- **A request the inbox brings to the user goes on meanwhile on the inbox's recommendation** (the user, 2026-12-22):
  `make inbox-decide ... VERDICT=escalated PROVISIONAL='...'`; `make ask-wait` exits 0 at once, a sign-off lands and the
  user approves it after, a question goes on with the option given. Never so: money, a test or limit loosened, a slower
  pace record, new or worse goldens or SM1 rows, git history, releases, third-party content. The 44 requests brought to
  the user in 48 hours waited about 64 session-hours.

## 0.736.0 (2026-12-22, Stage 736; an idle lane boards the oldest branch held for its own gate)

- `docs/TDD_736_IDLE_LANE_BOARDS.md`. Tooling only: no behaviour of the lab and no record moves.
- **A lane with no train never sits idle while every queued branch waits for its own gate**: the oldest queued boards
  alone, its train's full gate its own (as one riding alone does, Stage 489); the rest stay held for their gates.

## 0.730.0 (2026-12-22, Stage 730; make sessions-stuck)

- `docs/TDD_730_SESSIONS_STUCK.md`. Tooling only: no behaviour of the lab and no record moves.
- **`make sessions-stuck`** names the background sessions that sit idle while nothing would wake them, or while what
  their status line waits on (an inbox request, a remote or GitHub run, their land) ended over ten minutes ago: for the
  Inbox to wake them. About 37 session-hours in the 36 hours to 2026-12-22 went so (Sep 330 minutes, Torch 142).

## 0.728.2 (2026-12-22, Stage 708; the land holds the GPU carry record)

- `docs/TDD_708_CARRY_HELD_AT_THE_LAND.md`. Tooling only: no behaviour of the lab and no record moves.
- **`make land` holds main's GPU carry record** (`make carry-gpu`, some 3 min on the Mac's GPU with no window shown)
  where the branch changes what can move a carried body's picture: the pass, its host, the screen's composing, the
  carry's own files. Once a tree. No gate runs the GPU, so such a change landed unseen. `LAND_CARRY=0`: not held, said.

## 0.728.1 (2026-12-22, Stage 726; the remote's branches cleaned up)

- `docs/TDD_726_BRANCH_CLEANUP.md`. Tooling only: no behaviour of the lab and no record moves.
- **A landed branch leaves the remote** (the user, 2026-12-22): the train deletes it and its `land/` branch on origin
  where main holds their tips. **`make branches`** lists origin's branches main holds that nothing uses (`DELETE=1`:
  deleted) and those main does not hold (never deleted: the user's). The remote held 786 branches: 643 merged and
  unused, 50 main does not hold, 41 merged and in use, the rest the tools' own.

## 0.728.0 (2026-12-22, Stage 728; an alarm asked once, main's runs alone)

- `docs/TDD_728_ALARMS_ASKED_ONCE.md`. Tooling only: no behaviour of the lab and no record moves.
- **An alarm is put to the Inbox once a day, whatever tools a worktree runs**: every ask is kept in
  `alarms_asked.json`, which older tools never rewrite, and one asked by them is found among the inbox's requests by its
  words. The same SM1 rows went to the Inbox four times in five hours (requests 200, 209, 231, 235).
- **Alarms of main's failures read main's own runs alone** (`main.yml`, `verify-main.yml`): request 234's
  `carry_record` came from a remote check of a branch.

## 0.723.0 (2026-12-22, Stage 723; gates to GitHub's runners when this Mac's slots are full)

- `docs/TDD_723_GATES_AWAY.md`. Tooling only: no behaviour of the lab and no record moves.
- **A gate or a long run no longer waits for this Mac's slots**: where they would not be free within 20 s, `make gate`
  runs CI's commit gate on the worktree as it stands (`tools/remote.py gate`, its own `gate/` ref, the branch never
  pushed) and `make check`'s filters of over a minute run `make remote-check`; a quick check stays here (`LOCAL=here`:
  wait as before). The inbox, 2026-12-22: at 10:33 UTC the runners had room (22 of Pro's 40 jobs) while all 10 slots
  were held, 7 runs waited, and the load was 29.6 on 12 cores.

## 0.722.0 (2026-12-22, Stage 722; CI's caps for forty runners)

## 0.710.3 (2026-12-22, Stage 696; a smooth record walked before the main it lands on is refused)

- `docs/TDD_696_RECORDS_WALKED_ON.md`. Tooling only: no behaviour of the lab and no record moves.
- **A smooth record names the commit it was walked on** (`walked_on`), and **`make land` refuses a branch whose changed
  record was walked before the branch last merged main**, naming the experiments and the command. Stage 588's records,
  walked on a base without four stages landed before it, read rows those stages made as new on main. A record changed in
  its owners alone passes. `LAND_SMOOTH_STALE=1`: queued all the same.

## 0.710.2 (2026-12-22, Stage 695; the smooth walk watches a bench with no tutorial)

- `docs/TDD_695_WALKED_LEFT_TO_ITSELF.md`. No behaviour of the lab and no picture moves; nine experiments gain their
  first `SM1` records.
- **The smooth walk (`SM1`) watches an experiment with no tutorial, left to itself:** a person speeds the clock to 60x,
  then its `watch_s` of the lab's time (600 s by default) is watched. Nine experiments no walk had checked are walked now
  (complexes, mercury, iodine, cold_finger, cold_flask, dew, round_flask, layers, sides).
- **What the walk leaves out is named with why** (`tools/smooth_record.py not-walked`, in `smooth.yml`'s log): the free
  lab, and the optics' scenes.

## 0.710.1 (2026-12-22, Stage 705; the first-year rows after Stage 673)

- `docs/TDD_705_FIRST_YEAR_ROWS.md`. Documents only: no behaviour of the lab and no record moves.
  - Experiments 24, 45 and 48 are shipped (Stage 673), T-Y1-1 and R-Y1-1 say so; the tally is 50 shipped, 4 missing.
  - Radioactive decay is later, its own track (the user, 2026-12-21); the other additions stay (README question 23).
  - An open kernel row, T-CORE-16: potassium nitrate's heat of dissolving reads 13 % over the handbook curve's.

## 0.710.0 (2026-12-22, Stage 710; chemsim's command surface, approved)

- `docs/TDD_710_CHEMSIM_COMMANDS.md` (T-HEAD-1, R-HEAD-1; the inbox's q190, the user's approval q195). A document alone:
  no behaviour and no record moves.
  - **`chemsim`**, the lab from a shell for anyone, a binary apart from `chem_tool`: verb first, data on stdout, `--json`
    with named formats, units on every quantity, every file its format, exit codes 0 / 1 refused / 2 usage / 3 a
    conservation law moved / 130 interrupted.
  - **The choices:** a config in JSON with comments; scripts in words (JSON sessions still read); lab folders (`init`,
    `runs/`); the name a build variable. The roadmap's T-HEAD-2..6 build it.

## 0.709.0 (2026-12-22, Stage 709; the week's use of the plan by session)

- `docs/TDD_709_USAGE.md`. Tooling only: no behaviour of the lab and no record moves.
- **`make usage`**: each session's share of the plan's week (since Saturday 01:00 UTC) and of the last 24 hours, read
  from the sessions' own transcripts (each answer once, subagents with their session, weighed by the API's list
  prices), the week by day, and the plan's percent carried to the reset at the last day's pace (the inbox, q186).

## 0.699.0 (2026-12-22, Stage 699; a remote run's failure cleared by main's own verification)

- `docs/TDD_699_REMOTE_FAILURE_CLEARED.md`. Tooling only: no behaviour of the lab and no record moves.
- **A failure a remote run found on main's tip is cleared once main's own verification, on that commit or later, runs
  the entry and passes it.** `carry_record` stayed an alarm (request 183) from a remote run of the evening before,
  though main's verification had passed it after Stage 671.

## 0.694.1 (2026-12-21, Stage 666; a new layer drawn growing as it arrives)

- `docs/TDD_666_ARRIVING_LAYER.md` (GAME_SPEC §11, §18 SM1; the blend time's first part, the inbox's q115 A). The drawing
  alone changed.
  - **What a vessel gains at once comes in over 0.3 s** of the screen's clock, its level with it: a gentle pour's layer, a
    vessel's first liquid, more of what it has. It came in one frame (density_column's "10 % on that", triiodide's
    "Stopper it", specific_heat 2 and 6). A steady pour is drawn as before.
  - **What a vessel is poured from falls as smoothly**, over the same 0.3 s, unless it is emptied or loses a layer whole.
  - **Side by side, each lab's liquids are drawn by its own flows.** The lab not chosen was drawn on by the other's.
  - **A pipette drawn up while the clock stands** fills over the same 0.3 s where it is, not 2 s later in the flask it runs
    into (vinegar 3, hardness 2).

## 0.694.0 (2026-12-22, Stage 694; the user's tracks of 2026-12-21 in the roadmap)

- `docs/TDD_694_USER_TRACKS_IN_THE_ROADMAP.md`. Documents only: no behaviour of the lab and no record moves.
- **The user's tracks of 2026-12-21 are in the roadmap**, each requirement quoting the user (source U13): textures,
  realistic 3D, wires, puzzle lessons, plumes, sound, the engine's evaluation, AI agents at several levels, mishaps,
  "more", and a headless build of the engine. Each track has its owner, and §5 the sessions' tracks and the rule of
  seven sessions; the headless build waits for the first spare session slot.

## 0.690.3 (2026-12-21, Stage 687; a stage made on another waits for it)

- `docs/TDD_687_STACKED_STAGES_WAIT.md`. Tooling only: no behaviour of the lab and no record moves.
- **A stage made on one that has not landed is held until it has, or rides behind it in the same train**, and the log and
  its `make land` name the stage it waits for. Stages 676 and 682 were each made a train alone, without the 668 they are
  made on, and refused with a hint about their entry's place that was not the cause. `LAND_BELOW=0`: as before.
- `tools/reads_audit.py` writes the names of the entries it stopped and takes a runner's share (`--part K/N`). The 271 that Stage 678's audit stopped or could not run, audited again for up to 300 s on the runners: none
  reads a file of the repository that its key does not name.

## 0.690.2 (2026-12-21, Stage 672; the roadmap held to what has landed)

- `docs/TDD_672_ROADMAP_AUDIT.md`. Documents only: no behaviour, no record moves.
- **Every row of `docs/roadmap/` says Done (by which stages), Partly (what is left) or Open.** Of `ROADMAP.md` §2's 235:
  113 done, 44 partly, 71 open. §5 says which session holds each track, and lists the open ones no session holds.
- **Radioactivity** (the user, 2026-12-21) is a track for a later stage: T-RAD, R-RAD-1, its scope to be written. The
  licences the user chose the same day are in T-LIC-1's row.

## 0.690.1 (2026-12-21, Stage 664; a flame's heat and a boil's cloud come and go smoothly)

- `docs/TDD_664_SMOOTH_FIXES_4.md` (`SM1`, part 4). The drawing alone changed: no digest and no session's record moves.
- **A flame's shimmer comes and goes with its light.** It came whole as the flame was lit and went whole as its light ended.
- **A burner lit by a monitor comes from none.** Its flame came a quarter lit in its first frame: its fade had counted the time it
  was out.
- **The steam over a boil comes over 1.4 s as its burner is shut**, the time its gas takes to rise through it. The whole
  cloud was there in one frame.
- **Each half of a side by side keeps its own flames and clouds as last drawn.** The two halves shared them (the
  flames' since Stage 588).
- **`chem_tool smooth` names what drew a body it found** (`bath/steam`).

## 0.690.0 (2026-12-21, Stage 690; the engine's evaluation scored, its method tried on twelve cases)

- `docs/TDD_690_EVALUATION_SCORER.md` (`docs/EVALUATION.md` §8, step 2). No behaviour of the lab, no picture and no record
  moves.
- **`tools/evaluate.py`**: each case's run is written from its paper and frozen by its hash before its first run. It is
  played at the paper's conditions, at their ends and at half the step, and scored against what was measured and
  against the plain textbook result. No share is printed for the development set; the test set prints its total alone.
- **The twelve development cases tried the method**: five are gaps (a silver-silver chloride electrode, acetone's
  iodination, astrakanite, chloroform), four reproduced, three not. Five faults of the method were found, and the scorer
  now finds a bench that does not open before the case is frozen.
- **The sealed test set is in the repository, encrypted.**

## 0.689.0 (2026-12-21, Stage 689; a guided step lets a hand clear what the lab names as in the way)

- `docs/TDD_689_IN_THE_WAY.md` (GAME_SPEC §13.2 "What is in the way"). No reading and no record moves.
- **No more dead end in a guided tutorial**: where the lab refuses what the step asks for because something is in the way (a
  pipette left on the flask), that thing may be set aside, opened or shut, though the step does not ask for it.
- **Ten steps in nine tutorials passed with a pipette or a beaker left where a later step needed it gone** (`buffer`,
  `antacid`, `carbonate_curve`, `conductivity`, `extraction` twice, `quota`, `triiodide`, `vinegar`, `yield`): each now
  asks for it, and `standard` with them. Found by `chem_tool skips`, which plays every tutorial with such a gesture left out.
- A vessel put on a balance, or into a well, that holds another says which and what to do, not "takes nothing".
- A lab saved after a salt bridge was taken off could not be opened again; it can.

## 0.688.6 (2026-12-21, Stage 678; what the commit gate's budget leaves)

- `docs/TDD_678_WHAT_THE_BUDGET_LEAVES.md`. Tooling only: no behaviour of the lab and no record moves.
- **An entry this Mac never timed costs what GitHub's runners measured** (fetched once a day), not a guess of 5 s: a change
  that reaches everything runs 2,246 entries in the same budget in place of 1,984.
- **An entry whose own test or data file the branch changed runs whatever the budget**, up to one more budget of them.
- **The gate names what it left out**: how many, and the file with every name (`Testing/left_out.txt`).
- **The long experiments' instructions are held once a day** on main, when this Mac is quiet (`tools/pace_daily.py`); one
  dearer than its record is an alarm to the inbox with the stages landed since the last hold.
- `tools/reads_audit.py`: the files a cached entry reads that its key does not name. Of 3,225 entries, 19 did (a corpus, two old
  saves, the shader, every bench ...): a change to one left a stale pass standing. All 19 keys name them now, and a test
  binary's entry holds what its own source names whether the impact map has it or not.
- **The train's conductor starts again when any tool it has loaded changes**, not `train.py` and `land.py` alone: Stage 667's
  list of main's failures never reached the one that ran, and Stage 668 failed its train on `carry_record`.
- **A failure a remote run showed on main's tip is kept a day**: a hundred remote runs are read, not thirty (four hours).
- **An alarm the inbox answered is quiet a day**, or until the stage its answer names has landed and main still fails with it.
- **A text given to `make`** (`SUMMARY=`, `QUESTION=`, `WHY=`, ...) **reaches its tool letter by letter**: "$10" arrived as "0".
- **One full smooth walk a stage** (the user, 2026-12-21; `docs/WORKFLOW.md`): a second one is warned of as it starts.

## 0.688.5 (2026-12-21, Stage 682; remote runs give way to the trains)

- `docs/TDD_682_REMOTE_RUNS_GIVE_WAY.md`. Tooling only: no behaviour of the lab and no record moves.
- **A remote run of more than one job is held on this Mac** while a train is at GitHub's twenty runners and remote runs
  have six jobs already (`tools/remote_hold.py`): pushed in turn, after three hours at most. It says what it waits for and
  how many are ahead, and outlives the session that asked. `REMOTE_PRIORITY=1`: past it, for a fix of main's red.
- **A newer run of the same command on a branch cancels the older** (`REMOTE_KEEP=1` keeps both).
- **A run says what it will cost** where its command ran before, and a walk of every experiment always (some 464
  runner-minutes). `smooth_record.py`, `shares.py` and `flame_study.py` refuse an argument they do not know.
- `tools/ci.py waits SINCE [UNTIL]`: how long the trains' jobs and the others' waited for a runner.

## 0.688.4 (2026-12-22, Stage 684; the table of smells in the game's data, and its reader)

- `docs/TDD_684_SMELL_TABLE.md` (T-SMELL-5d; R-SMELL-1, R-SMELL-8). Nothing shows a smell yet: no digest, record or
  session moves.
- **`data/smell/table.json`** (the user, 2026-12-21: "Publish them"; licence by the inbox): 1,171 compounds, 1,170
  with their composed words (up to six, from every source together), 685 odourless, 579 looks of sixteen numbers;
  thresholds, pleasantness and irritants by column under their sources. A part of its own under CC BY-NC 4.0
  (`data/smell/LICENSE.md`, `CREDITS.md`), a file beside the game and not in the binary: a copy without it is whole
  and nothing smells. Baked by `make smell-bake NAME=wide16` (Stage 659's table), never edited by hand.
- **Its check** (`tools/smell_rows.py`; ctests `smell_rows`, `smell_rows_self_test`): a gas or vapour of the game
  with neither a row nor a place among the odourless fails with the command to run (`make smell-row ID=`); a settled
  row changed and not baked again fails; ten entries of `data/sources.json` (`from_structure`, `from_words`) and the
  part's entries not stale where it is absent (`check_sources.py` `PARTS`).
- **Its reader** (`lab/smells.hpp`: `Smells::read`, `of_species`, `named`, `odourless`, `without`) and `chem_tool
  smell [SPECIES|NAME...]`; a package carries the part's licence and credits where the copy has it.
- **What others wrote taken out**: the labels copied from fragrance lists out of the records and the lab's rows (the
  scores stay); Haz-Map's numbers out (its terms unread).

## 0.688.3 (2026-12-21, Stage 676; what an experiment costs is held in instructions, at its own land)

- `docs/TDD_676_PACE_IN_INSTRUCTIONS.md`. Tooling only: no behaviour of the lab and no record of the lab's moves.
- **Each experiment's cost is held by the instructions it takes, a quarter over its record** (`data/pace.json`'s
  `work_all`, `work_most`; `rules.work_over`), in place of its CPU's share of a half where the machine counts them (the
  Mac): the same within 0.3 % under any load, where the CPU's seconds move by half. A ceiling only falls, unless the user
  accepts a slower pace (`make pace-work ONLY=... WHY='Stage N: ... (the user, DATE)'`).
- **`make land` holds the short experiments** (`make pace-hold`, about a minute) where the branch changed the game or its
  data: the commit gate's budget leaves the dearest out, and GitHub's runners count no instructions.
- **A slowdown known is a second ceiling** (`owed`, with who owes the fix), said at the gate's end and held in its
  turn within a twentieth: the 31 experiments Stage 591 made over a quarter dearer, their ceilings from before it. It takes the place of `check_pace.py`'s `CPU_KNOWN` (Stage 668).
- **A branch's tip is asked of `git ls-remote`** by `commit_gate.py ask`; the shared GitHub reader answers no `fresh` read
  from its cache and serves nothing over ten minutes old near its limit, now 60 questions a minute; `remote.py wait`
  asks less often of an older run (Wall's and Artifact's reports: branches just pushed were refused their gate).
- **A gate's pass is kept for the tree it ran**, not for a commit made while it ran (`gates.sh`).

## 0.688.2 (2026-12-21, Stage 673; Nernst's equation, the entropy of dissolving, Hess's law)

- `docs/TDD_673_NERNST_ENTROPY_HESS.md` (T-Y1-1, R-Y1-1; experiments 24, 45 and 48).
- **Two experiments**: `nernst` (a cell's voltage as its copper is diluted; two copper concentration cells) and `entropy`
  (ΔH, ΔS and ΔG of dissolving potassium nitrate). `solution_heat`'s report asks also for the heat of hydration.
- **A salt bridge taken off keeps its gel.** It ran out into the two beakers, some 3.5 mL into each.
- **A command given while liquid spills onto the floor is no longer refused** ("cannot leave the world"), and a beaker
  brought to its brim by a tubing let go no longer breaks an invariant.
- **A laid tubing is chosen by a click under a strict tutorial**, in a step that asks for it, and reached by the
  keyboard everywhere.

## 0.688.1 (2026-12-21, Stage 659; a look from several starts, a description from every source, an edge that learns its softness)

- `docs/TDD_659_SMELL_STARTS_AND_SOURCES.md` (T-SMELL-5c2; R-SMELL-9, R-SMELL-1). Research tools only
  (`tools/smell/`, outside every gate): the game is as it was, no digest or record of it moves.
- **The edge's two softnesses** (the user's design, 2026-12-21: "I approve of the learned soft edge parameters"):
  a width set before the morph (wider where the bands are stretched, so it varies within a picture) and a width
  laid on after it (the same everywhere), each added to the pixel's, each with an effect whatever the other is
  (`procedural.edge`, `soft_of`; `viz/bands.glsl` `u_soft`, `u_after`). A look that learns them is sixteen numbers
  (`make smell-found EDGE=two`); none of the kept tables moves.
- **The pilots on the lab's 43** (the stage's TDD, sections 3 to 8): two starts agree 0.47 in colours and 0.26 in
  knobs; the plain median of five starts loses recognition (0.79) where each row from its most central start keeps
  it (0.90, polished 0.95); neither the picture's size nor its edge moves the scores; each number taken out; a
  price on the form's numbers (the user's L1, on shape knobs only) brings nothing to rest at nothing up to 0.3 and
  removes the softness first above it; what the four sources cover.
- **The finder's handles**: `make smell-found START=<table> RATE=` (a polish), `PIN='name=value,...'` (numbers held
  for every row), `SIDE=` (the picture's size), `L1=` (the price, default none).
- **The knobs' panel** (`make smell-knobs`, `build/smell/knobs.html`): every number of a row a slider, any taken
  out, kept tables' rows to begin from, drawn live by the shader. Local only.
- **A compound described by every source together** (`smell/described.py`; the user, 2026-12-21): one prompt of
  the six words most said, each source by its trust (how well it is found again by the others: Dravnieks 1.15,
  PubChem and the fragrance labels 1.0, Keller 0.37), the sources and their agreement kept with the row; a
  compound only compared to a chemical ("amine-like") takes that chemical's own row's words, and says so. 1,127
  of the wide rows are described (867 before), 145 of them by what they are like.
- **One table of several starts** (`make smell-middle`; `learned.middle_of`, `agree`): each row from its most
  central start, then polished (`make smell-found START= RATE=`; the wide table a part at a time). On the lab's
  43, five starts: recognised 0.903 (one start: 0.82 to 0.93); two such tables agree more than two starts do.
- **A number at rest** (`make smell-rest`; `tell.rested`, `at_rest`, `changed`; the user's zeroing rule): a
  softness at nothing only where under 2% of the pixels change, curl, wiggle, breakup and roughness where the
  look stays the same in kind, a row's switch kept only where it loses no sighting by the finder's own encoder.
  On the lab's table 1.86 of a row's 6 such numbers go to nothing and the recognition by the scoring encoder
  rises 0.020 ± 0.005 (the strict reading, pixel by pixel for all: -0.012 ± 0.005).
- **The wide table** (`wide16`, 578 looks, and the lab's `lab16`; five starts, their middle, a polish, numbers at
  rest; about six hours of the GPU in holds of under fifteen minutes): against Stage 654's, a sighting finds its own
  look 0.624 of the time (0.562), 6 pairs the same to the eye (23), recognised by red-blind, green-blind and no-hue
  eyes 0.40, 0.43, 0.29 (0.37, 0.38, 0.20); a mixture's walk a little less in order (0.887, 0.924). The lab's 43:
  0.942 (0.826). Recorded in `bench/smell/tell.json`.

## 0.688.0 (2026-12-21, Stage 688; a model as the beginner)

- `docs/TDD_688_A_MODEL_AS_THE_BEGINNER.md`. No behaviour of the lab, no picture and no record moves.
- **`tools/beginner.py EXPERIMENT`**: a model plays an experiment's tutorial by text as a first-year student would, given the
  screen and nothing else, and reports apart what it could not do and what it did not understand, in the words that
  confused it, with the replay's frame. By hand only, on the user's plan, one at a time, within an action and a token limit.
- **It is asked first what it knows of the project and which tools it has**: anything but the game's one tool, or a word of
  the project, and it does not play.
- **Its first run stopped at "Click 10x on the clock"**: the screen shows no "10x". Played by text, the clock's slider now says
  how it is set, and a click on the card's words is answered. The card's note is named "about the clock" to a screen reader.
- **A screen reader and a play by text name a vessel's glassware** ("buffer, volumetric flask"), where every one was a "vessel":
  the second tutorial it played says "Click the volumetric flask", and it could not tell which of nine that was.

## 0.686.1 (2026-12-21, Stage 671; a supply from the cabinet is the hand's at its click again)

- `docs/TDD_671_CABINET_AT_ITS_CLICK.md`. Stage 588's fix-forward: main's carry records (`carry_record`,
  `carried_gpu.json`) failed on the mark "across".
- **A supply taken from the cabinet is the hand's at its click**, as before Stage 588. Stage 588 had made it wait for the
  pointer to move, as a burner on the bench clicked for its valve waits under its gauze. Its change of layer and the
  hand's ease then came in its carry's first frames, torn. What stands on the bench still waits (Stage 588).

## 0.686.0 (2026-12-21, Stage 686; the game played by text)

- `docs/TDD_686_PLAYED_BY_TEXT.md` (GAME_SPEC §13.21, D35). No behaviour of the lab, no picture and no record moves.
- **`chem_tool play EXPERIMENT`**: the game played by lines of text: a line in for what a hand does (click, right, drag, hover,
  wheel, type, key, wait), what the screen then shows out, by the names of the element tree. It gives nothing a player
  could not see, and its journal replays in the game.
- **`report stuck: ...` and `report confused: ...`** tell the makers apart what a player could not do and did not understand,
  with the step and the replay's frame.
- **A screen reader reads a chosen item's label and reading**, where it said the word of the item's first button ("base,
  vessel, stir"): found by playing titration by text.
- **No unseen buttons**: a click on the word "tap" of a chosen burette no longer stirs it, and the pour menu's buttons are in
  the element tree only where they are drawn.
- **`tools/play.py`** keeps a game open between a session's shell calls (`docs/WORKFLOW.md`, "Playing by text").

## 0.685.4 (2026-12-21, Stage 663; a wall's junctions continuous where its means meet)

- `docs/TDD_663_WALL_JUNCTIONS.md` (GAME_SPEC §6 "The wall"; a fix-forward of Stage 591; the inbox on the user's
  behalf, request 106).
  - **A wall's junctions are continuous.** The floor's and the split's conductance was the steady heat over the steady
    means' difference, with a pole where the means meet while heat still runs: a warm tube cooling in ice water had its
    floor go 12.35, 13.22, 11.84, 12.38, 10.61 C from second to second. Now the least-squares conductance of that ratio
    and the glass's own admittance there (`Profile::admittance_w_k`): the ratio where it is the glass's own, the glass's
    own where the means meet, nought where heat and difference disagree.
  - A test holds it: the tube's cells never bend from second to second (past its first 20 s, under 0.05 K; on main 3.46).
    Stage 411's limit as it was (its two labs 1.6e-8 K apart).
  - **Two Simpson parts to a decay length** (Stage 653's, held back for this): the demo's step 6.54 M -> 6.25 M
    instructions (+15.8 % over main before 591).
  - Records: 11 and the demo's session moved readings beyond their resolution, listed for the user (`make approvals`):
    four ice baths melt less (alum's by 0.4 g over its run, 38 of its resolution), magnesium oxide's crucible 0.9 C
    hotter (9), the demo's flask 0.09 g more water (9).
  - Quota's most steps in a sample stay within its pace record, not made again: 200 of 202.4 at 100x, 212 of 213.4.

## 0.685.3 (2026-12-21, Stage 674; the code MIT, the data CC BY 4.0, every source credited)

- `docs/TDD_674_LICENCES.md` (T-LIC-1, R-LIC-1; the user's choice). No number changes and no record moves.
  - **Licences:** `LICENSE` (MIT), `data/LICENSE.md` (CC BY 4.0; `data/smell/` apart), `THIRD_PARTY.md`. Every package carries them,
    and every trust page says them. fdlibm's notice, missing from `math.cpp`, is kept.
  - **Credits:** `data/CREDITS.md`, written from `data/sources.json` (`tools/credits.py`; ctest `credits_drift`).
  - **The 32 entries whose terms were not read are read.** Five sets of values are under terms that forbid passing them on
    (permanganate, iodine and triiodide, C2* against CH*, water's and air's rows): marked, named in the data's licence, and replaced next.

## 0.685.2 (2026-12-21, Stage 681; how the engine is evaluated, and on what)

- `docs/TDD_681_EVALUATION_PROTOCOL.md`, `docs/EVALUATION.md`. Documents only: no behaviour of the lab and no record moves.
- **The engine is to be judged on 60 published, independently repeated experiments it was not fitted to**: 12 for
  development, 24 for validation, 24 for a sealed test set. What qualifies, how they are chosen, what is excluded because
  our data already holds it, and the score with its baseline are fixed before any of them is run.

## 0.685.1 (2026-12-21, Stage 668; the golden records run again when the game's code changes)

- `docs/TDD_668_SCRIPTS_KEYED_BY_THEIR_BINARY.md`. Tooling only: no behaviour of the lab and no record moves.
- **A script entry is keyed by the binaries of the tree it runs, wherever its command names them**
  (`gate_cache.tree_binaries`). Every golden record (`verify_golden.*`), the carry records and the `chem_tool_*`
  checks run `chem_tool` inside `sh -c "..."`, and were keyed by their `reads:` labels alone: a land that changed the
  game's code and no data left their cached passes standing, so the records did not judge it (Stage 597's rule).
  `carry_record` failed on main unseen so (the inbox, 2026-12-21). Now they run whenever `chem_tool` changes, or by
  their reach where the impact map has them.
- **Three CPU floors known to be missed since Stage 591** (`carbonate`, `hydrate`, `solution_heat`: about half their speed;
  Wall owes the fix) are said at the gate's end (`!! pace: ...`) and do not fail it (`check_pace.py`, `CPU_KNOWN`; the
  inbox, request 123). Their steps and digests, and every other floor, fail as before.

## 0.685.0 (2026-12-21, Stage 685; a tutorial followed without seeing its card)

- `docs/TDD_685_TUTORIAL_WORDS.md` (GAME_SPEC §13.18, D28; R-TEACH-5). No behaviour of the lab, no picture and no record moves.
- **The tutorial's words are in the screen's element tree**: the step's title and text (`tutorial:card`), why, what the clock
  does, and each check with whether it is done. A screen reader found only the card's "strict" button there.
- **"Read aloud" says each step once as it comes**, and the whole card again when Tab stops on it.

## 0.667.4 (2026-12-21, Stage 661; a block melts from its faces: it lets go of its glass and floats up whole)

- `docs/TDD_661_BLOCK_LETS_GO.md` (T-LIQ-21's rest; the inbox, questions 104 and 105). GAME_SPEC §11 "A block melts
  from its faces", §18 **H4**.
- **A block is held by its glass only while frozen to it.** Once a film one molecule thick has melted over the glass it
  touches (the step's own extents, summed; the molecule its liquid's), it lets go: one free piece, its share kept, afloat
  where its liquid bears it, rising as one piece. With no liquid left beside it, it is held again.
- The kernel is as it was. Saved: `let_go`, `melted_m3`. T-LIQ-21 and T-LIQ-4 (Stage 264's) marked done.

## 0.667.3 (2026-12-21, Stage 653; a wall's profile for less)

- `docs/TDD_653_WALL_PROFILE_COST.md` (GAME_SPEC §6 "The wall", §18 WP3; the inbox on the user's behalf, requests 83, 106).
  - **WP3's bounds in closed form.** Whether a wall's profile leaves what its glass touches and holds is found from each
    piece's ends and the one height it may turn at, exactly, not from 162 heights read (`Profile::fitted_range`).
  - The demo's step: 6.94 M -> 6.54 M instructions (-5.8 %); main's 5.40 M, so 591's +28.6 % over it is +21.2 %.
  - No reading moved beyond its resolution (emulsion's, extraction's and soap's digests, within 5e-8 of one).
  - **Two Simpson parts to a decay length** (0.29 M more) measured and held back: with them a flicker of 591's,
    a cooling tube's floor jumping step to step where its junction's steady means meet, crossed Stage 411's limit.
    The junction's fix-forward is next, and the two parts after it.

## 0.667.2 (2026-12-21, Stage 655; main's Windows smoke runs again)

- `docs/TDD_655_WINDOWS_UNZIP.md` (dev cycle; no behaviour, no record changes).
  - **Main's Windows smoke runs again.** windows-latest's Git bash lost `unzip`, so `smoke / windows-godot` failed in
    main's verification on 977d2c04d. smoke.yml's and release.yml's Windows steps unpack Godot's zip with Python's
    `zipfile`.
  - **A cold compiler cache is no longer lost.** A Windows build cut at its job's limit never saved its cache, so every
    next run started cold and was cut again (`smoke / windows`, 12-20 and 12-21). Each build step now has a limit of its
    own (100 min, under the job's 150): what compiled is kept for the next run.
  - **The cache holds the objects now.** No ccache was installed on the Windows runners, so every run compiled
    everything; and its key was the commit's, which a second run of a commit cannot save under. It is the run's.
  - **The flame fields are taken from the store,** as on the other runners (Stage 505): the Windows builds solved every
    burner's themselves, past their whole limit, and nothing they had not ended was kept. The Windows package takes
    them too. Both jobs pass (run 50846392660), their builds in 10 and 11 minutes.

## 0.667.1 (2026-12-21, Stage 644; caps and a centrifuge's loading made smooth)

- `docs/TDD_644_CAPS_AND_ROTOR.md` (GAME_SPEC §13 "They unfold and fold away", §12.8 SM1; R-SMOOTH-1). Every digest and
  session as it was: only the screen's drawing moves.
  - **A screw cap is put on and taken off over 0.3 s**, growing from nothing a little over the mouth, where it appeared
    in one frame (soap's "Cap the four tubes", 76.7 on the eye metric).
  - **A tube put into a centrifuge goes over its rotor and down into its bucket**, hidden by the housing's front, and
    comes up out of it the same way to where it is put. It vanished in front of the housing (soap 17.3, emulsion 14.2)
    and appeared at its square (76.7 in both) in one frame.

## 0.667.0 (2026-12-21, Stage 667; a failure shown on main's own tip by a remote run is main's)

- `docs/TDD_667_MAIN_FAILS_SHOWN_REMOTELY.md`. Tooling only: no behaviour of the lab and no record moves.
- **What a remote run on main's own tip fails counts as main's known failure** (`tools/ci.py`'s `remote_known`):
  a `make remote-check` whose commit is main's first-parent commit with `.remote/` alone added. A train that meets
  the entry is let past it as it is past main's verification's failures (Stage 337), with the run as its evidence,
  until a newer such run passes it. The inbox (2026-12-21): `carry_record` failed on main's tip (run 50823635509),
  but main's verification had not run it since Stage 588 (its key misses the game's code: the next stage), so
  Stage 653's train could not land.

## 0.662.0 (2026-12-21, Stage 662; a time limit from what was measured, not from the seed)

- `docs/TDD_662_LIMITS_FROM_MEASURES.md`. Tooling only: no behaviour of the lab and no record moves.
- **Main's two known failures, `lab_tests.footprint.6` and `lab_tests.next_body.7.0`, were limits, not a slowdown.**
  Main's verification (run 50706966471) cut them at 450 and 300 s under the sanitizers; on a runner alone they take
  384 and 568 s (run 50795570808). Their limits were ten times the seed's costs (45 and 12.4 s: this Mac's of 12-12),
  as they had never run there before. The cuts' floors (Stage 385) already give them 4,500 and 3,000 s at the next
  run that picks them.
- **A seed's cost no longer sets a limit** (`gate_cache.plan_costs(known_only)`): it still plans the shards, but an
  entry no run has measured is given the tree's most (900 s, the sanitizers' 7,200) until one does.

## 0.660.2 (2026-12-21, Stage 657; a red walk's SM1 rows attributed to the land that made each)

- `docs/TDD_657_SM1_ROWS_ATTRIBUTED.md` (dev cycle; no behaviour, no record changes; the inbox's q97 (c)).
  - **Each row a red daily walk found new or worse has an owner.** smooth-blame.yml runs after smooth.yml fails. It
    reads the earlier walks back to where the row was not, then bisects each experiment's lands on the runners, judged
    against the failing commit's record. smooth.yml had been red six runs of six since 12-16, with no row owned until a
    session bisected by hand.
  - **The owner is told:** tools/alarms.py puts each stage's rows to the Inbox as an alarm (Stage 628) while main's
    newest walk is red. A train's own commit, or a row no bisect placed, goes to Dev.
  - **Its cost:** runner time only on a red day, 4 jobs at once, measured in the TDD.

## 0.660.1 (2026-12-21, Stage 588; SM1 fixes, part 3)

- `docs/TDD_588_SMOOTH_FIXES_3.md` (R-SMOOTH-1; GAME_SPEC §12.5, §13.1, §18 SM1). The drawing alone changed.
  - **A flame comes and goes over a quarter of a second** of the lab's clock, as it is lit, put out or turned: its level
    and its light. It came and went in one frame. The lab's heat is the lab's at once.
  - **What is clicked stands where it is until the pointer moves it.** A burner clicked to reach its valve, under a
    tripod, put its flame before the gauze at once (`heating_curve`, `mixtures`, `copper_cycle`: "the burner off").
  - `chem_tool smooth --pictures N`: as many of a walk's changes pictured as asked.
  - **The smooth records made again** (`bench/smooth/`, with the user's approval, 2026-12-20 and inbox request 82): the
    rows the stage mends are gone (some 33: the burner on and off, a switch clicked, a supply pressed), and every row of
    main's stands with its owner (TDD §4), among them `charles` 3 and 6 (Stage 646's) and ten rows Stage 647 brought.

## 0.660.0 (2026-12-21, Stage 660; solubility's golden record played in parts)

- `docs/TDD_660_SOLUBILITY_IN_PARTS.md` (the inbox, question 102). Nothing in the game changes: no digest, reading or
  record moves but the new points.
- **`verify_golden.solubility` never varied.** Its three flakes on the train (2026-12-20 02:16 and 20:20, 2026-12-21
  10:32) were each its one entry cut at the 900 s limit beside a shard's others, then passing alone in 612 to 802 s.
- **It is played in 3 parts** (`bench/verify/parts.json`, Stage 299's way, as alum's 4): `verify_golden.solubility.0`
  to `.2` and `.person`, its points (`bench/verify/solubility.points.jsonl`, at the CPU's thirds) and its pace in
  as many parts (`data/pace.json`).

## 0.658.0 (2026-12-21, Stage 658; the review page, every look drawn live by the bands as a shader)

- `docs/TDD_658_SMELL_REVIEW_PAGE.md` (T-SMELL-5c; R-SMELL-9, R-SMELL-6 partly). Research tools only
  (`tools/smell/`, outside every gate): the game is as it was, no digest or record of it moves.
- **The bands are a shader** (`tools/smell/viz/bands.glsl`): the look's formula as one fragment shader, the same
  text drawn offline and in a browser, held to the Python pictures the measures scored (to a byte's rounding on the
  lab's 43 looks, the tint and the face with them). A field of one look, and of two plumes mixed at every point by
  the mixture's rule with the opacity by the strength: the first text of the game's overlay.
- **An edge a pixel wide at any zoom** (the user's choice: "bands growing with the zoom, sharp at every level"),
  and what is too thin to draw left out by its cycles a pixel: a look zoomed far out goes to its mean colour and
  does not shimmer. Drawn so, a sighting is given to its own look 0.88 of the time among the lab's 43 (0.81 with the
  research's soft edge) and 0.65 among the wide table's 562 (0.56), by an encoder that took no part.
- **The review page** (`make smell-review`: `build/smell/review.html`): every look live (its drift, its tint's
  pulse and face): the lab's rows with what their sources say, the wide table's 562 looks, the pairs the eye cannot
  tell apart, mixtures at any share, the lab's rows as if they had none, a look over the game's bench at any zoom,
  two plumes at three standard room smell levels. A verdict and a note a row and **nothing forced**; the answers are
  a file. The page checks itself in a headless browser (`CHECK=1`).
- **Decided by the user** (2026-12-21, through the inbox: "I approved of the smells logics, proceed with
  recommendations"): a compound with no row takes its nearest relative's look altered by 0.3 of the spread, has no
  relative under a likeness of 0.45, and its pleasantness and threshold are five relatives' with no dice
  (`docs/roadmap/SMELL.md` §9, 20).
- **The smell store is bounded**: what it downloads and makes is held to 12 GB after every smell command (what is
  made and can be made again goes, the longest unused first; never a download or a kept table). `make smell-store`.

## 0.656.6 (2026-12-21, Stage 654; the wide table of looks found, and a compound with no row on the rows' own numbers)

- `docs/TDD_654_SMELL_WIDE_TABLE.md` (T-SMELL-5b2; R-SMELL-9, R-SMELL-1 partly). Research tools only
  (`tools/smell/`, outside every gate): the game is as it was, no digest or record of it moves.
- **The user's choice at Stage 639's sign-off: the table of looks found directly ships, no mapping.** And during
  this stage (`docs/roadmap/SMELL.md` §9, 18 and 19): the look is sharp at any zoom, its bands growing with the
  zoom as the bench does ("I like the second option, of bands growing with the zoom, sharp at every level": an
  edge a pixel wide by the field's own slope, no texture); the smell's motion goes by the host's time, "not be
  affected by the speedup or slowdown of the lab".
- **A look is its words'**: the table is kept by words. Of the 824 compounds the sources describe beside the
  lab's 43, 519 distinct words: rows of the same words have one look, to the bit, and a row finds its look by what
  it says.
- **The wide table is found**: 562 looks for 867 compounds, a part of 64 at a time against every row found before
  it (none of them moving; the lab's own 43 first), an hour of the GPU in five holds (`make smell-found WIDE=1`:
  kept after each part, taken up where it stopped).
- **Measured** by an encoder that took no part: a sighting is given to its own look among the 562 at 0.56
  (chance 0.002), a picture says its own words at 0.83; 23 pairs of 157,641 are the same to the eye, alike smells
  whose drafts are worded apart. With no hue the table is crowded (182 pairs, one sighting in five recognised).
- **A compound with no row is given its nearest relative's own look, altered** by dice of its own structure (0.3
  of the spread between relatives' looks: 2.4 just-noticeable differences of colour from its relative's, where a
  stranger's is 7.3), and its five relatives' pleasantness and threshold with no dice (the threshold off by 0.67
  of a decade against 0.89 for the mean of all). Measured on the table's rows, each held out: **the look is a sign
  of its kin, not a forecast of its smell** (relatives' own looks are as far apart as strangers'; the given look
  is nearer its own true look than another's 0.59 of the time, a half being nothing).
- Records: `bench/smell/tell.json` (the run `table:wide`), `bench/smell/relatives_rows.json`.

## 0.656.5 (2026-12-21, Stage 649; the GPU's carry held to the truth under the full ray limits)

- `docs/TDD_649_THE_STRIPE.md` (GAME_SPEC §12.3, §18 O50, O4; R-SMOOTH-1, R-GPU-5). Nothing in the game changes.
  - **The GPU's `close` carry was not lagging.** A ray limit of the game's picture (Stage 465, `LAB_TRACE_TURNS=0`)
    draws a coloured liquid's surface as a 3 to 4 row yellow stripe the truth does not have: a ray turned back under
    the surface is cut where it turns. In a rise of a pixel a frame, the measure read the stripe as the frame before.
  - **`make carry-gpu` runs under the full limits, as `make screenshots`** (the user's choice): the carry is held to
    the truth the CPU's frames are. `carried_gpu` and `carried_over_gpu` made again (`close` 15.98, `pour` 39.39,
    approved by the user).
  - The stripe is its own stage (the user): how a ray cut at its turning-back limit is finished.

## 0.656.4 (2026-12-21, Stage 650; what comes off its floor rises over its rise time)

- `docs/TDD_650_FLOOR_AT_A_RATE.md` (GAME_SPEC §11 What floats, §18 SM1; the inbox's choices on the user's behalf,
  questions 88 and 91).
  - **A heap that comes off its floor is drawn rising** over its physical rise time: its grains' terminal speed
    (Ferguson and Church, at their own size) through its liquid's depth; 0.43 s in the freezing bath. The physics has it
    off its floor at once, as before; no digest moves.
  - **A picture shows no more of a rise than a pixel's move**, SM1's reach over the depth it rises through at the
    bench's fit: the bath's ice over 27 pictures, 0.45 s of the screen at 1x and at 48x alike.
  - **freezing_point's bath at 49 s, freezing_ideal's ideal bath at 68 s**: their ice comes off its floor without a
    jump (both SM1 rows gone). The guide's shorter steps, tried, did not change the picture and were dropped.

## 0.656.3 (2026-12-20, Stage 645; what floats stands over its surface as the heap it was)

- `docs/TDD_645_WHAT_FLOATS_SMOOTHLY.md` (GAME_SPEC §11 What floats, §18 SM1; the inbox's choices on the user's behalf,
  questions 74 and 75).
  - **What floats lies about its waterline** (Archimedes): its solids' mass over the liquid's density times their
    volume is the share of its bulk under the surface, the rest over it. At the depth that first bears it, it lifts off
    its floor where it stood.
  - **It keeps the heap it stood as**: a grain pile's angle of repose does not depend on gravity, so buoyancy gives it no
    slump. Drawn, its flat part and its cone stand over the surface, in the pass and the truth alike.
  - **freezing_ideal's bath at 68 s**: its crushed ice comes to float without a jump (SM1's row gone). Left for their
    own stages: the first hair of ice in a tube drawn opaque (freezing_ideal 9, freezing_point 12), and a panel pour's
    first frame (specific_heat 4).

## 0.656.2 (2026-12-20, Stage 639; smells told apart: the measures, a table of looks found with no mapping, the motion, pleasantness as a slow tint, relatives)

- `docs/TDD_639_SMELL_TOLD_APART.md` (T-SMELL-5b; R-SMELL-9, R-SMELL-4, R-SMELL-3, R-SMELL-1 partly). Research tools
  only (`tools/smell/`, outside every gate): the game is as it was, no digest or record of it moves.
  - **Whether smells are told apart is measured** (`smell/tell.py`, `make smell-tell MODEL=`), on the lab's 43
    described smells: each recognised among the others from a sighting (a moment of its motion, cut, turned, at half
    opacity over the wall or the bench) by an encoder that took no part; no two different smells the same to the eye
    (colour and form, by a stand-in of no learned weights); the same for a red-blind eye, a green-blind eye and no
    hue; looking apart tracking smelling apart; a mixture between its parts with no jump; the user's three groups;
    the pleasantness' tint. Each with a planted test.
  - **A mapping is the limit, whatever it is asked.** With a term that asks looks to lie as far apart as smells do
    (`make smell-learned TELL=`), a lab smell is still recognised half the time (0.47 to 0.53), a fifth with no hue.
  - **A table of looks found with no mapping** (the user's question during the stage; `make smell-found`): each
    row's own fifteen numbers found by gradient through the encoder, all rows together. A smell is recognised 0.77
    to 0.87 of the time (a half with no hue), none the same to the eye, a picture's own words 0.86 against 0.73,
    scored by the encoder that took no part; with the term at 8 looks follow smell distance better than any
    mapping's (0.40) and the user's groups are kept (0.76). The bands' direction is held (the overlay draws one).
    **A compound added later is found against the table as it stands: nothing is trained, no row moves.**
    Recommended; the user's to choose.
  - **The look moves** (`smell/procedural.py`): the bands' two coordinates shifted (where a band starts, and its
    wave's phase).
  - **Pleasantness is a slow tint, a face and a scale** (the user, in place of an icon in the look, a flower or a
    fly, which was built and taken out: it sat on the bands): every 3 s the look pulses for 1 s, lighter and bluer
    where pleasant and darker and more orange where not, by the root of the magnitude (every colour shifted the
    same way, so a look keeps its own contrast: recognised 0.70 at a pulse's top, 0.81 between; mixed toward one
    colour, 0.58); darker against lighter, so which way a pulse goes is read by every eye, one with no hue too (an
    orange and a blue of one lightness: a half of the looks with no hue). A face drawn in the scale's colour (a smile to a
    wavering frown, no font's emoji) flashes over the look at each pulse's top and stands in the cursor's panel;
    the scale with its faces is the overlay's legend. `build/smell/<name>_moving.html`
    plays twelve lab smells.
  - **A compound with no row takes its relatives' smell** (`smell/relatives.py`, `make smell-relatives`), shifted by
    its structure and altered by dice seeded with its own structure (integer arithmetic, pinned): nearer its own
    true smell than another's 0.70 of the time (the trained student: 0.71; a half is nothing), the same every time.
    Under a likeness of 0.45 relatives tell nothing. Under a table the rule must work on the rows' own numbers: the
    stage after.

## 0.656.1 (2026-12-20, Stage 591; a vessel's wall as two cells and a profile)

- `docs/TDD_591_WALL_PROFILES.md` (GAME_SPEC §6 "The wall", §18 WP1, WP2, WP3; the user, 2026-12-19: "we should prefer
  single ring profiles or dual ring gradient").
  - **A vessel's wall is three cells**, not a floor and 4 to 24 rings: the floor, the wet wall up to the level of
    what it holds (its liquid's; a dry bed's bulk top, Stage 589's; a syringe's gas to its plunger) and the dry wall over it. The glass's temperature along the wall is a profile (the fin equation, each
    wall cell's change a uniform source, held to the cell's mean), drawn at 23 heights: a smoother curve on the
    thermal camera and in the glass's colour. The split follows the level, its strip's glass and what lies on it
    moved between the cells along the one edge that may carry glass (`Edge::glass`, the kernel's).
  - **What lies on a wall lies at 32 fixed knots**, each at the profile's temperature there: iodine on the cold
    finger, dew and frost, soot. Drawn a coat a knot; saved (`lying`). **Each knot keeps its inside and its outside
    apart** (`lying_out`, the inbox for the user, question 76): a face takes and gives only its own side's, so a hot
    bath's dew on a syringe's barrel stays outside as its plunger rises past it. Stage 441's guess of a ring's one side
    is retired; the kernel's one wet face a ring stays.
  - **A vessel standing in a bath** takes each outside at its own heights: the bath's water to its level, its gas over
    that, the room over its brim; each by what the profile over its stretch passes. Charles's syringe in ice water
    reaches 1 °C (it had settled at 1.03 °C), and its line meets nothing at −271.98 °C (main −271.94).
  - **Invariants**: WP1 (a wall's profile holds its cells' means, is one at the split, passes nothing at the brim),
    WP2 (a deposit's knots sum to its cell's, none negative, none on the other cell's; each side moved by its own
    faces alone), WP3 (the maximum principle:
    the profile between the lowest and the highest of what its glass touches and holds, at every knot). Without it a
    crucible's rim over a burner read −58 °C, frost on a hot crucible; where the cells' own profile would leave its
    bounds it is clamped and the cells' heat given back where there is room, continuously.
  - **Readings moved** (against main, the same tests): the hot beaker's dew in 2 min 477.9 → 460.0 mg; the cold
    finger's tube 29.68 → 29.63 mg; frost in 5 min 1.49 → 1.12 mg; the 90 s screen run's frost 85.5 → 77.2 mg.
    A lone 1 L ice bath takes a quarter more of the room's heat through its three wall cells than through its fifteen
    rings (30 min in a dry room: 41.9 g of ice melted, main 33.3; in the room's humid air 46.7 g, main 37.1): the ice
    baths' melt is what moves most in the records (ammine's bath 145.8 → 160.7 g of water, alum's ice 40.0 → 29.7 g).
    **A cell holder steps no longer than its loop** (`KindDef::longest`): its cuvette's heat capacity over its heater's
    gain, some 3 s: it holds at 49.80 °C for 50 °C and no longer swings (main swung 0.3 K, the stage's longer steps a kelvin).
    Magnesium burnt under a shut crucible lid leaves 10.9 % (main 9.8 %; its test's 8 % as it was).
    Every digest moves (a bench's cells changed); the records' readings judge them (§10 of the TDD): every
    experiment's report within its resolution; 36 records with readings beyond it, listed for the user (`make approvals`).

## 0.656.0 (2026-12-21, Stage 656; a tooling train keeps its verdict over a game land)

- `docs/TDD_656_TOOLING_VERDICT_HOLDS.md` (dev cycle; no behaviour, no record changes; the inbox's q97).
  - **A tooling train lands over a game train's land** where no entry its change reaches also reaches what main
    changed. Before, it was gated again whenever main moved: in the 24 h to 12-21 09:00 ten tooling trains passed CI
    and were made again (1,133 runner-minutes). Those trains' stages, with the ones stacked on them, waited 41.6 h, a
    third of all delay.
  - **How the entries are told apart**: the tip's ctest listing (configured, nothing built) and the impact map; the
    scripts both changes reach run again here in seconds; a binary entry both reach, a long script, or `Makefile`
    changed by both gates it again. Replayed on the night's eight: six would have landed at once.
  - **The shares measured after a land** go into the game's trains alone.

## 0.651.0 (2026-12-21, Stage 651; the zoom track closed: what is left)

- `docs/TDD_651_ZOOM_TRACK_CLOSED.md` (T-REN-ZOOM-22; R-GPU-5). Findings only: nothing in the game changes.
  - **Track T-REN-ZOOM ends.** Of the plan, everything but ZOOM-6 (colour by a table) and ZOOM-7 (render scale with an
    upscaler) is built, across Stages 465 to 636.
  - **Two views are left over 8.33 ms held at 6x.** The freezing mixture a minute in is about 19.5 ms, about 13 ms of it
    the full pass under its bath's creeping vortex and ice. The mixtures are 19.6 to 20.7 ms, from Stage 538's soot.
  - **What would take them further** is said in the roadmap's T-REN-ZOOM section for whoever takes it up: a record of
    the bodies a beam met, the slurry's physics, ZOOM-6, and ZOOM-7.

## 0.647.8 (2026-12-20, Stage 636; a tube frozen through lays no level)

- `docs/TDD_636_FROZEN_THROUGH.md` (T-REN-ZOOM-21; R-GPU-5; GAME_SPEC §12.3 "A level that moves", §18 O52). The lab is as
  it was; what a ray reads is the same.
  - **A vessel that holds no liquid lays no liquid's level nor vortex.** The freezing mixture's tubes, frozen through a
    minute in, still carried a level their ice and brine moved by a hair at every step, read as a liquid come or gone: each
    tube was drawn anew whole on 75 frames of 96, and every corner and ray through it traced again. Seen close at 6x,
    governed: arriving 17.1 ms a frame from 20.8, settling 19.7 from 21.5, held 19.6 from 20.9.
  - **O52**: every vessel's body that holds no liquid lays its liquid's level and vortex as 0; checked at every close
    frame of the census's plays, its self-test a dry beaker given a level.

## 0.647.7 (2026-12-20, Stage 635; a flame's rungs solved faster, to the same bits)

- `docs/TDD_635_RUNGS_FASTER.md` (T-BURN; GAME_SPEC §12.5; no behaviour, no record changes: every rung the same bits).
  - **Where a rung's time goes, measured**:
    - 94 % of the solver's steps are in steady rungs;
    - the dense cosine transform is a third of a large free rung's time;
    - no blanket cut of a rung's settling or averaging keeps a puffing flame within its own noise.
  - **The solver is faster, bit for bit**:
    - the departure points and the temperatures are worked out once a step;
    - the cosine transform takes two rows and four modes at a time;
    - a rung's rows are split over threads, so a column's free rung, solved before its floors, takes all of a runner's
      cores.
    - On the runners, five heavy columns take 1510 s where they took 2829 s (1.9x), each of 57 rungs the same bytes.
  - **A rung is keyed by the solver's declared revision** (`flame_field::SOLVER_REVISION`), not its source text, so a
    change that keeps every bit solves no rung again. Revision 1 is the old source digest: no rung was solved again.
  - **lab_tests' `flame_revision`**: a sample of every kind of rung (free and floored, steady and puffing, each burner
    and fuel, a side) is solved again to its last bit against the rung the build took, wherever the solver changes. It
    fails where a change moved a rung and its revision did not.

## 0.647.6 (2026-12-20, Stage 612; a vessel taken up, on the GPU: findings only)

- `docs/TDD_612_TAKEN_UP.md` (GAME_SPEC §12.3 "What moves is shown where it is", §18 `O50`; R-SMOOTH-1). Findings only:
  nothing in the game changes, and no record moves.
  - Since Stage 557, a vessel taken up eases nearer. Its picture changes in place at every pixel, so the carry cannot
    take it. Its pixels wait their turns, and its rim, covered a little more each frame, shows the wall while it waits.
    Measured on the CPU: stepping the rim at once holds O50 for the take-up. Letting the waiting pixels take their
    traced neighbours' pictures (Stage 583's fill) cuts the tear further.
  - Main's failing GPU carry record (`close`, seen 2.4 times closer) is not this: its failing frames are the zoomed
    carry's first, lagging on the GPU alone, untouched by every rule tried. Left open with the next step to take; the
    study's code taken out within its time box.

## 0.647.5 (2026-12-20, Stage 634; the freezing mixture measured two ways)

- `docs/TDD_634_FREEZING_MEASURED_TWO_WAYS.md` (T-REN-ZOOM-20; R-GPU-5). Findings only: nothing in the game changes.
  - **The freezing mixture seen close is not slower than at Stage 573.** Its 15.0 ms held at 6x was timed with the
    person playing 20 s before the close views; the census plays 60 s, and its 22 to 24 ms is the bath 40 s further on.
    On main: 15.7 ms the one way, 21.0 the other. Stage 568's own tree gives the census's numbers too (TDD 625 §1).

## 0.647.4 (2026-12-20, Stage 642; main's sanitizers finish at least every four hours)

- `docs/TDD_642_SANITIZERS_DUE.md` (dev cycle; no behaviour, no record changes).
  - **Main's sanitizer run takes as many shards at once as end it within four hours of the last that finished**, three
    at least, by that run's own shard hours; every one where it is late. Beside a train it took three (Stage 391),
    which made a run of ten hour-long shards 4.5 hours, and the run waiting behind it started only then: on 2026-12-20
    none finished for five hours.

## 0.647.3 (2026-12-20, Stage 641; the GPU's queue by expected minutes, a hold past them giving way)

- `docs/TDD_641_GPU_BY_MINUTES.md` (dev cycle; no behaviour, no record changes).
  - **The GPU's waiters rank by their expected minutes, the shortest first**, no longer by a short/long class. A
    3-minute `carry-gpu` was "long" like a 2-hour study and waited behind it (up to 50 minutes today). Each run
    declares its minutes (`--minutes`, `GPU_MINUTES=`), or they are its own past runs' median. One passed over long
    enough still goes first.
  - **A hold past its minutes gives way at its next turn**: a study's next GPU run waits while the GPU goes to whoever
    is waiting, then the study takes it back, its limit moved by the time it was without it.

## 0.647.2 (2026-12-20, Stage 628; what waited too long is put to the Inbox with its owner)

- `docs/TDD_628_ALARMS_WITH_OWNERS.md` (dev cycle; no behaviour, no record changes).
  - **Main's known failures open past 3 h, and branches left out of the queue past 3 h** (`tools/alarms.py`).
    - Each is put to the Inbox once, as a question naming its owner. For a failure, the owner is the stage landed
      between its last pass and its first failure: one of several, to bisect, or Dev. For a branch, it is that
      branch's session.
    - Every make in the owner's worktree says it (`!! alarm`) while it holds.
    - It is put again after 12 h if the Inbox answered it and it still holds.
  - The check runs at every make, once in 10 minutes on the machine, and reads what the conductor already read of
    GitHub. `make alarms` lists what holds.
  - The baseline it is measured against: the KPI over the 24 h to 11:52 read 36.2 h left out after failed trains, and
    0.35 h of main red per landed stage.

## 0.647.1 (2026-12-20, Stage 632; a train with no verdict from CI is queued again, not failed)

- `docs/TDD_632_NO_VERDICT_IS_NO_FAILURE.md` (dev cycle, a fix forward; no behaviour, no record changes).
  - **A train's run still going at the wait's end is waited for** while its jobs keep finishing (one in the last
    30 minutes), up to 4 hours from its push. Stage 626's train was failed at 90 minutes on 2026-12-20 with its last
    shards still running for runners, its one failure main's known `lab_tests.rest.8`; 626 was put out of the queue.
  - **Past those, its branches are queued again as they were**, never failed: its run cancelled, the next train gated
    afresh. A second such train within a day asks the inbox (the runners or the limits).
  - A failed run whose failures GitHub did not give at the first read is read again before the train is failed: a
    run that failed only on main's known failures is the train's pass.

## 0.647.0 (2026-12-20, Stage 647; a flask stood in a bath is held over it while the panel asks, and goes down into it)

- `docs/TDD_647_INTO_THE_BATH.md` (GAME_SPEC §13.3; dumas's SM1 step 7, the inbox's order with Stage 646's sign-off).
  - **What is let go over another vessel stays where the hand let it go while the panel asks**, rising until its foot
    is over the other's mouth. In a view seen closer it was drawn far off, at a corner of the screen, for as long as the
    panel asked: the pointer is then the panel's, in the screen's pixels, and was laid out as if it were the room's.
    It then followed the pointer to the panel's button, and glided back from there.
  - **Stood in the other, it goes down into it from over its mouth, and the liquid rises as it goes in**, where the
    level rose by 4.5 cm in one frame (dumas's bath).
  - **What is in hand is at the pointer in the room's frame wherever the view is**, also over the view's buttons, a
    panel or the notebook: a vessel, a part, a probe's tip, a camera's frame, a wire or a lead in hand. Carried over the
    view's buttons in a view seen closer, dumas's flask jumped 690 px in a frame.

## 0.646.1 (2026-12-20, Stage 623; iodine and iodide)

- `docs/TDD_623_TRIIODIDE.md` (GAME_SPEC §6 Across a boundary; T-SEP-13 part 6, R-SEP-3, R-SEP-6).
  - **Iodide water passes iodine across a still boundary as it should.** The water's triiodide, which gives up its iodine as
    the free iodine goes, now counts as what the water holds: an oil over iodide water takes its iodine in hours, as a shake
    gives it at once, where before it stood nearly still. A general rule: any form a fast equilibrium makes one to one of what
    crosses (starch's iodine too).
  - **A new experiment, `triiodide`:** iodine in an oil shaken with water and with potassium iodide water, each water
    titrated: the share, and triiodide's constant, by the distribution method.

## 0.646.0 (2026-12-20, Stage 646; a flask lifted out of a bath rises out of it, the bath's level falling)

- `docs/TDD_646_OUT_OF_THE_BATH.md` (GAME_SPEC §13.3; dumas's SM1 row 12, the inbox's order, user-approved).
  - **What is lifted out of a vessel and let go goes on from where it is seen.** dumas's flask, lifted out of the water
    bath and put down on the bench, was back in the bath for one frame (165 px down, its stopper with it): the click
    that put it down set its rise back, and one still "in" the bath on that frame was drawn where it stood. It now
    rises no lower than it has risen, and goes to its place from there.
  - **The bath's level falls as the flask rises out of it**, by what of the flask's outside is no longer under the
    surface (in hand, all of it), where it fell by 4.5 cm in one frame at the drop. The lab is as it was: what stands in
    a vessel displaces its liquid until it is set down elsewhere; the screen draws the level as it is seen.

## 0.643.3 (2026-12-20, Stage 637; the lab's smell rows, and the one procedure that adds a compound's)

- `docs/TDD_637_SMELL_ROWS.md` (T-SMELL-5, its first part; R-SMELL-1 partly). Research tools only (`tools/smell/`,
  outside every gate): the game is as it was.
  - **The game will ship a table of smells, not a model** (the user's second plan for the track, 2026-12-20: cheap
    on a consumer computer and the web build; telling smells apart first; mixtures as one blended look; the bands
    the look). `docs/roadmap/SMELL.md` §8, §9 and §11, the roadmap's T-SMELL rows and the R-SMELL requirements are
    rewritten to it.
  - **The lab's smell rows** (`tools/smell/lab_smells.json`): 53 compounds settled by hand from their sources, each
    statement with its reference: the user's list (hydrogen sulfide, the thiols, the amines, butyric acid, ammonia;
    acetic acid, chlorine, bromine, acetone, ether, formaldehyde; the esters, benzaldehyde, hydrogen cyanide, and
    **both mirror images of carvone and of limonene as rows of their own**), every species of the game that can be
    in the air, a lab's classics. 43 described (words, an odour threshold in air, pleasantness, whether it
    irritates), 9 odourless (**the room's own air among them, by decision: a room with nothing in it has no
    smell**), 1 by its relatives.
  - **One procedure adds a compound's smell** (the user: "the process of adding it should be streamlined to be very
    obvious"; `tools/smell/README.md`, "A compound's smell"): `make smell-check` names every gas or vapour of the
    game without a settled row and the command to run; `make smell-row ID=` prints what every source in the cache
    says of it, each statement with its reference, where else to look when they are silent, and drafts its row; the
    author settles it as described, odourless or by its relatives; `make smell-table` refuses, every reason said,
    while a row is not settled.
  - Found: Keller's measured pleasantness is of the smell only where the raters plainly smelled it (taken from 40
    of 100; before, a faint limonene read as unpleasant), and of one mirror image (its carvone is the spearmint
    one); a threshold calibrated from PubChem's old statements onto Abraham's scale agrees with Nagata 2003 within a
    factor of 1.7 on five compounds neither fit saw, and is three orders off on a sixth (butane), which a person
    caught; the threshold parser read "2,500" as 2.5 and the concentration that irritates as an odour threshold
    (55 compounds move; the kept reading of earlier stages stays, the rows use the corrected one).
  - Beside the 53, by the procedure alone, of the other 2,184 compounds PubChem describes: 677 odourless, 824
    described, 618 with no word of experience (`bench/smell/rows.json`).

## 0.643.2 (2026-12-20, Stage 633; a spill told once, and dumas's bath under its brim)

- `docs/TDD_633_ONE_SPILL.md` (GAME_SPEC §13.4, §11 "Over the brim"). The inbox's, on the user's behalf.
  - **A vessel running over its brim is one spill while what comes over follows what was on its wall within a minute**,
    told once, and the tray says nothing while it goes on. dumas's bath, warmed to its brim, came over a drop at a time,
    each bead off its wall before the next: it said so 482 times and the floor 427.
  - **dumas's bath 750 mL** (800 mL with the flask in it stood 1.5 mm under its brim, and ran over as it warmed from
    60 °C): under its brim at a boil. The unknown's molar mass as it was (45.5420 g/mol); dumas 3982 steps where 4225.
  - The save's `wet_last` (a vessel's clock as something was last on its wall; not digested).

## 0.643.1 (2026-12-20, Stage 621; a view in motion shows the room at the view now)

- `docs/TDD_621_A_VIEW_IN_MOTION.md` (GAME_SPEC §12.3 "A view's change resamples the settled pixels", §18 `O50`;
  R-SMOOTH-1, R-GPU-5). Every digest and session as it was: the scene at rest is unchanged.
  - **Panning and zooming out no longer show strips at the edge.** While the view moves, what the last settled picture
    never held is now the room drawn at the view now: the wall, its ruling and the bench's plate, at the radiance the
    pass shows the plate. Where a body was seen there, its picture at 1x is still shown. It was a flat patch, and the
    plate's place a strip until the view rested. On the GPU, of what a move changed, at the worst frame: panning back
    9.6 % shown torn to 0.3 %, zooming out 11.9 % to 1.3 %; O50 held on every frame of a view's move.
  - The tear measure judges a view's moving frames against the truth at the view now (`Ui::optics_now`), the whole
    room held as moved for 40 frames; `data/plays/view_moves.json`, its record `bench/carry/view_moves_gpu.json`.

## 0.643.0 (2026-12-20, Stage 643; a CI job's partial checkout holds what its scripts import)

- `docs/TDD_643_CHECKOUT_HOLDS_IMPORTS.md` (dev cycle; no behaviour, no record changes).
  - **Every branch's commit gate on CI runs again**: since Stage 626, stage.yml's `decide` job checked out
    `tools/commit_gate.py` alone, which now imports `tools/ci.py`, and failed. It checks out `tools`.
  - **A new gate entry, `workflow_imports`**, fails when a job's partial checkout lacks a script it runs or a module of
    tools/ that script imports.

## 0.640.2 (2026-12-20, Stage 605; soap)

- `docs/TDD_605_SOAP.md` (GAME_SPEC §6 Drops, Soap; T-SEP-13 part 5, R-SEP-3, R-SEP-6).
  - **A soap: sodium dodecyl sulfate**, its ion and its salt, from measured data (its solubility, its critical micelle
    concentration with salt and with temperature, its surface excess) and two calibrated values (its adsorption, the share of
    its charge kept), each held to its source.
  - **A soap keeps an emulsion.** In the water under an oil it lowers the tension between them (Szyszkowski), so a shake
    makes finer drops, and it charges their surfaces, so the water between two drops holds them apart (DLVO, the charge held
    fixed). A tube's cream then stands at the bench and never clears. Salt screens the charge and the drops merge as if
    there were no soap; a centrifuge presses them past what their films stand. One law decides both.
  - **A new experiment, `soap`:** four capped tubes of water and cyclohexane, three of them soapy, shaken alike. One soapy
    tube salted, one spun, one left standing, and a tube with no soap beside them; the report reads their boundaries.
  - **Knob M11, `mixing.soap`** (in the textbook preset): off, a soap lowers no tension and holds no drops apart.
  - **Fixed: a tube carried by hand into a centrifuge** kept being shaken in its bucket, unseen while it spun; as the rotor
    stopped it clouded over again. A shake now ends where its vessel leaves the bench.

## 0.640.1 (2026-12-20, Stage 619; what an encoder draws for a smell, and the bands: a look of nine knobs)

- `docs/TDD_619_SMELL_DRAWN_BY_GRADIENT.md` (T-SMELL-3 again; R-SMELL-3: the look chosen). Research tools only
  (`tools/smell/`, outside every gate): the game is as it was.
  - **Pictures drawn by gradient** (the user, 2026-12-20: "What happens if we optimize the gradient of an image for
    the prompt? ... What are their common attributes?"; `make smell-dream`, `bench/smell/dream.json`): a picture,
    free or a mask between two colours, optimised for a smell's words by two encoders and scored by a third. Asked
    for one word they drew the thing and its name in letters; so every view is mirrored half the time, and **a
    smell is asked for by its words of experience alone** (the user: "Using smell descriptors detaches the source
    from it's smelled experience, and that should be the core of our efforts"; `tools/smell/experience.json`,
    `Space.asked`: across the pipeline).
  - **A budget on detail that gives no form**: a price on a mask's boundary length (`EDGE=`; the user's choice over
    a low-rank or folded form). A free mask at a price of 0.01 says its smell's words at 0.995, by its shape alone
    0.976 (Stage 607's best look 0.79), with a boundary of 32 picture widths in place of 82.
  - **The bands** (`smell/procedural.py`, `make smell-procedural`, `smell-speak`; `bench/smell/procedural.json`):
    the elements the user saw in the masks (swirls, grain, spikes and fuzz, zigzag, plumes and waves, dots and
    drops, stains, straight edges) as one set of parallel bands bent by nine knobs (scale, teeth, direction, curl,
    wiggle, point, breakup, rough, cover) between two colours, of nothing a fragment shader has not. Its knobs and
    colours found for 28 smells' words: 0.907, by the shape alone 0.697 (Stage 607's looks 0.60 to 0.62). **The
    user chose it.**
  - **Over a whole screen** (`procedural.bands_field`): scale and teeth mixed between their doublings, one
    direction, a swirl a cell, so a knob that changes across the screen moves no band elsewhere; the layer's
    opacity from nothing to a half by the smell's strength (the user's).
  - **The mapping to the bands, trained end to end through the look's own pictures** (`smell/learned.py`, `make
    smell-learned`; `bench/smell/learned.json`), held-out smells by SigLIP 2: from the description's vector a
    picture says its own words at 0.78 (0.64 from the structure alone); from OpenPOM's embedding 0.69 (0.67); with
    no hidden layer 0.66; a warm start (parameters found smell by smell, taught first) does not help (0.64).
    **Nearly all of it is the colours'** (shape alone 0.51 to 0.54): the knobs hardly move between smells.
  - **What a smell's point tells of parameters found smell by smell** (`make smell-told`): under a ceiling of 0.61
    (colours) and 0.30 (knobs) between two findings, the description's vector tells 0.19 and 0.08, OpenPOM's
    embedding 0.06 and 0.02, as any reading of the structure does. Two knobs (direction, cover) a smell does not
    decide at all.
  - A training takes a time (`SPEND=`, `MOST=`): it stops there with what it has and the same command goes on, so
    a hold of the GPU is short while another session waits; a procedure's pictures are drawn where the encoder
    lives (a step 0.73 s to 0.52 s).
  - What follows is the track's second plan (the user, 2026-12-20): no gallery (Stage 611 dropped); a table of
    smell rows made at build time, the lab's compounds first, mixed into one look at run time; telling smells
    apart first.

## 0.640.0 (2026-12-20, Stage 640; the flame worker's frames off the stack)

- `docs/TDD_640_FLAME_FRAMES.md` (dev cycle; no behaviour, no record changes).
  - **The flame field's large locals left the stack.** A flame's field is 86 KB, and under ASan each one a function
    held kept its own slot: `flame_field::at` 259 KB, `table()`'s lambda 173 KB, `at_point` 172 KB, `look`'s lambda and
    `soot_under` 87 KB, of a macOS worker thread's 512 KB. Each is now written into its caller's field or a thread's
    scratch, and none of these functions passes 3 KB. The arithmetic is the same, in the same order: every value to the
    bit.
  - **`asan_frames`' cap for a hand-written function in those units is 64 KB** (it was 384 KB).

## 0.638.0 (2026-12-20, Stage 638; every generated function's frame held under ASan, before a land)

- `docs/TDD_638_ASAN_FRAMES.md` (dev cycle; no behaviour, no record changes).
  - **A new gate entry, `asan_frames`**, compiles the units that hold generated functions as the asan tree does, and
    holds each generated function's frame to 32 KB, every other function there to 384 KB. It runs in the train's gate
    when the generators, their data or those units change, about 19 s. It catches Stage 606's class (a generated
    table's frame growing with the table until main's sanitizer run overflowed a stack) before a land, not after.
    Each run proves itself on a planted function too big.
  - **Glassware's generated table writes each shape as a function of its own:** `built_shapes` was 161 KB under ASan
    with 31 shapes, and each shape's function is now under 200 bytes. Its values and order are as before.

## 0.631.3 (2026-12-20, Stage 615; a reaction far from its balance is a source the heat solve sees)

- `docs/TDD_615_A_SOURCE_IN_THE_SOLVE.md` (R-CORE-1; GAME_SPEC §5 "Conduction", §3). The user's choice through the
  inbox (question 22).
  - **The heat of a rated reaction far from its balance goes into the heat solve as a source over the step**, in any
    cell (Stage 483 did it for a flame's zone alone). The guide no longer counts it as heat hidden from the solve.
    magnesium_oxide takes 6421 steps where it took 9196 (its slowest minute 532 where 2400: the crucible's burning
    magnesium, its contents within kelvins of its walls since Stage 589, was held to 1/240 s by it), activity_series 801
    where 1521; the crucible's converge reads 0.55 resolutions from short steps where it read 1.0.
  - T1 takes a sourced cell's temperature without its source among its network's extremes, as the solve's bound does
    (the step's trace carries the sources).
  - demo's flask reads 0.11 K warmer from step 17 (1.13 of its resolution) and magnesium_oxide's flare 3.5 K hotter
    (1217.2 °C); 30 experiments' readings move within their resolution.

## 0.631.2 (2026-12-20, Stage 620; a spirit burner burns steadily)

- `docs/TDD_620_SPIRIT_BURNS_STEADY.md` (fix forward of Stage 587, T-BURN; R-SMOOTH-1; GAME_SPEC §3, the step guide).
  Records with a lit spirit burner move (listed in the TDD; they land first, approved after).
  - **Fixed: methanol's and propan-2-ol's flames jumped frame to frame.** A spirit lamp's zone burns all but e^-9 of
    the vapour it holds as a frame's step begins, so what it holds as the step ends is what that step's wick brought,
    whose amount is the step's length. The step guide followed it, and the steps cycled between 1/240 s and 1/60 s,
    each lamp's flame between 0.6 and 2.9 of what it burnt. The guide no longer reads a rate that spent its own species
    in its step (1 - e^-2 of it or more); what brings that species is still measured. Each fuel's lamp, alone and
    under a flask, burns within a few millionths of itself frame to frame after a wait.

## 0.631.1 (2026-12-20, Stage 625; what a soot film costs a frame, findings)

- `docs/TDD_625_SOOT_FRAME_COST.md` (R-GPU-5). Findings only: nothing in the game changes, to the bit.
  - **Mixtures seen close slowed with Stage 538's soot.** Its bath's beaker stands over a yellow flame, and the soot on
    it darkens all through the boil at the tutorial's 10x clock. Each commit's tree timed by its own close census: 6x
    12.5 ms on Stage 568's, 19.6 on 538's, 18 to 23 since. With the `burner.soot` knob off, same build: the fit 2.6 ms
    against 6, 6x 12 against 19.
  - **Why**: a film is drawn anew as a ring's lightness moves by 1/200, some ten times a second there, and every kept beam
    through its rows is traced again, though a film turns no ray.
  - **Tried and dropped**: its darkness left out of what traces a ray again (traced pixels then keep the old soot, one or
    two visibly); a film held to 1/100 (half the gain, pixels past 1 on the eye metric). Open: a beam that records the
    films it crossed and is re-coloured as they darken.

## 0.631.0 (2026-12-20, Stage 631; the approvals say who moved each record, and what moved first)

- `docs/TDD_631_APPROVALS_RANKED.md` (dev cycle; no behaviour, no record changes).
  - **Each list names the stage that moved its record.** For a landed record, it is the merge on main's first-parent
    line that changed it. For a record not landed, it is the branch's own build. When a train's records came after
    several merges, `make approvals BISECT=n` finds the merge on GitHub's runners by a binary search, one run a step.
    The 32 lists of stage-589's merged build are Stage 589's.
  - **What moved is ranked.** Each reading's moves over the steps are one line. The experiment's answer comes first
    (its report's answers, its results' quantities), then a warning newly fired, then a move past ten of its
    resolutions; the rest are counted. The lists are ordered the same way: freezing_point's water 4.2 °C colder
    (41.6 of its resolution) is now first.
  - The inbox's sign-off evidence holds each list's mover and ranked lines.

## 0.630.1 (2026-12-20, Stage 626; one reader asks GitHub for every session)

- `docs/TDD_626_ONE_CI_READER.md` (dev cycle; no behaviour, no record changes).
  - **Every question to GitHub from this machine goes through one reader** (`tools/ci.py` `gh()`). On 2026-12-20
    GitHub's secondary rate limit refused this account for minutes, and the conductor with it. `remote.py wait`
    asked three questions every 15 s, and `ci.repo()` asked one more on every read.
    - A read's answer is shared by every session for 20 s (`CI_READS_TTL_S`).
    - A rate-limit refusal starts a backoff that every session keeps (60 s, doubled up to 15 minutes).
    - Near the limit (`CI_READS_SOFT`, 30 a minute) and during a backoff, everyone but the conductor is answered
      from the cache or waits.
    - `make ci-reads` shows who asked how much. `ci.py gh ARGS` runs a session's own reads through the reader.
  - `remote.py wait` asks once a minute, with one jobs list, and asks again later, not sooner, when GitHub does not
    answer.
  - `repo()` reads origin's address. Self-tests ask GitHub nothing: `train.py`'s asked for run 5 on every run.

## 0.630.0 (2026-12-20, Stage 630; a train's records no longer hold the train)

- `docs/TDD_630_RECORDS_BESIDE_THE_LANE.md` (dev cycle; no behaviour, no record changes).
  - **A tip moved by its records alone keeps its early CI run to its end.** CI's gate on the new tip starts from
    that run's passes (`ci.py train-states` takes its own ref's run before), and runs again only what the result
    cache's keys say read the records; an entry of unknown reads always runs. In the last day, 11 early runs were
    cancelled and a second full gate ran after each re-make: 605's ran 3,239 entries and kept 25.
  - **A train stacked on another is made on a thread of its own.** The train below lands when its gates end, not
    when the stacked train's records are made: 586's train passed CI at 10:08 and landed at 11:25, behind 589's
    re-make.
  - One train settles at a time, the stacked one after the train below, and none before its records are made.

## 0.629.0 (2026-12-20, Stage 629; each session's status in one line, all of them in one table)

- `docs/TDD_629_SESSION_STATUS.md` (dev cycle; no behaviour, no record changes).
  - **`make status DOING='...' WAITING='...' WHO=<name>`**: a session's one line, its worktree's, with the time.
  - **`make sessions-status`**: every session's line of the last day, each with its branch's train state and its open
    inbox requests, marked STALE past 2 h. The Inbox sees what every session does and waits on without asking any of
    them.
  - A CLAUDE.md rule beside Stage 617's: keep your status line whenever what you do or wait on changes.

## 0.627.0 (2026-12-20, Stage 627; a GPU run refuses an extension older than its tree)

- `docs/TDD_627_STALE_EXTENSION_REFUSED.md` (dev cycle; no behaviour, no record changes).
  - **A GPU run on a tree's own project refuses an extension older than what it is built from** (`native/`'s
    sources, `data/`), and says `make native`. After `make land` fast-forwarded FPS's branch, a census played today's
    tools on yesterday's extension and hung the GPU ("timeout waiting for fence" every frame).
  - It is checked in `tools/gpu_snapshot.py`'s `snapshot`, so it covers pass_times, census, compile_cost and every
    `gpu_snapshot.py run`. `GPU_STALE_OK=1` plays it anyway.
  - The make targets already built first, and `make run` and `make play-ready` fingerprint their inputs.

## 0.624.1 (2026-12-20, Stage 622; the second colour by ratio)

- `docs/TDD_622_SECOND_COLOUR_BY_RATIO.md` (T-REN-ZOOM-19; R-GPU-5; GAME_SPEC §12.2, §18 O51). The lab is as it was:
  only the picture of bubbles in a liquid whose colour changes moves, within an eighth of what is visible.
  - **A changed pixel's second colour (its bubbles left out) is taken from its first's change** where its colour alone
    changed: the last second colour times the first's new over old, in each colour. It is read exactly again once its
    changes count 16, each counting one more for each hundredth its colour moved by. Fizz seen close, governed: held at
    6x 7.8 ms a frame from 8.9, settling there 8.5 from 9.8, at 2.4x 5.4 to 5.7 from 6.3.
  - **O51**: each second colour by ratio within 1 on the eye metric of the exact one (fizz's worst 0.43, a deepening
    blue's 0.16); its self-test a ratio a quarter too bright. `chem_tool study pass --limits` with `LAB_RATIO_STUDY`
    holds a play to it; `LAB_SECOND_RATIO=1` reads every one, as before.

## 0.624.0 (2026-12-20, Stage 624; a flame's plume under a vessel ends at its top)

- `docs/TDD_624_PLUME_TO_THE_TOP.md` (fix forward of Stage 616: main's lab_tests.rest.8, "the air bends no line of sight
  by the most it may (Stage 550)", on Linux and on the Mac alike). The lab is as it was; only the shimmer under a
  warm vessel over a flame changes.
  - **Fixed: the air bent sight by the most the pass allows at a heated vessel's floor.** Stage 616 merged a flame's
    plume into its vessel's and left the flame's source with none, so its hot gas ended within a pixel at the vessel's
    floor. The flame's plume now rises to the vessel's top, where their merged plume begins, and eases out over its
    last fifth. The most a line of sight bends there is 0.61 px at 4x (of 3.53 allowed) and 1.33 px at 8x (of 7.05).

## 0.618.8 (2026-12-20, Stage 610; a player's frames after a step, findings)

- `docs/TDD_610_COLOURING_AFTER_A_STEP.md` (T-REN-ZOOM-18; R-GPU-5). Findings only: nothing in the game changes, to the
  bit; a study's knob for timing alone.
  - **What fizz's lean pass spends after a step, seen close**: 45,000 to 51,000 pixels coloured again a frame for eight
    frames, 170 ns each. Listing the changed pixels again at every frame of the turns costs a millisecond at most: not
    the cost. Nor are the bubbles shown again as their phase moves.
  - **A changed pixel's second colour is a fifth of the frame** (the colour with its bubbly body left out, Stage 233):
    governed, held at 6x 9.5 ms with it, 7.6 without. Its cost is its bands' light, not its walk of the kept beams
    (0.15 ms of the 2): one walk for both colours cannot bring fizz under 8.33 ms, and is not built.
  - `LAB_SECOND_COLOUR=0` (no second colour) and `=2` (its walk without its light), for timing alone.

## 0.618.7 (2026-12-19, Stage 589; what lies in a vessel takes its walls' heat)

- `docs/TDD_589_WHAT_LIES_IN_A_VESSEL.md` (T-GEN-2 part 2's Open, R-GEN-1; GAME_SPEC §6 "What lies in a vessel").
  - **Aluminium shot melts over a Bunsen burner.** What lies in a vessel took its heat from the floor alone and through
    its gas: a bed of shot on a red-hot floor stood near 470 °C. Now:
    - a metal's grains conduct as the metal does (Lienhard's Tables A.1 and A.2: aluminium 237 W/m K, copper 398, iron
      80, lead 35, magnesium 156, silver 427, zinc 121; magnesium oxide 48, graphite 165), and a solid with none
      measured as the middle of its class (metals 156, the rest 2.9; held out, each typically off by 2.5 and 2.7 times);
    - a bed against a vessel's side takes its heat as on its floor;
    - the walls over what lies in a vessel radiate to its top, and the top radiates out of the mouth to the room (a
      lid keeps that in: a bed of magnesium oxide over a burner comes 48 °C hotter with the lid on), each by its
      emittance: the thermal camera's where tabled, else its long-wave index's over the band (water 0.94), else a
      metal's 0.03 and anything else's 0.9.
  - Each species is a metal or not as its optics say (a reflector by n + ik, a liquid with an extinction index, a
    molten metal and its solid).

## 0.618.6 (2026-12-20, Stage 607; a smell's mapping trained on the whole still picture, by a larger encoder)

- `docs/TDD_607_SMELL_STILL_PICTURES.md` (T-SMELL-3 again; R-SMELL-3 partly). Research tools only (`tools/smell/`,
  outside every gate): the game is as it was.
  - **One still picture, its shape with its colour** (the user, 2026-12-20: "a simple visual word embedder which
    does not take animation into account"; "the training to follow the full rendered image with the shape, not just
    the colors"). A render table's row is one frame; the mappings are trained against LAION's CLIP ViT-H/14 and
    scored by SigLIP 2 (`make smell-rank ON= BY=`); three more encoders pinned and asked (`bench/smell/e0.json`:
    every one passes on colour, none agrees with the published pairs of a word and a shape on more than one look).
  - **The shape asked alone.** Each "do its pictures say its words" measure also with every picture one plain
    colour, and with the shape held still. From the structure alone, held out: V4 motes 0.62, V7 ripples 0.61, V6
    strokes 0.60 by the shape alone (the zeros 0.49 to 0.55); the blob, the lines, the flow and the wisps hardly
    above the zeros. The literature's shape is below chance on V4 and V6 (0.44).
  - **The look is a black box to every trained mapping** (the user: "parameters come in, an image comes out"): one
    network, one loss, every parameter. A term for the shape alone (M6) was tried, did no better than M4 on a
    planted encoder, and is removed. M3n: the user's two steps with the second step a network; it ranks below the
    table of nearest pictures it replaces.
  - **The ranking moved** (`bench/smell/leaderboard.json`, 64 candidates, nine measures): V7 ripples by M4 leads
    (11.6), then V7 M5 and V4 motes M4; Stage 602's leader, V3 blob M4, is sixth. Spearman 0.91 between the two
    rankings. On frames truly rendered the order holds (`bench/smell/rendered.json`).
  - `make smell-agree A= B=`: the same mapping trained against two encoders, how alike its parameters are, the
    colour's and the shape's apart (`bench/smell/agreement.json`).

## 0.618.5 (2026-12-20, Stage 616; a flame against what it meets, without the solver's change)

- `docs/TDD_616_FLAME_MEETS.md` (T-BURN-11, R-BURN-1, R-LIQ-12; GAME_SPEC §12.5). The bench's lab is as it was: only
  the picture changes.
  - **A spirit burner's flame under what stands over it**: with its wick up, its flame meets a flask over it and
    spreads along its bottom, as a Bunsen's does under a gauze (its three fuels' ladders solved again under a floor).
  - **One plume over a heated vessel**: a flame's hot gas and the warm air off the vessel it heats rise from the
    vessel's top as one shimmering plume of their summed heat, not two laid over each other.
  - The narrow floor (a crucible's), the warm floor and the gauze's mesh are a later stage (616b): they change the
    flame's solver, so every flame is solved again.

## 0.618.4 (2026-12-19, Stage 583; a vessel moved in front of another)

- `docs/TDD_583_IN_FRONT_OF_ANOTHER.md` (GAME_SPEC §12.3 "What moves is shown where it is": over another, §18 `O42`,
  `O50`; R-SMOOTH-1). The lab is as it was: every digest, record and session.
  - **A vessel carried in front of another tears less where they overlap.** Stage 578's carry takes a moving vessel's
    picture with it, and over another vessel that picture holds the other one too, which was dragged along in strips
    until each strip's turn. A carried pixel whose picture is visibly not the one its place showed, and that looks
    through the carried vessel and one that stood, is now traced again in turns of its own, pixel by pixel on an even
    lattice rather than by tiles, and until its turn shows its nearest neighbour traced that frame: pixelated rather than
    in strips (the user's choice at the look). On the GPU, of what a move changed over another body: 7.9 % shown torn to
    5.5 %; 6.7 % jumping in a frame by visibly more than the truth did to 2.7 %.
  - Measured and not built: a picture composed over what stands behind (worse on both hosts: a vessel seen through
    another is not the vessel seen directly), and what more retraces a frame would buy (32,768 a frame: 5.0 %, some
    2 ms a frame).
  - The tear measure counts what a move changes over another body apart, the frames after a move as the pass at rest,
    and what jumps (the count of what is torn in a frame alone did not see what the look saw);
    `data/plays/carried_over.json`, its records in `bench/carry/`.

## 0.618.3 (2026-12-20, Stage 613; the safety burner's button from the keyboard)

- `docs/TDD_613_SAFETY_BUTTON_KEYS.md` (T-BURN-10b, R-BURN-4; GAME_SPEC §13). Every bench that was burns as it did.
  - **The safety burner's button from the keyboard**: Enter or a space on it holds it until it is pressed again (a
    key's press lets go at once, so the button could not be held from the keyboard). The pointer holds it while it
    is down, as before.
  - **The screen reader says what holds its valve**, and warns while it is held with no flame: its gas goes unburnt
    into the room. The readout shows the same warning.

## 0.618.2 (2026-12-20, Stage 608; a safety burner)

- `docs/TDD_608_SAFETY_BURNER.md` (T-BURN-10, R-BURN-4; GAME_SPEC §7, §13). Every bench that was burns as it did.
  - **A safety burner** (`safety` true on any gas burner; in the cabinet's supplies a Bunsen with one): its gas
    passes a valve that only its button, or a hot thermocouple in its flame, holds open. Hold its button, light it,
    hold on some seconds until its thermocouple holds the valve, then let go. If its flame goes out, its gas is shut
    some half a minute to a minute later, so no more of it goes unburnt into the room.
  - Its thermocouple's tip is heated and cooled as a small body of metal is: its times to hold and to let go follow
    from its size and the flame it stands in, held to the gas code's 90 s.

## 0.618.1 (2026-12-19, Stage 595; a Meker burner)

- `docs/TDD_595_MEKER.md` (T-BURN-9, R-BURN-4; GAME_SPEC §12.5, §13). Every bench that was burns as it did.
  - **A Meker burner** (`make` `meker`, in the cabinet's supplies): a Bunsen's valve and collar on the gas main, its
    wide head a grid of 97 small square holes. Its flame is many small blue cones side by side, one over each hole: short,
    as wide as its head and even across it, for heating a crucible held some 10 mm over its grid. It never strikes back:
    its holes are too narrow for a flame to pass down them.
  - Its flame is one hole's flame, solved at build, repeated over every hole of its head as it loads; where the small
    flames' hot gas merges, it is one gas over the whole head, not their sum.

## 0.618.0 (2026-12-20, Stage 618; what moved on the merged build alone is recorded)

- `docs/TDD_618_MOVED_ON_THE_MERGED_BUILD.md` (dev cycle; no behaviour, no record changes).
  - **A train whose CI fails only on golden records no merge marked is made again with them re-made on its tip**,
    a reading beyond its resolution recorded and listed for the user (Stage 597). Before, its branch went out after
    its ride (stage-589, extraction, 2026-12-20). Once per train; `LAND_MOVED_RECORDS=0` turns it off.
  - `train_shape`'s failure line names the branch's build and files, not main's gate.

## 0.617.1 (2026-12-20, Stage 606; the flame table off the stack)

- `docs/TDD_606_FLAME_TABLE_OFF_THE_STACK.md` (fix forward of main's sanitizers at bb8bc1baa; no behaviour, no record
  changes).
  - **Fixed: every flame overflowed the stack under ASan** (all ten shards, 177 reports). `chem_flamegen` built each
    rung on the stack of one generated function; under the sanitizers no two blocks share their slots, and with
    Stages 565 and 587's burners its frame reached about 19 MB. The grids are now constant arrays outside the
    function, and each rung is made in its list and copied into. The table is the same (232 rungs, 2,906,112 floats),
    and no rung is solved again.

## 0.617.0 (2026-12-20, Stage 617; the user reads the inbox alone, and a session with no work tells it)

- `docs/TDD_617_NO_WORK_TOLD.md` (T-DEV; the user's request, 2026-12-20). No behaviour of the lab changes, and no record
  does.
  - **A session with no active work tells the inbox** (`make ask KIND=question`, "no active work") and waits. The inbox
    gives it the next work, tells it to stop so the user can close it, or brings the choice to the user. No session
    starts new work of its own after its track ends.
  - **The user reads the inbox session alone.** Everything a session has for the user goes to the inbox: sign-offs and
    questions by `make ask`, anything else by message. The inbox decides, or relays it to the user and records their
    answer. A question it brings to the user is still waited for (`make ask-wait`), no longer handed back for the
    session to ask the user itself.

## 0.614.1 (2026-12-19, Stage 586; a frame that finds the lab's steps still running waits for none of them)

- `docs/TDD_586_FRAME_NOT_WAITED.md` (GAME_SPEC §13.1; R-GPU-5, T-GPU-5). The lab and the picture are as before: the same
  steps, drawn when they end.
  - **Waiting on the lab misses a third of the refreshes it did.** A frame that finds the last frame's steps still running,
    nothing on the screen moving by itself, gives them its time and waits for none; the game keeps its files (progress,
    pictures, exports) once the steps have ended, where the first of them waited for the steps before every frame. Over
    eleven experiments at a person's pace: 1.12 % of a 120 Hz display's refreshes missed while waiting, down to 0.33 %;
    half seconds that stutter, 73 down to 4. The density bottle (isopycnic), 10.2 % down to 0.2.
  - **The density bottle's lab is a little behind while it runs fast through a wait**: 10 to 19 % (some 2.5 to 5 s of a
    person's 88), its step longer than a frame. Every other experiment keeps its pace to the frame.

## 0.614.0 (2026-12-20, Stage 614; no missed hand-offs with the inbox)

- `docs/TDD_614_NO_MISSED_HANDOFFS.md` (T-DEV; the user's request, 2026-12-20). No behaviour of the lab changes, and no
  record does.
  - **A sign-off from the inbox means land now.** It carries no precondition: `make land` already waits for the
    branch's own gate. `make ask-wait` says so.
  - **A session that tells the user it is waiting names what it waits on**: the inbox's request, a run's URL, or the
    user's answer. Never "waiting" alone.

## 0.609.0 (2026-12-20, Stage 609; every question for the user asked of the inbox first)

- `docs/TDD_609_QUESTIONS_TO_THE_INBOX.md` (T-DEV; the user's request, 2026-12-20). No behaviour of the lab changes, and
  no record does.
  - **Every question for the user goes to the inbox first, not only sign-offs.** A session asks `make ask KIND=question`
    and waits (`make ask-wait ID=n`). The inbox answers it on the user's behalf (exit 0), or says it is the user's
    (exit 4). Only then does the session ask the user, with the inbox's opinion in its question. CLAUDE.md says it as a
    standing rule.
  - A question is a request of its own: it neither replaces the branch's sign-off request nor is replaced by it.

## 0.604.6 (2026-12-20, Stage 590; fizz seen close, findings)

- `docs/TDD_590_FIZZ_CLOSE.md` (T-REN-ZOOM-17; R-GPU-5). Findings only: nothing in the game changes, to the bit.
  - **Where fizz's frame goes at 6x**: every sixteenth frame the flask's 400,000 pixels are coloured again from their
    kept beams (its copper's blue deepening past what a colour is held to). Its bubbles are a seventh of a frame; a cache
    of them by place alone, and a colour held to a looser step, were tried and dropped.
  - **A colour's change by a lattice of ratios**, built and dropped: strips of whole tiles coloured from their beams keep
    their change, new over old in each colour, and a pixel between takes its strips' change. On the CPU's frames a
    beaker at 2.4x took 70 % of its changes by ratios, within 0.17 on the eye metric of its beams'; with each pass waited
    for, the lean pass's work for a step at 6x 67 ms to 27. Governed (a player's frames), no mark gained beyond the turns'
    spread (held 6x 8.92 ms against 8.75): the governor already spreads the colouring, and the lean pass's 7 to 10 ms a
    frame after a step goes on with fewer pixels coloured. Open: those frames' lean pass.

## 0.604.5 (2026-12-19, Stage 603; the blind gallery, the verdict's ranking and the judge)

- `docs/TDD_603_SMELL_VERDICT.md` (T-SMELL-4; R-SMELL-3 and R-SMELL-4 partly). Research tools only (`tools/smell/`,
  outside every gate): the game is as it was.
  - **A blind gallery to choose from** (`make smell-gallery`: `build/smell/gallery.html`, one file): nine
    candidates, the leaderboard's best and its floors, each mapping fitted on every smell and shown on the lab
    panel's 41 smells by their own GLSL, their names behind letters. Five parts: which of two pictures is this
    smell's; which candidate shows a smell better; which of two is stronger or more pleasant at a glance, by each
    mark and by the gauge; the panel side by side (from the measured description, or from the structure alone);
    strips of a smell growing stronger and mixing into another. `CHECK=1`: a headless browser walks the page.
  - **The choices are ranked** (`make smell-verdict FILE=`): shares told with intervals, the candidates' strengths
    by Bradley and Terry's model, and the rank correlation of the eye's order with the leaderboard's.
  - **An independent judge is ready and not sent** (`make smell-judge`): Claude asked the gallery's questions of
    seven candidates, every question twice with its pictures swapped, as one batch. Its cost is said without a
    network: 1,724 requests, 5 to 23 dollars (11 likely). It runs on the user's go and their key, for evaluation
    only.
  - **Found on the panel:** methane is shown with a smell (no row says it has none; the student reads one); a
    smell read from its structure lands two thirds of the panel's spread from its measured description's picture;
    the literature's table uses a third of a look's range and the trained mapping most of it.
  - **Not in this stage:** the user's verdict and the judge's answers, which are the user's to give.

## 0.604.4 (2026-12-19, Stage 602; a smell mapped to a look, the mappings ranked)

- `docs/TDD_602_SMELL_MAPPINGS.md` (T-SMELL-3; R-SMELL-3 partly). Research tools only (`tools/smell/`, outside every
  gate): the game is as it was.
  - **A smell is mapped to a look's parameters seven ways, and the ways are ranked by cross-validation.** Two nulls,
    the smell space's own components, a table from the literature (each smell word's source colour, harshness and
    fineness), the two steps through a picture's encoder, the same end to end, and both together; each on all eight
    looks, fitted on four fifths of the molecules and asked of the rest, trained against one encoder and scored by
    another (`bench/smell/leaderboard.json`; `make smell-report` shows the table).
  - **It works, and two mappings lead for opposite reasons.** A held-out smell's picture beats 82 % of the other
    smells' descriptions with the end-to-end mapping (a null: 50 %), 64 % when the smell is read from the molecule's
    structure alone. The literature's table is weaker at the words (54 %) and the best at what people are published
    to match: colour 0.64, round against spiky 0.76 (the end-to-end: 0.57 and 0.56). The measures do not choose
    between the two; the user's eye will. The two together, expected to win, land between them.
  - **A look with a shape beats a flat colour** on every mapping that means something; the blob leads, by less than
    the mappings differ.
  - **Reading the smell from the structure is the weak link:** the picture of a compound never seen lies about two
    thirds of the way to another smell's. With OpenPOM's embedding as the smell space that falls to 0.38 and the
    words rise to 67 %; its labels' licence is the open question it has been since Stage 592.

## 0.604.3 (2026-12-18, Stage 581; an emulsion spun)

- `docs/TDD_581_EMULSION_SPUN.md` (GAME_SPEC §6 Drops, §13 the centrifuge; T-SEP-13 part 4, R-SEP-3, R-SEP-6).
  - **The emulsion experiment gains a second part, spun:** two capped centrifuge tubes of the blue solution and oil, shaken
    alike; one spun at 3000 rpm against a tube of water, the other left standing. The spun one is clear before its rotor is at
    full speed; the standing one takes the better part of a minute. The report reads both boundaries at one moment and asks
    which cleared first.
  - **Fixed: the S key on a second vessel** while the first was still being shaken now shakes it at once. In a tutorial that
    asked for both in turn, the second never began and the step never went on.

## 0.604.2 (2026-12-19, Stage 582; molten lead, zinc and aluminium)

- `docs/TDD_582_MOLTEN.md` (T-GEN-2 part 2, R-GEN-1; GAME_SPEC §8 "A substance's phases"). Every reading within its
  resolution (the most, `activity_series`'s, 0.014 of one); the digests moved with the table's size.
  - **A solid melts to a liquid of its own.** A solid's row may say where it melts and with what heat; its liquid is
    made with the table, `molten_<solid>`, melting exactly there. Lead (327.46 °C), zinc (419.53 °C) and aluminium
    (660.32 °C) so, each with its density, viscosity, conduction, compressibility and surface tension from the reference
    correlations (the NEA's lead handbook; Assael et al.; Leitner et al.), its heat of fusion and heat capacity
    NIST-JANAF's. Molten, each is seen as a liquid metal, by its solid's measured index, as mercury is.
  - **On the bench:** lead and zinc shot in a crucible over a Bunsen burner melt, and freeze again off the heat.
    Aluminium does not melt there yet: a vessel's walls do not radiate to what lies in it, and a bed of shot on a
    red-hot floor stands near 470 °C (Open).
  - **A molten metal and water take up none of each other** (nor ethanol, acetone, cyclohexane or dodecane): with no
    pair they mixed ideally, and a lump of aluminium in hot water went into it as a melt.
  - Iodine and magnesium wait: iodine's liquid lacks a measured density, viscosity and conduction in any source read;
    molten magnesium would stop burning, its reactions being the solid's.
  - The liquids kept in place go from 8 to 12 (Stage 575's `PerLiquid`): the emulsion's steps cost 1.4 % more work, the
    other plays measured 0.2 to 0.4 %.

## 0.604.1 (2026-12-19, Stage 598; the smell's looks, and what an encoder sees of them)

- `docs/TDD_598_SMELL_LOOKS.md` (T-SMELL-2; R-SMELL-3 and R-SMELL-4 partly). Research tools only (`tools/smell/`,
  outside every gate): the game is as it was.
  - **Eight candidate looks for a smell, and three marks for its pleasantness, to be looked at:** `make smell-page`
    writes one page that draws them all (a flat swatch as the floor, lines, wisps, a blob, motes, a flow of two
    colours, strokes, ripples), with sliders for intensity (the opacity, and a ring gauge), pleasantness (a face, a
    nose, or a face whose nose wrinkles) and the look's colour, harshness and fineness. Each look is one GLSL
    function of three to eight parameters that serves a glyph at the cursor and a field over the screen alike.
  - **A picture's encoder carries a smell's colour and not its shape.** Asked the published matches (lemon yellow,
    mint green, berry pink, caramel and musty brown, burnt and putrid dark), two encoders each put the expected
    colours above the others with an AUROC of 0.93 (0.47 with the words dealt to other colours). Asked whether
    pungent and sour are spiky and sweet is round, they fail on every look but one, and disagree with each other. So
    a mapping may be trained against an encoder for colour, and harshness comes from the literature
    (`bench/smell/e0.json`).
  - **The colour's parameters span what the screen shows.** Measured, a quarter of each chroma axis changed nothing
    (the colour asked for was outside the gamut); the parameters now say a share of the chroma the screen shows at
    that lightness and hue.
  - **Each look's parameters are measured** as an encoder and a stand-in for the eye see them, and each look's cost:
    0.7 to 2.3 ms a frame at 1920x1080, the strokes and the ripples over 7 (`bench/smell/axes.json`, `cost.json`).

## 0.604.0 (2026-12-20, Stage 604; session records held where they are checked)

- `docs/TDD_604_SESSION_RECORDS_HELD.md` (dev cycle; no behaviour, no record changes).
  - **The `session_record` self-test makes its own record** (`chem_tool bench --record`, 0.4 s). Before, it used
    `bench/sessions/pressure`, so a branch whose session moved failed it as a tooling failure (`train_shape`, stage-565
    and stage-587).
  - **`make sessions-check` fails when a session is not digest for digest.** Its exit was `tail`'s, so it never failed;
    now it says `make sessions`.

## 0.601.7 (2026-12-19, Stage 587; the spirit burner's wick and its fuels)

- `docs/TDD_587_SPIRIT_FUELS.md` (T-BURN-8b, R-BURN-4; GAME_SPEC §12.5, §13). Every bench that was burns as it did.
  - **A spirit burner's wick turns up and down**: on the slider every burner has, from 1 to 9 mm (4.5 as it is made).
    Turned up its wick burns faster and its flame stands taller; turned down, slower and shorter.
  - **Methanol or propan-2-ol in its bottle** (`fuel`): each burns at its own rate, lights at its own temperature and
    has its own flame, solved for it at build. Methanol's flame is a little smaller and shows no yellow; propan-2-ol's a
    little larger.

## 0.601.6 (2026-12-18, Stage 565; fuels, and a gas cartridge burner)

- `docs/TDD_565_FUELS.md` (T-BURN-8, R-BURN-4; GAME_SPEC §7, §12.5, §13). Every bench that was is as it was.
  - **A cartridge burner**: a burner on a can of liquid butane (`make` `cartridge`), 60 g of it an hour wide open at
    20 C, as a laboratory cartridge burner's maker gives. Its gas is the liquid's vapour, its pressure the liquid's: as it
    burns the can cools and its flame weakens; in a cold room it barely burns; it goes out as it empties.
  - **Four fuels in the tables**: propane and butane (liquid and gas), methanol and propan-2-ol, with their boiling and
    burning; each held to its sources (NIST's vapour pressures and heats, Westbrook and Dryer's rates).
  - **A flame of any fuel**: the flame's shape is solved at build for each make of burner and its fuel, and its limits
    follow its fuel's flame speed (NACA Report 1300).
  - **A sealed can of liquid butane could not be made**: a sealed cell's temperature was judged before it was given its
    energy. Now it is judged at the energy it is given.

## 0.601.5 (2026-12-19, Stage 593; a smell from a structure, measured)

- `docs/TDD_593_SMELL_FROM_STRUCTURE.md` (T-SMELL-1; R-SMELL-1 and R-SMELL-2 partly). Research tools only
  (`tools/smell/`, outside every gate): the game is as it was.
  - **A compound's smell is predicted from its structure and the prediction is measured.** From what the game can
    count of a molecule, a model gives the words that describe its smell, whether it smells at all, whether it
    irritates, how pleasant it is and at what amount it is first smelled. On molecules held out it finds the words
    with an AUROC of 0.80 and "no odour" with 0.95, pleasantness with r 0.61, and the threshold within a factor of
    ten (`bench/smell/e1.json`).
  - **Small and inorganic molecules read worse,** and are scored apart, as is a panel of the game's gases and a
    laboratory's classic smells that the model never sees (`bench/smell/panel.json`). For the lab's known gases a
    measured row has to stand above the estimate.
  - **The rows:** five public sets joined on structure, 6,747 molecules. Each source's terms and each file's hash are
    in a ledger (`tools/smell/sources.json`); nothing fetched is committed, and what may not ship is marked.
  - **A mixture's smell** follows the rule of `docs/roadmap/SMELL.md` §3, its invariants tested. How intensity grows
    with concentration is fitted from people's ratings at two dilutions; the rule's other constants are design
    values, said as such.
  - Long runs go to GitHub's runners (`make smell-remote`), which make the same rows and folds as this machine, bit
    for bit.

## 0.601.4 (2026-12-19, Stage 584; a crystal's sheen)

- `docs/TDD_584_SHEEN.md` (T-LIQ-18, R-LIQ-13; GAME_SPEC §12.3 "A crystal's face is a mirror").
  - **Iodine's crystals glint.** Each needle of a deposit has a face, turned from the glass it grew on by a tilt of its
    own, that turns away Fresnel's share of iodine's index (n 2, k 1 to begin: 0.2 met straight on, the user's eye to
    judge). What it turns away is a ray of its own, walked into the room as the glass's front reflection is: a coat
    of crystals shows a violet-grey sheen over its near-black, each face by its angle. It turns with its vessel and
    grows from nothing with its crystal: nothing pops. Lamps and flames light nothing yet, so there are no sparks.
  - `data/optics/media.json`: a surface may name its faces' index (`faces`, an `nk_table`); iodine's deposit does.
  - **Fixed: a wall's dew dried up whole left what was dissolved in it dry** (invariant X2, the user's cold finger): the
    last quantum of its water now stays while something is dissolved in it, as everywhere else in the kernel. Invariant WD1 reads what a wall held of its solid as it gave it back, not as the step began, and a face's rows of one gas summed against its ledger (a gas given back from two of its phases in one step).

## 0.601.3 (2026-12-19, Stage 585; a nucleation rate's nuclei borne by the trapezoid)

- `docs/TDD_585_NUCLEI_BY_THE_TRAPEZOID.md` (GAME_SPEC §3; R-CORE-1). A step bore its nuclei at its nucleation rate
  as the step began, and the guide held that rate to 2 % of itself a step. The nuclei now have the trapezoid an
  extent has had since Stage 175: half the rate's change over the step is borne with the next. Their rate's change is
  held to what the trapezoid misjudges instead, a third of itself a step. Ammine's step 5 at 100x takes 177 steps of
  its ten seconds where it took 332, no farther from short steps (its worst sample, step 22's drying, is as it was).
  Every experiment against short steps: 80 of 90 alike, all steps 2.1 % fewer (alum 12 %, ammine 12 %, solubility
  18 %, yield 24 %), the same 34 over a resolution.
  A reaction still paying back what a long step took too much is no longer said to stop (the demo's crystals were
  said to grow twice).

## 0.601.2 (2026-12-18, Stage 572; iodine taken out of water by an oil)

- `docs/TDD_572_EXTRACTION.md` (GAME_SPEC §6 Across a boundary, §10; T-SEP-13 part 3, T10, R-SEP-3, R-SEP-6).
  - **Iodine dissolves in an oil.** Crystals of iodine dissolve in cyclohexane to its measured solubility (2.7 g in 100 g at
    25 C), as they would melt into a liquid of their own, and turn it violet.
  - **Iodine shares itself between water and an oil**, about sixty to one toward cyclohexane. Shaken, the two share it at
    once; left standing, it crosses the line between them slowly, a few percent an hour.
  - **A new experiment, year 1,** `extraction`: iodine water shaken with cyclohexane once with 10 mL and twice with 5 mL; what
    each left titrated with thiosulfate, starch showing the end point. Two small portions take more than one large.
  - **Starch**, the indicator of iodine's titrations: dissolved, it takes iodine into its helix, deep blue (fifty times iodine's
    own colour), so firmly that the last trace shows; its blue fades as it warms. Measured: how firmly at 1 to 20 C, its heat,
    its colour.
  - **Fixed: "all of it" on the pour slider,** clicked at its very end, poured a pixel's share short of all; a recorded play's
    click there missed the slider, and poured 50 mL by hand from a vessel holding more. The arrow keys now reach all of it too.
  - **Changed: iodine's vapour with no crystals to grow on** no longer stays at any strength. Over its liquid's vapour pressure it
    condenses, as every vapour does, to a mist of liquid iodine that freezes in time.
  - **Fixed: water condensing into a dry vessel** (dew into an oil) could hold nothing dissolved until the next step: its balance
    is now found in the same step.

## 0.601.1 (2026-12-19, Stage 579; main's verification mended: the smoothness walk's names, the sanitizers' keys)

- `docs/TDD_579_SMOOTH_NAMES.md` (GAME_SPEC §12.8, §18 SM1; R-SMOOTH-1). The lab is as it was: every digest, record and session.
  - **The smoothness walk names a change by the thing it lies on.** A stirring rod or a tripod's leg lying across a vessel had taken the vessel's changes, and they were told as the screen's own: 76 rows of main's walk on 2026-12-18. A bar now counts only where it lies.
  - **The record of what changes at once made again on all 90 experiments** (`bench/smooth/`): 105 rows renamed, and 45 rows new or worse since 2026-12-17, recorded with the user's approval and listed as Open in the TDD. Main's daily walk is green again and catches the next one.
  - **A keys run under the sanitizers has an hour, not 900 s.** `hydrogen_volume` does the same work as before, and took 705 s alone on a runner.

## 0.601.0 (2026-12-19, Stage 601; a slimmer context)

- `docs/TDD_601_SLIMMER_CONTEXT.md` (T-DEV). No behaviour of the lab changes, and no record does.
  - **CLAUDE.md cut from 27.5 KB to 9.8 KB.** Its full command catalogue moves, word for word, to `docs/WORKFLOW.md`
    "Commands", and its per-header map to `docs/ARCHITECTURE.md` "The map". It keeps the rules, the everyday
    commands and a directory a line. A line that went in CLAUDE.md's map or catalogue goes there now.
  - **Every make's banners are said once per worktree**, again after an hour or when they change (`tools/said.py`;
    `BANNERS=all`: every make). This covers main's failure, the approvals waiting and the inbox's verdict.
  - **`make remote CMD=` passes its command as written**: `$OUT` and a redirect are the runner's.

## 0.600.0 (2026-12-19, Stage 600; the inbox's sign-off lands)

- `docs/TDD_600_INBOX_SIGN_OFF_LANDS.md` (fix forward of Stage 599). No behaviour of the lab changes, and no record does.
  - **`make land` takes the inbox's sign-off.** It took only "signed off by the user", so it refused every stage the
    inbox signed (stage-593 first).
  - The inbox's sign-off is checked against the inbox's own record: the request it names must be signed for that
    stage and branch.

## 0.599.0 (2026-12-19, Stage 599; the inbox)

- `docs/TDD_599_INBOX.md` (T-DEV; the user's request, 2026-12-19). No behaviour of the lab changes, and no record does.
  - **A stage's sign-off is asked of the inbox, not of the user in each session.** `make ask SUMMARY='...'` puts the
    request in one inbox with what the stage changed; `make ask-wait` waits for the verdict. An inbox session signs
    it off on the user's behalf, rejects it where the user plainly would, or brings it to the user.
  - The user's verdicts and overrulings are kept, for the inbox to learn what the user cares about.
  - The user answered about two thirds of some 160 messages in five days with "status?", "signed off" or "proceed".

## 0.597.1 (2026-12-19, Stage 594; main's carry record after Stage 557)

- `docs/TDD_594_CARRY_RECORD_AFTER_557.md` (GAME_SPEC §12.3, §18 O50). Nothing in the game changes.
  - **Main's carry record made again** (the user's approval): since Stage 557 a vessel taken up comes nearer over 0.15 s,
    and the pass does not carry a picture that changes size, so the close carry's worst frame is 11.8 % torn where 9.4 was
    recorded, and a set-down's mean 5.3 % where 4.8. It failed ctest `carry_record` on main, and every train with it.

## 0.597.0 (2026-12-19, Stage 597; land first, approve after)

- `docs/TDD_597_LAND_FIRST.md` (T-DEV; the user's decision, 2026-12-19). No behaviour of the lab changes, and no record
  does.
  - **A reading that moved beyond its instrument's resolution no longer stops a stage.** Its record is made, and what
    moved is listed for the user, who looks at it when back: `make approvals` (every make says how many lists wait). A
    reading the user does not take becomes a fix-forward stage.
  - The train, the pre-land, `make remake`, `make verify-record`, `make records` and `make sessions` do so.
    `APPROVED=0` (or `APPROVE_LATER=0`): refused, as before. Smooth's, carry's and the estimators' records wait for
    `APPROVED=1` as they did.
  - Fixed stages waited 5 to 14 hours overnight for an approval of records that main's merges had moved (514, 441,
    567).

## 0.596.1 (2026-12-19, Stage 592; the smell track written down)

- `docs/TDD_592_SMELL_TRACK.md` (T-SMELL-0; R-SMELL-1 to R-SMELL-6). Documents only: the game is as it was.
  - **A track for smell** (`docs/roadmap/SMELL.md`, the user's ask of 2026-12-19): what the air smells like, shown
    around the cursor and over the picture by one core mechanic: the airborne mixture's place in smell space, a trained
    mapping to a few parameters, an animated look.
  - **The research comes first:** any compound's smell predicted from its structure, eight candidate looks and four
    pleasantness marks, six mappings, a cross-validated ranking and a blind gallery for the user's choice. The game's
    two modes follow that verdict.
  - **What was surveyed:** how the game holds its gases, what people match to a smell, what a picture's encoder can
    tell, the models and their data's terms.

## 0.596.0 (2026-12-19, Stage 596; a train GitHub's network failed is run again)

- `docs/TDD_596_NETWORK_NOT_THE_STAGE.md` (T-DEV). No behaviour of the lab changes, and no record does.
  - **A train that GitHub's network failed runs its failed jobs once more**, and its branch stays in the queue. On
    2026-12-18 one whose checkouts and Godot download failed was read as its stage's failure, and Stage 572 was out of
    the queue for a day: the download was not counted as a runner's setting up, nor a job other than a shard's, and the
    jobs cancelled beside them were counted against it.
  - **Godot's download is tried again** before its job fails.

## 0.580.0 (2026-12-18, Stage 580; the rays' budget and the level of detail held together)

- `docs/TDD_580_BUDGET_AND_DETAIL.md` (GAME_SPEC §12.2, §12.3, §18 O34 (h), O40 (f); R-GPU-5, T-GPU-5). The picture is drawn as
  before; which rays a frame traces, and at which level, follows the frames.
  - **Waiting on the lab misses fewer than half the refreshes it did.** The rays' budget is judged by the refreshes a 120 Hz
    display shows (TDD 559 §5's governor): a late frame the next one makes up is no miss, a cut is judged by the frames it
    leaves missed, a slow loss of a refresh in ten frames is seen, and a raise that failed is not tried again at once. Over
    eleven experiments at a person's pace, two turns each: 2.07 % of the refreshes missed while waiting, down to 0.99 %; half
    seconds that stutter, 98 down to 43. Boiling points of mixtures, 10.5 % down to 0.8.
  - **A person at work holds the level of detail.** Nothing is lifted while a hand is at work or the view moves, and a lift
    still settling is settled no longer: a gesture's misses lower the level as any. So acting misses fewer than before
    (0.41 % against 0.48; stutters 4 to 1), where the budget alone made it worse (0.49 to 0.71 before main's Stage 578).

## 0.578.2 (2026-12-17, Stage 557; instruments and the panel's pour change gradually)

- `docs/TDD_557_INSTRUMENTS_AND_POURS.md` (R-SMOOTH-1; GAME_SPEC §13.1, §18 SM1). The drawing alone changed.
  - **A balance or a spectrophotometer stays where it stands** as something is put on it or taken off: what is put on it
    goes to its middle. It moved to the cuvette by up to half a square, and a square over as the cuvette was taken off.
  - **A flame flattens only under what is put over it**, not under what is held before it in the hand.
  - **A pour from the panel is seen whole**: the vessel goes to the other's mouth, turns, pours, turns back and goes home.
    It was at each of these places from one frame to the next. The pour begins 0.15 s after the press.
  - **A vessel put back while it pours** turns upright on its way.
  - **What is let go is set down from above**, in front of an instrument it is let go over. It was behind its case at once.
  - **A vessel taken up comes nearer to the eye over 0.15 s**, and goes back so. Its foot had the bench's edge in it at once.
  - **What is taken up rises first**, in its place, as far as the hand has moved, until it is clear of where it stood: off
    its stand, out of the vessel it stood in. Only then does it go to the hand. A stand's top was in its glass at once, a
    thermometer was in front of its beaker's water at once, and a click that moved a little did both.
  - **A stand, a clamp or a tripod stays** while what it held rises out of it: it rose with it and snapped back.
  - **A flask clicked and put back on an instrument's middle stays**: it went a square over (a tutorial refused it).
  - **What stands on a vessel goes with it** in the hand: a stopper stayed in the air where its flask had stood, and was
    on it again as the flask was put down.
  - **A meter's lead, a pour's stream and a coat of dew go with their vessel** as it is carried and lands: a lead's end
    was where a carried beaker's rod had stood, and a beaker's dew where the beaker stood while it glided home.

## 0.578.1 (2026-12-19, Stage 576; the slowest experiments at 100x: two rules measured, dropped)

- `docs/TDD_576_HIDDEN_HEAT_AND_HELD_VAPOUR.md` (GAME_SPEC §3, §5, §6; R-CORE-1). Findings only: the game is as it was.
  ammine, the slowest at 100x, is held by three windows of short steps: its copper oxide's nucleation rate (2 % a step),
  the acetone drying under suction (the hidden heat's 0.03 K), its crucible's ammonia. Foretelling a hidden heat no
  conducted heat fed by its rate cut ammine's drying from 384 steps to 239, but read vinegar 4.3 resolutions from short
  steps (0.85 on main). Holding a vapour at its liquid's saturation over the step took a drying cake from 0.52 K off
  short steps to 0.05 K, but read quota 7.6 off (1.03 on main), its funnel's liquor draining within the step. Both
  dropped by the user. Open: main's drying on a suction is 0.5 K warm after 30 s at long steps.

## 0.578.0 (2026-12-18, Stage 578; what moves is shown where it is)

- `docs/TDD_578_WHAT_MOVES.md` (GAME_SPEC §12.3 "What moves is shown where it is", §18 `O50`; R-SMOOTH-1). The lab is as
  it was: every digest, record and session.
  - **A vessel in hand no longer looks shattered.** Since Stage 464 a pixel whose rays moved is traced again on its
    tile's turn, up to eight frames on, and until then showed what was at its place: a carried vessel was drawn in
    strips, each where the vessel had been at that strip's last turn. A body that bends the view and moves straight
    now takes its pixels' picture with it, by the whole pixels it went; each is still traced again on its turn, so a
    frame traces no more than before. Where it bent the view before and another body does now, the pixel starts again
    at once.
  - **Measured, in the game.** A new measure, tear: each frame of a move is held to the truth of its scene, and a
    pixel that shows an earlier frame instead is torn (a ghost, a hole, a lagging piece). A bottle carried by hand
    (`data/plays/carried.json`) on the GPU's own frames (`make carry-gpu`), of what a move changed: seen 2.4 times
    closer 11.3 % torn in the mean and 36.6 % in the worst frame before, 5.6 % and 12.0 % now; set down 9.0 % and 41.0 %,
    now 6.4 % and 20.5 %; before another bottle 6.0 % and 18.3 %, now 4.1 % and 9.8 %. With the room whole in view a
    single bottle was little torn before (2.3 %; now 1.8 %): so few pixels are all traced at every frame. It is where
    much moves, the default 2x and closer, that a vessel was in strips.
  - **Held.** `O50`: no frame of a straight move over a fifth torn (before, 8 frames of this play). `bench/carry/`
    records how torn each mark stands, on the GPU and on the pass's frames as the CPU steps them, which every runner
    can check (`make carry-check`, `chem_tool study carry`).
  - **Not better:** the pixels visibly off the truth in all fall little. A carried picture is up to a pixel aside until
    its turn, and what is seen through a carried glass goes with it for up to eight frames (grey specks of the wall's
    lines on clear glass). A vessel turned to pour, and one changing size on its way out of the cabinet while zoomed,
    wait their turn as before.

## 0.577.3 (2026-12-18, Stage 575; a table as large as its chemistry)

- `docs/TDD_575_CAPS_IN_PLAY.md` (T-FND-6 part 3, R-PACK-3; GAME_SPEC §10 "As many as a table has"). **The lab is as it was**:
  every digest, record and session.
  - **A table may hold as many dissolved particles (to 65,535) and liquids as it names.** It was refused past 128 particles
    and 8 liquids. The general laws and packs will pass both.
  - What the kernel keeps of each (a cell's particles, a mixture's activities and volumes, each liquid's share) is as long
    as the table's lists: 128 and 8 held in place, as before, more on the heap.
  - A table four times the size, each copy with its own particles and liquids, is a test: its first copy goes as the
    table does, to the bit, and a copy's salt dissolves in a copy's liquids, every invariant held.
  - The cost: within 1 % of the instructions on ten of twelve plays measured; the iodine clock 1.2 % and the emulsion
    1.9 % more (TDD §4).

## 0.577.2 (2026-12-17, Stage 567; a reaction nears its balance as it goes there)

- `docs/TDD_567_NEARING_A_BALANCE.md` (GAME_SPEC §7 "As it nears its balance"; T-LIQ).
  - A reaction's rate falls as its balance nears, in closed form over a step. It was asked the whole of its first rate and cut
    at its balance: a salted ice bath went to and fro between two states from step to step.
  - Only a reaction its rate's own step would take past its balance: one whose balance something else keeps moving (a mouth
    carrying off what dried crystals give up) takes its rate's own step, as before.
  - The bath in guided steps reads 0.08 of a resolution from steps of 1/120 s (1.43 before).
  - Three experiments' readings move by more than an instrument's resolution, each nearer what short steps read: freezing_point,
    freezing_ideal, alum.
  - A sediment's band that stands no higher than the one under it is not drawn: a frozen tube's nanolitres of frost had every pixel
    through it coloured again at each step.

## 0.577.1 (2026-12-18, Stage 573; why the close views left slow at 6x are slow)

- `docs/TDD_573_SLOW_FRAMES_LEFT.md` (GAME_SPEC §19; T-REN-ZOOM-16, R-GPU-5). Nothing in the game changes, to the bit.
  - **Findings only.** Zoomed in at 6x, four views are still slower than 120 frames a second: the freezing mixture (15 ms a frame), the mixtures (12.2), fizz (8.6), and Charles's flask in its worst frames.
  - **The freezing mixture's frames are the bath's own work.** Its stirred vortex and the ice fronts in its tubes creep a pixel every 5 to 7 frames, and about 200,000 pixels see them. Every way tried to spare that work is measured in the TDD and was dropped: longer turns speckled the picture, and a whole-pixel hold still took 14.6 ms.
  - **A slurry that turns less** was built, measured and taken out. Ice in a stirred bath would slow its turning (Boyer, Guazzelli and Pouliquen's suspension viscosity). It made this view slower and is left Open for a physics stage, its law and sources in the TDD.

## 0.577.0 (2026-12-18, Stage 577; findings: a coat that takes up what it grew together, dropped)

- `docs/TDD_577_COAT_TAKEN_TOGETHER.md` (GAME_SPEC §12.3; R-GPU-5, T-GPU-5). Nothing in the game changes.
  - **Built, timed, dropped.** A vessel's dew taking up what all its rings grew at most every quarter second (the user's
    choice of the interval) gained nothing on main: Boiling points of mixtures misses 8 to 10 % of a 120 Hz display's
    refreshes while it boils with it or without, down from 30 % since Stage 568 has a coat's nearby rings drawn anew together.
    What is left is no one thing: 3.2 ms of the processor and 6 of the passes, one after the other.

## 0.574.2 (2026-12-18, Stage 570; a vessel's rings kept, not cut every frame)

- `docs/TDD_570_RINGS_KEPT.md` (GAME_SPEC §19; R-GPU-5, T-GPU-5). Nothing in the game changes, to the bit.
  - **Half of a boiling mixture's frame on the processor gone.** Since Stage 441 each vessel's dew, drawn every frame,
    cut the vessel's wall into rings from its shape again: 43 % of the frame's time on the processor while Boiling
    points of mixtures boils. A shape's rings are now cut once and kept (`walls::rings_kept`): composing a frame 5.4 ms
    to 2.8, as it was before 441, and the frames whose processor's part is over 8.33 ms 590 to 240 of 4,350.
  - **Found, not mended: the GPU's half.** Mixtures still misses some 30 % of a 120 Hz display's refreshes while it
    boils. Its dew grows, a ring at a time, and each change traces again what looks through it, through the tubes'
    bath (the passes 17.5 ms a frame against 7.4 with the rings standing). The next stage's (TDD 570 §5).

## 0.574.1 (2026-12-17, Stage 571; oil and water, and mercury, cost less)

- `docs/TDD_571_KEPT_FLASHES.md` (GAME_SPEC §6, §10). The lab is as it was: every digest, record and session.
  - **The emulsion takes 47 % less computing, oil and water 33 %, Torricelli's tube 29 %.**
  - Two liquids that do not mix are parted once for each mixture, where every probe of the equilibria parted them again.
  - A bent tube's friction is worked out once a stretch, where each bend worked it out again.

## 0.574.0 (2026-12-18, Stage 574; the rate laws behind one interface)

- `docs/TDD_574_RATE_LAWS.md` (T-FND-6 part 2, R-PACK-3; GAME_SPEC §7). The lab is as it was: every digest, record and session.
  - **Each rate law is a file of its own:** first order, at a solid's surface, in solution, among gases. The step asks a
    reaction's law, and nothing else in the core names one, so a law added later (the general laws' defaults, a pack's)
    is a file and a row of the list.
  - Every law is held by one test, one added later too, and the test fires on a law broken on purpose.
  - **A reaction made instant or inert between steps (the "instant" knob) asks each other reaction its own law.** As
    first written, the list of laws was not made again with the reactions'; caught by the stage's own test, before any
    record met it.
  - The same computing to within 0.3 % in ten experiments.

## 0.569.3 (2026-12-17, Stage 563; a salt in water comes back out of it)

- `docs/TDD_563_FAMILIES.md` (T-GEN-4, R-GEN-1; GAME_SPEC §7, §8, §10).
  - **45 soluble salts have a solid**: nitrates, chlorides, sulfates and their hydrates, potassium iodide, chromate and permanganate,
    sodium thiosulfate, phosphates. Each dissolves as much as was measured, by temperature, and warms or cools its water.
  - **A solution boiled down is dry at its end**, its salt a solid. It had stood as a liquid at 570 °C.
  - **Iodine dissolves**: a little in water, quickly in potassium iodide.
  - **Nickel's, zinc's, cobalt's, iron(II)'s, manganese's and magnesium's salts make water a little acid**, each by its measured constant.
  - In a pack or the data, a salt is its solubility in one short row, a molecule that dissolves another, an acid its constant.
  - **Readings that moved** (approved): zinc and iron(II) sulfate solutions read lower pH (galvanic cell 6.15 → 5.52), the dichromate
    dye 3.42 → 3.94, chromate 9.00 → 9.08, copper nitrate 4.64 → 4.48; the iodine solution conducts 4 % more (triiodide carries current).
    Every report's result as it was.

## 0.569.2 (2026-12-16, Stage 538; soot on what a flame touches)

- `docs/TDD_538_SOOT_ON_GLASS.md` (T-BURN-7, R-BURN-3 in part; GAME_SPEC §11 "Soot", H13). A yellow flame left the glass
  over it clean.
  - **It blackens it**: soot is drawn to the colder glass as the flame's heat is, made of the gas's own carbon, and it
    weighs on a balance. Open the collar until the flame is blue and none comes.
  - **It is seen**: a dark film on the glass, darkest low down and fading up the side, as dark as soot was measured to be.
  - **It burns off**: glass or porcelain over some 500 C loses it to the room's air as carbon dioxide, in hours; at 600 C in
    minutes. A beaker of water keeps it.
  - The knob H13 turns it off. A burner whose air goes with its gas burns yellow turned low, and lays soot there too.
  - **The demo's low flame is blue**: its tutorial asks for the burner's air collar open as well as its valve turned to a
    fifth, so its flask stays clean and its copper sulfate blue. It warms a little faster, and its readings moved with that
    (approved by the user).
  - `make screenshots` waits for the demo's tutorial's own check (under 0.1 g of its oxide), not a microgram: since Stage 441
    that took nine hours of the lab's, and the script gave up.

## 0.569.1 (2026-12-17, Stage 568; a close view of what freezes)

- `docs/TDD_568_WHERE_THE_ICE_FORMS.md` (GAME_SPEC §12.3, §18 O43, O48; T-REN-ZOOM-15, R-GPU-5). The lab is as it was: every digest,
  record and session.
  - **What freezes or steams takes less of the GPU seen close**: at 6x the freezing mixture 14.7 ms a frame from 38, a flask at the boil 8.1 from 19.7,
    boiling_point 8.2 from 17.9, fizz 8.5 from 11.6, Charles's flask 7.4 from 11.
  - Ice forming at one height of a bath, or a precipitate settling, has only what is seen at that height coloured again.
  - A growing frost is drawn anew when the light through it has changed enough to tell, all its rings together.
  - A stirred liquid whose level creeps has the rays through its surface traced again each quarter of a pixel, not each 16th.
  - Fix forward of main's sanitizers (`lay.8`, Stage 564): a vessel's lowest layer read the index of a band under it, past the table's end.

## 0.569.0 (2026-12-17, Stage 569; a separating funnel)

- `docs/TDD_569_SEPARATING_FUNNEL.md` (GAME_SPEC §6 What is dissolved, §13 An outlet; T-SEP-13 part 2, T10, R-SEP-3, R-SEP-6).
  - **A separating funnel**, 250 mL, with a stopper and a tap. It stands over another vessel, and what it holds runs out from the
    bottom, the heavier liquid first.
  - **Its stopper left in, it hardly runs:** the air over the liquid thins until the room's pressure holds the rest up. The same goes
    for every vessel with a tap.
  - **A new experiment, year 1,** `separating_funnel`: a blue solution and cyclohexane shaken, left to clear, run off one after the
    other and weighed.
  - **Fixed: a little salt water in an oil left its salt behind.** A stream that carried some into the oil gave the water back without
    its salt. Each part now keeps its strength.

## 0.566.4 (2026-12-17, Stage 562; the last of a liquid goes)

- `docs/TDD_562_LIQUIDS_THAT_GO.md` (GAME_SPEC §6 A vessel's walls, §8 A cell's equilibrium as one solve).
  - **Magnesium oxide takes 74 % less computing, the spirit burner about 30 %, Dumas's flask and Torricelli's tube 11 %.**
  - A hot or drying cell's last picograms of liquid leave it. They stayed, and were solved for in vain at every step.
  - A dish in a bell jar or a bath takes heat as if from a pool only as far as liquid covers the floor beside it. Three
    quanta of water in Torricelli's jar halved the time its air took to cool; the bell jar's air, pumped down, reads −2.3 °C, where
    it read 11.0.

## 0.566.3 (2026-12-17, Stage 559; the frames a 120 Hz display misses, counted, and fewer of them)

- `docs/TDD_559_REFRESHES_MISSED.md` (GAME_SPEC §19; R-GPU-5). The lab is as it was: every digest, record and session.
  - **Played at a 120 Hz display's pace, the 84 experiments run at 119.5 frames a second on the mean**, 80 of them at 118 or
    more. `make census PACED=1` plays them so and counts the refreshes missed.
  - **Every frame's scene is prepared for less**, a tenth to a quarter less in the four experiments timed, with the same
    picture to the bit. In Boiling points of mixtures the processor held up 540 frames of a boil, and holds up 8.

## 0.566.2 (2026-12-17, Stage 560; oil and water shaken: drops that rise, merge and part)

- `docs/TDD_560_DROPS_THAT_PART.md` (GAME_SPEC §6 Drops, §13 Shaken by hand, §20; T-SEP-13 part 1, R-SEP-3, R-SEP-6).
  - **Oil and water shaken turn cloudy**, and clear in their own time: the drops rise, crowd under the oil and merge. Harder shaking
    makes smaller drops. Until now two liquids parted at once, whatever shook them. A hard stirring does it too.
  - **Shaken by hand:** pick a stoppered vessel up and move it quickly up and down, or press S. An open one says it needs a stopper.
  - **A new experiment, year 1,** `emulsion`: cyclohexane and a blue solution shaken, the boundary between them read on the
    cylinder's scale each second.
  - **A new reading,** "+ boundary": the mark the lowest liquid stands clear up to.
  - A knob, `mixing.parting` (M10), turned off parts two liquids at once, as before.
  - **The tutorial recorder** proposes a check for a vessel shaken or let be, cloudy or clear.
  - **Fixed: keys after a prediction.** Once a prediction was made, its field went on taking every key: the clock's `[` and `]` did
    nothing for the rest of the experiment.
  - **Fixed: a closed vessel carried by hand left its stopper hanging where it had stood,** and a beaker the tube standing in it.
    Each is now drawn where its vessel is.
  - **Fixed: a film of liquid a few thousandths of a millimetre thick in a closed vessel** could be left with no temperature.
  - **Fixed: the last of an oil drying in an open beaker** could stop the lab, a billionth of a mole from dry.

## 0.566.1 (2026-12-13, Stage 441; every vapour condenses on a cold wall)

- `docs/TDD_441_CONDENSATION.md` (GAME_SPEC §11 Deposits; T-LIQ-17, R-LIQ-13; the user's choices: held then runs,
  every one by its phase, the room too, beads growing from mist).
  - **Every vapour by its phase.** Every reaction of one condensed species to its own gas, whatever its law, is a
    wall's pair (datagen): a vapour deposits on a wall colder than its saturation as the liquid or the solid whose
    saturation is the least there. Water's dew over 0 C, frost under it; iodine as Stage 425 had it, to the bit.
    So do the changes of phase Stage 532 makes: ice's, and the solids' of the liquids that freeze.
  - **The room's air on every outside.** Each ring's outside is a face to the room's 45 % humid air. A 250 mL beaker
    of ice water takes 89 mg of dew in ten minutes, and the room's air loses as much.
  - **Held, then runs.** A ring's liquid condensate is held up to some 0.1 mm (Beysens's coverage, caps sliding at
    0.37 of the capillary length: water's 108 g/m^2, its beads 1 mm). The rest runs (`run_off`, a step part before
    the settling): from an inside into its vessel; from an outside into what it stands in, or to the bench's puddle.
    A ring's condensate is on the side whose gas holds the more of its vapour, and only that side gives it back.
  - **Drawn as drops that refract.** Dew and a hot vessel's steam are one texture the pass makes at each place
    (`lab/coat.hpp`): drops on a nested lattice of octaves that grow, meet and merge into fewer, larger ones,
    continuous in the depth, each a lens that turns the light from behind (an ellipse as the glass shows it, white at
    its rim), the larger drawn over the smaller. Under a pixel, a mist. Steam lies only over its liquid's top. Frost
    is a texture of six-armed ice crystals that let light through and turn it at their edges.
  - **The experiment "Dew, frost and a steamed glass"**: ice water sweating, the freezer's ice frosting, hot water's
    steam on its own walls.
  - A sealed vessel's sizing memo is saved: a loaded lab no longer sizes it again an ulp apart.
  - **A vessel in a lit oven** meets the oven's air with its rings, not the room's: a crucible dries in it, its upper
    rings no longer taking back its steam at the room's temperature.
  - **Long steps as short.** A gas its own liquid holds gives its walls dew at its fraction as the step's exchange
    began; the guide leaves the heat its walls draw out of its hidden heat and holds a ring's dew by its face's rate.
    A dish cooling at 80 C takes 78 steps in two minutes again (195 with the walls' dew counted as unforeseen).
  - **Two tutorials.** The demo goes on once under 0.1 g of its oxide is left, which its next boil dissolves; the
    solubility curve's last beaker is heated with its micro-burner wide open.
  - Records: the pressure session's stoppered flask cools to 70 C in 779 s (1306 s): its steam condenses on its
    walls. The demo's flask keeps 0.7 g more water; its distillate is 0.5 g more.

## 0.566.0 (2026-12-17, Stage 566; the keyboard plays speed up their long waits)

- `docs/TDD_566_KEYS_WAIT_FASTER.md` (GAME_SPEC §13, an experiment verified by keys). Nothing in the game changes. The test
  that plays each experiment by keyboard speeds the clock up in a long wait, as a person would: the solubility play passed
  main's sanitizer limit of 15 minutes since Stage 514.

## 0.564.0 (2026-12-17, Stage 564; the slow single frames of a close view)

- `docs/TDD_564_SLIGHT_MOVES.md` (GAME_SPEC §12.3, §18 O43, O49; T-REN-ZOOM-14, R-GPU-5). The lab is as it was: every digest,
  record and session.
  - **The divider's column seen six times closer takes 7.4 ms a frame from 12**, its worst frame 9 from 21. The worst frame of fizz is
    16 ms from 29, of Charles's flask 14 from 17.
  - A liquid that bends light a little more or less than it did is taken up by the screen in turns, never more than a pixel from what
    is there (four in a thin front between two liquids).
  - A liquid whose colour alone changes has no ray traced again.

## 0.561.2 (2026-12-17, Stage 553; a close view of what fizzes, boils or dries)

- `docs/TDD_553_A_LEVEL_THAT_MOVES.md` (GAME_SPEC §12.3, §18 O43, O48; T-REN-ZOOM-13, R-GPU-5). The lab is as it was: every digest,
  record and session.
  - **A vessel that changes at every step takes less of the GPU seen close**: at 6x fizz 18 ms from 25, Charles's flask 10 from 21, the
    mountain's 19 from 24, the divider 20 from 25; at 2.4x fizz 11 from 17, the mountain's 7 from 14 (the governor off).
  - A level that creeps colours again only the pixels whose rays cross the rows it moved over.
  - A hot wall's glow, how far up bubbles last and a column's colours running into each other are drawn anew once the change could be seen.

## 0.561.1 (2026-12-17, Stage 554; what freezes solid is a block)

- `docs/TDD_554_A_BLOCK.md` (T-LIQ-21; GAME_SPEC §11 "What grows in a bed's pores fills them").
  - A tube of liquid frozen through stands as tall as its solid, level and white. It stood nearly twice as tall, as a heap of
    loose grains.
  - It stays in its tube when tipped, and turns with it. It poured like a powder before.
  - Solids tipped in, rained down or poured are heaps, as they were.
  - No instrument reads otherwise in any experiment, within its resolution.

## 0.561.0 (2026-12-17, Stage 561; sealed vessels cost less)

- `docs/TDD_561_SEALED_PAIRS.md` (GAME_SPEC §6, §10). The lab is as it was: every digest, record and session.
  - **The bell jar takes 40 % less computing, Torricelli 16 %, the vacuum pump 6 %.**
  - Two sealed vessels' common pressure is found in five or six measures, where it took thirty.
  - A solution's volume of mixing is kept for the same solution, where each measure worked it out again.

## 0.558.0 (2026-12-17, Stage 558; a solution spun to its gradient: sugar weighed, ethanol rising)

- `docs/TDD_558_SPUN_SOLUTIONS.md` (GAME_SPEC §6 What is dissolved in a field, §12.3 A solution's index, §13 The notebook, §20;
  T-SEP-8's experiments, R-SEP-2, R-SEP-6).
  - **Two experiments, year 2.** `spin_a_solution`: sugar water spun four days at 50,000 rpm; three drops on the refractometer
    weigh sugar's molecule at 334 g/mol, where it is 342. `ethanol_rises`: ethanol and water spun ten days, the top 4.5 %
    stronger in ethanol than the foot.
  - **Dissolved sugar**, its volume, diffusion and index each from its source.
  - **Fixed: the index of mixed liquids.** Ethanol and water take less room together than apart; their index left that out and
    read 0.01 low at 30 % ethanol. It is now within 0.001 of an Abbe refractometer's to 30 %.
  - **Fixed: a spun tube's energy.** A layer split in a tube's round foot changed the column's weight by a hundred-thousandth,
    and the liquid paid for it in heat.
  - **Fixed: the notebook takes a refractometer's, a density meter's and a centrifuge's readings** on a bench read by
    instruments, each with its name and unit. The author's picker offers them too.
  - **A centrifuge's lid** is raised and let down over half a second, where it was up or down in one frame.

## 0.555.3 (2026-12-16, Stage 535; a flame's soot modelled)

- `docs/TDD_535_SOOT.md` (T-BURN-6, R-BURN-1 in part; GAME_SPEC §12.5 "A flame's fields"). A flame's yellow was placed by
  eye, its shape and its colour. The picture alone changes: no record moves.
  - **Its soot forms and burns at measured rates**, held to the soot NIST measured in three methane flames: a flame's base
    is blue, its soot grows up its sides to a bright tip, and it fades as its air is opened.
  - **It is a candle's orange** now, not a greenish yellow: hot soot's own light at 1874 K, the temperature measured where
    a methane flame's soot is most.

## 0.555.2 (2026-12-16, Stage 531; a flame's limits)

- `docs/TDD_531_A_FLAMES_LIMITS.md` (T-BURN-5, R-BURN-3 in part; GAME_SPEC §7 "A flame's limits", §13 "The Bunsen
  burner", H12). A Bunsen's flame stood at its mouth whatever its gas and air.
  - **It strikes back** where its gas is low and its air wide open, as a real one does: it burns inside its barrel, with no
    flame to see and less heat for what stands over it, until its gas is shut. From measured limits (natural gas in air,
    tubes of 7 to 14 mm).
  - **It can be blown out**, its gas still on, and lit again: two buttons, the commands `snuff` and `light`. Out, its gas
    goes unburnt into the room. It goes out too when the room's oxygen runs out.
  - Both are warned of and never refused; the knob H12 turns them off. A burner whose air goes with its gas does neither:
    no bench, journal or record moves.

## 0.555.1 (2026-12-15, Stage 523; a Bunsen's gas and air apart)

- `docs/TDD_523_GAS_AND_AIR.md` (T-BURN-4, R-BURN-3 in part; GAME_SPEC §12.5 "Gas and air apart", §13 "The Bunsen
  burner"). One slider opened a Bunsen's gas and its air together.
  - **It has two now**: its valve, the gas, and "air", the collar at its foot. Gas sets the flame's size, air its colour:
    the same gas burns tall and yellow with its air shut, short and blue with it open. A yellow flame gives more of its
    heat to the room as light and less to what stands over it.
  - **Until its collar is turned its air goes with its gas**, as before, and a button gives it back: no bench, journal,
    save or record changes.
  - The air a jet draws in keeps its share of the gas as the gas is turned down (measured: the Bureau of Standards,
    1921), so the collar alone sets the mixture.
  - A command (`collar`), a quantity and a tutorial's conditions; by the arrows, typed, and read out.
  - The dark specks by a flame's corners under a flask are gone (there since Stage 320): a rounding slip where a flame is
    mixed from two solved gaps.

## 0.555.0 (2026-12-17, Stage 555; alum's drying in little over half the work)

- `docs/TDD_555_FILMS_SOLVED_ONCE.md` (GAME_SPEC §7, §8). The lab is as it was: every digest, record and session.
  - **Alum's play to the end of its drying takes 45 % less computing.**
  - A drying film of a few micrograms was solved eight times a step, going round to where it began each time.
  - A crystal in its last film was asked each step what dissolving all of it would do, a question the solver gave up on.

## 0.552.6 (2026-12-16, Stage 546; a protein weighed by spinning it: an analytical ultracentrifuge)

- `docs/TDD_546_SCANNED_WHILE_IT_SPINS.md` (GAME_SPEC §6 A front kept inside a layer, §13 analytical_ultracentrifuge, §18
  FR1, §20; T-SEP-10 part 2, R-SEP-2, R-SEP-4, R-SEP-5, R-SEP-6).
  - **An analytical ultracentrifuge**, a Beckman Coulter Optima XL-A with its rotor An-60 Ti: 60,000 rpm, 290,000 × g, and its
    sector cells. It scans the cell in its first place while it spins: the absorbance against the distance from the axis, the
    boundary's radius and spread, and the cell as it looks through its windows.
  - **Haemoglobin**, red, its mass, volume, diffusion and colour each from its source. Its speed in a field is not given to
    the game: it comes out at 4.0 S, where 4.2 is measured.
  - **A solute's front** is kept down a column by Lamm's equation, so a protein's boundary moves, sharpens at the foot and
    blurs as a real one does, the same at any speed of the clock.
  - **Two experiments, year 3:** `sedimentation_velocity`, haemoglobin's mass from its boundary's speed and spread; and
    `sedimentation_equilibrium`, its mass from where it rests after two days.
  - The readout's "+" buttons name what they record: a multimeter's volts and a rotor's speed said mL.

## 0.552.5 (2026-12-15, Stage 514; a Bunsen burns its gas)

- `docs/TDD_514_BUNSEN_BURNS.md` (T-BURN-3, R-BURN-2; GAME_SPEC §7 "A gas burner's flame", §13 "The Bunsen burner", H11,
  BF1). The Bunsen was a body at 1927 °C that burned nothing and heated a crucible as hard as a litre beaker.
  - **It burns methane** (a species now, its burning a reaction) with the room's oxygen, its carbon dioxide and steam
    into the room: 951 W wide open, a third of it a fifth open, each step's gas as it comes, at any pace.
  - **What stands over it takes a share** of its burnt gas's heat by how wide it is and how hard the flame blows: wide
    open a crucible 180 W, a 250 mL beaker 410 W, a litre's 560 W (475 W each before). The rest is its plume's and its
    light's, all accounted for.
  - **A low flame is livelier**: a real Bunsen turns down to a fifth of its gas, no further. The demo warms its acid
    and puts the flame out (two steps more, and more water to distil); the solubility curve has a micro-burner, its
    valve 30 to 90 % open where it was 0.46 to 0.97 %.
  - The knob H11 off, the flame is the body it was.
  - The records of the 29 Bunsen experiments and the two sessions moved, approved by the user on 2026-12-15: no report's answer by more than a
    part of its tolerance.
- A reaction that goes on is no longer said to have stopped, and begun again, where a wait ends in the middle of it.

## 0.552.4 (2026-12-16, Stage 548; a speck of liquid is no wet vessel)

- `docs/TDD_548_SPECKS_OF_LIQUID.md` (R-CORE-1; GAME_SPEC §6, §13). A vessel boiled dry is dry, though a few molecules of
  water are left in it.
  - Such a speck had a crucible over a burner at 261 °C after 30 s, for 129 with none: its wall was heated as by a pool.
  - It also kept the steam in, as a vessel with water in it does.
  - Every experiment was played with its room 1e-5 and 1e-3 K warmer: magnesium oxide's drying no longer has two answers.

## 0.552.3 (2026-12-16, Stage 549; what a panel hides is not drawn)

- `docs/TDD_549_WHAT_A_PANEL_HIDES.md` (GAME_SPEC §12.3, §18 O47; R-GPU-5, R-GPU-1). The lab is as it was: every digest, record
  and session.
  - **With the notebook open over it, the freezing point's bath seen close takes 14.5 ms a frame, from 22.** What lay under an
    open panel was drawn all the same; it is left out while the panel hides it, and drawn again as it shuts, its last details
    within a quarter of a second.
  - **The Dumas flask seen close takes 11 ms, from 14; the mixtures 14, from 15; the ice bath 7, from 8.** A close view keeps more
    of its light's paths: up to 1 GB of memory where the view needs it and the machine has 16 GB, 384 MB as before
    everywhere else.
  - The freezing point seen close at 60x with its notebook shut is 2 ms slower.

## 0.552.2 (2026-12-16, Stage 547; stands and what is taken from the cabinet come and go gradually)

- `docs/TDD_547_STANDS.md` (R-SMOOTH-1; GAME_SPEC §13.1, §18 SM1). How the lab behaves is as it was: the drawing alone changed.
  - **A tripod or a stand unfolds and folds away**, and its beaker rises and comes down with it. Pressing a burner no
    longer takes its tripod away; lifting the beaker off leaves the tripod standing.
  - **What is taken from the cabinet grows to the bench's scale as it crosses onto it**, under the pointer. It was up to
    several times as large from one frame to the next.
  - **What is let go goes to its place**, not there at once.
  - **A glass vessel in hand moves as the hand does.** It went by hops of a layout's pixel, three or four of the
    screen's on a bench seen close.

## 0.552.1 (2026-12-16, Stage 551; a test reads a view it keeps)

- `docs/TDD_551_A_VIEW_KEPT.md`. Main's sanitizers failed on a test of pouring by hand (`pour.6`, Stage 475) that read an
  item of a view already gone. It takes a copy. Nothing of the game changes.

## 0.552.0 (2026-12-16, Stage 552; the activity models behind one interface)

- `docs/TDD_552_ACTIVITY_MODELS.md` (T-FND-6 part 1; GAME_SPEC §10 "One excess, its models"; R-PACK-3). The game is as it
  was: every digest, session and record.
  - The four models of how a mixture departs from an ideal one (Pitzer, Born, NRTL, Redlich and Kister) each have a file
    of their own behind one interface. Another, estimated or a pack's, is a file and a row.
  - One test holds every model of the list: its activities, heats and volumes are the derivatives of one energy.
  - A step costs 0.5 to 0.8 % more.

## 0.550.0 (2026-12-16, Stage 550; a close view at rest)

- `docs/TDD_550_A_CLOSE_VIEW_AT_REST.md` (GAME_SPEC §12.3, §12.5, §18 O46; T-REN-ZOOM-12, R-GPU-5). The lab is as it was: every
  digest, record and session; the picture is the same.
  - **Every frame takes half a millisecond to a whole one less of the GPU, a close view at rest up to three**: Dumas's flask seen
    six times closer 10.2 ms from 13.2, 3.5 from 4.9 at 2.4x; a person at work on the bench 1.7 to 2.4 from 2.3 to 3.2 (the
    governor off).
  - Each square of the screen says when anything seen there has changed, and a tile where nothing has is left alone by the
    screen's, the corners' and the lean pass, until its turn for another batch of rays.
  - The air's shimmer over a flame is drawn only where the wall behind it has an edge to move.

## 0.545.7 (2026-12-16, Stage 522; jars of mixed grain sizes, and three experiments on settling)

- `docs/TDD_522_MIXED_SIZES.md` (GAME_SPEC §6 "Sizes settling", §13; T-SEP-12's last part; the user's ask).
  - **Three second-year experiments.** *Sizes by settling*: beads of 90, 40 and 18 um timed as they fall past a beam read
    86.5, 39.5 and 17.9. *Crowded beads*: the same beads at 2, 10 and 20 % settle at 0.156, 0.105 and 0.062 mL/s. *The law
    of the spin*: 8 minutes at 1000 rpm and 2 minutes at 2000 clear a tube to the same mark.
  - **A jar may hold several sizes** (`sizes`, by weight). **The top of a settling cloud is read** on its vessel's scale
    ("+ cloud"). The centrifuge's timer stops at 3, 4 and 8 minutes too.
  - **Fixed: a centrifuge tube's pellet.** In a tube with a conical tip the liquid over it cleared, and nearly all the
    grains still counted as held up: what lands on the sloping wall now slides to the tip.

## 0.545.6 (2026-12-15, Stage 513; mixed grain sizes settle each at its own speed)

- `docs/TDD_513_SIZES_SETTLE.md` (GAME_SPEC §6 "Sizes settling"; T-SEP-12's second part).
  - **Coarse grains settle first.** A suspension of several sizes, or of several solids, has a top for each, where all of
    it fell at one mean speed: malachite of 120 um is down 17 s after the stirrer stops, of 30 um at 66 s. A spread of
    sizes has a blurred top, and lies graded.
  - **What is poured off is the fines.** Cloudy liquid poured or drawn from over a settled bed takes the sizes that stand
    in it; every size went in proportion before.
  - Stirring holds up the fines first, and lifts them first from a bed. Turbidity and the picture read each size, by
    height.

## 0.545.5 (2026-12-16, Stage 539; two clear solutions mixed give their precipitate)

- `docs/TDD_539_SALTS_ON_DEMAND.md` (T-GEN-3; GAME_SPEC §8 "A salt by its solubility"; R-GEN-1).
  - **Silver nitrate and potassium iodide give yellow silver iodide.** So do twenty-two other pairs that stayed clear: silver's
    chromate (red), carbonate and sulfate, barium chromate (yellow), strontium's sulfate and carbonate, the carbonates of
    iron(II), zinc, nickel, cobalt, manganese and magnesium, eight phosphates, and nickel's and manganese's hydroxides.
  - **Mohr's titration has its end:** silver takes all the chloride first, then turns the chromate red.
  - A salt a pack brings needs its formula, its density and its measured solubility. Its heat, its entropy and its reaction
    are made from them, and the table gives that solubility back exactly.

## 0.545.4 (2026-12-15, Stage 509; a solid's grains keep their sizes)

- `docs/TDD_509_SIZE_CLASSES.md` (GAME_SPEC §4.7, §7, §9 "Sizes", §13.19 K7, §18 X4, §20; T-SEP-12's kernel; the user's
  choice). A solid in a vessel holds up to eight grain sizes at once, where it had one mean.
  - **Each size grows and dissolves by its own grains**: fines go first, a seed keeps its size under a shower of new
    crystals, fines tipped on coarse grains stay fine. Two sizes in one beaker dissolve as the two apart (1.693 mmol left
    of 2 against 1.693; at their mean 1.608).
  - **Two rates made again to their own targets**, set when every crystal was at the mean size: the breeding of crystals
    by stirring (2e10 to 1.2e11: half a solution's excess out at 15.6 min, as before) and the black oxide's growth in
    base (9e8 to 9.45e8: 0.60 black at two minutes, as before).
  - **Knob K7** `kinetics.sizes`, off in the textbook preset: one size a solid, as before.
  - How mixed sizes settle and look, and the experiments on them, are the next two parts. A solid of one size is as it
    was, to the bit.

## 0.545.3 (2026-12-16, Stage 542; the ice bath's bursts gone)

- `docs/TDD_542_A_BED_MOVES_NO_RAY.md` (GAME_SPEC §12.3, §18 O12, O43; R-GPU-5, R-GPU-1). The lab is as it was: every digest,
  record and session.
  - **The freezing point's ice bath seen close no longer stutters as its ice melts**: 5 or 6 frames over 16.7 ms in ten
    seconds, from 223, and 7.9 ms a frame on average, from 10.7. Light goes straight through crushed ice as it is drawn, so a melt
    moves no ray: its pixels are coloured again, and none is traced.
  - Its picture is nearer the truth: pixels at an edge no longer start again at each melt.

## 0.545.2 (2026-12-16, Stage 537; every experiment seen close)

- `docs/TDD_537_SEEN_CLOSE.md` (GAME_SPEC §12.1, §12.3, §18 O42, O43; T-REN-ZOOM-11, R-GPU-5). The lab is as it was: every
  digest, record and session.
  - **Zooming into the divider's two liquids takes 12 ms a frame at 6x, from 33, and 7 at 2.4x, from 23; into the boiling
    point's flask 10, from 22.** Found by playing every experiment and zooming into its busiest vessel (`make census CLOSE=1`).
  - A layered liquid's colour spreading no longer has its light's paths traced again, nor does a change in how many layers the
    simulation keeps an even part in, nor an index's change too small to see.
  - What does move is traced again a tile at a time, at most seven frames late: the hot baths' worst frames are halved
    (the mixtures 48 ms to 29, fizz 47 to 24).

## 0.545.1 (2026-12-16, Stage 544; an older save opens)

- `docs/TDD_544_OLDER_SAVES.md` (GAME_SPEC §13, Save and load; §18 D2).
  - **A save made before the game gained a reaction opens.** Until now any change in the list of reactions refused it. Its
    reactions are matched with the game's by name; one added since acts in it from then on, one the game has no more is left
    out, and the screen says which. So the game starts again where it was left after an update that adds a reaction.
  - A save of a lab with an electrical circuit opens after the game has gained a species too; it was refused, or its
    circuit's carried charge read as another's.

## 0.545.0 (2026-12-16, Stage 545; every experiment walked once a day for what changes at once)

- `docs/TDD_545_SMOOTH_RECORD.md` (R-SMOOTH-1; GAME_SPEC §12.8, §18 SM1). The game is as it was: no digest, record or
  picture moved.
  - **Every experiment is walked once a day on main** for what changes at once, in main's verification. What stands
    today is recorded (`bench/smooth/`), and the run fails on something new or worse.
  - **What stands most:** a stand or a tripod that is there or gone in one frame, a thing taken from the cabinet that is
    full size at once, two cuvettes that blink as the violet fades. None is mended here.
  - A pair of labs shown side by side is walked too, each half; a walk that saw no picture fails.
  - `make smooth-check ID=a,b` walks experiments on a branch; `make smooth-record` writes what stands.

## 0.543.2 (2026-12-15, Stage 508; an ultracentrifuge: a salt gradient that makes itself, three plastics banding in it)

- `docs/TDD_508_ULTRACENTRIFUGE.md` (GAME_SPEC §6, §11, §13 ultracentrifuge, §18 CF1 and T2, §20; T-SEP-10 part 1, R-SEP-2,
  R-SEP-4, R-SEP-6).
  - **An ultracentrifuge**, a Beckman Coulter Optima MAX-XP with its rotor MLS-50: 50,000 rpm, 268,000 × g, in vacuum,
    held from 0 to 40 °C; its 5 mL tubes. Contents denser than its rating are warned of.
  - **Caesium chloride**: the element, the ion, the salt and its crystallization, each constant held to its source to
    saturation. Spun to rest it lies within 0.008 g/mL of the maker's own gradient.
  - **`isopycnic`** (year 3): nylon, PMMA and PET beads in one uniform solution, spun three days, each in a band where the
    liquid is as dense as it; a drop from each band gives its density by its index.
  - **A micropipette** (0.2 mL) dipped at a height: by hand, by keys ("." and ","), by a tutorial
    (`depth:<vessel>:<mm>`).
  - **A band inside a rotor's gradient** stands where the liquid's density is its own, not at a layer's face.
  - **Corrected:** a spun tube's field is taken from its whole contents' surface, not its solvent's (9 mm off in a strong
    salt solution); a draw at a height counts the room its beads take; a solid weighs in the ledger with what it displaces;
    two halves of a layer the field orders no longer overturn before they have parted;
    a filter crucible's suction stops at what its cake and frit keep, whatever its steps' length (Stage 85 drew up to a
    step's flow more: 1.0 of 1.6 mL at 5 s a step).

## 0.543.1 (2026-12-16, Stage 529; the check that nothing changes at once made cheap)

- `docs/TDD_529_SMOOTH_COST.md` (R-SMOOTH-1; GAME_SPEC §12.8, §18 SM1). No digest, record or picture moved.
  - **A whole experiment can be walked**: one to fourteen minutes on a runner, 5.5 on the mean of twelve, where it took
    from twenty minutes to hours. Changes are found in the same frames, but that a flicker is counted fewer times.
  - **Found by it:** the two cuvettes of `crystal_violet` blink as the violet fades. Not mended here.
  - A fault that comes frame after frame (a vessel carried in hops) is told once, with how many frames were like it;
    `chem_tool smooth ID --every` walks them all.
  - **A game kept while its readings are being logged opens again.** It was refused where a report's answer could not
    be worked out yet.

## 0.543.0 (2026-12-16, Stage 543; CI's builds share what they compiled)

- `docs/TDD_543_OBJECTS_SHARED.md` (T-DEV). No behaviour of the lab changes, and no record does.
  - **A build on GitHub starts from the objects of the builds most like it**: the newest trains', its branch's own, a
    train's branches'. It started from main's of up to four hours before, and after a land that changed a header of the
    kernel every branch compiled four fifths of the tree again.
  - Stage 392 saved a train's objects for this, where GitHub lets `land/train` alone read them.
  - Replayed on two days' builds: a train's compile falls from 10 minutes to 7, a branch gate's from 13 to 10.

## 0.541.2 (2026-12-16, Stage 533; magnesium's flare burns as hot whatever the step)

- `docs/TDD_533_A_FLARE_THAT_SETTLES.md` (R-CORE-1; GAME_SPEC §7, §11). The flare in an opened crucible read 2,910 °C; it
  burns at 2,862.
  - **Its mouth brings the oxygen its surface burns**, where a step longer than the burning read as burning at once.
  - **Metal its nitride gives back thickens the grains there are**; it was counted as new crystals, four times as many.
  - The flare reads within 3 °C from steps of 1/240 s to 1/1920 s (33 °C until now), in a quarter fewer steps in play.
  - No other experiment's answer moves.

## 0.541.1 (2026-12-16, Stage 536; a melting ice bath seen close)

- `docs/TDD_536_ICE_DRAWN_AS_IT_WAS.md` (GAME_SPEC §12.3, §18 O43; R-GPU-5, R-GPU-1). The lab is as it was: every digest,
  record and session.
  - **The freezing point's ice bath seen close takes 13 ms a frame on average, from 31.** Melting ice is drawn as it was until it has
    moved a 16th of a pixel, as a liquid's surface is, and then only the rays that cross its top are traced again.
  - Its picture is nearer the truth: its pixels were started again before they had settled.

## 0.541.0 (2026-12-16, Stage 541; a build starts on the cores that are free)

- `docs/TDD_541_FREE_CORES.md` (T-DEV). No behaviour of the lab changes, and no record does.
  - **A build starts on three or more free slots** of this machine, its jobs cut to them: most asked six of ten, so they
    went one at a time with four cores idle. Gates, tests and records keep their width.
  - **A build of 15 seconds or less** has two places of its own, closed while the GPU is timed or a game is open.
  - Replayed on three days' runs: the waits for slots fall from 38 hours to 14, waiting and running together from 91 to 69.

## 0.534.3 (2026-12-16, Stage 528; a pour by hand within the frame)

- `docs/TDD_528_HAND_POUR.md` (GAME_SPEC §13.1; R-GPU-5). The lab is as it was: every digest, record and session.
  - **Pouring by hand takes well under half the time a frame**: the demo's acid 13.4 ms to 5.1. Decanting off
    a solid, 23.6 ms to 9.0. The search for the hand's tilt asks of the vessel only what its answer reads.
  - Every frame takes about 1 ms less of the screen's thread: the cabinet's pictures are looked up without spelling each
    supply out again.
  - A supply's picture in the cabinet no longer shows what the hand held over the first box as it was made.

## 0.534.2 (2026-12-16, Stage 532; every liquid freezes, and ice gives its vapour to dry air)

- `docs/TDD_532_PHASE_SIBLINGS.md` (T-GEN-2; GAME_SPEC §8 "A substance's phases"; R-GEN-1).
  - **Cyclohexane freezes in an ice bath,** at 6.67 °C, and dodecane in ice and salt, at −9.56 °C, each to white crystals
    that sink in it and melt again. Ethanol, acetone and mercury freeze too, colder than a bench gets.
  - **Ice gives its vapour to dry air** without melting, as iodine's crystals do: 260 Pa over it at −10 °C.
  - **A liquid a pack brings needs only its structure:** its solid and its vapour are made from it, and it evaporates,
    boils and freezes. Measured values in its row come first, and a change of phase that is listed stands.
  - **Ice at −10 °C is dry.** A few ng of supercooled water stayed on it and gave the beaker's wall a whole liquid's
    contact; it goes as vapour now, so ice warms more slowly until it melts (the heating curve's).
  - Two liquids that lie apart come each to its own vapour's balance: the cell's solve held both in one sum.
  - No layer is thinner than a molecule, so a film drying in a vessel no longer holds the steps short.
  - Pressure moves every one of these, as it did boiling: ice melts 0.0075 K colder an atmosphere, now held by a test.
  - A first crystal's rate counts the liquid's own mass; it took every liquid's for water's.
  - Four more estimated quantities are scored on the data's own rows: boiling points 12 K off, heats of vaporization 2.8
    and of fusion 5.0 kJ/mol, melting points 59 K (root mean square). The melting points and heats of fusion in play are all
    measured.

## 0.534.1 (2026-12-15, Stage 515; what held alum's slowest samples)

- `docs/TDD_515_ALUM_HELD_BY_TRACES.md` (R-CORE-1; GAME_SPEC §3, §7, §11). Alum, the slowest experiment at 100x, was held
  by things no instrument reads.
  - **Its dish after the flame**: 87 steps of ten seconds where it took 465; its wash 26 (198). Its second wash takes the
    420 it did.
  - **A gas burned as its mouth brings it** no longer holds the step by its swing from nothing, only by how nearly a step
    fills the cell; its burning's rate is read from its law.
  - No experiment's answer changes: the readings that move do so by the steps the guide takes.

## 0.534.0 (2026-12-16, Stage 534; no hitch as a close view arrives or its liquid is drawn anew)

- `docs/TDD_534_LONE_SLOW_FRAMES.md` (T-REN-ZOOM-9; GAME_SPEC §12.3, §18 O42; R-GPU-5). The lab is as it was.
  - **The first frame after a zoom is half as long or less**: Le Chatelier's tubes come to 6x with a worst frame of 13 to 15
    ms from 33 to 35, to 3.8x with 10 from 25. The store of traced light was made again, larger, at each closer view; it is
    made whole as the game opens. It holds 384 MB of the GPU's memory from then, where a close zoom used to take it there.
  - **A liquid drawn anew no longer takes one long frame**: 12 to 14 ms at 6x from 25. Its pixels are coloured within the
    budget from the change's first frame, the last of them seven frames later.

## 0.530.1 (2026-12-14, Stage 485; floating and banding: light grains rise into a cream, every solid rests at its band, a density column)

- `docs/TDD_485_FLOATING_AND_BANDING.md` (GAME_SPEC §6 "Floating and banding", §18 FL1, §20; T-SEP-11, R-SEP-3,
  R-SEP-6). Settling records move (§4 there; the user's approval at the records step).
  - **A rising set**: grains lighter than their liquid rise by Stage 316's law, mirrored, into a cream under the
    surface; `suspended` counts both sets.
  - **Bands**: each solid rests on the first liquid it cannot cross (a bed on an interface, a cream under a lighter
    layer); its law reads the liquid it crosses. Invariant FL1; a layer split in halves now sends its solids where
    they lie, not half of them up.
  - **Two of Stage 316's numbers corrected**: the fronts move over the section where they stand (a conical tube's
    were 230 times too slow, a beaker's twice), and the settling liquid's density is the solution's own.
  - **A draw by height** takes a cream from the top; **`rests_ml`**, the mark a solid rests at, read on a vessel's
    scale by instruments.
  - **Six plastics** (polypropylene, HDPE, polystyrene, nylon 6,6, PMMA, PET): densities from the RSC, AmesWeb and
    LibreTexts, heat capacities from the ATHAS data bank.
  - **What floats drawn where it floats**: a cream, floating beads, a bed on an interface, each a slab of its own
    solids' colour; a sediment's strata the floor's alone. A hand's pour takes each solid at its own share, so a cream
    poured off leaves what lies under it.
  - **A column's boundaries drawn where its liquids' are**: a band's height counts its solutes' volume and what floats in
    it (a strong salt column's were up to some 1 mL of 85 off).
  - **`density_column`** (year 1): four tinted salt solutions laid gently in a cylinder, six kinds of bead each
    resting on the first liquid denser than it.

## 0.530.0 (2026-12-16, Stage 530; a ray its vessel magnifies a million times is held where it is)

- `docs/TDD_530_A_RAY_MAGNIFIED.md` (GAME_SPEC §18 O9). No pixel changes, no record, no digest: the check was wrong, not the picture.
  - **Main's thorough runs pass again in the freezing point's ice bath.** Crushed ice is seen through since Stage 490; a ray
    guided round the bath's glass lands a million pixels on for a pixel of the screen, and O9 held it as if it did not.
  - Such a ray is held to a millionth of a pixel of the screen by the truth's own ray started that far to a side.

## 0.527.2 (2026-12-16, Stage 521; a fuller picture where the frame has room, without the hitch)

- `docs/TDD_521_LIFTS_IN_TURNS.md` (T-REN-ZOOM-10; GAME_SPEC §12.3, §18 O40; R-GPU-5, R-GPU-1). The lab is as it was.
  - **The limits on the rays are lifted a tile of the screen at a time**, as many pixels a frame as the frames bear, and the
    fuller picture is judged once its pixels have settled. It was judged by the frames that traced it, and taken back.
  - **Le Chatelier's tubes are drawn with fewer limits** at the fit, 1.6x and 2.4x, within the target; they had all five.
    The slowest frame as they settle at the fit: 20 ms from 34.
  - **A view come closer starts with the limits on**, and they are lifted once it has settled: arriving at 1.6x 6.4 to 7.4
    ms a frame from 8.3 to 8.9.
  - A level of the picture is kept where its frames keep 120 a second on the mean; frames a tenth over had passed.

## 0.527.1 (2026-12-16, Stage 526; nothing on the bench changes at once: the invariant and what checks it)

- `docs/TDD_526_SMOOTH.md` (R-SMOOTH-1; GAME_SPEC §12.8, §18 SM1, UX8). The game plays as it did: no digest, record or
  picture moved, and no experiment is held to the new invariant yet.
  - **A new invariant: seen slowly enough, everything on the bench changes gradually.** A play is checked frame by
    frame. A frame that moves the picture by much is played again in two halves, and so on down to a tick of the lab's
    clock (17 ns). What still changes within one tick changed at once.
  - **The few things allowed to change at once are named in `data/smooth.json`**, each with why: the room's light switch
    and an instrument's display.
  - `chem_tool smooth ID` walks an experiment played as a person plays it and writes a picture of each finding.
  - **Found on its first walk:** a bottle picked up is drawn a few pixels aside at once, and a vessel in hand moves in
    hops of a millimetre (three pixels). Neither is mended here.
  - **A first survey of four experiments** also found that a thing taken from the cabinet or put away is there or
    gone at once, and that the tripod under a beaker goes from the picture during the step "Two low flames". None is
    mended here.
  - A walk costs about ten seconds a finding, too much for a gate. Cutting that comes before any experiment is held.

## 0.527.0 (2026-12-16, Stage 527; the pour panel's pour no longer stops the picture)

- `docs/TDD_527_POUR_BESIDE.md` (GAME_SPEC §13.1; R-GPU-5). The lab is as it was: every digest, record and session.
  - **Pressing Pour no longer freezes the screen** while the lab works the pour out (up to 2 s, in titrations,
    calorimetry and dilutions). The frames go on, and the pour is seen as it runs.
  - What the hand or the keys do meanwhile is done after it, in order. A recording and its replay are the same session.

## 0.525.0 (2026-12-16, Stage 525; a step costs what its cells hold, whatever the size of the table)

- `docs/TDD_525_COST_BY_WHAT_IS_HELD.md` (T-FND-5; R-GEN-4, R-CORE-2; GAME_SPEC §19 "Cost by what a cell holds"). No behaviour
  changes: every digest, session and record is as it was.
  - **A species table ten times the size costs a step 1.07 to 1.15 times as much,** where it cost 2.8 to 4.2 times.
    Composing a frame costs the same.
  - **A step on today's table costs 15 to 29 % less.** A cell stores only what it holds, and a reaction is asked only where it
    could go.
  - ctest `table_cost` holds both. `chem_tool pace --table N` and `study compose --table N` measure them.

## 0.524.0 (2026-12-15, Stage 524; main's sanitizers never one shard at a time)

- `docs/TDD_524_SANITIZERS_THREE.md` (T-DEV). No behaviour of the lab changes, and no record does.
  - Main's sanitizers run three shards at a time beside a land train, never one: a run told one at a busy moment kept
    it to its end, 7.4 hours where all ten at once take one, and main's failure was told that late. Simulated on three
    days' jobs, the longest such run falls from 9.1 hours to 4.4; trains and branch gates take what they took.

## 0.520.2 (2026-12-15, Stage 518; a kept beam stands while nothing moved where its rays flew)

- `docs/TDD_518_WHERE_ITS_RAYS_FLEW.md` (GAME_SPEC §12.3, §18 O12; R-GPU-5). The lab is as it was: every digest, record and session.
  - **A vessel carried along the bench no longer has every other vessel traced again.** A kept beam knows where its rays flew,
    the scene says where anything moved, and a beam that met neither stands.
  - **A pixel whose beam stands goes on as settled as it was**, neither coloured again nor started again.
  - **Pixels whose own rays moved take turns at a hand's pace too**: their count is kept between a hand's moves.
  - A minute of a person's play, frames over 16.7 ms: peroxide's 320 to 5, mixtures' 110 to 5, ammine's 24 to 4.

## 0.520.1 (2026-12-15, Stage 500; each deposit its own packing and grains)

- `docs/TDD_500_EACH_DEPOSIT.md` (GAME_SPEC §11 "Each deposit its own packing", §20; T-LIQ-20 part 4; the user's ask).
  - **Each deposit packs at its own share**, by its own grains and under the weight on it: a heap of copper oxide stays
    a heap under a loose sludge of copper hydroxide, and a sludge with a load on it packs sooner. A sludge kept as several
    deposits packs as one.
  - **Each keeps its own grain size**: a coarse heap's does not shrink as fine grains of the same solid form over it.
  - **A cloud clumps, falls and shades by its own grains**, not by the mean of its and the heap's; a turbidity sensor
    reads those.
  - **The picture**: each deposit at its own bulk, a heap standing while the sludge rises about it and hidden
    where the sludge buries it. Thirteen experiments' records made again, every reading within its resolution but alum's
    (approved by the user): its drying wait ends 84 s sooner, so 1.1 g more ice is left in its bath; its yield as it was.
    The per-pixel source is unchanged. A vessel of one kind of grain is as it was, to the bit.

## 0.520.0 (2026-12-15, Stage 520; spectra whose terms are open)

- `docs/TDD_520_OPEN_SPECTRA.md` (R-LIC-1; GAME_SPEC §8, §12.5, §12.6). Three sets of spectra were held under terms that
  do not let the game pass them on. All three are replaced.
  - **Neon glows orange-red**, not pink: its lines by a measurement against a calibrated lamp.
  - **Helium's tube is more orange and mercury's a little greener;** nine of mercury's faint lines are gone. Hydrogen's
    lines have their light calculated.
  - **A flame test looks as it did:** its lines come from the National Bureau of Standards' tables.
  - **Iodine's vapour is a slightly paler violet,** three bands in place of a table, without the fine bands a spectrometer
    would show.

## 0.519.0 (2026-12-15, Stage 519; what the data lacks can be estimated, and each estimate says how far off it may be)

- `docs/TDD_519_ESTIMATORS.md` (T-GEN-1, R-GEN-2, R-GEN-3; GAME_SPEC §4.1 "Estimators"). No behaviour changes: nothing in
  play reads an estimate yet, and no value of a substance moved.
  - **Sixteen methods for eleven kinds of value** (a solid's density, enthalpy, entropy and heat capacity, a gas's, a
    dissolved form's) work from a species' formula, ions, waters and structure (`data/estimators.json`).
  - **Each is scored on the game's own measured values,** each left out in turn. `chem_tool estimate` prints the scores,
    a species' estimates beside its values, and what the tables lack. ctest `estimates_holdout` holds the scores.
  - **Found by them:** a solubility worked from estimates alone is off by four powers of ten in the middle case, so a
    measured constant must decide what precipitates. The sum of parts that gives the game's complexes their heat
    capacities and volumes is too low for every measured form.
  - Thirteen diffusion coefficients that read as measured are estimates, and now say so.

## 0.517.0 (2026-12-15, Stage 517; no pixel shows light that is not there)

- `docs/TDD_517_FALSE_LIGHT.md` (T-REN-ZOOM-8; GAME_SPEC §12.3, §18 O45; R-GPU-5, R-GPU-1). The lab is as it was.
  - **The black, cyan and orange pixels of a vessel seen close are gone.** They were no noise of the first rays, as Stage
    511 had it, but two faults. The wall's light over a narrow strip far off the screen was a difference of two large
    numbers, 64 times too much or nothing. And past two thirds of the pool of kept beams, the GPU read one pixel in two
    from a record one place out: its place was carried as a float, which cannot hold it.
  - **No settled pixel shows less than no light** (**O45**): held over the seams of three tubes at 6x in the gate, and on
    the GPU itself at every picture a play takes.
  - **A view at rest takes a lift of the rays' limits** where vessels stand in vessels: it was mostly not told of one, the
    number that tells it lost in a sum too large for it. Such a view's limits are lifted less often for now (TDD 517 §5).
  - The tubes settling at 6x, a player's governed frame: 8.3 ms from 13 to 15; the other views as they were.
  - **The infrared view no longer stands on the visible's rays** in some runs: told apart by a number lost in a sum too.
  - A first correction is shown at its whole weight, as it was: measured, it is nearer the truth than the estimate alone.

## 0.516.3 (2026-12-14, Stage 490; wet powders as measured)

- `docs/TDD_490_WET_POWDERS.md` (T-LIQ-19 part 2; the user's choices). Ice looked grey under water; the physics and its
  data behind a wet powder:
  - **A grain's inner scatterers** turn aside the same light in air and under a liquid: a freezer's ice's air bubbles
    (0.2 %, 43 µm; Carte 1961), by Mie as Mullen and Warren's bubbly ice (Q_sca 2.002, g 0.857).
  - **A grain's absorption from its k** where sourced: ice's from Warren and Brandt 2008, a large weakly absorbing
    sphere's α (2D/3) m²(1 − (1 − 1/m²)^(3/2)) (Mie within 6 %): crushed ice 0.99 / 0.94 / 0.83 at 450 / 550 / 700 nm in
    air, 0.97 / 0.87 / 0.65 under water (its calibrated 0.9 row read as absorption made it 0.48).
  - **A bed seen through** where its grains turn aside little (1.5 φ t / D under e^(−16) within a millimetre): a haze of
    its grains along the line of sight's chord through its heap, wet under its liquid (or the level it fills its pores
    to), dry over it. Crushed ice in its meltwater L 92 against the water's 88; out of it white (96-98). Every
    precipitate's bed stays opaque, to the bit.
  - **The kernel's mush keeps a growing solid's pieces** (Stage 71's rule counted all of it again as 100 µm crystals: an
    ice bath's 2,000 pieces were 229 million one frame in, melting on 38 times their area): only what grows past the
    grains' size is new crystals, the count by their area.
  - **Melting's heat at rest by each piece's share of the liquid** (Nu 2 / (1 − a/b), (b/a)³ = 1 + V_liquid / V_solid;
    2 in plenty of water, 135 for crushed ice in 5 g of its meltwater): on their real area, Nu 2 held crushed ice's
    water 6 °C over 0 under a burner. heating_curve's plateau holds at 0.1-0.3 °C, then turns up over some 25 s.
  - Eight golden records re-made with the user's approval: the ice and salt left in six experiments' baths, the moment
    heating_curve's last ice goes (its tutorial says the line bends upward there), magnesium_oxide's flare 3 °C lower
    (the nitride gives magnesium back over 2,020 °C, no longer counted as 20 µm grains).

## 0.516.2 (2026-12-15, Stage 511; a view come to rest traced in turns)

- `docs/TDD_511_ARRIVALS_IN_TURNS.md` (T-REN-ZOOM-5; GAME_SPEC §12.3, §18 O34 (g), O44, §20; R-GPU-5). The lab is as it was:
  every digest, record and session.
  - **An arrival at a closer view is traced in turns**, 12,288 pixels a frame, where all of them were traced in one; the
    rest show the picture the zoom carried.
  - **A pixel has one kept record** (**O44**), by the screen's tile it is in. Tubes standing in a bath asked for three a
    pixel, spent the pool, and had 8,000 pixels traced again at every frame at 6x.
  - **The rays' budget is not raised by frames that did not ask for it**, nor judged by a view still arriving, and its floor
    is 15,000 points from 30,000.
  - The tubes in their bath, a player's governed frame: arriving at 6x 9.3 ms from 19.2 (the worst frame 31 from 77), at
    3.8x 8.3 from 11.3; held at 6x 8.2 from 10.2. A view at 3.8x settles in some 80 frames for 42.
  - The store of beams in the vessel's own frame, the stage's plan, is not built: it would spare one frame of an arrival.

## 0.516.1 (2026-12-15, Stage 512; a frame waits for none of the lab's steps)

- `docs/TDD_512_NOTHING_WAITS.md` (GAME_SPEC §13.1; R-GPU-5). The same picture, sooner; the lab's steps as they were.
  - **Every frame of every experiment waited for the lab's steps**, since Stage 250: the Godot host asks each frame
    whether two replays stand side by side, and the answer waited. It waits for nothing now.
  - **The lab's view is made on the thread its steps run on**, and a supply's once: the screen's thread makes none.
  - **The screen's list is made once a frame**, for what lies under the optical pass and what lies over it.
  - The demo's waiting 9.4 ms a frame to 4.0, ammine's 8.0 to 5.5. Over every experiment as a person plays it, with
    Stage 496: 94 % of the frames within 8.33 ms (87 %), and no phase of any experiment averages over it.

## 0.516.0 (2026-12-15, Stage 516; the runs on the GPU open no window and take no focus)

- `docs/TDD_516_QUIET_WINDOWS.md` (T-DEV). No behaviour of the lab changes, and no record does.
  - A Godot that a tool runs on the GPU (`tools/slots.py gpu`: timings, screenshots, compiles, studies) never shows its
    window and never comes to the front: 347 such runs in a day each took the focus from whoever was at the machine.
    Its pictures and timings are what they were; `GPU_WINDOW=1` shows it; `make run` is as it was.
  - Found on the way: macOS holds a window nobody sees to 120 frames a second whatever vsync says, so a timing taken
    while another window covered Godot's read 8.33 ms for every faster mark. The quiet runs are not held.

## 0.510.3 (2026-12-15, Stage 507; a gas burned as its mouth brings it)

- `docs/TDD_507_BURNED_AS_IT_COMES.md` (R-CORE-1; GAME_SPEC §11). The mouth's exchange filled a cell as if nothing
  burned while it did, so a flare burned slower at longer steps: magnesium's crucible, ten seconds after its lid was
  back, 1,464 °C at 1/240 s against some 1,432 °C converged.
  - The exchange of a gas the cell's rated reactions burn is solved with that burning over the step, and what comes in
    by it displaces as much of the gas the cell holds, none against its fraction nor past equal (E1).
  - In guided steps the flare's worst reading is 14 resolutions from its converged run (285 before).
  - Magnesium oxide's record moved beyond its resolution, approved by the user: the crucible after the flare 2,893.8 to
    2,911.3 °C. Six others moved within theirs; 72 are the same.

## 0.510.2 (2026-12-15, Stage 498; a flame's light from measured spectra)

- `docs/TDD_498_FLAME_LIGHT.md` (T-BURN-2, R-BURN-1). The picture alone: no instrument's reading, digest or record moves.
  - **A flame's blue is measured**: CH*'s bands, C2*'s Swan bands and CO2*'s continuum, each made ahead from its source's
    constants (`tools/flame_light.py`), in place of Gaussians placed by eye. Mixed as Nori's spectrum of a methane flame
    has them, which they give to within 5 % of its peak.
  - **The inner cone turns with the air**: C2* against CH* by the equivalence ratio (Kojima et al.): violet-blue wide
    open, blue-green as the collar closes. The mantle over it is CO2*'s continuum; a diffusion flame's mostly CH*'s. Each
    as bright as it was.
  - **A flickering flame holds its hue** where yellow soot and blue mantle puff unlike (TDD 314's Open): a ratio for each
    of CIE X, Y and Z in place of one, with no more of a pixel kept.
  - **Potassium's lilac**: its violet pair at its measured share of its red one (Meyerriecks and Kosanke).
  - **Potassium's red is its spectrum's**: single pixels had it deep red and the rest not at all, and with that put right
    it was ten times too bright, as the light's table took its last 65 nm for even. Its colour there is read by the
    nanometre (GAME_SPEC §12.2): by hand 0.330 of the room's red, drawn 0.321, in the truth 0.323.
  - **A metal's flame has no grain**: each line is cut at its whole nanometres, so a pixel has its light exactly
    (between neighbours on the eye metric, potassium's 6.5 to 0.8, sodium's 15.7 to 3.2).
  - **No faint blocks beside a puffing flame**: a light never under nought has no harmonic over twice its mean, and the
    flame's ladders are held to that as they are read.
  - **Copper chloride's blue**: its CuCl bands beside its hydroxide's green, by the chloride the drop held. A drop
    carries its chloride into the flame only with copper; a flame's load in umol counts its metals alone.

## 0.510.1 (2026-12-15, Stage 502; a pair side by side drawn at its frame's cost)

- `docs/TDD_502_SIDE_BY_SIDE_COST.md` (GAME_SPEC §12, §13.20; R-GPU-5). The same picture, sooner.
  - **The experiments shown beside their ideal lab** wait at 120 frames a second or near it: freezing_ideal 13.3 ms to
    7.7, thermometer_ideal 10.6 to 8.4; freezing_point, one screen, 9.6 to 6.8.
  - **A pair's halves are made while the lab's steps run**, as one screen is; they waited for them.
  - **What composing a scene did again at every frame is kept**: the room's wall painted once a view (the labels and
    panels painted with it were thrown away), a wet powder's colours and a suspended crystal's scattering by what they
    are of, a tube's place in the beaker it stands in. Every screen's, not a pair's alone.
  - **A grain over a millimetre scatters as one of a millimetre** (a powder's reflectance within 0.005, at the most
    0.014): a growing crystal's colour was worked out again at each size, 20 ms and more at a time.
  - **The frame's governor is told what a pair costs**: the two screens' composing, passes and painting were in none of
    its counts.

## 0.510.0 (2026-12-15, Stage 510; where every value comes from)

- `docs/TDD_510_PROVENANCE.md` (GAME_SPEC §4.1 "Where a value comes from", §13.7; T-FND-3, part of T-LIC-1; R-GEN-2,
  R-LIC-1). The lab is as it was: no value of the data moves, every digest and record.
  - **One entry a value.** Nine values had two entries in `data/sources.json`, some of them of two classes; the check
    refuses that now.
  - **A fourth class, estimated:** a value with no measurement of its own, taken from something else, with its method and
    the error expected of it. Twenty-eight entries that were called calibrated or design are.
  - **Each source's terms** (`licence`), but a design's: declared open, unread or restricted; one under restricted terms
    says why it is kept. Three are: NIST's spectral lines (the lamps', the flames') and iodine vapour's spectrum.
  - **Thirteen ions' volumes** named the sources Stage 427 had replaced; they name Krumgalz, Pogorelsky and Pitzer.
  - **In play:** `chemdata::Sources`; `chem_tool tables --provenance`; the trust page gives each source's terms, and an
    estimate's method and error; a supply's readout says where the numbers of what it holds come from.
  - Fixed: an experiment's trust page left out its own bench's entry where many benches share one.
  - A branch that adds a measured, calibrated or estimated entry gives it a `licence` (`data_sources` says so).
  - Tests: `native/tests/game/test_provenance.cpp` (four cases); ctests `data_sources_twin`, `chem_tool_provenance`; six
    more corruptions in `data_sources_self_test`.

## 0.506.2 (2026-12-15, Stage 496; what a vessel holds drawn as it was until it moves visibly)

- `docs/TDD_496_DRAWN_UNTIL_SEEN.md` (T-REN-ZOOM-4; GAME_SPEC §12.3 "Drawn as it was until it moves visibly", §18 O43,
  §20; R-GPU-5). The lab is as it was: every digest, record and session, and every probe's reading.
  - **What moved the keys at a close view** was a colour drifting by thousandths of itself and a level creeping by a
    64th of a pixel: neither seen, each colouring every pixel of the vessel again and tracing the light it sends on.
  - **A body's colours** are drawn as they were last drawn until the light's cube root would move by a 200th (0.2 of
    L*), **a liquid's surface** until some part of it has moved a 16th of a pixel: against what is drawn, so a slow drift
    is drawn once it has gone so far (**O43**). The screen's scene alone.
  - Le Chatelier's tubes in their bath, the pixels coloured again: a tenth of what they were settling at 3.8x and 6x, a
    sixth held at 6x. The picture: at most 5 of 8,040 sampled pixels visibly apart, as near the truth as before.
  - **A closer view begins with less of the rays' budget** (§12.3, O34 (f)): a load grown by a quarter or more begins with
    as much less of the budget as it is more. A settled view now leaves the budget whole, and an arrival spent all of it:
    22 ms a frame at 6x for 14 before; 15 with the rule.
  - On the GPU (the M3 Pro), the passes at the whole budget: held at 3.8x 8.4 ms from 19.9, at 2.4x 6.8 from 14.1, settling
    at 6x 16.4 from 24.3. A player's governed frame: 10.1 from 11.8 held at 3.8x, 10.9 from 12.4 at 2.4x, 13.6 from 14.1 at
    6x; at the fit the limits on the rays are lifted where they had no room to be.
  - Measured and left out: an index held the same way (a boiling beaker's index moves visibly at most of its steps).

## 0.506.1 (2026-12-15, Stage 497; the temperature a hot cell may change by in a step)

- `docs/TDD_497_HOT_CELLS.md` (R-CORE-1, pace; GAME_SPEC §3). The guide held any cell whose matter changes to 0.5 K a
  step, whatever its temperature: magnesium's crucible, cooling from 2,900 °C, to 1/190 s.
  - Above 373 K, the hottest cell 0.5 K was calibrated on, the limit grows as T², what makes the same change of 1 / T.
  - Magnesium_oxide at 100x: 12,562 steps → 6,452.
  - Vacuum's last step waits for the popped flask's water to boil back to 100 °C: it ended in the step the stopper
    popped, and its readings fell either side of the flash (109.5 or 100.4 °C).

## 0.506.0 (2026-12-15, Stage 506; the land train's conductor hands over where main's tools change under it)

- `docs/TDD_506_HAND_OVER.md` (T-DEV). No behaviour of the lab changes, and no record does.
  - **A land that changes the conductor's own code** beside a game train no longer stops the tooling lane until that train
    ends: a new conductor takes the free lane at once, the one before ends with its train. Six tooling stages had waited
    so since 12-10, 36 to 131 minutes each.

## 0.505.2 (2026-12-15, Stage 504; the refractometer reads by its lab's table)

- `docs/TDD_504_REFRACTOMETER_BY_TABLE.md` (GAME_SPEC §13 "A lab's tables"; T-FND-2, R-PACK-2; an Open item of Stage
  478 closed). The lab is as it was on the build's tables: every digest and record.
  - The refractometer takes a liquid's index and a solute's molar refraction from its lab's table's media, not the
    build's: a species a table set adds is read by its own numbers. Before, such a liquid read as water and such a
    solute added nothing.
  - The lint `game_tables` has no exception left (`PENDING`).
  - Test: `native/tests/game/test_table_set.cpp` (one case, on a set with a liquid and a solute of its own).

## 0.505.1 (2026-12-15, Stage 494; a pixel's record carried through a change elsewhere in its vessel: measured, dropped)

- `docs/TDD_494_CONTENT_CARRIED.md` (GAME_SPEC §12.3; R-GPU-5). Findings only: the game is as it was. A pixel whose
  vessel's contents changed on rows its rays do not cross was carried as it stood, not read again. On its own base it
  took bell_jar's waiting from 16.8 to 12.6 ms; merged with main's later stages (465 to 495), a player's frames are the
  same with it and without (bell_jar 8.9 and 8.3 ms, siphon 6.8 and 7.1, within the turns' spread). Dropped by the user.
  - `kept: through the play ... (Stage 33)` failed on the Mac since main's later stages, by one pixel whose first
    four points come a turn earlier with beams kept than without: the case's bound now holds pixels with as many
    points in both, and every pixel to what an eye sees.

## 0.505.0 (2026-12-15, Stage 505; the flame fields are solved once, for GitHub's builds too)

- `docs/TDD_505_FLAMES_SHARED.md` (T-DEV). No behaviour of the lab changes, no record and no flame does.
  - **A change to the flame solver** is solved once: its rungs go into a store in the repository
    (`refs/store/flame-rungs`) before a branch's gate, a remote run or a land asks GitHub to build them, and every build
    there takes them from it in two seconds. 25 builds had solved the last two changes again in 18 hours, 521 minutes
    of it, and a train that took 23 minutes took 76.

## 0.503.1 (2026-12-14, Stage 483; the spirit lamp's flame: its heat over the step, its zone passing)

- `docs/TDD_483_COMBUSTION_FLAME.md` (R-CORE-1, pace; GAME_SPEC §5, §13). Combustion held every step at 1/240 s: the
  lamp's zone, 0.028 J/K burning 83 W, its hidden heat 1.29 of its limit at the least step. Two splits of the step
  made the zone's and the wick's state the step's own:
  - **A rated reaction's heat over the step, in a passing cell**: the heat solve starts a passing cell at its
    temperature without what its rated reactions released in the step, and takes that heat as a source over it (it
    was all at the start: the flask under the lamp read 1.36 resolutions cooler at 1/30 s than at 1/240 s; 0.785 now).
    A cell the guide measures keeps it at the start: taken over the step everywhere, six experiments' records moved
    past their resolution, none nearer its converged run.
  - **A spirit burner's zone and wick top are passing cells**: the wick's top boils its step's fuel at once, 739 K at
    1/240 s and 594 K at 1/60 s; the guide measures what they heat and burn, not them.
  - The air its plume entrains, calibrated to ethanol's adiabatic flame temperature, is set again without the split it
    made up for: 0.000898 → 0.000918 mol/s, 2196.09 K.
  - Combustion at 100x: 27,789 steps → 7,438, its worst sample 24.6 → 68.4 lab s a CPU s; its record and combustion_ideal's made again (within 0.771 of a resolution), every other golden the same. The new converge case
    (`data/converge/combustion.json`): guided, 50,397 steps → 12,655, within 0.299 resolutions of 1/240 s.

## 0.503.0 (2026-12-15, Stage 503; a merge's records are checked before they are made again)

- `docs/TDD_503_RECORDS_CHECKED_FIRST.md` (T-DEV). No behaviour of the lab changes, and no record does.
  - **An experiment whose records both sides of a merge touched** has its record, readings, points, pace floor and time
    taken whole from the side that moved it, and checked on the merged build; they are made again only where a digest
    differs. Eight of the last eleven remakes of alum's on the trains (12 to 41 minutes each, CI's run started over)
    had made main's record again, digest for digest.

## 0.501.0 (2026-12-15, Stage 501; a run beside a train takes three shards while the runners allow it)

- `docs/TDD_501_SHARE_BY_RUNNING.md` (T-DEV). No behaviour of the lab changes, and no record does.
  - **CI's runs beside a land train** run up to three shards at once while the other runs' jobs that really run are
    eleven at most, not one: shards a run's own share holds back were counted as runners taken, so 111 of 171 branch
    gates ran one shard at a time, and one verification of main took 8 hours with runners idle.

## 0.499.4 (2026-12-14, Stage 495; a frame's work under one budget)

- `docs/TDD_495_WORK_UNDER_ONE_BUDGET.md` (T-REN-ZOOM-3; GAME_SPEC §12.3 "A frame's work under one budget", §18 O41
  and O42, §20; R-GPU-5; the zoom track's second decision, approved 2026-12-14: behind its budget a changing vessel's
  pixels update a few frames late instead of the frame running long). The lab is as it was: every digest, record and
  session; the CPU's frames take neither rule unless asked. **On the GPU, a close view of a changing vessel costs
  what the rays' budget allows, not what its pixels are.**
  - **Measured first** (TDD §1, §2). At the five limits the frame of the tubes in their bath at 6x is the lean pass
    (14 ms of 24) and the corrections (11): the bath's pixels coloured again at each step of the lab, 60 ns each,
    which nothing budgeted. Turns scattered pixel by pixel saved nothing (a pass's group of 2 by 32 pixels runs as
    long as its slowest); a pixel that waits with its whole group costs a hundredth of one coloured.
  - **An idle step is not taken.** A pixel waiting for its corrections, its content as it was, was stepped at every
    frame to find that it was not its tile's turn for a batch. The step is skipped (`step_idle`), what it asks still
    asked; the frames are the same, value for value (**O41**).
  - **A changed pixel is coloured again on its tile's turn.** One whose content changed while its kept record is its
    own for the shape it looks through waits its tile's turn (`colour_waits`, `colour_turn`), the stride the
    budget's (`colour_stride`: two points a pixel against three quarters of the rays' budget, a power of two, eight
    at most; by the count kept of them from frame to frame). No pixel waits eight frames, and at rest each shows
    what it shows with no turns (**O42**). A waiting pixel carries its record through each change of what lies in
    its vessel, as its step would (O12 with turns: a record that missed a change was traced again). The corrections' budget is less by the colouring's part
    (`colour_points`): the governor's one number reaches the colouring, the beams traced and the corrections.
  - **The passes' groups lie on the screen's tiles**, so a tile's turn is a group's.
  - **On the GPU** (the M3 Pro, a player's governed frame, mean ms; the stage against both rules off): the tubes in
    their bath held at 6x 12.3 from 20.2, arriving there 12.3 from 20.0, held at 3.8x 10.3 from 16.3; at the fit 7.9
    and 7.9 (TDD §3).
  - What it gives up: a changing vessel seen close shows its content up to seven frames behind, tile by tile
    (§20 `picture_waits_turn`, new). `LAB_COLOUR_TURNS=0`, `LAB_IDLE_SKIP=0`: each off, a timing's.
  - Tests: `native/tests/game/test_work.cpp` (six cases: the stride's arithmetic, O41 and its self-test, O42 and its
    self-test, O12 and O42 through the tubes seen close). `chem_tool study pass --idle --turns --rays POINTS`. `tools/shader_budget.json`, `pass_budget.json`
    written again (five functions; the exposure's pass keeps the count).

## 0.499.3 (2026-12-14, Stage 478; tables loaded in play: the data's reader a library, a lab opened on a set read while the program runs)

- `docs/TDD_478_TABLES_IN_PLAY.md` (GAME_SPEC §4.1 "A table set", §13 "A lab's tables", §14; T-FND-2, R-PACK-2). The
  lab is as it was on the build's tables: every session digest for digest, every golden record as it was.
  - **One reader** (`native/tables`, `chemdata::load_tables`): what `chem_datagen` read, refused and derived is a
    library, used at build and in play; `chem_datagen` prints its output. Files reach it by name (a folder, a host's
    texts).
  - **A table carries what goes with it**: what its species do to light (`SpeciesTable::media()`), its electrodes
    (`SpeciesTable::electrodes()`), its names (owned); a reaction its texts. The kernel's circuit and the lab's scene,
    spectrophotometer, kinds and notices read them by the table they work on (ctest `game_tables`, extended).
  - **Through the C API**: `cg_tables_new`, `cg_tables_add`, `cg_tables_load`, `cg_lab_open_on`; `chem_tool run|bench
    --tables DIR`.
  - **Test.** The data's files read in play are the build's tables to the bit (every species, the solution model, the
    reactions, the electrodes, the media); both sessions play on such a set digest for digest with their records; a
    set with two gases and an equilibrium the build does not have (N2O4 and NO2) runs in a lab to its own K within
    1e-6.
  - **What moved**: the reader computes with `chem::portable` in place of libm, so a set is the same on every
    platform: 735 of the 287,855 embedded optical numbers by at most two units in their last place (3.9e-16). No
    digest, reading or golden moved.
  - **Open**: a set a lab is opened on holds the build's species first and in order, or the lab refuses it (the lab
    names 46 places by the build's index: T-FND-4); the named optics, the observer and the flow law stay the build's; no screen opens on a set yet
    (T-PACK-2, T-PACK-13).

## 0.499.2 (2026-12-14, Stage 474; a column read by height: a pipette draws where its tip stands, an Abbe refractometer and a density meter read the sample, a spun gradient kept when its rotor stops)

- `docs/TDD_474_COLUMN_READ_BY_HEIGHT.md` (GAME_SPEC §13 `fill` at a height, `sample`, refractometer, density meter,
  §6 "A profile keeps its field", §18 DR1, SD3, §20; T-SEP-4, R-SEP-5, R-SEP-6). The lab is as it was on every
  bench: every session digest for digest.
  - **A draw by height**: `fill`'s `at_mm`, the tip's height over the vessel's floor. A slab of the contents centred
    on the tip, as long as the sample: each layer's share of it by its profile there (Stage 444's), the sinking
    solids by the cloud's and the bed's shares (Stage 316's). On the screen an empty pipette carried over a vessel
    shows its tip's height in mm and draws there when it is put down. Invariant DR1.
  - **An Abbe refractometer** (ATAGO NAR-1T: nD 1.3000–1.7000, read to 1e-4, ±2e-4, its prisms at 20 °C) and **a
    density meter** (Anton Paar DMA 35: 0–3 g/cm³ to 1e-4, ±1e-3, its sample's temperature to 0.1 °C): `sample`
    (from a vessel, at a height or from the top), `empty` (onto the tray, or into a vessel). Each holds its sample in
    a sealed cell of its own. Gated at their sources: water and the CRC's sodium chloride solutions at 20 °C.
  - **A profile keeps its field**: a column holds the field its profiles formed in before the one it is in, and the
    profile read relaxes from it by Mason and Weaver's transient; a tube spun for a day and stopped is still graded.
    Invariant SD3.
  - **`settle_or_spin`** (year 1): copper hydroxide brought out in two tubes, one spun, one left to stand; the liquid
    over each read on the density meter and the refractometer.

## 0.499.1 (2026-12-15, Stage 488; converged flames)

- `docs/TDD_488_CONVERGED_FLAMES.md` (T-BURN-1, R-BURN-1). The picture alone: no instrument's reading moves.
  - **The study** (`tools/flame_study.py`: each variant's rungs solved on the runners, a rung a shard; `chem_flamegen`
    says each rung's time and Roper's height): 6, 8 and 10 cells a bore's radius, settled 0.3 or 0.8 s, averaged 0.4
    or 1.0 s. A finer grid moves the heights by a few per cent and makes a lazy flame's puffs no more regular (they
    are chaotic); a longer average makes them regular: 0.57 to 0.98 of four of the five lazy rungs' fluctuation held
    by their first harmonics (0.10 to 0.96 before).
  - **The flames were never short.** Roper's correlation is a luminous height; Sunderland et al. (Combust. Flame
    116, 1999) measured the stoichiometric one at 0.73 of it, where the solver's are. `data/flame.json` "checks":
    two methane jets at their conditions, solved with the ladders and held within 15 % of their L = 0.129 d Re; the
    Bunsen's ladder held within a quarter of 0.73 of Roper's (was within 35 % of Roper's).
  - **Settled 0.8 s, averaged 1.0 s** (were 0.3 and 0.4): the ladders solved on the runners (`make flame-fields`).
  - **The solver's step held stable.** Its diffusion is explicit and its step was the flow's alone: on a small bore's
    cells (the jets', the spirit's wick) past the stable limit. Now at most 0.9 h^2 / 4D at the flame's temperature;
    the Bunsen's rungs are as they were, the jets' heights 11 % short and 9 % long of the measured, and the spirit
    burner's tall flames, its "noise" before, cycle at 11 to 13 Hz.
  - **A cycle is what repeats.** The solver keeps a cycle wherever it finds one (a rise counted after a dip: the
    nearly closed Bunsen read at twice its rate before); a rung is drawn puffing where its first three harmonics hold
    `cycle_held` (0.4) of its fluctuation (was: its frequency within 0.3 of Cetegen and Ahmed's), each burner at the
    mean of its puffing rungs' frequencies. The spirit burner's tall flame flickers.
  - **The roadmap's lighting stage written in two parts** (the user's scope, 2026-12-15; `docs/roadmap/BURNERS.md`
    T-BURN-12a, 12b): reflections that reach things of their own layer; then flames as light sources.

## 0.499.0 (2026-12-15, Stage 499; every way onto a train asks the branch's gate; a failed build ends a train)

- `docs/TDD_499_ONE_WAY_ABOARD.md` (T-DEV). No behaviour of the lab changes, and no record does.
  - **A branch whose own gate is red boards no train, whichever way it would**: a stacked train asks as the first does;
    a branch that would share a train waits while GitHub does not answer (an hour at most); a train that failed
    leaves out those red by now before anything is searched or halved.
  - **A build's or the Godot job's failure is the verdict at once**: a branch's gate is red then, its shards still
    running, and a train's run is ended. Before, stage-474 (no `<cmath>`), red at 20:19, failed trains until 00:35.

## 0.493.0 (2026-12-14, Stage 493; a train failed on its build leaves out the branch that brought the error)

- `docs/TDD_493_BUILD_CULPRIT.md` (T-DEV). No behaviour of the lab changes, and no record does.
  - **A train that failed on its build** (CI's build or Godot job) reads the compiler's errors from the failed jobs'
    logs, matches the files they name to the branch whose merge changed them (where two did, `git blame` of the lines
    in error says whose commits wrote them), and leaves that branch out; the rest make a train again at once. Before,
    it was halved: train 5123dd02b's six branches waited some three more CI rounds for stage-474's missing `<cmath>`.
  - None named, or no single branch: halved as before.

## 0.492.6 (2026-12-14, Stage 487; what is held up coloured by its own solids)

- `docs/TDD_487_CLOUD_COLOUR.md` (GAME_SPEC §11 "A sediment's strata coloured", §20; T-LIQ-20's follow-on, TDD 476's
  Open; the user's choice). **A change of the picture**: no reading, digest or record moves.
  - **The haze and the flocs their own solids' colour**: each solid's amount less what the strata hold of it, mixed as
    a stratum is; every layer that is none of it the sediment takes it, in the pass and the truth alike. Copper
    hydroxide made over copper oxide: its cloud blue (0.52, 0.71 green and blue in the truth), not the mix's grey
    (0.29, 0.38). A cloud of the whole's mix is drawn to the bit as before.

## 0.492.5 (2026-12-14, Stage 491; a flame's dark path darkens only the path's own layers)

- `docs/TDD_491_FLAME_DARK_LAYERS.md` (main's verification at 49e053829: `iodine_lab.6` under ASan). `path_without`
  (Stage 314) darkened all four of a pixel's layers, one past its count unset (on the CPU, the stack's numbers: a body
  past the scene's table). Now only its own. No behaviour or picture changes.

## 0.492.4 (2026-12-14, Stage 484; the limits on a ray lifted while the frame holds)

- `docs/TDD_484_LIMITS_BY_THE_FRAME.md` (T-REN-ZOOM-2; GAME_SPEC §12.3 "Lifted while the frame holds", §18 O40, §20;
  R-GPU-5, R-GPU-1; the user's ask, 2026-12-14: the limits turned on and off by the frame rate, as the passes are
  shown while others compile). The lab is as it was: every digest, record and session; the CPU's frames and the truth
  are the picture with none, as they were. **The picture on the GPU is drawn with as few of Stage 465's five limits
  as its frame affords.**
  - **Levels.** Level 0 is Stage 465's five. Level 1 lifts the meetings (sixteen a body, four turnings back), 2 the
    branch inside a vessel, 3 the four wavelengths, 4 the one-way pixels' corrections: the picture with none. The
    order is by what lifting shows for what it costs (TDD 465 §3).
  - **The limits are a frame's values.** The host gives every pass the level's five numbers in its parameters (bits
    of the push constant's `plain`: no byte more), and the per-pixel source reads each where it read a define: one
    compiled pass draws every level, and a change of level compiles nothing. Against constants: 2 to 4 % of a heavy
    frame (0.6 to 0.8 ms of 25 on the tubes at 6x), nothing measurable at the fit; the cold compile as it was (38 s).
  - **`lab::Detail`** (`lab/governor.hpp`, engine-free, beside the rays' governor) sets the level from each frame's
    time, its CPU's part, whether the rays' budget is whole, and the pixels read by rays. A kept frame shows no room
    under the target (a display hands out whole refreshes), so a lift is a trial: after half a second of kept frames
    the level goes up through every step not known to fail under this load (a light bench is at the picture with none
    in one lift); frames missed bring it down by what they missed by, each step passed is tried alone after, and a
    lift taken back waits four times as long (to a minute) under that load. Frames missed under a load come by itself
    (a closer view, a pour) are not a lift's: no wait grows. Frames are missed where the last ten fell a refresh and
    a quarter behind: a display's pacing (a late frame the next makes up) and one slow frame are no trend. At level
    0 the rays' governor answers, as before; while the level is over 0 its budget is left whole.
  - **A lift's pixels are traced again**: the lifts' tag is in a refracting pixel's shape key (in turns where they
    are many, Stage 464). **A lowering traces nothing again**: on the CPU the bottle lowered at 6x keeps the better
    picture (1 sampled pixel visibly apart from the picture with none, where level 0's own has 15) and traces no more
    rays.
  - **O40** (`lab::check_detail`, GAME_SPEC §18): on GPUs made of a frame's cost at each level, with whole refreshes
    and without, nine frames in ten keep the target where level 0 does, the mean level is within half a level of the
    highest that keeps it, and a steady load makes no more than two lifts in a minute and a half. Self-tested.
  - C API: `cg_ui_frame_detail`, `cg_ui_ray_limits` (`cg_ray_limits`), `CG_RAY_LEVELS`. `chem_tool study pass --limits
    --level N --lift MARK --lower MARK`. `make pass-times` and a play's report say each mark's level
    (`LAB_PLAY_LEVELS`). `make run FULL=1` is the picture with none at every level, as it was.
  - **On the GPU** (a player's frame, a paced window; free, the five pinned, none pinned, ms): a bottle held at the
    fit, at 1.6x and at 2.4x is the picture with none at the five's frame (8.9, 8.9, 8.9), at 3.8x at level 2 (9.4,
    9.0, 9.3), at 6x the five (8.9, 9.2, 10.5); the cost play settled, carried and stirred the picture with none at
    8.3; the pour, the nested vessels seen close and the tubes in their bath at every view stay at the five (the tubes
    held at 6x 20.4, 21.7, 41.5). A view arrived at with a level lifted costs its arrival more than the five's (the
    bottle at 2.4x 9.2 where 8.3; none 13.8); a new load is explored once (the tubes at the fit: five changes of level
    in a second and a half, then a trial after 2, 8, 32 and 60 s).
  - **Open** (TDD §6): the load is the vessels' area on the screen, which a pour or a boil does not show (a step that
    failed while it lasted keeps its longer wait after, a minute at the most); one run of the limits' study in
    sixteen that differed and was not found again.

## 0.492.3 (2026-12-14, Stage 482; a sediment poured from its top, settled graded)

- `docs/TDD_482_SEDIMENT_STRATA.md` (GAME_SPEC §11 "A sediment poured from its top, settled graded", §20; T-LIQ-20
  part 3; the user's choices: graded by fall speed, one cell with the strata following it).
  - **Poured from the top**: a hand's pour runs a sediment of more than one solid from its top deposit down (a drain
    may take each solid by itself, `Edge::solids_from`; saved where given): malachite tipped on copper oxide leaves
    before the oxide, dry or after the water.
  - **Graded settling**: what settles out of a liquid arrives by each solid's flux (its volume held up times its own
    fall), so coarse copper oxide stirred up with fine malachite lies under it; two deposits of the same solids in
    shares more than a quarter apart are two; past eight deposits the two least neighbours join.

## 0.492.2 (2026-12-14, Stage 481; a flame's rung kept by what it is made of)

- `docs/TDD_481_FLAME_SOLVE_KEYS.md` (T-BURN-0). Tooling: the flame fields are the same bytes (`0861f61c…`); no
  digest, record or session moves.
  - **Why.** Stage 354 kept the generator's whole output by its objects: since 2026-12-10 the cache here held four
    entries under four keys, all the same bytes. The solver shared its file with the lab's reading of the fields (and
    the optics' headers), embedded the whole of `data/flame.json`, and was one key for all 44 rungs. T-BURN-1's
    finer, longer solve is some six times the work: past this machine's five minutes.
  - **The solver apart** (`lab/flame_solve.hpp`, `flame_solve.cpp`): given its data (`Data`, `data_of`), it includes
    nothing of the lab's but the portable math.
  - **A rung's key is what it is made of**: the solver's source text, every value of `data/flame.json` it read, its
    burner, parameter and floor; no system, compiler or object. A change of a flame's look or of its metals' lines
    solves nothing; a rung added is the only one solved. Linux solves the same bytes as this Mac (measured), so a
    rung a runner solved serves here.
  - **`make flame-fields`**: the rungs the cache lacks solved on GitHub's runners, a column a shard, and kept here.
  - ctest `flamegen_self_test`; `tools/gen_cache.py` saves CI's cache where a build added a rung.

## 0.492.1 (2026-12-14, Stage 476; each stratum of a sediment its own solids and colour)

- `docs/TDD_476_STRATA_COLOURS.md` (GAME_SPEC §11 "A sediment's strata coloured", §20; T-LIQ-20 part 2; the user's
  choices: picture only, bands by height). **A change of the picture**: no reading, digest or record moves.
  - **Each deposit its own solids** (saved, not digested): what newly lies is made of what was held up; a solid that
    leaves goes from the deposits holding it, from the top; where nothing is held up, a solid made from another lies
    where that one was (copper hydroxide heated to oxide: a black layer where the blue one was).
  - **Drawn by them**: the level's deposits are bands by height (each its own solids' colour, its top the level that
    holds its bulk and those under it), the pile its points'; a ray ending in the sediment takes the colour of the
    band or pile it ended in, in the pass and the truth alike. Copper oxide under copper hydroxide's rain: a black
    heap in a blue band.

## 0.492.0 (2026-12-14, Stage 492; a train keeps its own Version line where a branch's merge meets it)

- `docs/TDD_492_VERSION_LINE_SETTLED.md` (T-DEV). No behaviour of the lab changes, and no record does.
  - **A merge into a train that stops on GAME_SPEC.md's Version line alone** keeps the train's line and goes on: the
    train writes it again for each stage it versions. Before, a branch that merged main while the other lane's train
    ran (main's line newer than that train's) was left out of the train stacked on it: Stage 491, twice.

## 0.489.2 (2026-12-14, Stage 473; a sediment as strata: a pile its own size where it arrived)

- `docs/TDD_473_SEDIMENT_STRATA.md` (GAME_SPEC §11 "A sediment as strata", §20; T-LIQ-20; the user's scope: shapes
  first, one colour). **A change of the picture**: no reading, digest or record moves.
  - **A pile its own size**: at its slope its base is no wider than its height over it (a spatula's dose a small cone
    at its repose, not a low one across the floor), clipped by the walls once it reaches them; its apex where its
    grains arrived.
  - **Strata**: a vessel keeps what lies as the deposits it arrived in (saved, not digested): a tip a point where its
    grains are coarse or the vessel dry, a cloud's rain over the floor, growth in place; losses from the top down.
    Drawn as a level and one pile: rain at a slope drapes a pile, a sludge's buries it.

## 0.489.1 (2026-12-14, Stage 465; the zoom's cost measured, and the picture drawn with five limits on a ray)

- `docs/TDD_465_ZOOM_MEASURED.md` (T-REN-ZOOM-1; GAME_SPEC §12.3 "The limits the picture is drawn with", §20; R-GPU-5;
  the user's ask and choice). The lab is as it was: every digest, record and session. **The picture on the GPU is
  drawn with five limits on a ray** (below); the CPU's frames and the truth are the picture with none, as they were
  (`make pass-ab BASE=main` the same bits).
  - **Why.** Zooming into a vessel drops the frame rate and leaves the picture grainy. Measured (the GPU's own frame,
    the governor off): Le Chatelier's tubes in their bath 10.7 ms at the fit, 37 at 2.4x, 61 at 6x; a bottle that does
    not change 5.5 to 6 ms held at any view, but 22 ms arriving at 6x and 19 settling. The work follows the vessels'
    area on the screen: a changing vessel never settles (9 % of the screen's pixels read every frame at 6x), and
    every refracting pixel asks its corrections whether its rays part or not.
  - **Two plays that zoom** (`data/plays/zoom.json`, `zoom_beaker.json`: the fit and four closer views, each arrived
    at, settled and held), and `chem_tool study retrace --play FILE --after N` (the frames a view takes to settle).
  - **Seven limits on a ray as a study's knobs**, off unless asked in the environment (`LAB_TRACE_MOST` of Stage 221,
    `LAB_TRACE_TURNS`, `LAB_BENT_MOST`, `LAB_MEMBERS_BENT`, `LAB_LEGS`, `LAB_NODES`, `LAB_ONE_WAY`), on the GPU (a define
    before a pass's source) and on the CPU (`chem_tool study pass --limits`: a third build of the source, the
    headless host's own). `make pass-times WITH='LAB_LEGS=2 ...' SHOTS=dir OUT=name` times each as a version and keeps
    its pictures; `tools/limits_page.py` sets each beside today's (`build/limits/index.html`).
  - **What each spares** (the tubes at 6x, of 61.4 ms): no branch inside a vessel 26 %, one wavelength a ray 32 %, no
    ray turned back inside a body 20 %, four meetings a body 6 %, the four together 55 % (27 ms) with pictures close
    to today's; a one-way pixel asking nothing 10 % there, a third at 2.4x, and the bottle's settling from 19 to 5 ms.
    What stands in a vessel drawn flat spares 44 % and loses its glass; traced alone, 11 %. "One vessel bends a ray"
    spares nothing on a bench. No set holds 8.33 ms on the tubes at 6x (20.7 ms with all five): the rest is the
    changing picture's own, the track's later stages'.
  - **A coarse lattice with the rays' geometry interpolated** was studied (`test_grid.cpp`, `LAB_GRID_STUDY`): a lone
    bottle at 6x fills 78 to 88 % of its blocks of 4, tubes in a bath 13 to 30 %. Dropped from the track.
  - **The user's choice (2026-12-14): every limit shown is acceptable but the inner vessels drawn flat.** The five
    that gain are the host's defaults: no branch inside a vessel, one wavelength a ray (a prism's and a grating's
    keep four), no ray turned back inside a body, four meetings a body, no corrections for a pixel whose rays go one
    way. `make run FULL=1` (and `make pass-times FULL=1`) is the picture with none; the screenshots' `O4` is taken so.
    On the study's thirteen plays the five move under 1 % of the sampled pixels visibly (the most 0.7 %), and the
    tracer's work is 0.42 to 0.87 of what it was. ctest `pass_limits` holds the game's limits, read from the host's
    file, within 10 of a thousand pixels of the frames with none.
  - **The game as it is now, on the GPU, against `FULL`** (each pass waited for): the tubes in their bath held at 6x
    24.6 ms where 62.1 (19.4 where 40.5 governed, a player's frame), at 2.4x 12.5 where 38.3, at the fit 8.7 where
    11.0; mercury in a beaker, close, 6.0 where 24.2; the pour and the rest after it as they were (19 and 21 ms). The
    frame still grows with the view. The passes' cold compile is main's (37 s, 40 s).
  - **A branch not walked crosses its vessel as the ray did**, then shows the wall's light at the pixel: with the
    wall's light alone, mercury behind glass showed grey (3 % of that play's pixels visibly apart; 0.5 % now).
  - §20: `picture_ray_limits` (new). `tools/shader_budget.json` (+1.0 % lines, 3 functions: the taken limits' blocks
    counted, their `#else` not) and `tools/pass_budget.json` (+1.3 to 1.7 % instructions) rewritten.
  - Next (TDD §11, the user's ask): the limits lifted while the frame holds, by the governor.
  - Open: the bench's infrared mark in single precision differs from run to run on main (`study pass`, §7).
    The screenshots' `O4` is over its record on main's own pass since a354cee6 (the pour panel 17 to 20 visibly off
    where 16 are recorded, the boiling flask 7 to 8 where 2), with the limits unasked as with them: not re-recorded
    here (§7).

## 0.489.0 (2026-12-14, Stage 489; a branch that rides alone boards at once)

- `docs/TDD_489_ALONE_BOARDS.md` (T-DEV). No behaviour of the lab changes, and no record does.
  - **Alone, at once:** a queued branch that would ride a train alone boards with no commit gate asked or waited for:
    its train's full gate holds all a commit gate would. Stage 477's land waited 57 minutes for its own gate.
  - **Beside others, as before:** a branch no gate judges has its gate asked and waits for it (Stage 447); while a
    train runs, the gates of the branches queued behind it are asked, so they run beside it.
  - `make land` no longer asks the gate; the conductor does, knowing who else boards.

## 0.486.0 (2026-12-14, Stage 486; CI's cost counts only the jobs a runner ran)

- `docs/TDD_486_JOBS_A_RUNNER_RAN.md` (T-DEV). No behaviour of the lab changes, and no record does.
  - **`tools/ci.py usage` and the KPI** count a job's minutes only where a runner ran it. A job that waited in a
    concurrency group and was replaced (main's gate behind the one before it, a remote run) has a start and an end
    but cost nothing: 35.9 runner-hours in the 72 hours to 2026-12-14.
  - **The KPI over those 72 hours:** 2.332 → 1.879 hours wasted per landed stage; CI that bought nothing 61.0 → 30.1
    runner-hours (main's 17.7 → 0, remote's 13.0 → 0.2). The measure corrected, not the cycle made faster.
  - TDD 477's 477.1 corrected: GitHub took a branch's gate before the land.

## 0.480.2 (2026-12-14, Stage 479; a solid a rated reaction makes, by its cell)

- `docs/TDD_479_SOLID_BY_ITS_CELL.md` (R-CORE-1, pace). The guide holds a rated reaction's driver to 2 % of itself a
  step, counted by how much of a species the step's extent was (Stage 175). A solid of the reaction is now measured
  by a hundredth of its cell at least, as a liquid's trace is (Stage 256), but the grains a surface law grows on or
  wears away. Alum heated in its crucible: its trihydrate, made from nothing by a first order as the crucible warmed,
  grew by the driver's share a step and held every step of the warming (201 steps a sample of 10 s, 87 now). At
  100x: hydrate 2,689 → 2,137 steps, carbonate 2,533 → 2,237, alum's heating 2,201 → 1,971. Four golden records
  moved within their resolutions (hydrate 0.644 the most); every converge case as it was or nearer (freezing_point
  2 → 1.35).

## 0.480.1 (2026-12-14, Stage 464; pixels whose kept record moved traced again in turns on the GPU)

- `docs/TDD_464_MOVED_IN_TURNS.md` (R-GPU-5; the user's approval, a change of the GPU's picture). A census of every
  experiment on main ranked freezing_point's waiting the heaviest mark (18.6 ms, 54 fps): its two test tubes' ice grows
  a fifth of a pixel a frame, and some 15,000 pixels traced their beams again every frame, work the rays' budget does
  not hold.
  - **On the GPU, a pixel whose own kept record no longer holds** (what its rays found moved: shape, rows, a light) is
    traced again at most 4,096 a frame and at least one frame in four; the rest show what they showed, at most three
    frames behind. A restart, a new exposure, a pixel newly covered, a panned view and a sensor's display are stepped
    at once. The CPU's frames never take turns: no digest, golden or record moves.
  - freezing_point's waiting, a player's mean frame turn about: 19.8-20.6 ms to 15.1-15.3 (66 fps); its full pass
    waited 30.9 ms to 10.2. Bell_jar's waiting 4-8 % shorter; siphon's (its corrections) as it was.
  - Drawn coarser (the heap and the contents to a quarter pixel) gained nothing: 238 beams traced again a frame to 204.

## 0.480.0 (2026-12-14, Stage 480; the burners and torches track written down)

- `docs/TDD_480_BURNERS_TRACK.md` (the user's approval). The track T-BURN (`docs/roadmap/BURNERS.md` §6 to §8,
  R-BURN-1 to R-BURN-4, source U9), from the user's ask for flames that look better and burners and torches more
  realistic and more of them:
  - **The looks first:** the flame generator's output cached by its inputs (T-BURN-0), converged flames (T-BURN-1),
    a flame's light from measured chemiluminescence spectra (T-BURN-2).
  - **A Bunsen that burns its gas** (T-BURN-3): today's Bunsen is a reservoir at 1927 C; it is to burn methane from
    the tap with its air, its products into the room, its heat by a measured impingement, the reservoir kept as a
    knob's ideal limit. The Bunsen benches' records move, with the user's approval.
  - **Then:** gas and air apart (T-BURN-4), a flame's limits (T-BURN-5), soot modelled and soot on what a flame
    touches (T-BURN-6, 7), fuels and a gas cartridge (T-BURN-8), a Meker (T-BURN-9), a safety burner (T-BURN-10), a
    flame against what it meets (T-BURN-11), a flame lighting what is around it (T-BURN-12), torches (T-BURN-13).
    Glass working is a track of its own (T-GLASS).

  Docs only: no digest, record or session moves.

## 0.477.0 (2026-12-14, Stage 477; a branch's gate when asked, not on every push)

- `docs/TDD_477_GATE_WHEN_ASKED.md` (T-DEV; the user: "Cut the push gates"). No behaviour of the lab changes, and no
  record does.
  - **`stage.yml` runs when asked**, never on a push: `make land` and the conductor ask it of a queued tip that no gate
    judges and hold the branch while it runs; `make play-ready` asks it beside the user's look; `make remote-check`
    (no filter) asks it and waits; `tools/commit_gate.py ask` alone. A push is a backup and costs nothing.
  - **Why:** 2026-12-12 to 14, 270 pushes ran 151 gates, 103 runner-hours; each branch's newest gate alone was 32 %.
    A quiet spell of 20 minutes would have kept 74 %.
  - **`LAND_OWN_GATE_WAIT_S` 45 → 90 minutes:** a gate asked at the land runs whole while the branch waits.

## 0.475.1 (2026-12-14, Stage 471; the pinned note at the least step)

- `docs/TDD_471_PINNED_AT_THE_LEAST.md` (R-CORE-1, pace). The guide's pinned note (Stage 178: a cell the heat solve
  foretells may be warmed by 0.025 of its driving difference a step) grows with the step; where it would pass 1 even
  at the lab's least step (1/240 s), no step is there to take, and it holds none. bell_jar's jar, its gas 0.23 J/K
  over the boiling beaker, the steam condensing on its wall at 31 W, held the guide at its least for fifteen seconds:
  its 100x pace 3,721 steps → 2,085, its readings within a resolution of themselves. The demo's condenser, which the
  note was calibrated on, meets it at longer steps and holds as it did.

## 0.475.0 (2026-12-14, Stage 475; solids poured by hand as liquids are: the bar counts them as they stand, the liquids first and then the bed, the stream a liquid's)

- `docs/TDD_475_SOLID_POURS.md` (GAME_SPEC §13 To a mark, A hand's pace, decanting; §12.3 a powder's stream; §20
  `sediment_one_bed`). **A behaviour change**, the user's request (2026-12-14: "Solids should be pourable just like
  liquids").
  - **The bar counts solids as they stand** (`ItemView::held_ml`, `bed_ml`): a vessel's settled solids are a bed at
    the bar's foot, gaps and all, in their sediment's colour, its liquids over it; a dry powder its heap. A vessel
    with no solids is as it was, bit for bit.
  - **One hand for anything**: a powder, dry or under its liquid, has the bar, the target, the five-second plan and
    the let-go of a liquid (`pour_tilt` searches the rate as it stands); the powder's slow pace of its own is gone.
  - **The liquids first, then the bed**: settled solids run over the lip only while none of the liquid does.
  - **A powder's stream** leaves the lip along a liquid's path, as wide as it runs, its grains a cloud through it.

## 0.472.4 (2026-12-14, Stage 457; a thin haze by two fluxes, a powder darker under a liquid)

- `docs/TDD_457_THIN_HAZE.md` (GAME_SPEC §11 "A thin haze and a wet powder", §20; T-LIQ-19, narrowed by the user at
  Stage 316's sixth look). **A change of the picture**: no reading of an instrument moves.
  - **Two fluxes**: a haze's light is Kubelka and Munk's slab over its depth, its grains' deep reflectance their row:
    a thin haze its grains' own light, paler than a heap of them (`4r/(1 + r)²` of its haze against r), a deep one
    the row as before, a white one (bubbles) as before. Held to a Monte Carlo slab within 0.11 of the room's light
    (0.04 where τ′ ≤ 0.5), nearer than the old `r · haze` at each depth.
  - **Its depth**: its grains' Mie extinction at 550 nm in the liquid, δ-scaled (Q_ext − g Q_sca), where their index
    is sourced (`data/grains.json`, 14 solids); else the old efficiency of 2.
  - **Wet**: a powder under a liquid scatters less against the liquid's index while it absorbs as much: its row
    darker (copper hydroxide's 0.3 µm grains at a dry 0.5: 0.24 under water). A row placed by eye as its precipitate
    is seen in water (copper hydroxide's, iron(II) hydroxide's, brochantite's) is as placed under water and paler dry.
  - Mie's series (`lab/mie.hpp`), held to Bohren and Huffman's sample, its limits and Zhang and Voss's table.

## 0.472.3 (2026-12-14, Stage 463; a rated reaction through a solution's own balance)

- `docs/TDD_463_BUFFERED_TAKE.md` (GAME_SPEC §7 "Through a solution's own balance"; §3, the guide; R-CORE-1). A rated
  reaction held short, where the step asked more of a species than the cell held, goes on through a fast equilibrium
  of the solution (no gas, no solid) that makes it from a larger store, as one reaction: `2 K⁺ + HSO₄⁻ → K₂SO₄ + H⁺`.
  - **Why.** Potassium sulfate in alum's second ethanol wash took the free sulfate each step, a ten-thousandth of the
    hydrogen sulfate the equilibrium made it again from: it grew by an amount a step, not a second, and the held rule
    kept the guide at 1/240 s for half a minute, half of alum's steps at 100x.
  - **How.** `Simulation::buffered_take`: the combined reaction `a·rated + b·fast` to its own affinity's end, its
    reactants or the rest of the rate's asking, one transform (T1 holds each to its own affinity), counted as its
    parts in the tallies and flows. A phase change (a vapour condensing to a film) is left to its surface.
  - **Test.** Alum's wash grows the same potassium sulfate in two lab seconds at 1/240 s and 1/6 s steps (342.8 and
    343.0 µmol), more than thirteen times the free sulfate. `CHEM_RECORD_ROWS=n`: every moved reading of a check.
  - **Records.** alum beyond its resolutions, approved by the user: the mid-wash pH 1.28 → 0.88 (a step later
    within 1.5 resolutions), the bath's ice 0.34 g more melted (a run 18 s longer), the alum collected 7.005 → 7.028
    g; copper_cycle within; every other experiment digest for digest. Alum's parts at 100x: 12,352 steps → 6,370,
    the wash's worst sample 2,397 → 421.

## 0.472.2 (2026-12-14, Stage 468; a bench centrifuge: tubes spun in a swing-out rotor, their precipitate settling by depth in its field)

- `docs/TDD_468_BENCH_CENTRIFUGE.md` (GAME_SPEC §13 centrifuge, §6 Its field, §11 In a field, §18 CF1, §20; T-SEP-3,
  R-SEP-1, R-SEP-4). The lab is as it was on every bench without one: every session digest for digest.
  - **A bench centrifuge**, the maker's Hettich ROTOFIX 32 A with its swing-out rotor 1619 (`data/centrifuges.json`,
    its operating instructions and data sheet): six places, 500 to 4000 rpm, 2701 × g at its tubes' tip, a run-up of
    22 s to 97 %, a run-down of 25 s, a timer of 1 to 99 min. Its speed a closed form of the time since it started;
    its ramps' ends and its timer's are the step's events.
  - **Held tubes**: with its lid open, `load` holds a centrifuge tube inside (`Place::Held`: off the bench, out of
    view, out of a hand's reach but `unload`); `lid` (locked while it turns), `spin {rpm, seconds?}`, `stop`.
  - **Its field**: before each step each held tube's column takes the rotor's field at the step's mean ω², its bucket
    along the resultant at its middle, linear in depth (CF1); a precipitate's settling reads it, each of Kynch's fronts
    at the field where it stands. Copper hydroxide spun at 4000 rpm is down within 90 s; beside it on the bench 93 %
    is still held up.
  - **Out of balance** it shakes (over 2 g, warned of), and past 10 g its drive cuts out on the way up and it coasts
    to rest: warned, never refused. **Windage** warms its tubes from the mains, (rpm/4000)³ of 0.52 W, calibrated to
    the maker's 10 K in an hour; knob `rotor.windage` (W4).
  - On the screen: its body (grey powder-coated housing, its lid, its display), a tube carried onto it loaded, its
    readout's lid, start and stop, a tube out, its speed and timer. The rig word `spin`, condition `spinning`,
    quantities `rpm` and `rcf`; in the cabinet's instruments.

## 0.472.1 (2026-12-14, Stage 470; a species is its id)

- `docs/TDD_470_SPECIES_BY_ID.md` (T-FND-1, which is T-ORG-1; GAME_SPEC §4.1; R-PACK-2, R-Y2-ORG). The lab is as it
  was: the tables the build generates from `data/` are the same bytes, so every digest, record and session stays.
  - **Every data file names a species one way** (`chemdata::Names`, `chem/formula.hpp`): by its id, or by its formula
    and phase while one species alone has them. A formula two species share is refused with their ids. The 144
    equations stay as they are written; an isomer is named by its id.
  - **Two species may share a formula and a phase** where a `smiles` each, of different constitutions, or a `form`
    tells them apart: ethanol beside dimethyl ether, calcite beside aragonite. With neither, the second is refused.
  - **A structure is a subset of SMILES** (`chem/smiles.hpp`), read at build only and held to the formula's atoms and
    charge. One constitution is one structure however it is written (aromatic or with its double bonds, either
    resonance form). Ten species have theirs: ethanol, acetone, cyclohexane and dodecane with their vapours, acetic
    acid and the acetate ion.
  - **A dissolved species that names no ions is a particle of its own by its id,** an ion with its charge too, and
    `ions` and a `basis` may name it by that id: two isomeric ions are two particles.
  - ctests: `datagen_refuses_ambiguous_species`, `_same_structure`, `_isomer_untold`, `_smiles_not_its_formula`,
    `_smiles_malformed`, `_ion_not_a_particle`; `datagen_takes_isomers`.

## 0.472.0 (2026-12-14, Stage 472; main's long entries every six hours with the sanitizers)

- `docs/TDD_472_LONG_ENTRIES_SIX_HOURLY.md` (T-DEV; the user's choice). The lab is as it was: every digest, record and
  session.
  - **`tools/ci/main_only.txt`'s eight long entries run in verify-main every six hours** (`long (full)`, the release
    tree, by reach), not in main's full gate after every land (some 33 runner-minutes a land). A failure there makes
    main red as the sanitizers' does (`tools/ci.py main_red`).

## 0.469.1 (2026-12-13, Stage 316; a precipitate's flocs: born through its liquid, settling in minutes by Kynch's zones, seen falling)

- `docs/TDD_316_FLOCS.md` (GAME_SPEC §11 A precipitate's flocs, §11 A settling precipitate, seen, §20; the texture
  plan's settling grains; TDD 44's Open "a real precipitate is a cloud of flocs"). **A behaviour change**, the user's
  choice (2026-12-10).
  - **Born held up**: what a vessel's sinking solids gain while it holds a liquid is born through it (a precipitate,
    a powder poured in); what a bench sets out or a lab loads lies; what floats never.
  - **Flocs**: a vessel's fine grains clump by Smoluchowski's Brownian, shear and settling rates into one fractal floc
    size (D 2.2, Kranenburg), capped by the shear (0.995 mm to 30 s⁻¹) or a gel, and fall at Ferguson and Church's
    speed in the liquid's viscosity at its temperature. Calibrated to Guerra et al.'s flocs (1.42 mm/s settling
    together at 100 mg/L), `data/flocs.json`, its gate `measured: a metal hydroxide's flocs`.
  - **Zone settling** (the user's second look: "very much not smooth and abrupt"; their choice): crowded flocs settle
    together, hindered (Richardson and Zaki's `(1 − φ)^4.65`) or as their network drains (Kozeny and Carman), so the
    cloud stands some four minutes, thinning as it clumps, and its top sinks over some 2.5 minutes onto a bulky sludge
    (`Item::bed_share`) that packs over tens of minutes (before, it lay on the floor at once).
  - **Seen**: clear over the settling front, as hazy as it was held up under it; the flocs drawn falling under it on
    Stage 233's lattice at their true size (a body's vec4 11, `FLOCS_DRAWN`).
  - **A haze's light from where it first scatters**: the light a haze turns back crosses its liquid to the mean depth
    of a first scattering (half its chord where thin, a scattering length where thick, `haze_back`), so a cloud in a
    coloured liquid is its own colour, not the liquid's (the user's first look: "nothing changes visually").
  - **Kynch's zones** (the user's fourth look, 2026-12-13: "it just flickers from 1 layer to 3 layers, to 2 layers,
    back to 1, the solids cone grows larger, becomes smaller"; their choice; GAME_SPEC §6 A settling suspension:
    Kynch's zones). Phase 9's column of layer cells parted and merged several times a second, each time moving 3 % of
    the solids between the cloud and the cone. Now a vessel's suspension is three zones in its one liquid cell (a clear
    top, a cloud at one share, a bed: `Item::lying_m3`, `cloud_m3`, `bed_share`, saved and digested), the cloud's top
    sinking at its flocs' speed and the bed's rising by the shock between them; a cloud at its flocs' gel point lies
    as a network, and the bed packs as it drains. Played frame by frame at 1x after the precipitate bench's pour, what
    is held up moves at most 0.024 % of the solids a frame and what lies 0.014 %, never back and forth. A stirrer lifts
    what its work pays for at the mixing efficiency (K3); a stream landing keeps a cloud mixed to the level while it
    holds it all; a pour takes its top slice's solids. The kernel is main's again (no settling between layers), but
    for the stirrers' reservoir below.
  - **A bed's edge steady at any speed of the clock** (the user's fifth look, 2026-12-13: at 0.1x "the size grows
    suddenly and then immediately shrinks back"). A pixel traced again showed its fixed estimate alone for a frame, a
    row off at the bed's edge, every few frames as the bed grew. Now a pixel not yet settled keeps what its corrections
    found at one point's weight through such a change (Stage 440's rule, GAME_SPEC §12.2): a row's most from one frame
    to the next 1.6 % of the light, 10 % before. Two
    things that started the beaker's histories oftener are gone: water's vapour from a hydroxide's dehydration drawn as
    a gas's bubbles (a vapour of the vessel's own liquid condenses in it), and the solids' long-wave row summed in
    float.
  - **A sludge lies level** (the user's sixth look, 2026-12-14: "a clear section both above and below the cloud"): a
    precipitate's sludge was drawn as a dry powder's cone (35°) of its bulk, with clear liquid beside it under the
    cloud and its peak in the cloud; it is drawn level across the floor, its top the bed's front, as it settled
    (`contents::lying`'s `slope`; the lab's pour reads its solids as a heap's, as before). A cloud's colour against its
    sludge's is T-LIQ-19 (Stage 457).
  - **A stir's lift is the stirrer's work** (T2 after Stage 426; the user's choice, 2026-12-12): a stirred column's
    potential energy rises from a reservoir of the stirrers' work (the mains) into gravity's, not out of its liquid's
    heat; a stirrer lifting a powder off a floor no longer lowers the world's entropy. A world with a column has the
    reservoir, so every digest moves.
  - **No black floor**: a thick animated layer's shown-at-the-phase line no longer overflows single precision (inf /
    inf at a mean extinction times chord past 88), and flocs under their liquid's floor are their mean.

## 0.469.0 (2026-12-14, Stage 469; main's sanitizers every six hours, none after each land)

- `docs/TDD_469_SANITIZERS_EVERY_SIX_HOURS.md` (T-DEV; the user's choice). The lab is as it was: every digest, record
  and session.
  - **verify-main runs every six hours where main is unverified** (no wait for a quiet main), not every two:
    some 420 runner-minutes a run, 53.6 runner-hours in two days, CI's largest cost.
  - **No sanitizers' short tier after each land** (`main (asan)`, about 9 runner-hours in two days): verify-main's
    runs are main's sanitizers. A sanitizer failure is seen within about seven hours of its land.

## 0.467.0 (2026-12-14, Stage 467; main's full gate after a carried train starts from the trains' states)

- `docs/TDD_467_MAIN_STARTS_FROM_TRAINS.md` (T-DEV). The lab is as it was: every digest, record and session.
  - **Main's full gate after a land with no run gated on what landed** (a train's verdict carried over a tooling land,
    Stage 375) starts from the newest six passed trains' gate states (`gate.yml`, `tools/ci.py recent_trains`), as a
    land's gate does since Stage 298. Three such lands in two days ran 1,996 entries again (140, 133 and 41
    runner-minutes, against 33 for a land found).

## 0.466.0 (2026-12-14, Stage 466; the general laws and the packs written down)

- `docs/TDD_466_GENERAL_LAWS_AND_PACKS.md` (T-PACK-0; the user's approval). Three new tracks from the user's ask for
  "a realistic sandbox with open extensibility":
  - **T-GEN, the general laws** (`docs/roadmap/GENERAL_LAWS.md`, R-GEN-1 to R-GEN-4, T-GEN-1 to T-GEN-12): any
    combination of materials simulated reasonably where no data exists. A resolution chain per value (a patch,
    measured, calibrated, estimated, the ideal default) with its provenance; estimators that fill a species' missing
    rows; reaction families that generate the network; anchors; all at the bake, never in play. A measured value
    outranks every estimate, and "reasonable" is scored (a hold-out, qualitative oracles, a blind survey).
  - **T-PACK, the engine and its packs** (`docs/roadmap/PACKS.md`, R-PACK-1 to R-PACK-7, T-PACK-0 to T-PACK-14):
    four layers (the engine; official packs, on; community packs bundled, off; packs a player adds), `chem-pack/1`
    holding every kind of content, declared patches, knobs by layer with a knob and a preset for every pack, one
    plugin interface in three tiers (a plugin proposes, the engine disposes), rendering primitives, and the standard
    a pull-request automation holds.
  - **T-FND, the foundations both stand on** (T-FND-1 to T-FND-7): species by id, tables loaded in play, provenance,
    roles in place of names, cost by what a cell holds, and the kernel's laws, models, processes and checks behind
    interfaces and registries.

  What the seven sessions at work asked of the order is in both documents. `EDITOR.md` §2.5's "a pack never overrides
  a built-in number" is now the declared patch; open questions 9 and 26 are answered.

  Docs only: no digest, record or session moves.

## 0.462.0 (2026-12-14, Stage 462; a parted experiment's points taken in its record's own run)

- `docs/TDD_462_POINTS_IN_ONE_RUN.md` (T-DEV). The lab is as it was: every digest, record and session.
  - **`chem_tool verify ID --record` takes a parted experiment's kept points in the record's own run**
    (`lab::VerifyOptions::take_at_of`), keeping them where each still stands within 0.05 of its share of the run's
    CPU; else they are chosen again and taken by a second run, as before. alum's record: 315 s, one run, where it
    took 585 s and two. Its points file is the same where the lab is (`cpu_share`: the share each was chosen at).

## 0.461.1 (2026-12-14, Stage 460; a gradient bends light, a solution's index)

- `docs/TDD_460_GRADED_RAYS.md` (GAME_SPEC §12.3 "A gradient bends light", "A solution's index"; T-SEP-9's rays,
  R-SEP-5). A graded column bends the light through it, toward its denser liquid.
  - **The index varies within each band** (n² linear in each half, by Stage 455's shares, now fitted over the colour and
    the index), since the view's rays run along the layers and a step at a band's plane would bend none.
  - **A ray goes along the ray equation's parabola**, walked in chords (to a half's end or a 2e-3 cm sag, 24 a shape at
    most), the along-level momentum kept, turned back whole where it cannot enter (a mirage). The truth and the
    per-pixel source alike (invariant O39, new). A boundary of liquids that do not mix stays a step; a body not graded
    is traced as before, bit for bit.
  - **A solution's index** by Lorentz and Lorenz: each ion's molar refraction (Fajans and Luehdemann 1935, Pacák 1989,
    Heydweiller 1925; copper's fitted to Urrejola 2010 and Hervello 2007) over the solution's volume, its solutes'
    volume of mixing included (`ItemView`/`LayerView::solutes_mixing_ml`). Gated: 47 salts' refractions at infinite
    dilution, and NaCl, KNO₃ and CuSO₄ solutions' measured index; the lab's rise within 5e-4 of the measured.
  - §20: `picture_liquids_that` (the index graded, chords bounded), `solution_index` (new). The pass +3 to 4 % in each
    pass's instructions (`tools/pass_budget.json`, `tools/shader_budget.json`).
  - **Records.** None move: the picture alone (no digest reads it).

## 0.461.0 (2026-12-14, Stage 461; a train's records kept by what they are made from)

- `docs/TDD_461_TRAIN_RECORDS_KEPT.md` (T-DEV). The lab is as it was: every digest, record and session.
  - **A train's records made again on its tip are kept by what they are made from** (`tools/train.py`
    `records_key`: the tree without the tooling lane's files, the records' own tools kept; `land/train.records.json`):
    a train made again where main moved by tools alone takes them as they were made, not made again (2026-12-13:
    alum's 1,259 s, then 1,168 s more and a second CI full gate on a main moved by five tool files).
    `LAND_RECORDS_REUSE=0`: made again each time.
  - **A remake's golden record, person run and pace survey run side by side** (`tools/land.py` `records_remade`),
    then the pace floor and parts.

## 0.459.2 (2026-12-13, Stage 450; a held reaction cuts the step by a quarter at most)

- `docs/TDD_450_HELD_BY_A_QUARTER.md` (GAME_SPEC §3, the guide; §19, R-CORE-1). Stage 125's held rule (a rated
  reaction asking more than twice what its cell held shortens the next step by what it took against what it asked)
  now cuts the step by a quarter of itself at most, the bound the guide keeps for any step's change. Alum's drying
  cake used up its film's aluminium at 1.07 s steps, asking 4,000 times what it took, and was cut to 1/240 s; it grew
  back over eight steps, though the crystals took about as much a second at every step from 0.13 s up. Alum's drying
  at 100x: 39 steps a sample to 17, some 36x to 88x.
  - **Records.** Alum's and precipitate's golden records made again, every reading within its resolution (the most
    0.25 and 0.005 of one); alum's pace recorded.

## 0.459.1 (2026-12-14, Stage 455; a column drawn graded)

- `docs/TDD_455_COLUMN_DRAWN_GRADED.md` (GAME_SPEC §12.1 "A column drawn graded"; T-SEP-9's colour, R-SEP-5). A
  column's colour runs on through its layers where the column has resolved a gradient, instead of a stair of bands.
  - **Each band a profile** linear about its middle, its slope its neighbours' differences limited by minmod (van
    Leer's MUSCL): each band's mean colour is its layer's; no height is past both neighbours, so a step the column still
    holds (the layers bench's, a thin layer beside a thick one) stays a step; the column's ends are flat.
  - **A step stays a step** at a boundary of liquids that do not mix, between a tube's slugs and across a divider.
  - The band table's entry grows to six (`BAND_STRIDE`: its middle and its two shares), `MAX_BANDS` 133 → 64; O1 holds
    the shares. The pass and the truth read it through one source; the flat view in slices.
  - §20: `picture_liquids_that` (a band's colour graded; a slanting ray reads one height).
  - **Records.** None move: the picture alone (no digest reads it).

## 0.459.0 (2026-12-14, Stage 459; the commit gate runs the tool entries of a branch that changed the tooling)

- `docs/TDD_459_TOOLS_TESTED.md` (T-DEV). The lab is as it was: every digest, record and session.
  - **A branch that changed the tooling** (`tools/`, `.gitattributes`, the Makefile, `gates.sh`, `.github/`,
    `native/CMakeLists.txt`) **runs every entry of a tool's script in its commit gate, whatever the budget**: 66
    entries, some 90 s of CPU. Stage 456's own CI gate failed on `merge_drivers`, an entry its local gate had left to
    CI by the budget. `GATE_TOOL_MOST_S` (60 s): the costliest such entry run; 0: never.
  - **A landed stage's number is never claimed again** from its old worktree: main's history and TDDs are read first.

## 0.458.1 (2026-12-14, Stage 454; siphon's moving level at a quarter of a pixel: measured, dropped)

- `docs/TDD_454_QUARTER_LEVEL.md` (GAME_SPEC §12.3; the 8 ms frame; after TDD 449 §3). Findings only: the game is as it
  was. An upright vessel's contents drawn to a quarter of a pixel while they move (drawn anew at a 64th twice within 60
  frames of the screen) drew siphon's levels anew in 116 of 599 waiting frames, not 299, its pictures as near the truth
  as the 64th's; on the GPU, against its base in turns, siphon's waiting gained nothing (56 a second with the governor
  off, 84 to 93 with it on, either way). Dropped by the user. Found on the way (Open): a pool slid to the glass and
  drawn 0.0007 cm short of it (mercury, zoomed) is traced as air below its surface line, by the pass and the truth
  alike; and O9's slope, read half a pixel each way, misses a ray grazing a liquid's surface.

## 0.458.0 (2026-12-14, Stage 458; the Mac's records made with the experiments side by side)

- `docs/TDD_458_RECORDS_SIDE_BY_SIDE.md` (T-DEV). The lab is as it was: every digest, record and session.
  - **`make verify-record` and `make times-record` run the experiments side by side** (`tools/records_fan.py`,
    `RECORD_JOBS`, the longest first): the same records in 8.7 and 5.4 minutes, where they took 16 to 27 and 12 to 20
    one at a time. Their times are each run's copy of `data/times.json`, merged back as `chem_tool` writes it.

## 0.456.0 (2026-12-14, Stage 456; the shares' pending list merged by experiment, one taken out staying out)

- `docs/TDD_456_PENDING_STAYS_OUT.md` (T-DEV). The lab is as it was: every digest, record and session.
  - **`bench/verify/shares_pending.txt` merges by experiment** (`tools/merge_lines.py`, the merge driver `pending`):
    an experiment either side took out stays out, and one either side added or marked again is kept. git's union
    brought one back where a train had written its shares in and a branch had added a line beside it. Battery's shares
    were measured again on the runners after Stage 438's land, its golden record unchanged.
  - **The train's self-test asks GitHub nothing about the tree's own HEAD**: its conductor cases failed in a tree
    whose HEAD's own gate was red (Stage 447's boarding took their entry out).

## 0.453.1 (2026-12-13, Stage 452; a column solved implicitly)

- `docs/TDD_452_IMPLICIT_COLUMN.md` (GAME_SPEC §6 "What is dissolved in a field"; Stage 444's Open, before T-SEP-3;
  R-SEP-2). A column's exchange of what is dissolved and of its liquids that mix is one implicit (backward Euler) step:
  each gap's flux at the step's end amounts, every species through the whole column at once (Thomas's algorithm), the
  ions together with each gap's no-current field (Newton's on the block-tridiagonal system), applied in the flow's
  order. Each mode decays by 1/(1 + λ dt): a centrifuge's long steps bring a column to rest at diffusion's pace, not
  the explicit gaps' caps' (a column of n layers relaxed by some 1/n² a step).
  - **The head's P dv̄.** A species' drift down a gap takes the change of its partial molar volume under the two layers'
    mean head, P (v̄ₗ − v̄ᵤ), as the column's weight books it: Stage 444's left it out (T2 found it at long steps).
    SD1 holds the same rest; the sedimentation potential is the closed form's to the fourth figure.
  - **Where a step moves far** (a ten-thousandth of a cell's matter), the drift and the volumes are read again at its
    end, twice at most.
  - §20 `column_implicit_step` (was `sedimentation_half_way`: a split vessel's sides and a tube's slugs keep their
    capped explicit exchange).
  - **Records.** Every reading within its instrument's resolution: three golden records made again as they are
    (oil_and_water, electroplating, iodide_electrolysis; the most a reading moved, 1.3e-5 of its resolution); the other
    75 and the sessions digest for digest.

## 0.453.0 (2026-12-14, Stage 453; `make claim` takes the number of the caller's own stage branch)

- `docs/TDD_453_CLAIM_OWN_BRANCH.md` (T-DEV). The lab is as it was: every digest, record and session.
  - **A `stage-N` worktree made before its claim can still claim N**: `make claim` in it claims N. Its own branch and
    worktree no longer hold the number against it. Anything else that holds N still refuses it (another session's
    claim, main's history, a TDD). One's own claim made again stands, and nothing is written twice.

## 0.451.3 (2026-12-13, Stage 449; the waiting marks' frames, read by their rate)

- `docs/TDD_449_WAITING_FRAMES.md` (the 8 ms frame). Findings only: the game is as it was.
  - **A frame's median misreads a heavy mark on this Mac.** Its frames alternate long and short, two in 16.7 to 17 ms,
    so the median and the share over 8.33 ms read the long half. By their mean, four of the census's ten waiting marks
    run at 120 frames a second or more, three within 10 % of it (dumas, ksp, ammine at 109), three short of it:
    siphon (72), fizz (86), capillary (87).
  - **Ammine's waiting** has nothing to spare: its beaker's solid dissolves, its vortex deepens and its bath's ice
    melts. A content grain of a 16th, held tags, rounded temperatures and a scene sent every third frame left its frames
    as they were.
  - **Siphon's levels drawn to a quarter of a pixel** would take it from 73 to 87 frames a second (governed): a change
    of the picture, put to the user, not built.

## 0.451.2 (2026-12-13, Stage 444; what is dissolved in a field)

- `docs/TDD_444_SOLUTION_GRADIENT.md` (GAME_SPEC §6 "What is dissolved in a field"; T-SEP-8, R-SEP-2, R-SEP-7). A true
  solution orders itself in its column's field: each species moves down its own total potential, its activity and its
  buoyant weight, M − v̄ρ, in the field.
  - **The drift.** Between layers, Scharfetter and Gummel's flux on Φ = (M − v̄ρ) a dz / RT − Δ ln γ: its rest exactly
    the sedimentation equilibrium at any step, Fick's at no drift. Ions carry no current (the field that holds a salt
    together, by Newton's root). Each gap moves no further than half the way to its rest. Liquids cross by the same
    law on their activities (ethanol rises from water); a split vessel's sides and a tube's slugs by activity alone.
  - **A layer the field orders splits** past a step's worth (1 M NaCl does not at 1 g, nor at 4,000 g over 5 cm; 3 M
    does at 4,000 g); alike layers do not merge where their field would order them as one.
  - **Each layer's profile** by height, Mason and Weaver's closed form from its column's last mixing
    (`CellMeta::mixed_ticks`: saved, not digested), and **the sedimentation potential** top to foot
    (`Simulation::profile`, `Simulation::sedimentation_potential`).
  - **SD1** (a settled column at its sedimentation equilibrium, a convergence check) and **SD2** (a profile's age
    never in the future, as the step ends where it mixed), with their self-tests.
  - **Knob M9** `mixing.sedimentation` (a vessel's, `Ideal::Sedimentation`; in the textbook preset): off, no field
    pulls on what is dissolved, and the column's ledger weighs none of it.
  - **Gates** at 1 g to 100,000 g against the closed forms (`native/tests/test_sedimentation.cpp`); Lamm's rising field
    and a measured CsCl gradient wait for the ultracentrifuge (T-SEP-10).
  - §20: `sedimentation_cross_terms`, `sedimentation_half_way`, `layer_profile_ideal`, `conventional_ion_volumes`.
  - **Records.** Every reading within its instrument's resolution: eight golden records made again as they are
    (syringes, siphon, oil_and_water, capillary, galvanic_cell, electroplating, iodide_electrolysis, battery; the most
    a reading moved, 0.02 of its resolution, a syringe's); the other 70 and the sessions digest for digest.

## 0.451.1 (2026-12-13, Stage 438; a sealed group settles in its eight rounds)

- `docs/TDD_438_SEALED_GROUP_PACE.md` (GAME_SPEC §6 "Cells sealed together", T1; the pace, R-CORE-1).
  - **Equalize's cut.** A sealed cell's equalizing halves its share only until both ends run the same quanta, and
    measures no share whose quanta are an end's. The run is the same, bit for bit. Bell_jar's strict run went 10.1 to
    4.9 s.
  - **A secant step.** From the second round, a sealed group's run is what the last run says closes the rest of the
    gap (the gap over the pressure a quantum closed), at most all the giver's gas. A beaker steaming under a pumped
    bell jar now stands at the jar's pressure as each step ends, where its eight rounds left it short and its boiling
    ran at the rounds' rate. Bell_jar's third step went 709 to 381 steps (12.7 to 33.7 lab s a CPU s); its strict run
    went 4.9 to 3.1 s.
  - **Records.** Bell_jar's golden record re-made with the user's approval (its readings moved past their resolution);
    torricelli's moved within resolution; `data/pace.json` re-made.
  - TDD 411 §6 corrected: hot baths' walls do reach the Nusselt join's Ra 1e9 (Stage 433, dropped).

## 0.451.0 (2026-12-13, Stage 451; a land's refresh reads only branches' records)

- `docs/TDD_451_REFRESH_READS_RECORDS.md` (T-DEV). The lab is as it was: every digest, record and session.
  - **The refresh after a land deleted the shares' follow-up state** (`shares_follow.json`), taking it for a record of
    a branch gone, so each land's follow-up measured again what the last had measured: 47 of 213 runner-minutes.
    It also failed at every land since 2026-12-08, on the train's queue (a list). It now reads a file as a branch's
    record only where it is one (`land.a_state`): never the queue, the follow-up or the train's files.
  - **A refresh no longer makes the other branches' pre-lands again** (`LAND_REFRESH_PRE=1` does): it forgets the
    records of branches merged or gone. In effect none was made since 2026-12-08, and nothing was missed.

## 0.448.0 (2026-12-13, Stage 448; sessions told without a message: stage claims, land news, a GPU hold)

- `docs/TDD_448_SESSIONS_TOLD.md` (T-DEV). The lab is as it was: every digest, record and session.
  - **Stage numbers are claimed from one file** that every worktree shares (`make claim TOPIC=`, `make claims`;
    `tools/peers.py`). A number is free where no claim, branch, worktree, main's history or TDD holds it.
  - **Each land is written down by the train**: its stages, main's commit, and what a branch must do once it merges
    main. Every make in a worktree prints the lands since its last make, once each (`make news`: the last day's).
  - **A study of many GPU runs holds the GPU once** (`make gpu-study RUN=`, `slots.py gpu --most S --quiet S`): the
    GPU runs it makes pass straight through. A hold has a hard limit (two hours by default; `slots.py renew` moves
    it) and an optional quiet start, headless Godots counted. `slots.py holder` says who holds the GPU in one line;
    `slots.py foreign` whether a Godot outside the hold runs.

## 0.447.0 (2026-12-13, Stage 447; a branch whose own gate failed boards no train)

- `docs/TDD_447_RED_BOARDS_NOT.md` (T-DEV). The lab is as it was. The last four trains that failed (Stages 411, 382,
  426, 427, 2026-12-12) each carried a branch whose own CI gate had failed before it was queued. Each found the same
  failure again at a train's cost (some 105 runner-minutes, the trains stacked on it, the branch out of the queue).
  - **`make land`** reads the branch's own gate (its tip's, or one below it through documents alone). Failed, it names
    the failures and queues nothing (`LAND_RED=1`: queued all the same).
  - **The conductor** holds a branch while its gate runs (45 minutes at most), and takes one whose gate fails out of
    the queue.
  - **Main's known failures** are not the branch's.
  - **The KPI** says why a branch was out of the queue: a failure the conductor found, or its own gate. Before, it
    counted them "by hand": Stage 404's 35.7 h of 41.
  - **The commit gate** reads a gate under way as running before its verdict's job is made.

## 0.446.1 (2026-12-13, Stage 445; a tube's slug's end drawn to a 16th of a pixel)

- `docs/TDD_445_SLUG_GRAIN.md` (GAME_SPEC §12.3; R-GPU-5, T-GPU-4). The lab is as it was: every digest, record and
  session. What changes is where a tube's liquid's end is drawn.
  - **A tube's slug's end is drawn to a 16th of a pixel along its path**, not a 64th (Stage 96). A thermometer's
    column creeping in its bath crossed a 64th every other frame; each time, the beams of its bath's pixels whose rays
    pass the column's end were traced again, their histories halved before they settled, and their corrections
    asked again at every frame: the most of thermometer's waiting work. On the CPU, thermometer's waiting a sampled
    frame: corrections 1,088 → 393, beams traced again 22.2 → 7.6, histories started again 13.7 → 1.0. Its pictures
    moved where those histories did, and are nearer the truth (the acting mark: 2 visible pixels before, none now).

## 0.446.0 (2026-12-13, Stage 446; the optical pass's Metal source without forced inlining)

- `docs/TDD_446_UNFORCED_INLINE.md` (GAME_SPEC §12.3). The lab is as it was: every digest, record and session, and the
  per-pixel source too. SPIRV-Cross writes every function of a pass's Metal source "always inline", and Metal's front
  end spent most of a cold compile writing out every call. The Godot host now rewrites the source inside Godot's shader
  container (`native/hosts/godot/msl_unforced.hpp`). Every function longer than 80 lines is left to the compiler; the
  corners' passes keep the old forcing. Anything not as read falls back to the old way, and `LAB_MSL_FORCED=1` keeps it.
  Every pass compiled cold, on the clock, **76 → 22 to 29 s**; the GPU's frames are as they were.

## 0.443.0 (2026-12-12, Stage 443; main's sanitizer shard: the cold finger's coat sampled sparsely)

- `docs/TDD_443_COAT_SPARSE.md`. The lab is as it was: every digest, record and session. Main's verification failed at
  765352308: `lab_tests.things.4` (Stage 425's cold finger at a person's pace, its coat against the truth's rays) timed
  out at 300 s under ASan. The truth was 55 of the case's 59 s in the release build. Under the sanitizers (`sparse()`,
  `LAB_SPARSE=3`) it now compares every third of its pixels each way, at most a ninth as many, with half the rays
  across, as the grating's case does: 4.5 s in the release build at that sparseness. The release ctest compares every
  pixel as before.

## 0.442.0 (2026-12-12, Stage 442; the screenshots wait for the pass, O4 against a record)

- `docs/TDD_442_SHOTS_SETTLED.md` (GAME_SPEC §18: O4; T-DEV). The lab is as it was: every digest, record and session.
  - **Each shot waits for the pass to settle.** It used to wait a fixed 240 frames; now it waits until the pass's frames
    ask for nothing more, 8 frames in a row (`ChemLab.optics_settled`, a read-back of the asks' totals; at most 480).
    The headless run no longer waits at all. A warm `make screenshots` takes **137 → 82 to 100 s** (the headless run 35 →
    11.5 s). Each shot's O4 at the wait's end and 240 frames later was identical in all fifteen shots.
  - **O4 is held to a record of the pixels that stand off** (`bench/o4/screenshots.json`, `tools/o4_record.py`, ctest
    `o4_record_self_test`). Every run had failed since Stage 290 on the flask over the burner (TDD 294). A run now fails
    where a shot has more pixels off than its record, or where a recorded shot was not reached. The record is each
    shot's most over six runs, because the count varies from run to run; `O4_WRITE=1` adds a run's counts.

## 0.440.0 (2026-12-12, Stage 440; a history halved where its rays moved and its estimate did not)

- `docs/TDD_440_HALVED_HISTORY.md` (GAME_SPEC §12.3, §19; R-GPU-5, T-GPU-4). The lab is as it was: every digest,
  record and session. What changes is when a pixel's history starts again.
  - **A settled pixel whose rays moved and whose estimate did not keeps its history, halved** (Stage 77 started it
    again). Fizz's heap, drawn anew once it has moved a 64th of a pixel, moves the rays of the rims about it by a
    hair; their estimates came out as they were, and each started again and asked its corrections afresh, the most
    of fizz's waiting work. On the CPU, fizz's waiting a sampled frame: corrections 1,346 → 990, histories started
    again 27.0 → 18.7. On the GPU, fizz's waiting passes waited for: 14.9 to 15.9 ms → 13.4 to 13.6, the
    corrections' jobs 12 % fewer. The study's plays' corrections 2 to 15 % fewer; their pictures moved, and where they moved
    over 1 on the eye metric they are nearer the truth (the tubes' 7th mark: 9 visible pixels before, none now).

## 0.437.3 (2026-12-12, Stage 428; the head in layers)

- `docs/TDD_428_HEAD_IN_LAYERS.md` (GAME_SPEC §6 "Its head"; T-SEP-6, R-SEP-7). Each layer of a column stands at its
  top's pressure and its head: the weight over its mean depth in the column's own field (Stage 420's), by Stage 426's
  potential, kept as a step begins and before its settling, and saved.
  - **What reads it.** A layer's chemistry alone: a gas's activity there (water at a deep column's foot boils hotter,
    0.27 K under 10 cm at 1 g), each condensed species' potential (`potential_over` with its partial molar volume of
    mixing), and the joint solve as the settling. Its energy, entropy and volume stand at its top's pressure (§20
    `head_in_chemistry_alone`).
  - **Knob V5** `pressure.head` (a vessel's, `Ideal::Level`): off, one pressure down a column. In the textbook preset.
  - **P3**: a column's heads rise down it, with its self-test. P2's text names the head.
  - **Records.** Every reading within its instrument's resolution (the most, thermometer_ideal's, 0.28 of one): the
    golden records made again as they are; the sessions as they were. The settlings' corpus carries a layer's head
    (`meta.head`), and `Simulation::settle_cell` keeps a cell's head as it stands.
  - **Shares past 32 reasons.** V5 made the textbook preset's reasons 32, and a 32-bit mask of them all was undefined:
    every measure against the textbook failed D34. `shares::measure`'s masks are 64 bits.

## 0.437.2 (2026-12-12, Stage 427; volumes that mix)

- `docs/TDD_427_VOLUMES_THAT_MIX.md` (GAME_SPEC §10 "Volumes that mix"; T-SEP-5, R-SEP-2). A mixture's volume is its
  species' own volumes and its volume of mixing, the pressure's derivative of its excess Gibbs energy.
  - **Liquids.** Redlich–Kister excess volumes, fitted to Osborne, McKelvy and Bearce 1913 (ethanol–water, seven terms,
    within 1.5e-4 g/mL) and Estrada-Baltazar 2003 (acetone–water, four terms). 50 mL of ethanol and 50 of water make
    96.54 mL.
  - **Salts.** Pitzer's volume terms (A_V and β⁽⁰⁾ⱽ, β⁽¹⁾ⱽ, β⁽²⁾ⱽ, C^V) of 17 salts from Krumgalz, Pogorelsky and
    Pitzer 1996. A strong solution's density follows its strength: NaCl within 2.5e-4 g/mL up to 6 mol/kg.
  - **The ions at infinite dilution**, on the conventional scale (H⁺ nought). 121 rows were rebased from Stage 63's
    footing, which had split sulfuric acid's apparent volume at 10 % as if it were sulfate's own.
  - **Partial molar volumes from the same model** (`chem::partial_molar_volume`): a cell's volume, a species' μ under
    pressure and the affinity probe agree.
  - **The lab.** A vessel's liquid, "to the mark" (the share found with the joined volume of mixing) and "pour N mL"
    take it.
  - **The knob** `volume.mixing` (V4), a model knob that warns. Off, volumes add. It is in the "ideal volumes" and
    "textbook ideal" presets.
  - **The experiment** `partial_molar_volume`: ethanol and water in a volumetric flask, weighed. Ethanol's apparent
    molar volume is 53.6 mL/mol against its own 58.68.
  - **Records.** Every reading that moved is in the TDD's §6, re-made with the user's approval.

## 0.437.1 (2026-12-12, Stage 436; the shading and a beam's reads written out once)

- `docs/TDD_436_SHADE_ONCE.md` (GAME_SPEC §12.3). The lab is as it was: every digest, record and session. As in Stage
  435, four functions of the per-pixel source call from one place: a pixel's layers by one call of `shade_layer`, its
  haze and its bubbles' share read once each, `bubbles_seen`'s mean by one call, and a beam's batch and fixed estimate
  by one call of `beam_read`. Every pass smaller (the screen's by a quarter, the beams' by a fifth to a third); every
  pass compiled cold, on the clock, **57 to 63 → 48 to 52 s** against 435's source (the screen's pass 32 → 25 s).
  The CPU's frames are the same bits in double precision.

## 0.437.0 (2026-12-12, Stage 437; a vessel rests on another's mouth)

- `docs/TDD_437_RESTING_FLASK.md` (Stage 425's Next, T-LIQ-16; the user: "Yes, start T-LIQ-16"). `attach` of a piece
  of glassware wider than another's mouth rests it there, sunk till its outside meets the mouth
  (`glass::rests_at`: a 250 mL round flask 2.1 cm into a 250 mL beaker); one narrower is refused, to be stood in.
  Its outside under the rim faces the other's column as a stood vessel's does (a cold disc facing down into the gas),
  so iodine's vapour deposits on a flask of ice water's floor; the other's mouth exchanges with the room through the
  gap round its rim (`rest_gap_mm` 0.2, design), in series as a lid's gap. `detach` lifts it off.
- The screen: drawn sunk in the mouth; the pour panel's "on its mouth" offers it.
- The experiment "Iodine on a flask of ice water" (`data/benches/cold_flask.json`, its play).
- No behaviour moves elsewhere: nothing rested on a mouth before.

## 0.435.1 (2026-12-12, Stage 434; a cut the frames pay for kept)

- `docs/TDD_434_FUTILE_CUT.md` (GAME_SPEC §12.2, §19; R-GPU-5, T-GPU-4). The lab is as it was: every digest, record
  and session. What changes is the budget of rays the governor gives a frame.
  - **A cut is taken back where it buys under 0.15 of what it would buy a frame that is all rays** (Stage 216's
    quarter). Fizz's heap asks the whole budget one frame in five or so, its frames between some 110k points: halving
    the budget bought its missed frames a fifth of what it would buy a frame of rays, and the cut was taken back and
    the budget held at its ceiling 120 frames at a time. Fizz's waiting on the GPU, governed, two turns: 10.7 and
    12.6 ms → 9.1 and 10.0 in the mean; the thermometer's 12.4 and 11.9 → 10.8 and 10.2. Eleven other plays as they
    were (8.65 → 8.55 ms over 56,015 frames). A probe's raise is judged as before (`PROBE_FUTILE`).

## 0.435.0 (2026-12-12, Stage 435; the walls' tracing written out once)

- `docs/TDD_435_ONE_CALL_SITE.md` (GAME_SPEC §12.3). The lab is as it was: every digest, record and session. A beam's
  footprint is read by one call of `beam_wall` in a loop over its pieces (eight calls before), and a footprint with
  no height by its rows' call: `swept_wall` is written out 4 times in each beams' pass, not 64. The beams' passes
  write out half as much; every pass compiled cold, on the clock, **103 to 110 → 55 to 60 s** against main's source.
  The CPU's frames are the same bits in double precision.

## 0.432.2 (2026-12-12, Stage 425; a vapour deposits on a cold wall)

- `docs/TDD_425_COLD_DEPOSITS.md` (Stage 382's Open "A deposit on a cold surface"; the user's choices: any cold wall,
  iodine first, the cold finger now and the flask on a mouth next, every vapour's condensation one of the next stages).
  A wall ring's face to a gas (`Edge::deposit`, `LinkKind::Wall`) carries a vapour that deposits on walls
  (`"walls": true` on its reaction: iodine's sublimation) at `h_m A (c - c_w)`, `c_w` its saturation at the wall's
  temperature (`saturation_fraction`), made solid in the ring's cell and sublimed back from it (`deposit_on_walls`,
  the Exchange process); invariant WD1. The lab sets each face's coefficient from its heat coefficient by the
  Chilton-Colburn analogy (gated at Lienhard's Example 11.13): a ring's dry span in its own gas, a stood vessel's
  outside in the other's. The view lists each ring's deposit and its wall's row; a save keeps an edge's deposit.
- Drawn: a ring's crystals as a print of needles each its own width, on the glass's side whose gas left them, each
  grown from nothing as the coat grows (`print::deposit`; the print's block takes each stroke's half,
  `OpticsPrint::own`; a print as before draws the same bits in double), each piece's own (its id's seed, the user's
  call at the look). `iodine_deposit` the crystals' surface; their sheen is a later stage (T-LIQ-18).
- The experiment "Iodine on a cold finger" (`data/benches/cold_finger.json`): a warm beaker of iodine over a gentle
  burner, a test tube of ice water stood in it.
- Behaviour moves only where iodine is: its digests and records (TDD §5).

## 0.432.1 (2026-12-12, Stage 431; a dissolving heap held)

- `docs/TDD_431_HEAP_HELD.md` (GAME_SPEC §19, §12.2; R-GPU-5, T-GPU-5). The lab is as it was: every digest, record and
  session. What changes is how often a dissolving heap is drawn anew.
  - **A heap is drawn as it was until it has moved a 64th of a pixel.** Fizz's malachite heap dissolved by some
    1/800 of a pixel a step and was drawn anew at every step; each time every beam through its flask's lowest rows was
    traced again (65 sampled pixels a frame, the study). Now 18; a heap that stands is drawn as before, to the bit.
    On the GPU, fizz's waiting frames 12.6 → 10.0 ms in the mean, those over 8.33 ms 96 → 57 % (the passes that
    trace, ungoverned, 11.9 → 1.5 ms a frame); what holds it now is the governor's judging of a load in cycles.
  - **`chem_tool study retrace` runs again** where a vessel holds a gas's row (Stage 382 added the row and the study
    named one row too few: it crashed on fizz and dumas), and tells a beam traced for its rows as that, not as held.

## 0.432.0 (2026-12-12, Stage 432; one build of a tree at a time)

- `docs/TDD_432_ONE_BUILD_A_TREE.md` (T-DEV). No digest, record or session moves. Two builds of one worktree's tree at
  once (a gate's and a `play-ready`'s) ran two ninjas in it, and some objects were recorded with no headers, never
  built again when one changed (a stale object: `chem_tool` crashed). Reproduced; now a build holds its tree's lock
  once it has its slots (`tools/slots.py`'s `tree_lock`), and a second waits for it. Before each build, objects held
  with no headers are removed, built again, and logged (`~/Library/Caches/chem-game-v2/stale_deps.jsonl`).

## 0.430.1 (2026-12-12, Stage 419; every experiment's sensitivity to its last bits, and a sealed speck that ran its network short)

- `docs/TDD_419_CHAOS_SURVEY.md` (GAME_SPEC §6, the heat network's limiter; TDD 404's and 411's knife edges).
  - **The survey.** All 85 experiments with a bench and a tutorial were played on the runners with the room nudged
    ±1e-9 K. Their readings were set against the golden records in resolutions: none moved by one. The most was
    thermometer_ideal at 0.27, then buffer at 0.06; 73 moved by under a thousandth.
  - **The cause.** The heat solve runs a network a share of its step if it would leave a cell outside its starting
    extremes (Stages 100, 155). A sealed cell was allowed no slack. The thermometer's stem holds 8 quanta of mercury
    vapour over its thread (9.4 K a quantum), and its heat, a part of a quantum rounded to one, took it past the
    network's coldest. The bath and the thermometer then ran three quarters of a step, at steps a billionth of a
    kelvin chose.
  - **The change.** A sealed cell is held to the quanta part of T1's slack (a real bulb still to 6e-8 K, Stage 100's
    0.004 K overshoot still caught). Two labs 1e-9 K apart now stay within 3e-7 K, against 0.058 K before.
  - **Records.** thermometer_ideal moved within resolution, its thermometer at ten seconds 49.2502 to 49.3166 °C (0.66
    of one); alum's pace points were made again. The sessions and every other golden record are as they were.

## 0.430.0 (2026-12-12, Stage 430; the cold compile cut again)

- `docs/TDD_430_RELAY_PASS.md` (GAME_SPEC §12.3, §12.7). The lab is as it was: every digest, record and session.
  What changes is how long the GPU's passes take to compile cold.
  - **A sensor display's record has a pass of its own** (the relay pass, the fourteenth). The beams' passes leave a
    beamed display's pixel stepped and stamped; the relay pass steps its record, sums what it asks for and shows it,
    after them. The beams' passes no longer carry a copy of the tracer for a display's rays.
  - **`ray_met` holds one copy of the tracer, not two** (`body_none`: a search that met nothing, written out once).
  - **Every pass compiled cold, on the clock: 125 → 83 s** against main's, on a quiet machine (the two full passes a
    third shorter each; the relay pass's 25 s beside them). The CPU's frames: the same bits in double precision at
    every mark of the study; the GPU's pictures of a camera framing a flame the same as main's.

## 0.429.1 (2026-12-12, Stage 352; the cold compile cut)

- `docs/TDD_352_COLD_COMPILE.md` (GAME_SPEC §12.3 O37, §12.7). The lab is as it was: every digest, record and
  session. What changes is how long the GPU's passes take to compile cold.
  - **The two slowest passes compile without their own copy of the corrections' tracing** (TDD 259 §4).
    Every correction is traced by the parts passes, a beam traced this frame included. The cold compile measured
    against 349's on the same machine: 507 → 256 s and 538 → 298 s, cut by 45 to 50 % (the full passes by 50 to 63 %).
  - **A rectangle's passes are ready only with its parts passes**; until then its bodies are drawn flat (Stage 349).
    The cheap passes compile first, so a bench with nothing stood in a vessel is drawn in full once BEAMS is compiled.
  - **O37 holds the frames the GPU reads** (no correction in place) to the frames with every correction traced,
    through the pour play; a sensor's display traces none, and is what it was, bit for bit.
  - `LAB_APART` (parts apart off) is retired.
  - **Four passes compile side by side, the two full beams' passes first** with the screen's (two at a time before,
    the full ones late). Against main's source on 12-12: **424 → 167 s** on the clock, every pass compiled cold (two
    at a time with this source: 212 s).

## 0.429.0 (2026-12-12, Stage 429; the GPU's timing plays shortened)

- `docs/TDD_429_SHORTER_PLAYS.md` (T-DEV). `make pass-times SECONDS=S` (`tools/pass_times.py --seconds`) plays the
  play shortened: no step over S seconds of the screen (a person's step, a step's frames at 120 a second; a zoom's,
  a pan's and a held key's steps as they were). Every version and turn plays the same shortened play, so an A/B
  compares as the whole play does, on fewer frames: a census A/B at `SECONDS=30` plays 3,750 of its 14,560 frames.
  Its logs and table take the shortened play's name. No digest, record or session moves.

## 0.426.0 (2026-12-12, Stage 426; a column's potential energy in the ledger)

- `docs/TDD_426_COLUMN_WEIGHT.md` (T-SEP-7; the user's approval). A column's potential energy is in the ledger
  (GAME_SPEC §6 "Its weight"): taken as its process begins and again before it is sized, the difference crossing
  gravity's edges, shared by heat capacity among the cells whose matter changed. A solid sinking through water warms
  it by its weight times its fall (3.98 g of copper oxide through 75 mL: 857.7 µJ, to a hundredth of a microjoule of
  m g Δh); a stir mixing a stratified column pays the potential energy it raises out of the liquid's heat (19.98 µJ
  of Linden's 20); a field scales it (Stage 420). Every column's top and layer has gravity's edge (`World::weigh_columns`).
  Z1 holds each column's row. §20: `no_gravitational_energy` keeps a pour's fall only, `stirring_column_mixing` its
  unbooked joules gone, `column_weight_between` new. Digests move: 24 experiments' golden records re-made, every reading within its
  resolution (the most 0.76 of it); a step some 1 % dearer.

## 0.424.4 (2026-12-12, Stage 422; a body's tags leave out the long-wave rows nothing reads)

- `docs/TDD_422_LONG_WAVE_UNREAD.md` (GAME_SPEC §19, §12.2, §12.4; R-GPU-5, T-GPU-5). Ammine's waiting traced again
  every pixel that looked through three flasks whose long-wave rows drift at every step (what their liquid holds), rows
  read only by the debug infrared view and a thermal camera's display. Where neither is in the scene, a body's
  signature and its light's tag leave them out (`long_wave_seen`); with either, as before. Ammine's waiting reads
  234.5 → 123.7 sampled pixels a frame, activity series' 37.8 → 20.8; on the GPU (governed, turn about) ammine's
  waiting 10.7 → 10.3 ms, activity series' 8.0 → 7.9. `chem_tool study retrace` counts every pass's corrections (none
  since Stage 407 put them in the lean pass). Measured and not taken: a tolerance on the light's tag (its most, no
  rows at all: ammine's waiting unmoved; the governor spends it). No record moves.

## 0.424.3 (2026-12-10, Stage 411; a liquid's layer at a wall is driven by its density's whole span)

- `docs/TDD_411_DENSEST_WATER.md` (GAME_SPEC §6; TDD 404's Open, the lab's sensitivity to its last bits).
  - **The cause.** Not the beaker's mouth. A ring of alum's beaker stood over its warm gas and under the ice bath's
    water. It settled at 8.49 °C, where its film sat at 4.24 °C and water's β, read from its rows, is nought. There
    Boussinesq's `|β| ΔT` is nought, and the convection falls to its conduction limit with an infinite slope. The ring's
    contact with the bath jumped ±50 % from step to step, and a billionth of a kelvin in the room grew to 0.36 K at the
    ring within four seconds.
  - **The change.** `walls::layer_drive`: where both of a layer's ends expand alike, Boussinesq's, bit for bit. Where
    the expansion turns within the layer (water's densest), the lesser side's span is added: the layer's whole span,
    continuous, never nought while its ends differ. A wall at 8.49 °C in ice water passes 218 W/(m² K), where it passed
    17.7.
  - **Measured.** With the room nudged by 1e-9 K eight ways, alum moves by at most 0.075 of a resolution (1.5 after
    Stage 404) and ammine by 0.03 (1.4).
  - **Records.** Every other wall's convection is the same bits, and the sessions are as they were. Nine golden
    records were made again with the user's approval. Six moved beyond resolution, the ice baths keeping more ice: alum
    154, ammine 115, freezing_point 7.1, thermometer 5, freezing_ideal 4.1, charles 3.9. Every report stays within 0.2
    of a resolution. bell_jar, heating_curve and torricelli moved within. freezing_point's shares were measured again.
  - **The train's failure.** An open syringe's warm water pushed home in one step (charles's random hands, V2). The
    overflow's spill, its solutes rounded to whole quanta, moved the rest's temperature by 2.9e-7 K, and its water stood
    3.6e-11 past the volume. The overflow now reads the cell again at the temperature its spill leaves and spills again
    while it is over (`test_brim.cpp`). The sessions are unchanged.

## 0.424.2 (2026-12-12, Stage 423; a rack holds tubes, and centrifuge tubes)

- `docs/TDD_423_HOLDERS.md` (GAME_SPEC §13; T-SEP-2, R-SEP-4). A test-tube rack holds vessels at its six places, the
  first kind that holds more than one thing (`KindDef::places`).
  - **Held.** `load {rack, item, place?}` stands a vessel in a place, its foot on the bench under the rack's foot.
    `unload` sets it beside the rack.
  - **What holds it is where it stands.** `Item::held_by` and `held_at` are cleared after every command for any vessel
    no longer at its place.
  - **The rack carries what it holds.** It moves as one `move` of them all; stowed, it lets go of everything.
  - **Centrifuge tubes** (glassware `centrifuge_tube`): conical glass tubes with a screw cap, 15 mL (PYREX 8082-15) and
    50 mL (KIMAX 0553832C).
  - **On the screen** the rack is steel wire whose rails cross in front of its tubes. A tube carried onto it stands in
    the place under the pointer.
  - No digest, record or session moves.

## 0.424.1 (2026-12-12, Stage 413; incompressible liquids, V2)

- `docs/TDD_413_INCOMPRESSIBLE.md` (T-KNOB-2's last knob, R-KNOB-1; Stage 370's Open). `volume.compressibility` (V2),
  a model knob that warns, as V1:
  - Off, each liquid a thousandth of its compressibility (`chem::IDEAL_COMPRESSIBILITY`): a sealed vessel full of
    liquid, a tube's slug, a thermometer's bulb, a thousand times stiffer and still with a pressure (nought left them
    none, so Stage 370 left V2 out).
  - And of constant density, V1's densities with it: a liquid that hardly gives but still expands has no stable
    state sealed (C_v = C_p - T V alpha^2 / kappa_T below nought), as the thermometer's bulb showed.
  - The presets "ideal volumes" and "textbook ideal" hold it. With V2 on, every digest, golden record and session is
    unchanged; the shares are measured again.

## 0.424.0 (2026-12-12, Stage 424; the train's self-test keeps to a land state of its own)

- `docs/TDD_424_SELF_TEST_OWN_STATE.md` (T-DEV; the user's approval). `make land-status` showed "stage-1: on its way"
  for a branch that does not exist: `tools/train.py`'s self-test (ctest `train_self_test`, every gate) wrote it, with
  an empty `queue.json`, into the real land state, from a case (Stage 397's `prepare`) without a state of its own.
  The whole suite now runs in a temporary land state, and a case that lets `LAND_STATE_DIR` go fails it, naming what
  it wrote. No digest, record, session or gate moves.

## 0.421.3 (2026-12-10, Stage 382; iodine sublimes, and a gas is seen by what it absorbs)

- `docs/TDD_382_IODINE.md`. A behaviour change only where iodine is; every digest moves all the same (a save lists every
  species of the table), the sessions made again by their readings, none of which moved.
  - **Iodine** (§8): `iodine`, I2(s), and `iodine_vapour`, I2(g), from NIST-JANAF; `iodine_sublimation` to
    41 Pa over the crystals at 25 °C, 0.57 kPa at 60 °C (the CRC's 1 and 10 mmHg within 3 %), as fast as the vapour
    spreads from the crystals through the air (its diffusion in air Takahashi's 0.08 cm²/s). Its crystals in the
    cabinet, a jar as every solid's.
  - **A solid and its own gas** (§7, the surface law): with no driver and nothing dissolved, the gas carried through
    the gas round the grains (Maxwell's law, Sh 2) from its concentration to the equilibrium's at the surface, the
    surface's own step Hertz and Knudsen's; the way it goes the affinity's (a supersaturated gas deposits on the
    grains). Only iodine's sublimation takes it: a sealed flask fills with violet in tens of seconds, an open beaker of
    a hundred crystals at 60 °C stays pale (its mouth lets the vapour out faster), a powder's holds the table's
    pressure. (First built as the equilibrium law: the user's look found an open beaker's plume a violet haze a metre
    high.)
  - **A vessel stood in another stays within its walls** (a fix to Stage 71): each where it was placed, held where its
    sides clear the outer's inside at every height it stands to (a conical flask stood through a 1000 mL beaker's
    wall by 13 mm; Dumas's flask in its bath alike; three test tubes in a beaker keep apart, a tube's round foot
    clearing its rounded corner).
  - **A vessel's gas seen through the liquid of the one it stands in** (a fix to 382.3): read along the traced ray,
    the pass's and the truth's, not at the outer one's entry: a flask in a water bath violet where its bent rays go
    into its gas, its wall's bright edge beside it, no step at its own outline. A pixel's kept beam keeps it too
    (`Beam`'s `gas0`, `gas1`; a kept record 66 vec4s, `CG_OPTICS_KEPT_VECS`): what a pixel shows before its
    corrections settle it was cropped, and so the crop came and went with the clock's speed.
  - **A 2000 mL beaker** (ISO 3819's low form: 130 mm across, 185 high, a 1.4 mm wall), in the palette; the iodine
    experiment's bath.
  - **A gas's colour** (§12): a vessel's headspace dims the light by its gases' absorption (`GAS_ROW`, a layer's
    `gas_cm`), the GPU's pass and the truth's alike, the flat drawing too; iodine vapour's from Saiz-Lopez et al.'s
    measured cross-section (`data/optics/iodine_vapour.csv`): a 250 mL beaker of iodine powder at 60 °C passes a third of
    the green its air would, all of the red: violet.
  - **A coloured gas over a mouth** (§11): what a mouth sends that absorbs tints the plume it rises in, on Stage
    369's cloud: a second channel of its grid (the mixture's column), a second body ("vapour") whose gas row is what it
    takes; the GPU's pass and the truth's alike. Over a 250 mL beaker of iodine powder at 60 °C, a sixth of the green taken
    over its mouth, a tenth half a metre up. A tint's rows widen with the height (a strong absorber is seen high up,
    where its plume is wide). R-LIQ-8's row for a coloured gas: what is sent and the mouth's temperature.
  - **Every plume rises by the mouth's buoyant exchange whole** (a fix to Stage 369): the warm gas it swaps for the
    room's, its heat and lightness; counted by the gases sent out on net alone, iodine's plume sank. A heavy gas's tint
    fades in with the plume's net buoyancy over its gross (a sinking plume is not drawn yet).
  - **The experiment "Iodine sublimes"** (`benches/iodine.json`, no tutorial): a flask of iodine faintly pink at 20 °C,
    stoppered and stood in a water bath at 80 °C, turns deep violet; a warm open beaker beside it stays pale, its
    plume faint.
    Simplifications `iodine_sublimes` and `coloured_gas_drawn` (§20).
  - **A close view past the pool of kept beams is held to the rays' budget** (the Godot host's pass): a pixel whose
    rectangle found no room in the pool (the bath and the flask at six times, 1.29 million pixels) traced in full at
    every step of the lab, a second's frame and Godot's fence timed out. Now such pixels take turns, as many a frame as
    the rays' budget holds beams, their lean step (which could only miss) not taken: zoomed in, the iodine play's mean
    frame 598 ms to 56 governed, the freezing point's 311 to 87 ungoverned. The CPU's frames never take turns: no
    picture, digest or golden moves.
  - The shader's budgets written again (8057 lines, 350 functions).

## 0.421.2 (2026-12-12, Stage 420; a column's field)

- `docs/TDD_420_FIELD.md` (T-SEP-1, R-SEP-1; GAME_SPEC §6 "Its field"). Standard gravity is one constant,
  `chem::STANDARD_GRAVITY`; its value written again anywhere in the game's code fails ctest `one_gravity`. A column's
  top carries its field, a₀ + w₂·depth (`CellMeta::field`, `field_gradient`; `World::set_field`; `chem::field_at`),
  set before each step by whoever holds the vessel. These laws read it at the depth they act at:
  - a stirrer's mixing;
  - a stream's plunge;
  - a split vessel's sides overturning;
  - bubbles stirring;
  - an electrode's convection.

  What joins vessels and what falls through the room keep the constant. At 2 g a stirrer mixes as half its turning
  does at g, to the bit; at 4 g a lock exchange runs twice as fast. Nothing sets a field yet: no digest, record or
  session moves.

## 0.421.1 (2026-12-12, Stage 412; composing cut and hashed less)

- `docs/TDD_412_COMPOSING_CUT.md` (GAME_SPEC §19, R-GPU-5; T-GPU-5). Activity series' waiting frame stood at some 12 ms
  with the governor's budget at its ceiling: its frame was the CPU's composing (some 5 ms) beside the GPU's, not the
  rays'. Composing it, at every lab step a test tube's sediment was found again (its search cutting the tube some 750
  times, 560 points a cut) and its rows hashed again a byte at a time:
  - **An upright vessel's level line read once** (`contents::cut`): its radius at the one height, its inside's stretch
    found by halving among the same points. The same bits (a test against the walk, every piece of glass).
  - **A long run hashed by words** (`fnv`'s runs of 1 KB or more: four lanes of eight bytes, xxHash64's round): the
    rows' tags are other numbers, the same picture; Stage 312's store of their bytes is gone.
  - **A level's searches kept by tube** (`Vessel::level`): eight an inside and the last sixteen answers, so the rack's
    tubes no longer take up one another's. The same level, to the bit.
  - Composing activity series' waiting frame 39.5 → 21.4 million instructions; on the GPU (governed, turn about) its
    waiting frame 13.1 → 8.5 ms, acting 5.1 → 3.0. No record moves. Open: the bench's infrared mark in single
    precision differs from one run to the next of one build (`study pass`).

## 0.421.0 (2026-12-12, Stage 421; the KPI counts a held verdict as used and a dropped stacked train as failed)

- `docs/TDD_421_KPI_COUNTS_RIGHT.md` (T-DEV; the user's approval). The KPI's "queue" (53 of 150.6 hours over 72) was
  mostly time in trains that had failed but were not read so: a train failed on the conductor's own tier (no CI run),
  and a stacked train dropped as its base failed. `tools/dev_kpi.py` reads both as failed trains (queue 41.9 hours,
  failed trains 37.3), and says apart a stacked train whose base passed and did not land. A train whose verdict held on
  a main the tooling lane moved lands as another commit; `tools/ci.py`'s `classify` counted its run superseded: 3.5 of
  the last day's 7.2 wasted runner-hours were used. `held_verdicts` reads the train log, and such a run is used. Over
  the last day the queue cost 0.9 hours: it is not the next lever. No digest, record, session or gate moves.

## 0.418.0 (2026-12-12, Stage 418; the separation track written down)

- `docs/TDD_418_SEPARATION_TRACK.md` (T-SEP-0; the user's approval). A new track, T-SEP: separation in a field
  (`docs/roadmap/SEPARATION.md`, R-SEP-1 to R-SEP-8, T-SEP-0 to T-SEP-14). One law covers a true solution's
  continuous gradient (salt in water, ethanol and water), a sol's atmosphere, settling grains and parting drops: each
  species drifts by its buoyant mass, with its activity, against diffusion, to the sedimentation equilibrium. It is
  held as a profile inside a layer, and as cells where it is strong. Its stages:
  - the field as a parameter;
  - holders and the bench centrifuge, with a column read by height;
  - volumes that mix, the head in layers, and potential energy in the ledger;
  - the gradient itself, the column drawn graded, and the ultracentrifuge;
  - then banding, size classes, emulsions and, approved apart, gas layers.

  Docs only: no digest, record or session moves.

## 0.417.1 (2026-12-12, Stage 416; shares measured again after the land)

- `docs/TDD_416_SHARES_AFTER_THE_LAND.md` (T-DEV; the user's approval). From 12-08 to 12-12 the branches measured
  shares again on the runners 26 times (10 to 130 minutes each, typically 40; eight stages twice or more), each on the
  stage's land path after its sign-off, and a train whose records moved could fail on `shares_drift` (404's). An
  experiment whose golden record moved past its shares is now named in `bench/verify/shares_pending.txt` (`make
  shares-pending`; the train and `make remake` name those they make again), and `shares_drift` (`chem_tool shares
  --pending`) holds it to D34 alone. After a land the conductor measures main's pending experiments on the runners in
  the background (`tools/shares.py follow`), and the next train writes them in and takes them out of the list, each
  where its golden record is still the one measured. `make shares-smoke` measures the pending ones once over on the
  runners (one player, nothing kept), so a crash shows on the branch. `make records` runs the chain: golden records,
  pace's parts, times, shares pending, smoke. Approval of a reading beyond its resolution is as before. No digest,
  record or session moves.

## 0.417.0 (2026-12-12, Stage 417; a check of every entry on the runners is the branch's own gate)

- `docs/TDD_417_REMOTE_CHECK_IS_THE_GATE.md` (T-DEV; the user's approval). In two days the unfiltered remote checks
  ran 8 times for 26.2 runner-hours, 20.9 of them in runs that failed or were cancelled (one 853 runner-minutes). Each
  ran every entry at every sample with no cache, while CI's commit gate on every push already runs the fast tier and
  the long entries the change reaches, merged with main. `make remote-check` with no filter (an `AREA` at most) now
  waits for the branch's own gate on its pushed tip and says its verdict and failures. An uncommitted edit or an
  unpushed commit is said instead. `THOROUGH=1` runs as before. `make land-check`'s merge probe (every gate's) and
  the train's `merge_conflicts` send the records and budgets drivers' marks to scratch files, as the golden driver's
  already went: they wrote `records_remake` into the worktree, and its next gate failed "goldens" on a merge never
  made (316, 12-12). No digest, record or session moves.

## 0.415.0 (2026-12-12, Stage 415; a runner's failure costs a job, not a train)

- `docs/TDD_415_RUNNERS_NOT_TRAINS.md` (T-DEV; the user's twofold target). In two days four trains of seven failed
  were lost to apt's mirror in a shard's setup. Each was made again, and every entry was run again: the failed jobs'
  re-run was cancelled by the same train's new push. One stage was put out of the queue. A CI run that failed on its
  runners alone (no entry failed, every failed job failed making its runner ready: `tools/ci.py`'s `infra`) now has its
  failed jobs run once more on the same run. The train waits for that verdict and settles on it (once a train),
  neither halved nor made again. A test's failure is not re-run: the shards ran it once more already (Stage 346).
  setup-linux keeps the packages' files in GitHub's cache (`tools/ci/apt_install.sh`'s `APT_DEBS`, keyed by the
  runner's image) and installs them with dpkg, no mirror asked. The impact map's fetch takes the newest impact.yml run
  that holds a map, not the newest run: 12-12's mapped nothing (main mapped already), and every gate since keyed every
  entry by its binary. No digest, record or session moves.

## 0.414.1 (2026-12-10, Stage 404; a tutorial's wait ends where what it waits for is met)

- `docs/TDD_404_WAITS_MET.md` (GAME_SPEC §13.2; Stage 257's Open, the lab's sensitivity to its last bits).
  - **The cause.** The screen checked a tutorial's step once per lab-second. A wait ended up to a second after its
    condition was met, and a last-bit change could add that second. Alum's dish heats at 30 °C a second, so it read
    495 or 530 °C at "burnt alum left". The ice baths moved by every wait's end.
  - **The change.** A step whose waits are quantities compared with values gives them to the lab's runs as watches
    (`Lab::RunOptions::until`). The run reads them each step and stops at the step they are met in. Each step is cut
    to land there by the last step's rate, as Stage 117's `wait_until` does. What that step read is saved
    (`watched`) and journaled (`until`), so a run in pieces, from a save or replayed steps as the run straight
    through.
  - **Measured.** With the room nudged by 1e-9 K eight ways, alum moved by at most 1.5 resolutions (354 before) and
    ammine by 1.4 (2.1). Every report was the same to 0.000 of a resolution. The ice bath's 1.5 resolutions come from a
    beaker's exchange of air at its mouth, which is Open.
  - **Records.** 36 golden records (32 experiments; alum in four parts) were made again with the user's approval: their step-end readings move as each
    wait now ends where it is met. Every report stays within resolution, the most 0.32 of one (bell_jar). The
    sessions are as they were.

## 0.414.0 (2026-12-12, Stage 414; the local gates run a failed entry once more, as CI's and the train's do)

- `docs/TDD_414_GATE_RETRY.md` (T-DEV; TDD 409's Open, the user's choice). A branch's `make gate` on a busy Mac failed
  on `verify_golden.heating_curve`'s pace CPU floor beside the gate's own parallel jobs (46-49 lab s a CPU second
  against 50.4; alone, at the same load, 57-59). `gates.sh` runs the release tree's failed entries once more
  (`GATE_RETRY=1` unless said, Stage 346's mechanism), as CI's release tree and the train's gates do: a pass then is
  said ("!! flaky", in the gate's summary) and not cached; a real slowdown misses alone too. The sanitizers' gate never
  retries. No digest, record or session moves.

## 0.410.1 (2026-12-11, Stage 407; the lean pass puts its parts apart)

- `docs/TDD_407_LEAN_PARTS_APART.md` (GAME_SPEC §12.3, §19, R-GPU-5; T-GPU-5). The census's GPU group (dumas, fizz,
  molar volume, thermometer, solubility, charles; activity series and ammine once composing was fixed):
  - **What its full pass steps**: in the waiting frames a quarter to three quarters of the full pass's pixels trace
    nothing; the lean pass sent them there for their corrections, which it read in place (it was compiled without the
    full pass's parts apart, Stage 221), its stub missing at the first.
  - **The change**: the lean passes put their parts apart as the full pass does, into the same lists; a lean step that
    put parts apart and then missed empties its pending record, which the finishing pass passes by. The same
    arithmetic (O36 with parts apart, value for value). The full pass now steps only what traces (dumas 38.8 → 9.2
    sampled pixels a frame, solubility 93.6 → 25.8).
  - **On the GPU** (turn about, each pass waited for): the waiting mark's passes dumas 20.1 → 18.7 ms, solubility 15.6
    → 14.0, charles 12.3 → 11.0; the lean pass most (solubility 2.5 → 1.0). `LAB_LEAN_APART=0` (as before) and
    `LAB_FULL_PER` (entries a full pass's group takes) kept for timing.

## 0.410.0 (2026-12-10, Stage 410; a branch's commit gate runs the entries its last gate failed on first)

- `docs/TDD_410_KNOWN_FIRST.md` (T-DEV; the dev-cycle KPI). Branch commit gates were CI's largest workflow (24 h:
  164 runs, 65 runner-hours), and their failed runs half of it (31 runner-hours). 22 of the 33 that failed on entries
  failed again on an entry the branch's gate before had failed on (19 runner-hours): each push of a branch being
  fixed ran every shard to learn it again.
  - **Known failures first:** `tools/ci.py branch-failures` finds the entries the branch's newest gate with a verdict
    failed on (none where it passed, or failed on more than entries; 30 at most). gate.yml's build job runs them
    before any shard. One that fails again fails the gate there, its summary naming them; else the shards run as before.

## 0.409.0 (2026-12-10, Stage 409; a train's gates here hold pace's steps, not this Mac's CPU)

- `docs/TDD_409_TRAIN_CPU_FREE.md` (T-DEV; the dev-cycle KPI). Every flake a train noted on 12-09 and 12-10 (five:
  `pace_heating_curve`, `pace_molar_volume`, `pace_galvanic_cell`) was pace's CPU floor missed on this Mac by the
  train's own fast tier, which runs beside CI's gate and every session's work; their steps never moved. The train's
  gates here (`tools/train.py`'s `local_env`) run with `CHEM_PACE_CPU=off`, as CI's runners do (Stage 191): the CPU a
  note, the steps held. A branch's `make gate` holds the floor as before. No digest, record or session moves.

## 0.408.0 (2026-12-10, Stage 408; a land train's shards meet free runners: every other run takes one share of what is left)

- `docs/TDD_408_TRAIN_FIRST.md` (T-DEV; the dev-cycle KPI). On 12-09 and 12-10 the trains waited some six hours for
  runners: a train's last shard started 14 to 34 minutes after its build. Each run yielded on its own (a branch gate
  4 shards, a remote run 3, main's sanitizers 3), and three to five branch gates at once held 11 to 20 of the twenty
  runners; main's own gate never yielded.
  - **One share** (`tools/commit_gate.py`'s `share_now`, `held_by_others`): while a train runs or waits, a run off
    `land/*` counts the Linux jobs every other run (a train's aside) holds or waits for, and runs what they leave of
    20 runners less the train's 14, at least one shard. `tools/ci.py parallel_of` (every gate.yml run: branches,
    main, verify-main, dispatch; every tree) and `tools/remote.py parallel_now` ask it; the old caps stay as upper
    bounds.
  - No digest, record or session moves.

## 0.406.1 (2026-12-10, Stage 405; the readings' own knobs)

- `docs/TDD_405_READINGS_KNOBS.md` (T-KNOB-2 part 5, R-KNOB-1). Six knobs, kind "observation", a tab of their own
  ("readings"), each an item's, an area's or the bench's:
  - `reading.error` (I1a): each instrument without its offset; `reading.resolution` (I1b): every digit;
    `reading.lag` (I1c): a vessel's thermometer at once; `reading.tolerance` (I1d): every mark and scale true;
    `reading.wavelength` (I1e): a spectrophotometer at its wavelength set; `reading.hand` (I1f): an "about" amount
    the amount aimed at.
  - The preset "perfect instruments" holds the six, and "textbook ideal" holds them too. A notebook's stated
    uncertainty loses the parts its knobs take away; the readout shows two places more where a reading is every digit.
  - The bench's rule "readings: truth | instruments" is as it was. With every knob on, every digest, golden record
    and session is unchanged; the textbook's shares are measured again.

## 0.406.0 (2026-12-10, Stage 406; a Linux runner's packages installed again where its mirror's index is empty)

- `docs/TDD_406_APT_RETRIED.md` (T-DEV; the dev-cycle KPI). Three times on 2026-12-10 a runner's `apt-get update`
  exited 0 with an empty index and every package was "Unable to locate" (exit 100): main 0ca706773's
  verification shard, main's sanitizer shard at 010cd2115, a remote check of Stage 399. Each lost a job and a gate
  run. `tools/ci/apt_install.sh` (setup-linux, determinism.yml, impact.yml's llvm) reads the index afresh and tries
  again, three tries 15 s apart; ctest `apt_install_self_test` plays a fake apt with a mirror empty once, twice and
  every time. No digest, record or session moves.

## 0.403.2 (2026-12-10, Stage 401; a beam held through a change keeps its history)

- `docs/TDD_401_HELD_PARTS_KEPT.md` (GAME_SPEC §12.2, §19, R-GPU-5; T-GPU-5). Fizz's waiting frames, the slowest
  of the census's after Stage 377:
  - **Where they go**: in pairs. At the lab's step (every other frame) its full pass reads some 9,000 pixels again
    (7.2 ms); at the frame after, those whose histories started again take their first corrections at once (17 ms,
    ungoverned). The step's frame, some 14.5 ms with the governor, is what the governor does not hold. What changes is
    the picture's own: the flask's malachite dissolving and its solution turning blue at every step.
  - **The change**: a pixel whose kept beams are read, held through a change off the rows they pass (Stage 248, its
    rays parting), keeps its history by Stage 377's rule (its estimate bit for bit as it was, its corrections' finding
    under what an eye sees). Thermometer's restarts a frame 32 → 20, its corrections 1,757 → 1,335 (the CPU's census);
    no pixel visible against main in 13 plays, and the truth finds 229 of the pixels that moved nearer it, 146 farther.
  - **Every experiment's census on the GPU**: 29 % of 815,302 frames over 8.33 ms (34 % at Stage 311); waiting frames
    42 %, acting 17 %.
  - **Composing a frame regressed since Stage 312**, bisected on the runners to Stage 345: every graduated vessel's
    print (a burette's fifty marks and their numbers) was made again at every frame. Each piece's print is made once
    for its scale now: composing redox titration's acting frames 3 to 4 ms → 1.2 (the runners), its frames 30 → 18
    million instructions (this Mac). No picture moves. The eleven composing experiments on the GPU again: frames over
    8.33 ms 45 → 35 %, those whose CPU part alone was over 5,067 → 311 of 152,452.

## 0.403.1 (2026-12-10, Stage 399; each experiment's strict play played once, for its golden record and its pace)

- `docs/TDD_399_PLAYED_ONCE.md` (T-DEV; the dev-cycle KPI). A paced experiment's `verify_golden.ID` and its
  `pace_ID` entry played the same strict play, digest for digest: on CI's costs some 3,500 s of the script entries
  played twice.
  - **The strict play tells who waits**: `lab::VerifyOptions::on_wait`, after a step's gestures and after each frame
    of its wait. `chem_tool verify ID --pace-out FILE` takes pace's samples from those calls, by `chem_tool pace`'s
    rules (the same `samples`, `all_steps` and `most_steps` for rates, battery, ksp and iodine_clock).
  - **One entry**: `verify_golden.ID` (`.K` a part) runs `verify --pace-out`, then `tools/check_pace.py --from` on
    its file. No `pace_ID` entry is made beside it. Every digest, record and session is as it was.

## 0.403.0 (2026-12-10, Stage 403; a solve's rounds counted from its phases' last change)

- `docs/TDD_403_ROUNDS_BY_PHASES.md` (GAME_SPEC §10). This closes TDD 387's Open item: a very supersaturated copper
  sulfate solution opened with Cu(OH)₂ or with its pentahydrate, as a 1e-14 change fell. The cause was the
  equilibrium solve's budget of 64 rounds in all. Past the activity model's range, the dry solve takes in its solids
  one at a time. The pentahydrate joined at about round 42 and came to rest at 56 to 102 rounds, depending on the
  amount, and every solve over 64 fell to the step's own settling (Cu(OH)₂).
  - **The rule**: a change of phases starts the count again. Such a change is a solid joining, going or being used up,
    a liquid or a gas forming, or the range's bound holding or letting go. The solve gets 64 rounds since its last
    change and 256 in all; sixteen crawling rounds still end it.
  - The corpus, the sessions and every solve that rested before are untouched. Copper sulfate past the range
    (0.25–0.4 mol in 50 g) now opens with its pentahydrate at every amount (a new subcase of debug.2).

## 0.402.0 (2026-12-10, Stage 402; a frictionless plunger, conductivity at Kohlrausch's limit)

- `docs/TDD_402_PLUNGER_IONS.md` (GAME_SPEC §13.19, §4.7; the roadmap's T-KNOB-2 part 4, R-KNOB-1). **Two knobs
  more**, each a vessel's:
  - `piston.losses` (W1): a syringe's plunger frictionless, its drag a thousandth of its glass's: a hand's push
    reversible, a plunger let go back where its gas is at the room's pressure (100.0 mL, against 99.65 with its
    friction);
  - `conductivity.onsager` (S5): a liquid conducting at Kohlrausch's limit, the meter's reading and a circuit's current
    alike (the cell's ideal bit `Kohlrausch`): the plating bench's 0.5 mol/kg copper sulfate reads 290 mS/cm, against 146,
    and 1 V drives 278 mA, against 222.
- **The presets**: "reversible mechanics" and "textbook ideal" hold W1, "ideal solution" S5.
- A lab with neither set is as it was: every digest, golden record and session unchanged.

## 0.398.6 (2026-12-10, Stage 387; each excess cheaper: E-theta's integral from a table, its layers analytic, a pass over the particles present)

- `docs/TDD_387_EXCESS_CHEAPER.md` (GAME_SPEC §10). The bits move within resolution, except at two knife edges (alum's
  golden record, Stage 257's chaos; and debug.2's 6 mol/kg copper sulfate flask, now 0.2 mol), both decided by the user.
  - **E-θ's J from a table**: J's series kept in ln x, every 1/32 from e^-10 to e^6, each node with its first five
    derivatives (Clenshaw's recurrence differentiated), and read by quintic Hermite interpolation: within 1e-13 of
    Harvie's series, one log a pass instead of a power and a series a product.
  - **The layers analytic**: E-θ's slope and curve in A_phi from x J', x^2 J'' and x^3 J''' in closed form (until
    then central differences: two more series a product).
  - **A pass over the particles present**: an absent particle's ln gamma is its charge's alone, worked out once a
    charge (the same bits).
  - Solubility 15 % less CPU, rates 12 %; the demo's step 4.7 % fewer instructions.

## 0.398.5 (2026-12-10, Stage 377; a beam traced again as it was keeps its history)

- `docs/TDD_377_SAME_RAYS_KEPT.md` (GAME_SPEC §12.2, §19, R-GPU-5; T-GPU-5). TDD 347's open question: why
  thermometer's waiting frames, few of their beams traced again, took the most corrections of any experiment's.
  - **The cause**: not a change of colour. A beam traced again for a change on its rows started its pixel's history
    again (Stage 77), and the history's fresh points brought the corrections. A thermometer's column moving a 64th
    of a pixel crossed the rows of every pixel of its beaker on them, and of the other beaker's (its reflections may
    meet it); nearly all their rays came out of the tracer bit for bit as before.
  - **The change**: a beam traced again is compared with its record (`kept_as`: every vec4 of its geometry, not the
    light it brought). Where every beam of a pixel is as it was, its rays go one way, its estimate came out as it
    was, and its corrections had found less than an eye sees beyond it, its history follows the drift rule, as a
    held beam's does at a change of colour. A beam whose rays part starts again as before. (The last two conditions
    are the truth's: without them four pixels at a tube's edge stayed visibly off it.)
  - **What it spares**, on the GPU: thermometer's waiting passes, ungoverned (`make pass-times`), 18.96 → 16.85 ms
    (−11 %), all of it in the corrections pass (12.99 → 10.29 ms, a fifth fewer jobs); fizz's acting frames,
    governed (the census turn about), 8.9 → 7.95 ms. A player's frame elsewhere is not told apart from the turns'
    spread: the governor holds it.
  - **The picture**: against main on the CPU, 1 pixel visibly apart in 13 plays, and the truth finds it main's; of
    the tubes' and bench's pixels over 1 on the eye metric, 57 are nearer the truth on the branch, 22 on main.
  - **`chem_tool study retrace`** says the pixels whose history started again, and of those that took corrections,
    whether their key moved, their history's frames and points; each body's content tag and the rows it changed on.

## 0.398.4 (2026-12-10, Stage 386; instant and inert reactions, the salt effect off)

- `docs/TDD_386_INSTANT_REACTIONS.md` (GAME_SPEC §7 Instant and inert reactions, §13.19; the roadmap's T-KNOB-2
  part 3, R-KNOB-1). **Two kinetics knobs** and **a law for each reaction**:
  - `kinetics.instant` (K1), the whole bench's: every crystallization and dissolution a fast equilibrium each step
    (20 salts', ice's, copper oxide's from its hydroxide);
  - a reaction's own law over it: `law {reaction, law}` and a bench's `"laws"`, "rated", "instant" or "inert" (left out:
    never run, P1 not checking it), or "table" again; saved and digested where set. Inert where a vessel holds its
    side is taken and warned of (the user's rule: warn, never refuse);
  - `kinetics.salt_effect` (K6), a vessel's: its rates in solution at their concentrations, the activity factor 1;
  - the simulation's lists changed between steps carry each rated reaction's state by its id (`remap_rated`).
- **The presets**: "instant equilibrium" holds K1, "ideal solution" K6, "textbook ideal" both; freezing point's
  subjects gain K1 (water frozen at once: no supercooling).
- **On the screen**: the settings' kinetics tab has "each reaction's law", a list with a search and pages, a row
  pressed in turn rated, instant, inert and its table's again.
- A lab with no knob and no law set is as it was: every digest, golden record and session unchanged.

## 0.398.3 (2026-12-09, Stage 369; steam over a mouth, a cloud any vapour, fume or smoke can use)

- `docs/TDD_369_STEAM.md`. A picture of the state, never state: every digest, record and session as it was.
  - **What a mouth sends out** (`ItemView::cloud`): each gas at the kernel's exchange law at the state now, and a
    boil's out-flow from settling; its vapours (gases whose liquid the table holds), their heat and lightness; every
    gas sent with its flow and fractions (`Source::gases`, for what reads a gas's composition over a mouth).
  - **A cloud over it** (`lab/cloud.hpp`): one plume with all the heat that rises over the mouth (Stage 319's
    `lab::plume`, its heat the same through every height): a heater's gas past the vessel and its water, and the
    steam's measured buoyancy (Fourcade et al. 2026, β 5.3); the fog where its mixing line with the room's air (45 %
    RH) passes saturation, one droplet on each of the room's air's nuclei (their scaling); its puffs at the mouth's
    frequency, faded where the grid cannot hold them. Drawn through the optical pass as a haze (the scatterer `fog`,
    white), from a pixel's two colours at the frame's phase; an instrument reads its mean. Over a burning Bunsen its
    hot gas keeps the plume over saturation: no fog; the burner shut, a just-boiled 250 mL beaker's steam stands a
    metre high, a tenth of haze over its mouth, shrinking as it cools. A pure steam plume's cloud goes as their
    measured length's ṁ^(2/5), 0.63 of it (a fire plume's spread: §20).
  - **R-LIQ-8's row for steam:** what is sent, the mouth's temperature, the room's humidity and the mouth's width,
    each in 400 steps, and the time: no step over 0.03 of haze, no snap.
  - **Fixed:** a field's first body (Stage 314's) was the body after it; flames held by their next part, a cloud's
    frames read nothing. A cloud whose grid draws nothing at any phase is none (CI's `flat.9.3`). A tall body in a zoomed view went by its box's middle; a cloud goes by its mouth.
  - The next stages, prepared: T-LIQ-12 fumes, T-LIQ-13 ammonium chloride smoke, T-LIQ-14 magnesium oxide smoke.

## 0.398.2 (2026-12-09, Stage 381; the target bar beside the vessel poured into, the pour bar beside the vessel poured from)

- `docs/TDD_381_TARGET_BAR.md` (GAME_SPEC §13, To a mark; the user, 2026-12-09). A behaviour change of the screen's
  alone: no lab command, digest or reading moves.
  - **The target bar**: beside the vessel poured into, its top at that vessel's top, drawn as the pour bar is (its
    liquids, its marks and numbers, "max"). Its line is what the vessel will hold after the pour: what it held at the
    press, plus what is to be poured. It moves against the pour bar's line. Past the vessel's brim, the line is red at
    the brim, with a warning and "spills N mL"; the pour is never refused.
  - **The pour bar** stands beside the vessel in hand, its foot at the pivot it turns about, on its side away from
    the other, clear of it at any turn. Each bar's writing is on its side away from its vessel.
  - **The pointer's height drives either bar**: at the pour bar's height, what is to be left; at the target bar's,
    what the other will hold. Neither is read until the pointer leaves the press's height by more than 6 px.
  - **Both vessels' marks are stops**, whichever bar is driven, and for the keys. A stop locks within 6 px and within
    a third of the way to its nearest other stop, so there is room between any two for a target of one's own.

## 0.398.1 (2026-12-10, Stage 383; a mixture's excess kept: Stage 341's cost a step cut, every digest as it was)

- `docs/TDD_383_EXCESS_KEPT.md` (GAME_SPEC §10). No behaviour changes: every digest, record and session is the same,
  bit for bit.
  - **The cause**: Stage 341's excess (three layers and a soft edge) costs about three times a pass, and a cell's was
    asked again and again in a step (its temperature, pressure and walls, each rated reaction's affinity, the
    settling's entropy, the checks), each time a whole pass. CI's solution-chemistry entries ran 2.5 to 4 times slower.
  - **The fix**: `excess_of` of a whole mixture is kept by the table and the mixture's particles and solvent
    (`excess_of_kept`), as its layers are each at 25 °C. A table's `serial()` is new for every copy, so an ideal
    solution's copy (Stage 362) is never taken for its original.
  - Measured on this Mac: ksp's pace from 341's 60.6 to 53.6 CPU seconds, solubility's from 127.3 to 93.7 (61.5
    before 341). What is left is in states asked once each: a crystal's Newton steps, a probe's extents, the solve's
    iterations (§6 Open).

## 0.398.0 (2026-12-10, Stage 398; main's two-hourly sanitizer runs run the cover)

- `docs/TDD_398_SANITIZER_COVER.md`. CI's workflows alone: every digest, record and session is as it was.
- **verify-main's two-hourly sanitizer runs run the cover of what they reach:** the cheapest entries that between them
  run every line and branch the others run (Stage 123's `--cover`, impact.yml's cover). The daily backstop and
  Sunday's uncached run still run every entry.
- **Why:** each two-hourly run took 400 to 680 runner-minutes. On CI's map and cover, the cover runs 752 of the 2,184
  entries it holds, and a plan's shards come to 61% of their seconds.

## 0.397.0 (2026-12-10, Stage 397; a train's CI run starts while its points are checked)

- `docs/TDD_397_EARLY_RUN.md`. Tooling alone: every digest, record and session is as it was.
- **A train's merged tip is pushed to CI before its parted experiments' points are checked on it**
  (`tools/train.py`'s `push_early`). Where the check holds, that run is the train's gate. Where the tip moves, its
  new tip is pushed and the early run cancelled.
- **Why:** the check (a build, then alum's parts) took 312 s on average across nine game trains, and up to 561 s,
  before each train's run was pushed; all nine held.

## 0.396.0 (2026-12-10, Stage 396; a branch's gate runs the self-tests as a train checks them out)

- `docs/TDD_396_TRAIN_SHAPE.md`. Tooling alone: every digest, record and session is as it was.
- **A branch's commit gate that changes the tooling runs every self-test as a train's and main's gates check it
  out:** one commit on `land/train` with no `main` at the full level, and main's sanitizer settings at both levels
  (`tools/train_shape.py`, the build job's last step).
- **Why:** three of nine failed trains since 12-08 were a self-test that passed on its branch: `gate_cache_fingerprint`
  under the gate's own `GATE_PLAN_COST`, and `train_self_test` (twice) with no `main` ref. Both replay as failures here.

## 0.395.2 (2026-12-10, Stage 393; a land on a red main starts its verification at once)

- `docs/TDD_393_RED_RECHECKED.md`. Tooling alone: every digest, record and session is as it was.
- **A land on a red main starts verify-main straight away.** main.yml's `recheck` job asks `tools/ci.py main-red`
  whether verify-main's newest verdict failed, and if so starts verify-main on main. It no longer waits for the next
  two-hourly slot after half an hour of quiet.
- **Why:** main was red 36 of 64 hours; a fix waited for that slot (up to 2.5 hours, more while lands went on) before
  the run that could close the span.

## 0.395.1 (2026-12-10, Stage 394; a cancelled gate keeps what its finished shards passed)

- `docs/TDD_394_CANCELLED_KEPT.md`. Tooling alone: every digest, record and session is as it was.
- **A cancelled gate keeps its finished shards' passes.** gate.yml's new `kept` job runs only in a cancelled run. It
  merges the shards that finished into the gate state and saves it as a verdict would. `tools/ci.py`'s
  `train_states` reads cancelled trains' states as well.
- **Why:** since 12-08, cancelled trains' and main's runs held 486 runner-minutes of shards that had finished and
  passed, and no state kept them.

## 0.395.0 (2026-12-10, Stage 395; a document both add lines to leaves a train's verdict)

- `docs/TDD_395_ADDED_DOCS_CARRY.md`. Tooling alone: every digest, record and session is as it was.
- **A shared `docs/ARCHITECTURE.md` no longer forces a second gate.** Before, a game train that passed CI was gated
  again whenever a tooling land had also added lines to that file. `tools/train.py`'s `carried_over` now leaves out
  `ADDED_FILES`: the documents the `added` driver merges and no gate reads.
- **Why:** on 12-10 at 09:10, train 2a6e2401e (Stages 383 and 369) passed CI and was gated again for that file
  alone, which 384 and 385 had added to meanwhile: 37 minutes and 108 runner-minutes more.

## 0.392.0 (2026-12-10, Stage 392; a train saves its build's compiler cache)

- `docs/TDD_392_TRAIN_CCACHE.md`. Tooling alone: every digest, record and session is as it was.
- **A train's build saves its compiler cache, trimmed to what it compiled or hit.** That is one build's objects
  (`ccache --evict-older-than` the build's age), saved as `ccache-linux-train-<run>`. The next train, the branches'
  gates and main's restore the newest.
- **Why:** trains restored main's four-hourly save, and 57 of 428 compiles hit. 383's train built for 8.5 minutes,
  and the tooling train before it compiled again what 370's train had compiled 7 hours earlier.

## 0.391.0 (2026-12-10, Stage 391; main's sanitizer gates yield to a train)

- `docs/TDD_391_SANITIZERS_YIELD.md`. Tooling alone: every digest, record and session is as it was.
- **Main's sanitizer gates run 3 shards at a time while a land train's gate runs or waits.** These are
  verify-main's runs and main.yml's short tier. `tools/ci.py`'s `parallel_of` decides; `gate.yml`'s shard matrix
  takes it as `max-parallel`.
- **Why:** over 63 trains, shards waited 369 minutes for runners, 110 of them while six or more one-hour sanitizer
  shards ran. On 12-10 at 01:31, 14 of the 17 jobs running were sanitizer shards (10 of verify-main's, 4 of
  main.yml's).

## 0.390.0 (2026-12-10, Stage 390; a pass kept at its reach and its binary)

- `docs/TDD_390_PASS_AT_BOTH_KEYS.md`. Tooling alone: every digest, record and session is as it was.
- **A pass is kept at two keys.** `tools/gate_cache.py` keys a mapped entry by its reach and by its binary, and the
  entry is unchanged if it passed at either.
- **Why:** each night's new impact map moves the reach keys of every entry the day's lands touched. Stage 384's
  tooling train, on a tree Stage 370's train had just passed, ran 1,822 of 2,499 entries because of it.
- **The binary key holds the files an entry read outside `data/` and `bench/`** (the map's). `KEEP` goes from 16 to
  32.

## 0.389.0 (2026-12-10, Stage 389; a generated header moves only the keys that reach it)

- `docs/TDD_389_GENERATED_BY_REACH.md`. Tooling alone: every digest, record and session is as it was.
- **A reach key holds the generated sources alone.** `tools/impact.py`'s `key_of` hashed every generated file into
  every key. Now only the embedded tables' sources (`.cpp`) go into every key. A generated header (the lab's
  `*_data.hpp`, `*_built.inc`) moves a key only through a reached source that includes it.
- **Why:** train run 48426621702 changed one lab data file (319's shimmer), and 448 of the 449 kernel tests keyed by
  reach ran again; 10 of 2,461 entries were unchanged.
- **One full run after the land,** since every reach key changes once.

## 0.388.0 (2026-12-10, Stage 388; a cancelled run's waste is what of it was cancelled)

- `docs/TDD_388_CANCELLED_JOBS.md`. Tooling alone: every digest, record and session as it was.
  - **The KPI's CI waste by job**: a run that ended "cancelled" was counted whole. Main's gate after a land runs its
    release gate to the end, while its waiting sanitizers' job is cancelled by a newer land (a concurrency group keeps
    one waiting): 11.6 runner-hours of waste in 14 hours, of which 4.6 were jobs cancelled mid-run. `ci.jobs_of` keeps
    each job's conclusion; `ci.wasted_of` counts a cancelled run's cancelled jobs alone (`make kpi`, `ci.py usage`).

## 0.385.0 (2026-12-10, Stage 385; an entry cut at its time limit is at least that long)

- `docs/TDD_385_TIMEOUT_FLOORS.md`. Tooling alone: every digest, record and session as it was.
  - **A timeout is a floor of the entry's cost**: an entry cut at its time limit recorded no cost (ctest's and the
    history take a pass's alone), so its limit, ten times its old cost, never grew. `chem_tests.solution.7` was cut at
    606 s at every ASan verification once Stage 341 tripled its cost. The seconds it was cut at are now its cost's
    floor (`costs/<tree>.timeouts.json`, merged from shards) until it passes: the next limit is ten times them.

## 0.384.0 (2026-12-10, Stage 384; a gate whose build is one CI built already takes its kit)

- `docs/TDD_384_KIT_REUSE.md`. Tooling alone: every digest, record and session as it was.
  - **A kit by what it is made of**: gate.yml's build keys its tree (`tools/ci.py kit-key`: git's trees of every path
    the build reads, and the runner's image) and marks its kit with the key. A run of the same key takes that kit
    (`kit-reuse`) and builds nothing: a train of the tooling lane, and a tooling branch's commit gate, whose trees are
    main's. The first tooling train (2f4431219) spent 13 of its 18 minutes building for half a minute of tests.
  - **The Godot job's key** reads `.github/actions` and `gate.yml`, not every workflow: a change to `remote.yml` ran it.

## 0.380.1 (2026-12-09, Stage 370; model knobs: the ideal volumes)

- `docs/TDD_370_IDEAL_VOLUMES.md` (GAME_SPEC §10 Ideal volumes, §13.19 Model knobs; the roadmap's T-KNOB-2 part 2,
  R-KNOB-1). **Two model knobs more**, the whole bench's as S1-S3 are:
  - `volume.expansion` (V1): every liquid at its 25 C volume, mercury included (no exception, the user's choice): a
    mercury thermometer's thread stands at its 25 C mark;
  - `surface.capillarity` (V3): no pull at a liquid's end along glass: no capillary rise, a flat meniscus.
- **A switch is warned of, never refused** (the user's rule): V1 switched while a vessel is sealed, or S1 over a
  solution (its heat of dilution, since Stage 341), moves its temperature, its energy held. The lab takes the switch
  and notes a Warning naming the vessel and the shift; switched back, it is as it was.
- **A preset "ideal volumes"**, and the textbook's holds them. A thermometer's fill and marks are the opened tables'.
- **V2 (incompressible liquids) is left** for a later stage: off, a tube's liquid-full slug has no pressure, and the
  lab fails (found by the shares' run: five experiments with tubes). The core's variant has it, tested.
- Records: none moved. The shares are measured again, since the textbook preset holds two knobs more.

## 0.380.0 (2026-12-09, Stage 380; heat shimmer from a warm or cold vessel)

- `docs/TDD_380_SHIMMER_SOURCES.md` (GAME_SPEC §12.5 Heat shimmer, §20; the roadmap's T-LIQ-10, R-LIQ-11). A vessel
  warmer or colder than the room bends what is seen past its air, at its true size, as a flame's does. Display only:
  the lab is as it was.
  - **Its sides' boundary layer**: Squire's laminar integral solution (its thickness as the quarter power of the height,
    its excess (1 - y / delta)^2), seen beside its glass, thicker up a warm wall and down a cold one; it passes the heat
    the walls' own law does within 9 %.
  - **Its plume** carries the heat its outside gives the room's air: the kernel's rings' loss to the room less what
    they radiate, its sides' and its floor's. It rises from its top as wide as its top; a cold vessel's sinks from its
    floor. Read back from what it bends, its heat is its outside's within 3 %. A beaker a few degrees off the room's
    bends less than any zoom shows, and draws none.
  - Each source of heat is now a block of the scene's header (up to eight, flames first), in no body's vectors.

## 0.379.2 (2026-12-09, Stage 362; model knobs: the ideal solution)

- `docs/TDD_362_MODEL_KNOBS.md` (GAME_SPEC §10 Ideal solutions, §13.19 Model knobs; the roadmap's T-KNOB-2 part 1,
  R-KNOB-1, R-KNOB-2). **Three model knobs**:
  - `activity.electrolyte` (S1): gamma 1, the solvent Raoult's;
  - `activity.liquids` (S2): ideal mixing, every pair of liquids miscible;
  - `activity.born` (S3): salts in other solvents as in water.
- Each is **the whole bench's**: refused on an item or an area. Off, the lab runs on its tables' ideal variant,
  the world and the simulation taken to it between steps, a bench opened so built on it.
- **A preset "ideal solution"**, and the textbook's holds them.
- A pair's ideal lab runs on them; the calculator and the planner answer by them; a "model" tab in the settings and
  the inspector.
- Records: none moved. The shares are measured again, since the textbook preset holds three knobs more.

## 0.379.1 (2026-12-09, Stage 378; a remote run's shards give way to a land train)

- `docs/TDD_378_REMOTE_YIELDS.md`. Tooling alone: every digest, record and session as it was.
  - **`make remote` and `make remote-check` run three shards at a time while a land train's gate runs or waits**, not
    all eight at once: the same work, longer, so the train meets free runners. On 2026-12-09 from 16:20 to 17:10 a
    train waited for runners while remote shards held 6 to 14 of the twenty.

## 0.379.0 (2026-12-09, Stage 379; an entry never measured is not 0 s)

- `docs/TDD_379_UNMEASURED_IS_NOT_ZERO.md` (tools only; no behaviour change).
  - **No runs is unmeasured**: ctest writes `name 0 0` for an entry it has never seen pass. `tools/gate_cache.py`
    read that as 0 s, which put 16 entries in main's ASan short tier on the least limit, 300 s; they timed out, and
    their lines stayed at 0 0. Cost files now leave such a line out, on reading and on merging.
  - **The self-test in any tree**: `gate_cache_fingerprint` pins the limits' bounds (300 to 900 s), which the
    sanitizers' `GATE_LIMIT_MAX_S=7200` no longer moves.

## 0.376.2 (2026-12-09, Stage 375; the tooling lane: a dev-cycle stage lands beside the game's trains)

- `docs/TDD_375_TOOLING_LANE.md`. Tooling alone: every digest, record and session as it was.
  - **A branch whose change is the tooling's alone rides a lane of its own** (the user: a change to the train "shouldn't
    run the full CI of shaders and invariants"): files under `tools/`, `.github/`, `docs/`, the Makefile, the
    documents; in `native/CMakeLists.txt` only a tool's self-test. Its trains (`land/train-tools`) are made and gated
    while a game train is, on CI alone, by what they reach; `make land-status` says which lane a branch rides;
    `make land LANE=game` keeps one on the game's.
  - **A game train's verdict holds over a tooling train's land** where main moved by the tooling's files alone and none
    is the train's: it lands, made again on the new main, not gated again. A tooling train is gated again over a game
    train's land. One push of main at a time.
  - **Every train's scratch is kept** by `tools/worktrees.py` (the stacked train's `train2` too, which it took for a
    merged worktree).

## 0.376.1 (2026-12-09, Stage 319; heat shimmer over a flame, and the bench's depth)

- `docs/TDD_319_HEAT_SHIMMER.md` (GAME_SPEC §12.3, §12.5 Heat shimmer, §20; the roadmap's T-LIQ-10, R-LIQ-11, R-LIQ-8).
  What is seen past a flame's hot gas wavers, at its true size. The lab is as it was: shimmer is drawn only as a pixel is
  shown, and instruments read the mean.
  - **The bend** is Gladstone and Dale's: air's index as its density (Edlén's standard air at the room's temperature),
    through the flame's own hot column (its field's hot channel), so a hotter, wider or stronger flame bends more by
    itself. A closed form of the frame's time: any speed, forwards or back.
  - **Its plume keeps its heat** (`lab/plume.hpp`, `data/plume.json`): over the flame its gas rises as a plume whose
    heat flux is the same at every height, the heat its flame gives the air (a Bunsen's gas burnt, less its light and
    what a vessel over it takes; a spirit burner's flame's). Heskestad's speed and widths (NIST's CFAST), its contrast
    solved from its heat, so it falls as it spreads; no hotter than 900 K over the room where it begins. Read back from
    what it bends, its heat is its flame's within 0.05 % at every height. Turbulent about its eddies' frequency
    (sourced: 0.38 of its excess, its eddies 0.16 of its width), with no sway; drawn while it bends light by 1e-5 rad,
    the same height at every zoom. Under a vessel it rises from the vessel's floor, drawn over it.
  - At true size it is small: some 0.2 px at 1x and 1.7 px at 4x for a Bunsen wide open, where the wall has lines to
    move. A larger flame moves more of the picture; a hotter one bends further. The bare wall is shown where the bend takes it; a pixel through the flame adds the wall moved there.
  - **The bench's depth**: a laboratory bench's 750 mm, its placed layer in the middle and the wall flush at its back.
    The wall now stands 37.5 cm behind the bench's plane, 220 px at 1x (before: 284 px, 48 cm since Stage 134). What is
    seen through glass moves a little. A flame's long-wave is read at the scale it was calibrated at, so the thermal
    camera reads as before.

## 0.376.0 (2026-12-09, Stage 376; why alum's crystals fell under their floor)

- `docs/TDD_376_ALUM_HELD.md`. A finding alone: every digest, record, session and test as it was.
  - **Main's known failure `lab_tests.alum_lab.3`: the cause.** Since Stage 340 drew the hand's amounts anew, alum's
    record pours its sulfuric acid over (within the hand's tenth), and the extra acid and water keep alum in the liquor:
    a yield of 81 %. Stage 341's floor (75 %) holds the case since; this stage's own (70 %) was dropped at the merge.

## 0.374.3 (2026-12-09, Stage 347; what a frame traces again)

- `docs/TDD_347_GPU_FIXED_WORK.md` (GAME_SPEC §19, R-GPU-5; T-GPU-5). Where the GPU's time goes in the experiments whose
  frames are most over 8.33 ms, and four things a frame traced again that were not what moved in the picture. Every
  digest, record and session as it was; the study's pictures the same bits but at the last mark of two plays (below).
  - **A heap drawn to a 1,024th of a pixel**, as what lies in a vessel is drawn to a grain: seed's crystal grew by a
    hair at every step of the lab and traced again every pixel through its rows (seed's census: 41 % of frames over
    to 16 %).
  - **Each body found in the scene before by its id and its place among those sharing it**: a thermometer's parts
    share its id, and each took the first's content tag as its own before (every pixel through it traced again).
  - **A change of what a clear vessel's reflection may meet is on that body's rows** (a beam's rows are its
    reflections' since Stage 133), not on every row: a thermometer standing in a beaker of water, 33 % of the pixels
    read traced again a step to 14 %. `nested` and `tubes` moved at their last mark, none visibly, nearer the picture
    with no beam kept than before.
  - **A syringe's plunger drawn where its scale reads to a 64th of a pixel's move**: riding its warming gas, it
    changed its shape's tag in a third of charles' waiting frames (3 % now). With the reflection's rows, charles'
    census turn about: its frames 0.5 to 0.7 ms shorter, 52 to 53 % over from 57 to 58; thermometer's no shorter
    (its waiting is in its corrections: the next question, TDD §6).
  - **`chem_tool study retrace --experiment ID`**: why the census play's pixels are traced again, mark by mark, on the
    CPU; `chem_tool study pass --unkept`: a play with no beam kept.
  - Proposed, not built (the user's call): the beams traced again a frame held to a budget; a solution's colour rows
    drawn to a grain (fizz).

## 0.374.2 (2026-12-09, Stage 341; activity coefficients with temperature, and the heat of dilution)

- `docs/TDD_341_ACTIVITIES_WITH_TEMPERATURE.md` (GAME_SPEC §10, The excess with temperature). A behaviour change.
  - **Pitzer's model at the solution's temperature**: until now, every solution's activity coefficients were taken at
    25 °C. Now Debye and Hückel's slope follows Archer and Wang's table, and each pair's, θ's and ψ's parameters follow
    pitzer.dat's changes with temperature. All are fitted to two functions of T over 0–100 °C, held at a soft edge
    past I 10.
  - **The heat of dilution**: a solution's excess enthalpy, L + J (T − T0), is in its energy, entropy and heat
    capacity. A solute moved alone carries its partial molar excess, so its heat shows where it is diluted.
  - **ψ past the range** (Stage 343 folded in, the user's choice): ψ's terms are held at their fit's edge. An acid
    salt's film stays supersaturated in potassium sulfate to the model's range.
  - **Calibrations made again**: alum's pair, alum's growth, KHP's anchor, persulfate's apparent Ea and the cuprate's
    rate. Cu²⁺'s heat moves near NBS's, so a boiled dilute copper sulfate drops a thousandth of its copper as the
    hydroxide.
  - **Sodium chloride's freezing points** are within 1.4 % of the measured to 4 mol/kg (they were up to 9 % off). With
    no hydrohalite, the salt-ice bath reaches −26 °C (§20's ice entry).
  - Records made again with the user's approval: 30 golden records and the demo session moved beyond resolution, and
    42 within it. Also made again: the settled corpus, the pace floors, the times and the shares of the experiments
    that moved. The studies' closed forms take each state's excess.

## 0.374.1 (2026-12-09, Stage 342; a gas's trace is held by its cell's gas: alum's dish cools at the guide's pace)

- `docs/TDD_342_ALUM_PACE.md` (GAME_SPEC §3, The step's length). A behaviour change in the guide's steps.
  - **The cause**: two parts per million of ethanol, brought into alum's cooling dish from the room by its mouth and
    gone out by it, changed by a third of themselves each step, and the guide held the dish at 4 ms for minutes.
  - **The fix**: `GUIDE_GAS_TRACE` (1e-4): a gas under a ten-thousandth of its cell's gas changes by its share of that
    part a step, as a liquid's trace by its cell's matter since Stage 256. The room's carbon dioxide and what a
    reaction makes keep their own. Alum's whole run: 31195 steps before, 28174 now (100x's cap: 19475 → 16529).
  - Every guide limit at a tenth (a scratch run on the runners): the readings it moves most were as far off before.
  - The records made again with the user's approval: alum's, ammine's and quota's golden records, alum's parts' pace.
    Sessions unchanged.

## 0.374.0 (2026-12-09, Stage 374; main's sanitizers by reach between daily backstops)

- `docs/TDD_374_VERIFY_BY_REACH.md`. CI alone: every digest, record and session as it was.
  - **Main's verification every two quiet hours runs under the sanitizers what the lands reached**, keyed by the
    impact map as main's gate after a land is; **once a day** (01:11 UTC, where main moved that day; by hand:
    `backstop=true`) and Sundays uncached, every entry a binary change touches, as before: what a map misses is met
    within a day. On 2026-12-07 to 09 its 17 full runs took 6.7 runner-hours each in their shards.
  - **The smokes (macOS, Windows, Linux) and the determinism probe run with the daily backstop**, not at every
    verification (some 1.2 runner-hours a run).

## 0.373.0 (2026-12-09, Stage 373; short GPU runs before long measurements)

- `docs/TDD_373_GPU_SHORT_FIRST.md`. Tooling alone: every digest, record and session as it was.
  - **The GPU's waiters take it from a queue, short runs before long ones** (`tools/slots.py gpu`): before, they
    blocked in one `flock`, let in in whatever order the OS woke them; over 48 hours 417 GPU runs waited 8.7 h, most
    behind batches of `pass-times` (344 runs, 17.5 h of running). Short: `screenshots`, `gpu-parity`, `prism-shots`;
    long: `pass-times`, `pass-cost`, `compile-cost`; `--class` / `SLOTS_GPU_CLASS` over them. The hold is the same
    exclusive lock: nothing runs beside a measurement, and a holder is never interrupted.
  - **A long run is passed over at most 15 minutes, or by 3 runs**, then it goes next. A dead waiter's ticket is
    dropped; one run alone takes the GPU at once. `slots.py status` and `report` show the queue and the waits by class;
    the log's record adds `class` and `passed`.
  - **`make pictures` was not waiting for the GPU but for six CPU slots**, 2.9 h in 48 hours, 2.2 h of it by runs
    that then took under two seconds (every picture already stored). It now reads the store on two slots first
    (`pictures.py --stored`) and takes six only when a picture must be captured.

## 0.372.0 (2026-12-09, Stage 372; a branch's commit gate on its merge with main, with the long entries it reaches)

- `docs/TDD_372_GATE_THE_MERGE.md`. Tooling alone: every digest, record and session as it was.
  - **A branch's commit gate runs on the branch merged with main**, as the train will merge it (main's merge
    drivers and attributes), where it merges cleanly; else on the branch alone, and the run says why. What a branch
    breaks with the stages landed since it last merged main is met on the branch, not in a train of ten.
  - **The commit gate runs the long entries the change reaches**: an entry over its 10-second limit runs all the same
    where it is keyed by what it reaches and has not passed at that key, the cheapest first, 1200 s of their cost at
    most (`GATE_REACHED_MOST_S`). On 2026-12-09 an 11-stage train failed on four entries one branch brought; three
    of them were such entries, which its own gates had never run.

## 0.371.2 (2026-12-09, Stage 345; graduations printed on the glass, and a hand's pour to a mark by its pour bar)

- `docs/TDD_345_POUR_TO_A_MARK.md` (GAME_SPEC §12.3 "A vessel's print", §13 "To a mark"; the user, 2026-12-08). A
  behaviour change: what a person's held pour does, and every graduated vessel's picture.
  - **A vessel's print.** Every graduated kind's marks are printed on the outside of its glass in an enamel (a white;
    a burette's amber; a syringe's black: `data/optics/media.json`), as real glassware is: a line at each mark, longer
    at each major one, longest and numbered at each numbered one, none past the last (the 250 mL beaker's 250); a
    pipette's and a volumetric flask's mark a ring. Each piece's print is off by its own scale, as its readings by its
    marks are (a value printed stands at its true volume over the scale). The marks are made with the shape at build
    time (`glass::Vessel::marks`); the print is a thing of the lab in front of its vessel (`OpticsBody::Print`: its
    strokes, read by the pass as a bar's line is, the truth through the same source), drawn flat too. Stage 52's one
    black fill mark is its ring now.
  - **To a mark.** A hand's pour of a liquid shows a **pour bar** on the press: a column 300 px tall from the press
    up, 0 mL at its foot and what the vessel holds to its brim at its top, with the vessel's own marks and numbers,
    and what it holds in its own colours, each layer to its height, falling as it pours. The pointer's height is what
    is to be left, locked onto a mark within 6 px; held still for a second, the pour runs to it in its five seconds;
    moved while it pours, it stops at the lip until the pointer is still a second again. Held still from the press,
    it pours all of it, as before, a second later. Up and Down step the target by a mark.
  - **A colour read beside the print.** The readout's colour of a printed vessel is read halfway between its inside's
    left and where its scale's lines start, through clear glass, not through a white line (GAME_SPEC §13.18).
  - **Fixed: a layered pour's stream drawn watery at a boundary** (Stage 208). A bit of a stream that a step drained
    past the bottom of the layer it left from recorded only that layer's solute; it now records what came up from the
    layer under it too (GAME_SPEC §12.3, The air between). Saved, not digested.

## 0.371.1 (2026-12-09, Stage 350; puddles evaporate)

- **A puddle evaporates into the room's air**, and the room's vapour condenses onto it, at a sessile drop's rate:
  diffusion through still air, Hu and Larson 2002's law (`ṅ = π R D Δc (0.27 θ² + 1.30)`, `data/surface.json`), for
  each liquid with a vapour and each gas dissolved in it (GAME_SPEC §11 A puddle evaporates;
  `docs/TDD_350_PUDDLES_DRY.md`). A water puddle 8 mL and 4 cm round at 25 °C and 38 % loses 0.21 g an hour, within
  1 % of the law; ethanol leaves a mixture first; a salt puddle in saturated air gains water; a 2 mL acetone spill is
  gone within the hour in dry air, and in damp air takes up the room's water as it goes. Still air is a
  simplification (§20, `puddle_still_air`): a real room's draughts are faster.
- What a puddle sends or takes moves as each step begins, as gas, through an edge of its own to the room's air.
- **Fixed (Stage 265): a puddle's heat to the plate never followed its size.** The conductance was set after the
  merges' moves, where the world refuses a change of an edge until the step closes; a puddle kept its first drops'
  (an 8 mL puddle had 0.022 W/K, not 0.51). Now set as a step closes and as one begins.
- On screen, a drying puddle shrinks a little each frame and leaves through nothing (a person-paced test at 600 times).
- The pressure session re-made: nine readings moved within their resolution, the most by 0.000337 of one.

## 0.371.0 (2026-12-09, Stage 371; priorities in the land queue)

- `docs/TDD_371_PRIORITIES.md`. Tooling alone: every digest, record and session as it was.
  - **A stage can go first.** `make land PRIORITY=n` queues a branch at a priority (`make land-priority B=stage-N
    P=n` sets a queued one's), and the conductor makes the highest priority queued a train of their own, before the
    rest; a riskier stage's failure does not hold them. The user's: stages that speed every other's land go first.

## 0.368.0 (2026-12-09, Stage 368; the KPI counts the time main is red)

- `docs/TDD_368_MAIN_RED.md`. Tooling alone: every digest, record and session as it was.
  - **`make kpi`'s fourth part, main red:** the hours main's verifications (`main`, `verify-main`) were red. Each
    workflow is red from a failed run to the next pass of the same workflow, and the two are merged as wall time.
    Each span is said with what opened and what closed it. A failure in setting a runner up (infrastructure) is
    counted and said apart. The KPI over the 47 hours the logs cover: 2.98 hours a stage (delay 1.51, CI 0.61, local
    0.50, main red 0.37: 18.8 h in 3 spans, none of it the runner's alone; 51 landed).
  - **A `verify-main` pass that ran only `decide`** (main not quiet, or its commit verified already) judges nothing.
    Run 48324521698 on 7a837ee94 was one: 7a837ee94's verification failed, and main is red as of 12-09 15:37.
  - `make kpi-trend` has a red column; a record from before this stage says `?` there.

## 0.367.0 (2026-12-09, Stage 367; a train's points checked once on its tip, not at each stage's merge)

- `docs/TDD_367_TRAIN_POINTS_ONCE.md`. Tooling alone: every digest, record and session as it was.
  - **The train checks its parted experiments' points once, on its tip**: each merge's doubt is collected (git
    alone), then one build and one check of their parts after the last merge. Where one does not hold, it is made
    again there (within its readings' resolutions) in one commit, `The train: ...`, after the last merge. Before,
    each merge had a build and a check of its own: the 11-stage train of 2026-12-09 took 30 minutes to make, about
    three minutes a stage, and nothing failed to hold. Now it takes one build and one check, some 2 to 8 minutes.
  - The records a merge marked (Stage 359) are made again in the same way, once on the tip, on the same build.
  - **Where something moves beyond its resolution on the tip** (or the build fails), the train is made again with
    the check at each merge, as before, which leaves out the branch that moved it. `LAND_POINTS_ONCE=0`: at each
    merge always.

## 0.366.0 (2026-12-09, Stage 366; a train's culprit search looks past an entry a later branch adds)

- `docs/TDD_366_CULPRIT_MISSING_ENTRY.md`. Tooling alone: every digest, record and session as it was.
  - **A failed train's culprit is found where one of its failed entries is a case a later branch adds.** The search
    runs the failed entries on each branch's merge; an entry is its file's n-th case, so an earlier merge may not have
    it. That stopped the search, and the train was halved blind: on 2026-12-09 an 11-stage train failed on six
    entries, `lab_tests.ui.39` among them, and the halving cost a CI gate of some 55 minutes. Now a merge's build is
    asked which of them it has, and one it has not cannot fail there.

## 0.365.0 (2026-12-09, Stage 365; the flame fields kept on CI by a branch and a train, not only by main)

- `docs/TDD_365_GEN_CACHE_ON_CI.md`. Tooling alone: every digest, record and session as it was.
  - **A CI build takes the flame fields from a small cache of their own** (some 8 MB), which a branch's or a train's
    build saves once it has solved them. Before, Stage 354's cache reached CI only through main's compiler cache,
    saved once in four hours, so every build solved them until then: on 2026-12-09, 522 s of a train's 16.4-minute
    build and 601 s of its Godot job; 447 s of a branch's 7.8-minute build.

## 0.364.0 (2026-12-09, Stage 364; a branch's commit gate yields to the trains)

- `docs/TDD_364_GATES_YIELD.md`. Tooling alone: every digest, record and session as it was.
  - **A commit gate runs on 4 shards at most while a train's gate runs or waits**, not 12, so the train meets free
    runners. On 2026-12-09 the trains waited 10 to 26 minutes for runners, and branches' commit gates held 46 % of
    the busy ones meanwhile.
  - **No commit gate for a push that changed documents alone, or nothing (a sign-off)**, over commits whose gate passed
    or still runs, a cancelled gate looked past. Before, 57 such runs cost 20 runner-hours in two days.
  - **Each CI build says its own compiler cache's hits**, not the restored cache's history: what the trains' builds
    (15 to 28 minutes) lose to misses, measured before it is changed.
  - **A shard on a newer runner image runs as its build's**, the image its only difference from the build's kit: a
    train failed today on that alone, while GitHub rolled out an image.

## 0.363.1 (2026-12-09, Stage 361; the dev cycle's KPI)

- `docs/TDD_361_DEV_KPI.md`. Tooling alone: every digest, record and session as it was.
  - **`make kpi`: hours wasted per landed stage** (`tools/dev_kpi.py`), from what is logged already: each landed
    stage's wait from its queuing to its land beyond its tests' own time, by part (the queue, the train's CI, left
    out and why, failed trains); CI runner-hours that bought nothing (cancelled, superseded, failed trains); waits for
    this machine's slots. Recorded each time (`make kpi-trend`). The baseline, over the 44 hours the logs cover: 2.42
    hours a stage (delay 1.51, CI 0.42, local 0.49; 51 landed).
  - **`tools/ci.py`'s waste was overcounted:** a stacked train's run that landed was counted superseded.
  - **`make remote` items with a colon** (`session:demo`) lost their shard's every file to the artifact upload: their
    directories are now named as it takes them.

## 0.363.0 (2026-12-09, Stage 363; main's verification of b2cfaaaf7 passed again)

- `docs/TDD_363_MAIN_VERIFIED.md`. Tooling, plus two casts that change nothing on this Mac: every digest, record and
  session is as it was.
  - **The sanitizers' tree's time limits are at most its job's two hours**, not the release tree's 900 s, which cut
    eleven entries of an hour or half an hour (Stage 346). A limit is made only from an entry's measured or seeded
    seconds; an entry whose cost is a guess gets the most.
  - **The web's build compiles again**: a scene's bucket hash narrowed to a 32-bit `size_t` (Stage 312).
  - **A surface reaction's transport probe holds a fellow past int64's range at its largest**, as arm64 converts
    it; x86 left it undefined (UBSan in alum's tests).

## 0.360.1 (2026-12-09, Stage 340; a hand's miss follows what the hand did)

- `docs/TDD_340_HAND_DRAWS.md` (GAME_SPEC §13.1, Readings). A behaviour change: every amount poured, tipped or moved
  by hand is drawn anew once.
  - **The cause**: a hand's miss (Stage 50, ±10 %) was keyed on the world's step count, so any change to the steps
    before a gesture (a faster solve, a new guide rule, a new activity model) drew it again. Records moved by what the
    hand did, not by what a stage changed.
  - **The fix**: it is keyed on the lab's own count of amounts drawn by hand, `hands`, saved in chem-save-2 (only
    once it is not nought).
  - The records made again with the user's approval: 32 golden records; the pace floors of alum's parts and of
    calorimeter (100x's cap: 48 → 55 steps); six experiments' shares (Stage 332). Sessions unchanged.

## 0.360.0 (2026-12-09, Stage 360; the knobs' areas)

- `docs/TDD_360_KNOB_AREAS.md` (GAME_SPEC §13.19; the roadmap's T-KNOB-4, R-KNOB-4). Knobs set over an area of the
  bench: a beaker that loses no heat beside one that does, on one bench. Where no area is set the lab is as it was:
  every digest, record and session.
  - **An area**: a rectangle of the bench's squares with knobs of its own (a preset's, or any), over the bench's for
    what stands in it; an item's own over its area's; the later area over one it overlaps. A bench's `areas`, the
    commands `area`, `unarea` and `knob`'s and `preset`'s `area`; an item carried across an area's edge takes its new
    knobs at the next step.
  - **On the screen**: the settings' and the inspector's knobs are "knobs of" the bench or an area; "+ an area" drags
    one over the bench's squares (or a corner, then the other: by the keys too). Each area a faint outline, its label
    and a tint where its outline is hovered, tinted while its knobs are shown; held in a published level, as its
    knobs are.

## 0.359.1 (2026-12-09, Stage 353; a layered stream's next colour comes down to the surface by its fall)

- **Fixed: a layered pour's next colour jumped down its stream in the frame before it landed** (at 60 frames a second:
  moves of 1.43, 1.72, then 3.60 cm). Where the lab's step had run ahead of the frame, every bit of a stream that
  would land within that step was drawn landed, the stream's first bit as Stage 264 meant, and also the bits
  behind it. So the next layer's colour reached the surface while the last of the layer before it still fell below it.
  Now only the stretch's first bit is drawn landed early; the rest are where the frame's time has them (GAME_SPEC §13,
  At the frame's clock; `docs/TDD_353_LAYERED_STREAM_BAND.md`).
- `lab_tests.ui.29` (Stage 208) checks every frame again, to the last before the change lands (Stage 351 left it out).

## 0.359.0 (2026-12-09, Stage 359; an experiment both sides made records of is made again on the merge)

- `docs/TDD_359_RECORDS_BY_EXPERIMENT.md`. Tooling alone: every digest, record and session as it was.
  - **An experiment's records merge by experiment** (`tools/merge_records.py`): its golden record, pace floor, time
    and shares. Where both sides made the same experiment's, one side's is kept (no conflict) and the experiment is
    marked. The train makes its golden record (within its readings' resolutions; else the user's, as before), time
    and pace floor again on the merged build and commits them; `make remake` does in a worktree, and the gate says
    so while the mark stands. Before, a pace floor made on both sides was a conflict (340 left out of a train on
    2026-12-09), and a golden record made on both sides kept the branch's, unchecked until CI.
  - **The train and `make land`'s probe merge by main's `.gitattributes`**, whatever the branch's own, so a branch
    from before a new driver merges by it too.

## 0.358.1 (2026-12-09, Stage 357; a conflict the train would meet is said when the branch is queued)

- `docs/TDD_357_CONFLICTS_AT_QUEUE.md`. Tooling alone: every digest, record and session as it was.
  - **`make land` merges the branch, before it queues it, with main and with each branch queued ahead**, as the train
    would merge them (git merge-tree with the repository's drivers; about a second a branch). One that would conflict
    is not queued; it is told the files, the branch, and what to do. Before, the conflict was found when the train was
    made, a train or more later (12-07 to 12-09: 8 branches left out for conflicts, 40 minutes to 8 hours each).
  - `make land-check` prints the same for the queued branches.

## 0.358.0 (2026-12-09, Stage 358; CHANGELOG.md and the shader's budgets merge without a hand)

- `docs/TDD_358_MERGED_NOT_CONFLICTED.md`. Tooling alone: every digest, record and session as it was.
  - **CHANGELOG.md is merged by union, then settled** (`tools/merge_changelog.py`, the train's own rule): an
    Unreleased entry of a stage main released goes where nothing of it is new, and the Unreleased entries of stages
    not released go first. Before, a merge of main left a released stage's Unreleased heading behind; the train's
    lint refused it (12-07 to 12-09: two branches left out, one for 141 minutes; a train held 40 minutes; seven
    commits by hand, 348's and 352's among them).
  - **The shader's budgets are written again, not merged** (`tools/merge_budget.sh`): where both sides changed them,
    ours is kept and marked, and the train writes them on the merged source and commits them (`make budgets` in a
    worktree; the gate says so while the mark stands). Before, three branches were left out of a train for them.

## 0.355.0 (2026-12-09, Stage 355; a branch that moves while its train runs no longer stops the land)

- `docs/TDD_355_MOVED_MID_TRAIN.md`. Tooling alone: every digest, record and session as it was.
  - **Main lands with every branch still where the train took it.** A branch pushed or queued again while its train
    ran is left out of the push. Before, one such branch made the atomic push refuse main and every other branch
    after CI had passed: on 2026-12-09 the 349 + 344 train passed at 10:53 and landed only on the next train, at 11:32.
  - What the train took of a moved branch is in main. Queued again, its newer tip stays queued for the next train
    (before, the land took it out of the queue by name); only pushed, it is "landed", with a note that its newer
    commits were not.

## 0.354.0 (2026-12-09, Stage 354; the flame fields solved once, not at every build)

- `docs/TDD_354_GENERATED_ONCE.md`. Tooling alone: every digest, record and session as it was.
  - **A build takes the flame fields from a cache** keyed by `chem_flamegen`'s objects (its sources, the headers
    they include, `data/flame.json`, the flags, the compiler), kept in the compiler cache's directory. The solve was
    10 to 13 minutes of every CI build and of every Godot job (some 20 runner-minutes a run, a third of a train's
    time), and 4 minutes of a new worktree's build here. Changed flame data or solver code misses the cache and is
    solved again.
  - CI's weekly run without the result cache solves them again and stops where the cache's differ (`CHEM_GEN_CACHE=check`).

## 0.351.0 (2026-12-09, Stage 351; an odd charge in a layer's diffusion carried by sulfate, not by a trace)

- **Fixed: the layers bench stopped at its step 7068 with T2** (the world's entropy fell by 4.9e-8 J/K, the tolerance
  1.2e-9), left alone at the screen's pace, in the user's game. A move of nickel ions down its boundary between two
  layers carried one quantum of bicarbonate, so the charge left to carry was odd. Sulfate, the anion both layers held
  the most of, does not divide an odd charge, so all of it went to hydrogen sulfate, a trace, which then moved far past
  its own gradient. Now the most-held ion carries what its charge divides, and the quantum or two left goes to the
  next (GAME_SPEC §9, A column's diffusion; `docs/TDD_351_ODD_CHARGE.md`).
- A test plays the layers bench at the screen's pace, its steps the guide's and at most 1/60 s, every invariant
  checked, to past step 7068 (`test_column_lab.cpp`).
- Records: none moved. Stage 208's stream test (`lab_tests.ui.29`) leaves out the frame before a layered pour's
  colour change lands: there it now moves 1.6 cm past its fall, the layered stream's fragility (the user's choice;
  Stage 353 to follow).

## 0.349.2 (2026-12-09, Stage 348; what a train costs on CI, said with every train)

- `docs/TDD_348_TRAIN_COSTS.md`. Tooling alone: every digest, record and session as it was.
  - **Each train's CI run is measured as its verdict comes in**: its wall minutes, those it waited for runners on
    its longest path, its runner-minutes by part, its shards' tests and setting up, the slowest. `make land-status`
    gives the last day's medians and what other shard counts would have come to; `tools/ci.py cost`, `costs`.
  - **What it found** over 39 trains: a shard sets up in half a minute, so fewer shards would save almost no runner
    time and would cost wall time; the trains waited for runners 11 % of their time (19 % since twelve shards, up to
    20 minutes a train); the build is now a train's longest step (14 min, from 5 to 9).

## 0.349.1 (2026-12-08, Stage 344; worked answers)

- `docs/TDD_344_WORKED_ANSWERS.md` (GAME_SPEC §13.7 A report's answer; the roadmap's T-KNOB-4, R-KNOB-5). The
  quantitative tutorials work their answers out of the student's own notebook, so each reason's share can be measured
  in them. A behaviour change in 17 tutorials' records, approved by the user ahead.
  - **The notebook's functions**: a curve's axis may be `time`, `ln(q)` or `inv(q)`; `slope`, `intercept`,
    `x_start`, `x_above` and `x_below` (each in an optional window of x), `rebound(q)` (a supercooled liquid's
    freezing point), `held(q, d)` (a plateau after warming).
  - **Answers** in `freezing_point`, `boiling_point`, `heating_curve`, `vapour`, `charles`, `electroplating`,
    `battery`, `thermometer`, `mixtures`, `copper_cycle`, `crystal_violet`, `peroxide` and `iodine_clock`, their play
    as it was.
  - **Records and a report** in `calorimeter` (the water made, the heat of neutralisation; each pour from the
    cylinder waits until it is drained), `titration` (the base run in, the acid's concentration), `solution_heat`
    (each salt's heat of solution) and `neutralisation` (the heat of neutralisation).
  - Three tolerances widened where the student's own method misses by more: `freezing_point`'s constant (0.3; the
    jump from deep supercooling freezes a tenth of the water at once), `boiling_point`'s (0.12; lower flames by keys),
    `solution_heat`'s (35 %; the beaker's glass).
  - The 17 tutorials' golden records and times made again; their shares measured.

## 0.349.0 (2026-12-09, Stage 349; every body is seen while the pass compiles)

- `docs/TDD_349_SEEN_WHILE_COMPILING.md` (GAME_SPEC §12.7 "Seen while compiling", §18 O38). The lab is as it was:
  every digest, record and session. What changes is what the screen draws while the pass compiles.
  - **No vessel vanishes while the pass compiles.** Before, once the screen's passes were compiled (about the
    seventh of thirteen), the room stopped being drawn flat and every vessel, tube and stream showed nothing until the
    passes that trace them were compiled, some 160 s on a cold start. A pour, or anything stood in a vessel, hid
    them all until the last pass (some 250 s). Now each body those passes trace is drawn flat over the pass's picture
    until they are ready.
  - **O38 holds it**: on every bench, with each combination of the passes ready or not, and at a person's pace through
    a flask filled, carried, poured into and stirred.
  - A pass compiled between a frame's upload and its run waits a frame, instead of being dispatched with no set.

## 0.346.1 (2026-12-08, Stage 265; the floor and its puddles)

- `docs/TDD_265_PUDDLES.md` (GAME_SPEC §11 The floor and its puddles; the roadmap's T-LIQ-4, R-LIQ-4).
  - **The floor**: a grey painted steel plate across the bench's bottom row, its top one square up, the lowest place
    of the lab; everything on the bench stands on it (drawn 3 px higher than before; no lab digest moves).
  - **Puddles**: what reaches the floor (a rivulet's foot, what falls from a raised foot or from the air when its
    target is gone, a burst vessel's contents) lies in a puddle of its own, a cell, where it lands: as thick as its
    liquid's puddle (water 1.7 mm), round, its heat to the plate. Two that touch are one at once, at the centre their
    volumes weigh to; at most 16 a bench. Saved and digested. A puddle does not yet evaporate (TDD Open).
  - **What runs down a vessel falls to the floor**: a vessel stands a square over the plate, so what reaches its foot
    gathers there and falls as drops or a stream, as from a foot over a burner. A drop at a foot leaves within 10 s,
    whole or not, as at a lip. The rivulet and the stream leaving its foot are one body: from the lowest point of
    the vessel's outside, straight down, with no seam.
  - **A puddle is drawn as a flat pancake**, its thickness all across, at its true size.
  - **A merge is drawn** over half a second: the two going over to the one, the one gone sliding into it and
    shrinking, their colours by their concentrations.
  - **The spill notice** says "spilled onto the floor".
  - **A pour by hand no longer flickers** on a fast screen's uneven frames: the pourer, its stream and where it stands
    are drawn at the frame's time (its head and rate less what has run since the lab's step), not the step's volume
    against the frame's turn.
  - **The floor's top is the grid line's top**, so the wall is white right over its edge and a puddle's colour shows
    against it; every foot stands a line's width higher, on its line's top.
  - **What lies in a vessel is drawn at the frame's time**: its liquid on from its step by the flow its last two steps
    made. A bottle turned by a hand no longer has its surface go toward its lip and back between steps.
  - **One continuous rivulet** (the user's recording: the rivulet and the stream under it gone for a frame or two):
    what runs down a vessel's outside is kept along its way, a section a length of it, and while liquid comes over it
    is one rivulet from the brim to its front, however a hand's rate goes; a change of rate runs down it as a change
    of its width, and a stop thins it from the brim down. What comes over stands over the brim for a moment (0.05 s)
    and goes on evenly, so an uneven step sends no pulse. Beads only onto a dry wall. The rivulet and what falls from
    a raised foot are sections of one path; what falls is drawn where the lab has it at the frame's time.
  - **The fall under a raised foot stays while the lab runs behind its clock** (the user's look: it was gone for
    seconds as the layers bench's beaker ran over): a stream leaving the foot at the lab's last step is drawn leaving
    it at the frame's time, however far the frame is past that step.
  - **Glass tubing laid by keys**: the arrows move its point an eighth of a square in a vessel's hollow (a quarter
    elsewhere), on the bench's own centimetres, so an end's height in a liquid is reached within a fifth of a
    centimetre (the floor's line had moved the keys' points off them: the siphon's end laid too high to run down).
  - **A hand-poured stream's and a running rivulet's edges still flicker**: the renderer starts again the history of a
    pixel whose body's shape changes at every frame, and shows five rays' estimate there. Found and filed (T-REN-4).
  - **Records**: pressure's (the bottle's burst into a puddle) within resolution, re-made, again after merging main;
    every other session as it was.

## 0.346.0 (2026-12-08, Stage 346; a flake does not fail a train, and a stuck entry does not hold one)

- `docs/TDD_346_FLAKES_AND_LIMITS.md`. Tooling alone: every digest, record and session as it was.
  - **A failed entry runs once more before it counts** (CI's release tree, the train's gates; never the sanitizers'):
    one that passes then is a flake, said against the stage that last changed its test (`make land-status`), passes
    the run and is never cached as passed.
  - **Each entry has its own time limit**, ten times its planned seconds, 5 to 15 minutes: a stuck entry fails named
    in minutes, not when its shard's job ends two hours on (a train's shard ran over half an hour past its eleven
    others on 2026-12-08).
  - **A stage's new entries are planned by their own times**, from its branch's commit gate, not by their binary's
    median (that shard held a new entry planned at 0.6 s).

## 0.337.5 (2026-12-09, Stage 312; the scene composed without making again what did not change)

- `docs/TDD_312_COMPOSED_ONCE.md` (GAME_SPEC §19; the roadmap's T-GPU-5). The scene the same to the bit; every digest,
  record and session as it was.
  - **Where composing went** (`chem_tool study compose`, `make compose-study PLAY=`: a census play's frames composed
    on the CPU, milliseconds and instructions by mark): in ksp, a liquid's shape and edge made again for every vessel
    every frame (44 %), every body's rows hashed byte by byte (18 %), a vessel's widest and level searched again, and
    the screen reader's colour reader sending 401 rays a frame whatever the time.
  - **Kept and replayed, to the bit**: the vessels' questions keep a bench's answers (32, where 1 to 8 missed every
    one); where a stream lands asks for the liquid as the scene draws it; a long run's hash is kept with its bytes; a
    vessel's widest kept by its outline; a level's bisection replays its last search's turns. The scene's images are
    made once (with none to make they were made, and sent, again at every frame).
  - **The colour reader** (Stage 273) rests once its name has settled, until anything it looks through changes, and
    reads within its millisecond a frame (at least 64 rays), where it read every nanometre first whatever the time:
    its name comes a few frames later.
  - **What it gained**: composing the eight experiments the census found CPU-bound, 5.1 to 8.4 ms a frame on the
    mean, is now 0.85 to 2.0 (ksp 8.4 → 1.9; dumas' heating flask 9.0 → 1.8).
  - **As a player has it** (their census again, on the GPU): frames over 8.33 ms 67 → 46 %, the mean 11.9 → 8.4
    ms (ksp 15.6 → 8.9); in none is the CPU's part alone over now (it was in 33 % of frames). What is over is
    the GPU's work, the next stage's.

## 0.337.4 (2026-12-08, Stage 336; a Bunsen as strong as a real one)

- `docs/TDD_336_BUNSEN_GAS.md` (GAME_SPEC §12.5; the roadmap's T-LIQ-6, T-LIQ-11). The Bunsen's flame is drawn at a
  laboratory burner's gas: 105 L/h of methane through a 13 mm bore, the datasheets' rating (95 to 110 L/h, 1.2 to
  1.5 kW). Before, it was drawn at 600 mL/min through 10 mm. The lab is as it was: its heat (some 475 W wide open) is
  already about 0.45 of a real burner's, as old tests through a gauze put it.
  - The flame is two to three times taller. Wide open, its inner cone is some 5 cm high and its tip stands at a
    tripod's gauze, where a laboratory sets it, so a flame under a floor (Stage 320) shows.
  - **What puffs**: a flame puffs where its solved fluctuation is near its bore's frequency, within three tenths of
    it. Its cycle is what of the fluctuation repeats. At this gas the lazy flame's puffs are less regular: Stage 314's
    rule (its harmonics holding 0.8 of it) would have stilled it at most settings.
  - `chem_flamegen` takes some 5 minutes on this machine (2.5 before): the faster stream takes more steps.

## 0.337.3 (2026-12-08, Stage 311; the frame census: every experiment as a person plays it, against 8.3 ms)

- `docs/TDD_311_CENSUS.md` (GAME_SPEC §19; the roadmap's T-GPU-5). Findings and tools: every digest, record and
  session as it was (a play's new step is read only by plays that name it).
  - **A play's `person` step** (chem-play/1): `{"person": S}` plays the open tutorial as `chem_tool verify`'s pupil
    does, at a person's pace, for at most S seconds, on the play's own frames (the pupil on a thread of its own,
    taking turns with the host's frames); its frames marked "acting" or "waiting".
  - **`make census`** (`tools/census.py`): each of the 74 experiments with a tutorial opened from the menu as a
    player opens it and played so for up to 120 s in a window on the GPU, the governor on; the frames counted
    against 8.33 ms, by phase and by the CPU's parts.
  - **What it found** (785,302 frames, Apple M3 Pro): 34 % over 8.33 ms, 27 % past the governor's 9.17; 21 of 74
    experiments keep 90 % of their frames within it. Two causes: the scene composed on the CPU (3.1 ms a frame; 4
    to 12 ms in ksp, redox_titration, Le Chatelier, activity_series, dumas and the titrations, where the CPU alone
    is over in 10 to 74 % of frames), and GPU work the rays' budget does not reach (fizz at a quarter of the rays:
    12.5 ms of passes left, the full pass 6.5 over 4,161 pixels). Stage 312 (the scene composed only where something
    changed) is the first remedy; the GPU's fixed work split by pass the second.
  - **A GPU run's snapshot is dated when it is taken**: a full copy kept the project's date, and another session's
    run pruned a snapshot as a day old while it was played from.

## 0.337.2 (2026-12-08, Stage 320; a flame spreads under a floor)

- `docs/TDD_320_FLAME_FLOOR.md` (GAME_SPEC §12.5 Under a floor, §20; the roadmap's T-LIQ-11, R-LIQ-12, R-LIQ-8). A
  Bunsen's flame that meets what stands over it spreads along its bottom. The lab is as it was: every digest, record
  and session.
  - **Solved ahead**: each Bunsen rung is solved again with a cold wall across its top at 0.85, 0.65, 0.45 and 0.25
    of its free height. The flow does not pass through the wall or slip along it, the gas leaves at the side, and no
    flame lives within half of methane's quenching distance of the wall. `chem_flamegen` now solves 44 rungs (155 s
    on this machine, 65 s before).
  - **Read at the gap**: a floor past the free flame changes nothing. Under it, the field is read between the floors,
    its box's top the floor. A smooth change of the gap or of the valve is a smooth change of the flame.
  - **The floor**: the lowest bottom of what stands on the bench over the free flame, such as a beaker on its gauze or
    a crucible. Wide open under a beaker on its tripod, the flame stands 50 px high at 1x instead of 67.5, and wider.
  - A floor stills a lazy flame's puffing: under half its height no rung puffs.
  - Each field's mean column is clamped at nought. The solver's undershoot at a sharp edge had drawn as light taken
    away, by up to 3.7 % of a free flame's soot and 12 % under a floor.
  - **Zoomed, every bar is where the view puts it.** A tripod's legs, a retort stand's rod and clamp, and a probe's
    ring, handle and cable had stayed at their 1x places since Stage 290.

## 0.337.1 (2026-12-08, Stage 332; each reason's share)

- `docs/TDD_332_SHARES.md` (GAME_SPEC §13.7 Each reason's share, §13.20, §18 D34; the roadmap's T-KNOB-4, R-KNOB-5).
  How far an experiment's result is off, and why, measured. The lab is as it was: every digest, record and session.
  - **Measured by playing**: each report item that is a number of the real lab is read off the strict run. For an
    answer that is the student's error, the answer less the truth; otherwise it is the truth's value. Each is read
    with the experiment's reasons off in every combination. The reasons are the `textbook` preset's knobs, or a pair
    experiment's own.
  - **The shares**: each reason's share is its Shapley value. The shares and the method's own (what is left with
    every reason off) add up to the value as it is (D34). A reason that stops the tutorial playing is the experiment's
    subject, left on (nucleation in freezing point). A reason that moves nothing is left out.
  - **Kept ahead**: `data/shares.json` (`chem-shares/1`), measured by `chem_tool shares` on GitHub's runners
    (`make shares-record`, at most 64 runs an experiment) and held by ctest `shares_drift` to the golden records.
  - **Shown**: the trust page's "Where it differs from the textbook" and the lab report's Discussion get a table for
    each item: each reason's share, in its unit and of the whole, and the method's own.
  - Measured where a report works out an answer or reads the lab: 34 experiments. Worked answers for the other
    quantitative tutorials come next.

## 0.337.0 (2026-12-08, Stage 337; a stage's failure stays its own: the train lands past main's known failures and leaves a failed train's culprit out)

- `docs/TDD_337_TRAIN_FAILURES.md`. Tooling alone: every digest, record and session as it was.
  - **Main's known failures are not a train's.** An entry main's own verification fails (`tools/ci.py known`: the
    newest run of main's gate and sanitizers, traced back to where it began, with the stages landed between) no longer
    fails a train, in CI's gate or the local ones, for a day from main's first failing it (`LAND_KNOWN_MOST_H`); a
    build's, the Godot suite's or any other failure still does. `make land-status` lists them.
  - **A failed train's culprit is found, not halved.** The entries new to main run here on the train's merges,
    bisected; the branch whose merge first fails them leaves the queue with them, and the rest are made a train again
    at once. Halved as before where they pass here, would take past 15 minutes, or more than entries failed.
  - **A busy machine is not moved readings.** The records' merged build waits for the slots (`LOCAL=only`); a failure
    of it is told as the build's, never with the approval's hint (321 and 333 were left out so on 2026-12-08).

## 0.335.2 (2026-12-08, Stage 333; the wall's ruling past the screen's edge while the view moves)

- `docs/TDD_333_WALL_PAST_SCREEN.md` (GAME_SPEC §12.3, §13; Stage 330's first Open item). The lab is as it was: every
  digest, record and session. On the screen at rest every pass is as before.
  - **The room past the screen**: zoomed, the scene now also holds eight wall tables, one for each place about the
    screen, laid out by the view from the whole room at 1x (`OpticsScene::wall_tiles`). They have their own revision,
    so they restart no pixel's history, and are made only when the view rests somewhere new (0.5 to 0.7 ms).
  - **Read while the view moves**: past the screen's edge the resample pass reads its place's table, so the wall's
    ruling runs on instead of stopping at the edge. `cg_optics::wall_tiles`; the Godot host puts them after the wall's
    own table in its buffer.

## 0.335.1 (2026-12-08, Stage 321; mixed electrolytes: Pitzer's theta, psi and E-theta)

- `docs/TDD_321_MIXED_ELECTROLYTES.md` (GAME_SPEC §10, "Mixed electrolytes"; docs/DATA_SOURCES.md, "Mixed
  electrolytes (Stage 321)"). A behaviour change: every solution of more than one salt has new activity coefficients.
  - **The mixing terms**: θ for two ions of one sign, ψ for those with one of the other sign (PHREEQC v3's
    `pitzer.dat`, its 25 °C values, every entry whose ions the tables hold: 21 θ, 49 ψ), and E-θ, the unsymmetrical
    mixing of unlike charges of one sign, from A_phi alone (Pitzer 1991, App. B; Harvie's J). Gibbs–Duhem holds by
    construction.
  - **Held to mixtures**: Harned's rule for HCl–NaCl (Lietzke and Stoughton, I 0.2 to 3), NaCl and KCl saturating
    hydrochloric acid (Ingham, Linke), NaCl with Na₂SO₄ (Chrétien), K₂SO₄ and CuSO₄·5H₂O in sulfuric acid (Babajewa,
    D'Ans; Bell and Taber, Foote). Potassium sulfate at D'Ans's point: +0.30 → −0.03.
  - **Calibrations made again** in the model's own activities: the Al–SO₄ pair (Seidell's alum), Cu²⁺–HSO₄⁻ β0 (0.60),
    KHSO₄'s S°, FeSCN²⁺'s and Fe(SCN)₂⁺'s constants and FeSCN²⁺–NO₃⁻ β0, Eriochrome Black T's four constants, the
    acid surface rates in free hydrogen ions (Majima, Nicol), the persulfate's rate, the base route to copper oxide.
  - Sulfuric acid's mean activity coefficient reads 2.5 to 4 % under Staples's (the bisulfate's and sulfate's E-θ;
    `pitzer.dat`'s acid kept whole).
  - **The solve's rest**: a part round no better than the best counts as no progress, as a whole one does. Rounds at
    the numbers' floor that alternate part and whole steps had run out (`equilibrium.cpp`).
  - The records re-made with the user's approval: both sessions (the demo's beyond resolution: its oxide dissolves
    225 s slower, its distillate 24.9 g, its check lowered to 24 g; its crop 9.51 g); 38 of 77 golden records beyond
    resolution, none failing its checks; the settlings' corpus harvested again.
  - Stage 302's freezing_ideal recorded again: its bath pH 0.03 higher (the same cause).
  - Pace floors: alum's parts recorded again (fewer steps); precipitate's most steps in a sample 83 → 135 (copper
    hydroxide back out of the cuprate on cooling), its speed 81.8x.

## 0.335.0 (2026-12-08, Stage 335; O2 reads a flame's field only from a cone)

- `docs/TDD_335_O2_FLAME_READ.md`. A check's fix after Stage 313 (main's sanitizers on Linux): every digest, record and
  session as it was. O2's bound read a flame's field from any body whose `MORE.y` passed 2.5, and a bar keeps its ends
  there, so a bar's column was read past the images' end. It now reads a cone's alone, as the pass does. A scene
  file's empty vector no longer calls `memcpy` with null.

## 0.334.0 (2026-12-08, Stage 334; the land train's conductor starts again on main's tools when a land changes them)

- `docs/TDD_334_CONDUCTOR_RELOADS.md`. Tooling alone: every digest, record and session as it was.
  - After each train the conductor compares `tools/train.py` and `tools/land.py` in the main checkout with those it
    started on; where one changed, it starts again on them in its own process (its lock let go, its log kept).
  - Found: the conductor started at 17:12 on 2026-12-08 ran every train until the evening on Stage 306's tools, though
    Stages 307-310 landed on main meanwhile: none of their changes to the train ran.

## 0.331.0 (2026-12-08, Stage 331; the side screens' moving pictures judged)

- `docs/TDD_331_SIDE_PAN_CHECK.md` (GAME_SPEC §12.3). Every digest, record and session as it was: the Godot host's
  check on a play's pictures alone.
  - **A picture of the side screens while they move is held to the last at rest.** Stage 330's check read only the
    lab's own pass's flag, which stands still while the side screens are shown, so their moving pictures counted
    as at rest. It now reads the side screens' own.
  - `data/plays/shadow_pan.json`: the shadow pair side by side, fitted, panned.
  - A picture taken while the view moves with none at rest before it is said (`UNHELD`): nothing holds it. A picture
    is taken three frames after its step, within the next step, so a still step after a picture at rest keeps it
    at rest.

## 0.330.6 (2026-12-08, Stage 314; a flame moves)

- `docs/TDD_314_FLAME_FLICKER.md` (GAME_SPEC §12.5 A flame moves, §20; the roadmap's T-LIQ-6, R-LIQ-6, R-LIQ-8). A
  Bunsen's flame puffs. The lab is as it was: every digest, record and session.
  - **Solved ahead**: the flame solver keeps its fields every 2 ms. Each burner's ladder keeps each rung's cycle as its
    first three harmonics over its mean, phase nought where its light rises, so the cycle morphs as the valve turns.
    These harmonics hold 95 to 98 % of a Bunsen's puffing. The spirit burner's flame has no cycle in its solve and
    stands still.
  - **A closed form of the time**: the flame puffs at its bore's frequency (Cetegen and Ahmed, 15 Hz for the Bunsen).
    Each frame shows its mean over the simulated time it stands for. At any speed, either way, the same moment draws
    the same flame; a frame a whole cycle long (a speed-up) shows the mean, with no strobing; paused, it stands.
  - **Drawn** from each pixel's two colours, as bubbles are (Stage 233): within 2.9 of the truth on the eye metric,
    its lightness to a hundredth. The flat tier's outline puffs too.
  - **Hosts**: `cg_optics.phase_span`; the Godot host's push constant carries the span in its word for whether the
    phase moved.

## 0.330.5 (2026-12-08, Stage 309; a land queued while a train runs is gated at once, stacked on it)

- `docs/TDD_309_STACKED_TRAINS.md`. Tooling alone: every digest, record and session as it was.
  - **Stacked trains.** While a train is gated, the branches queued since are made a second train on its tip and
    gated at once (`land/train2`, its own scratch worktree); it lands after the first, on its tip. Where the first does
    not land, the second's wait ends, its CI run is cancelled and its branches are queued again. One stacked train at
    most; `LAND_STACK=0` one train at a time.
  - Measured: 22 of 33 lands of 2026-12-07 and 08 were queued behind a running train and waited 0 to 65 min (mean 21)
    for it; 1 train of 31 failed.
  - A land's CI gate starts from the newest passed runs of both train branches.

## 0.330.4 (2026-12-08, Stage 302; experiments that compare a pair: where a flame's heat goes, supercooling, a thermometer's lag)

- `docs/TDD_302_SHADOW_EXPERIMENTS.md` (GAME_SPEC §6, §13.19, §13.20; the roadmap's T-KNOB-3, R-KNOB-5, R-KNOB-6). Every
  session, golden record and digest as it was: nothing changes unless H10 is off or a bench says `show`.
  - **The exhaust knob H10 `burner.exhaust`** (in `no_losses` and `textbook`). Off, a spirit burner's gases give the
    vessel over it their heat, cooled to what it heats, before they leave. A kernel edge `Edge::exhaust` does this,
    hot to cold, for gas leaving by the exchange or the gas tree. With no losses the flask takes 91 % of what the
    burner releases; the steam's heat of vaporisation still leaves.
  - **A spirit burner's account**: what it released, and what went to the vessel, its plume and its light
    (`lamp.released_kj`, `vessel_kj`, `plume_kj`, `light_kj`). It is saved but not digested.
  - **Reports read both labs**: `ideal.flask.celsius`, and `least(ideal.water.celsius)` from the ideal lab's
    notebook.
  - **A bench's pair opens as it says**: `"shadow": {..., "show": "both"}`.
  - **Three experiments**, each a pair side by side from the start, played by keys alone:
    - `combustion_ideal`: real 24 % to the flask, 32 % its plume, 22 % its light; ideal 91 %, its water 84 % of the
      table's.
    - `freezing_ideal`: the real water supercools; the ideal water freezes at 0 C.
    - `thermometer_ideal`: 10 s in 60 C water, 49 C real against 59.8 C ideal.

## 0.330.3 (2026-12-08, Stage 310; a parted experiment's points made again on the train where a merge moved them)

- `docs/TDD_310_POINTS_ON_THE_TRAIN.md`. Tooling alone: every digest, record and session as it was.
  - **Points on the train.** After a branch's merge on the train (and in a pre-land), an experiment played in parts
    whose points no side holds with the merged lab is checked by its parts on the train's build, side by side (alum:
    103 s); where a part does not hold, its golden record and points are made again (within its readings'
    resolutions; else the branch is left out, "records") and its pace parts, committed on the branch's merge.
  - Measured: the one failed train of 2026-12-08 (Stages 300, 299, 297) failed on 299's alum points made before
    297's tables; of the 9 merges since the points landed, 5 would have been checked, that one made again.

## 0.330.2 (2026-12-08, Stage 308; CI's gates cut, queued and cached for what they run)

- `docs/TDD_308_CI_SHAPE.md`. Tooling only: every digest, record and session as it was.
  - **A land's full gate on main no longer waits for the sanitizers of the land before it** (`main.yml`: a queue
    each).
  - **Main's compiler caches saved once in four hours a tree**, not at every land, and not again by the probe and the
    smoke (some 8 GB of the repo's 10 GB a land): a branch's gate state is kept.
  - **On CI a full gate takes a commit gate's pass** (the same key: the same sampling and image): a stage's pushes pay
    its land's gate ahead.
  - **CI's plan by an entry's median seconds there**, three cores a runner, up to twelve shards of 300 s (its shards
    ran 1.6-3.1 times their plan, unevenly); `alum_lab.4` and alum's person run left to main's gate.

## 0.330.1 (2026-12-08, Stage 307; a small train gated on this Mac)

- `docs/TDD_307_LOCAL_LANDS.md`. Tooling only: every digest, record and session as it was.
  - **A small train is gated here, CI not asked**, where what CI's full gate would run on it ends here within five
    minutes and before CI's run would: its tree built warm (about a minute; CI's build 2-16 min where the game's code
    changed), what it reaches estimated, nothing run first (`gate_cache.py --estimate-out`).
  - **Never a local queue longer than CI's run** (the user's rule): the run takes the slots with CI's finish as its
    bound (`slots.py run --estimate --most`); a wait past it goes to CI. `LAND_HERE=0`: CI always.

## 0.330.0 (2026-12-08, Stage 330; no black while the view moves)

- `docs/TDD_330_PAN_BLACK.md` (GAME_SPEC §12.3, "A view's change resamples the settled pixels"). Every digest,
  record and session as it was: the Godot host's resample pass and a play's step alone.
  - **The panels stay as they are while the view moves.** The resample pass wrote every pixel past the view
    opaque. Where Supplies or the outbox shows only its own drawing the pass's pixel is clear, so at the first frame
    of any pan it turned black. It is no longer written.
  - **The room past what the screen held, from every view seen.** As the view starts to move, its pixels are folded
    into the room's picture at 1x, whatever the view. A pan or zoom out shows that picture where some view showed
    the room, else the bare wall. It had been kept only at 1x, which a lab no longer opens at (Stage 290), so it
    showed black.
  - **A play's `"pan"`** (`[dx, dy]` a frame) and `data/plays/pan.json`. A picture a play takes while the view moves
    shows no more black than the last at rest, else `tools/play.gd` exits 1.

## 0.318.7 (2026-12-08, Stage 304; the stood tubes seen close: a closer view since Stage 290, not a slower pass)

- `docs/TDD_304_TUBES_FITTED.md` (the roadmap's T-GPU-4). Findings only: no code changes; every digest, record,
  session and budget as it was.
  - **The tubes play's close-up at 85 ms is a closer view.** Since Stage 290 every play opens fitted, so the play's
    zoom of six goes six times past Le Chatelier's fit, three times the pixels. With the view's "whole" pressed first
    (the views it played before 290) every mark's frame is as before, the close-up 27.7 ms governed (36 to 37 at Stage
    293). Stages 294 and 290's per-pixel source ruled out.
  - What a player has: Le Chatelier opens at its fit at 21 to 25 ms a frame, 14 at 1x (Stage 311's census counts the
    fitted views).
  - Open: `make pass-times`'s waited mode reads up to three times high after heavy frames since Stage 290, the frames
    themselves as they were.

## 0.318.6 (2026-12-08, Stage 301; a pair's two labs side by side, one pointer)

- `docs/TDD_301_SHADOW_SIDES.md` (GAME_SPEC §13.20 Side by side; the roadmap's T-KNOB-3, R-KNOB-5, R-KNOB-6). The
  screen's alone: every command, save, digest, session and golden record as it was.
  - **"both"**, the toggle's third button: the real lab and its ideal lab at once, each as the whole screen at half its
    size, each with its own optical pass at half the pixels (Stage 255's side screens). "both" again: one screen.
  - **One screen, two faces.** One selection, hand, view and set of panels; each half draws its own lab (its view,
    scene, readout, instruments' displays, refusal). The toggle is now a swap of faces.
  - **One pointer.** Over either half it is the pointer of both, at the same point of each screen, a ghost of it in the
    other half. A gesture is made in the half it is over and its command goes to both labs; a drag keeps its half.
    The keys act on the half last pointed at, or chosen by "real" and "ideal".
  - **Where they differ**, under the halves: the readings a resolution or more apart, the farthest first, both values.
  - **Both curves**: while a pair stands, the notebook's plot shows both labs' points, each in its colour.
  - Side by side is the screen's work (`sides_shown`: resume, reset); a journal of it replays to its records.
  - Measured on the GPU, the governor on: 11.9 ms a frame side by side, 7.7 ms on one screen
    (`data/plays/shadow_sides.json`).

## 0.318.5 (2026-12-08, Stage 313; a flame's fields)

- `docs/TDD_313_FLAME_FIELDS.md` (GAME_SPEC §12.5 A flame's fields, §20; the roadmap's T-LIQ-6, R-LIQ-6). A flame's
  shape is solved, not drawn. The lab is as it was: every digest, record and session.
  - **At build time** (`chem_flamegen`): an axisymmetric buoyant jet at low Mach number, burnt as Burke and
    Schumann's sheet, its soot formed where rich and hot. Each burner gets a ladder (a Bunsen's valve, a spirit
    burner's burning); four channels (inner cone, mantle, soot, hot gas) are projected through every line of sight,
    and a shape morphs smoothly between rungs.
  - **What is seen**: a Bunsen yellow and sooty with its air closed, yellow-tipped a third open, blue from half
    open, and its inner cone from 0.7 open; a spirit burner's flame grows with what it burns. The flame's metals
    glow in its mantle. Soot glows by heat and darkens what is behind it (Kirchhoff's law). The flat tier draws
    each channel's outline, a flame test too.
  - **Held to what was measured**: Roper's flame height, Cetegen and Ahmed's puffing frequency, and methane's
    laminar flame speed. Each channel's light is calibrated to the cone it replaced.
  - **On the way**: O2 now bounds a pixel by the light given off by heat too. A flame is pointed at only where
    nothing stands over it, so a crucible on a triangle above a flame is still the crucible.
  - **Roadmap**: Stages 319 (heat shimmer) and 320 (a flame spreading under a floor), at the user's request.

## 0.318.4 (2026-12-08, Stage 306; one gate per stage)

- `docs/TDD_306_ONE_GATE.md`. Tooling and the workflow's text: every digest, record and session as it was.
  - **A stage's one full gate is the train's.** The user looks once `make play-ready` is done and signs off; `make
    land` queues the stage. `make pre-land` is optional (CLAUDE.md's Stage Workflow, `docs/WORKFLOW.md`). A train's
    failure is fixed on the branch; a failure on main after a land is fixed forward by a new stage, never reverted.
  - **The train settles CHANGELOG.md** before a stage's version: a merged copy of a landed stage's entry dropped, the
    stage's own entry moved first, a blank line after every entry (106 put back on main), each said in its log.
  - **The train's local tier runs beside CI's gate**, not before it (median 80 s a train); a local failure cancels
    CI's run.

## 0.318.3 (2026-12-08, Stage 305; CI's gates run what a change reaches)

- `docs/TDD_305_CI_REACH.md`. Tooling only: every digest, record and session as it was.
  - **CI keys an entry by what it reaches.** Since Stage 191 CI's gates keyed every entry by its binary
    (`GATE_IMPACT=0`): a change to the lab ran every lab_tests case again, some 1,200, in every pre-land and train.
    `gate.yml`'s plan now fetches the newest map of what each entry reaches (`impact.yml`, nightly on main), as this
    machine's gates have keyed since Stage 118. `verify-main`'s full sanitizer run stays by binary: the backstop.
  - **The map is fetched again.** `impact.yml` uploads the map apart from the cover (a few MB against 64); `make
    quick`'s fetch had timed out on both together since 2026-12-05, every time, unsaid. A failure is said now, and
    tried again in ten minutes; a map over two days old is said.

## 0.318.2 (2026-12-08, Stage 297; potassium sulfate and its acid salt: alum's film dries)

- `docs/TDD_297_POTASSIUM_SULFATE.md` (GAME_SPEC §8, "A solution dried out", "One solver a simulation"; §9;
  docs/DATA_SOURCES.md, "Potassium sulfate and potassium hydrogen sulfate"). A behaviour change, approved by the user.
  - **Potassium sulfate, K₂SO₄(s)**: NBS 1982's ΔfH° and Cp, its S° calibrated to Akerlof and Turck's solubility at
    25 °C (+3.90 J/(mol K)), the crystal cell's density. Within 0.04 of Linke's solubilities from 10 to 50 °C.
  - **Potassium hydrogen sulfate, KHSO₄(s)**, standing for the acid salts between it and potassium sulfate
    (K₃H(SO₄)₂, Ky): NBS's ΔfH°, its S° calibrated at D'Ans's Ky + KHSO₄ point (+9.97), Cp from Tahoon et al.
  - **The solve's swing**: rounds that turn back each round, ever wider, are taken to where the swing turns, with the
    same series sum that already took rounds that shrink (`equilibrium.cpp`). The dry solve of an acid salt's film
    at the range's edge had run out of rounds.
  - **Alum's beaker film dries**: in the room's humid air it gives potassium sulfate, then the acid salt, and stands
    below the activity model's range; it had stood at the edge, solved three times a step. Alum's play: 42,434 steps
    to 33,632, its slowest sample 2.2 to 5.0 lab seconds a CPU second.
  - **Alum's ethanol wash brings potassium sulfate out of the liquor** (the hydroxide's excess, neutralized), some
    0.12 g among the crystals. The yield reads 98 % and x 11.7. The report judges what is weighed (the user's
    choice): the heated sample is the dish's salts as weighed, and x is worked from them.
  - The sessions re-made within resolution (the tables' two new species); alum's golden record re-made with the
    user's approval.

## 0.318.1 (2026-12-07, Stage 288; accessibility, its fourth part: a colour beyond its name, every tutorial by keys)

- `docs/TDD_288_ACCESSIBILITY_SPECTRA.md` (GAME_SPEC §13.18, its fourth part; §13.7, verify's fourth way; §18 D31; the
  roadmap's T-COM-A11Y, its fourth part; R-TEACH-5). Every digest, record and session as it was: the new quantities
  and the view's curve are read only where asked.
  - **A liquid's absorbance**: a vessel holding a liquid is read across its path at the middle of what it holds (the
    spectrophotometer's own sum, Stage 55, its walk through the layers shared): its absorbance at each nanometre from
    380 to 780, its peak and the L* of daylight through it, the lab's (`ItemView::spectrum`, `peak_nm`, `lightness`).
  - **In the readout**: a small curve under the colour's name and "absorbs most at 510 nm, absorbance 0.42" ("absorbs
    little" under 0.01); the tree's value and speech end with the same words.
  - **Colour as a quantity**: `lightness` and `absorbance_at` (its wavelength the measure, "510") for a vessel with a
    liquid: a monitor senses them, an alarm rings on them, the notebook records them (a colorimeter: to a whole and to
    0.001); the editor offers the liquid's peak and 450 to 650 nm.
  - **Every tutorial by keys**: verify's fourth way, `keys` (`chem_tool verify --modes keys`, `cg_verify`): each
    gesture by its keyboard twin at a person's pace, a key a fifth of a second, no pointer (a pointer's press fails
    it); ctest `verify_keys.<experiment>` (the long tier). Its first run took 6 of the 74 tutorials to their end; now
    all 74 (TDD 288 §5).
  - **What the keys found, fixed on the screen**: the cabinet's arrows skip its region round its parts, and Down past
    its last row scrolls it; Tab passes over a field without clicking it while a hand is full (or, under a tutorial,
    where its step does not ask for it); a square's Enter presses its item at the item's own point (and puts back
    there what it took up); a square in a thin item's footprint stands for it (a burette 3 px wide); every item over a
    square is a stop of that square's; the bench's Tab comes back to a square, and the arrows from its stops go back
    to the grid; glass tubing being laid by a fine point, a quarter of a square a press, said in cm; the stops a
    nanometre for a wavelength, a hundredth for a tap, a millilitre for the pour's share (said in mL); Enter presses
    an element at its own point (the cabinet's).
  - **At Stage 290's view** (main merged after the sign-off): the arrows go by where things lie, as at 1x; a thing
    past the view is reached by its square, the view following; a square's focus brings what it stands for into
    the view (a body behind the cabinet's panel); an item drawn over a square is followed by its own controls among
    the square's stops (a zinc strip's clip); Enter on the cabinet at its own point, a panel's as it is.
  - **The readout's graduated reading** ("reads 12.3 mL", a syringe's, a cylinder's) gave its places through
    `%.*f` to a formatter of doubles: on the Mac it read 0 places ("reads 12 mL"), on x86-64 Linux at times millions
    (one frame of minutes). Its places are now in its format; ctest `text_of_doubles` holds every `text_of` format
    to doubles. `verify_keys.*` each held to 900 s.

## 0.318.0 (2026-12-08, Stage 318; no branch stops the land train, and a stopped one is said)

- `docs/TDD_318_TRAIN_STOPS.md`. Tooling only: every digest, record and session as it was.
  - **One branch's error is that branch's.** A CHANGELOG the lint refuses once its version is given leaves that branch
    out of the train ("version"), the rest going on. On 2026-12-08 it ended the conductor (Stage 299's entry, below
    two newer versions): Stages 300, 299 and 297 waited 40 minutes with no conductor, their waiters silent.
  - **The lint and the pre-land see it first.** `tools/lint_changelog.py`: an Unreleased entry stands above every
    version (ctest `changelog_form`, at every gate). The pre-land gives its merge the train's version and lints it.
  - **A conductor that meets an error tries again;** the same error twice running ends that train's waits
    ("stopped", said with it). **A queue with no conductor is started again by any waiter** (three times at most,
    then said with the log's last lines), **and said at every make in every worktree**: `!! the land train is
    stopped`.

## 0.303.2 (2026-12-08, Stage 299; a land's gate without its long tail)

- `docs/TDD_299_LAND_TAIL.md`. Tooling and tests: every digest, record and session as it was (alum's golden record
  made again with its points: the same, digest for digest).
  - **A long play in parts.** Alum's strict run, its slowest shard's tail (pace 969 s, alum_lab.3 868 s, the
    recorder's leg 709 s on CI), is split at points its golden record's run stood at, three of them in the long wait of
    its step 19 at a quarter, a half and three quarters of its CPU. Each part is held to the record and ends at the next
    point digest for digest: `verify_golden.alum.0`-`3`, `pace_alum.0`-`3`, the recorder's alum leg from the wait's
    last point, alum_lab.3 from the last point. `make verify-record` makes the points again; `make pace-parts` then.
  - **The rest left to main.** A land's gate leaves `tools/ci/main_only.txt`'s entries to main's full gate, which runs
    them after the land.

## 0.303.1 (2026-12-08, Stage 300; the shadow lab, part 1: the pair and the toggle)

- `docs/TDD_300_SHADOW_LAB.md` (GAME_SPEC §13.20, §18 D32; the roadmap's T-KNOB-3, R-KNOB-5, R-KNOB-6). A lab may be a
  pair: the real lab and its ideal lab, the same lab with a preset's knobs off. A lab that is no pair behaves as
  before: every session and golden record is the same, digest for digest.
  - **The gaps, measured first**: combustion 17.6 % of the heat real, 71.7 % ideal; freezing water supercools to
    −4.41 °C real, freezes at 0 °C under `textbook`; a thermometer lags 101 s real, none ideal; the calorimeters
    differ by under 1 %.
  - **The pair**: the command `shadow {preset?, knobs?}` (and a bench's `"shadow"`) makes the ideal lab from the lab
    as it stands; `{off: true}` ends it. Every command goes to both, each lab with its own verdict, but a wait, `shadow`
    itself, and a knob command addressed by its new `"lab"` key. After every command and run, the lab behind runs to
    the other's clock (D32: one clock, one input). Saved, copied, digested and journalled as one: replays and resume
    points carry the pair.
  - **The toggle**: "real | ideal" in the room's corner; the lab pressed is the one drawn, read and poured by hand, and
    the other runs on in step. A refusal in one lab only is said on that lab's screen. In the settings, each preset
    has an "ideal" button that makes the pair, or ends it; with the ideal lab drawn, the knobs' rows set its own knobs.
    A reset keeps the pair. The toggle is keyed as any button.

## 0.303.0 (2026-12-08, Stage 303; a governor's cut not credited with its load's own fall)

- `docs/TDD_303_GOVERNOR_FALL.md` (GAME_SPEC §12.2, `O34`; the roadmap's T-GPU-4). The governor alone: every digest,
  record, session and golden as it was.
  - **A cut whose frames came down to their CPU's part is tried again.** The frames after a cut fall by all it could
    buy, and are down to their CPU's part: the budget before the cut is tried at once, as a probe, kept where the
    frames hold. When the room's view comes to rest (a few heavy frames, then 13 ms at any budget) the budget is back
    at the ceiling by frame 12 on the GPU, where it took 30 to 46 frames; every mark's mean frame as it was.
  - `O34` (e): after a heavy spell that ends by itself, the next 60 frames' mean budget is eight tenths of the
    ceiling's at least; its self-test fires on the rule before.
  - Open: the stood tubes seen close regressed on main after Stage 293 (every other frame 135 to 165 ms whatever the
    budget; not the governor).

## 0.298.3 (2026-12-06, Stage 264; over the brim and down the wall)

- `docs/TDD_264_OVER_THE_BRIM.md` (GAME_SPEC §6 Overflow, §11 Over the brim; the roadmap's T-LIQ-4, R-LIQ-4).
  - **The brim holds** what its liquid's tension holds over it (Gibbs' edge with Laplace's first integral): water
    stands 3.9 mm over a wide brim, a 50 mL beaker some 6 mL, less as a vessel turns (cos² of its turn).
  - **What is past it runs down the outside** as one rivulet on the screen's right, at its width and speed (Duffy and
    Moffatt's law, no faster than a fall from the brim): into a bath the vessel stands in, onto the bench (the tray),
    into the vessel it stands on, or, held up, off its foot as drops or a stream onto what is under it. Its liquid is
    on the wall meanwhile (`<vessel>~coat`), saved and digested.
  - **In the kernel**: an open cell, or a column's top, holds its brim over its volume and spills the rest to its own
    spill (`CellMeta::brim`, `spill_to`); V1, V2 and L1 hold it there.
  - **One notice** as a vessel runs over, for as long as some is on its wall; the tray's notice says nothing more of
    what a rivulet brings it.
  - **Records**: only where a vessel comes to its brim. separate, yield and quota within resolution; **dumas** (its
    bath holds 35 g over its brim) and **ksp** (an overfilled burette's outside drips into flask B) beyond, re-recorded
    with the user's approval; every session as it was.
  - **A stream poured by hand no longer flickers** (main's too): a bit the lab has landed is drawn landed while the
    frame's clock lags the lab's step. What is on a vessel's wall is reckoned exactly, so its rivulet runs from the
    brim to the bench while a hand's pour slows; a drop after a pour runs down as a bead of its own.
  - **ksp's second fill 20 mL, not 30**: 30 overfilled the burette, and what ran down its outside dripped into flask
    B uncounted (the student's [OH-] 17 % low). Re-recorded with the user's approval.
  - **Over the brim as over a lip** (the user's second look): slower than its drops become a stream (water: 1.7 mL/s),
    what comes over gathers on the brim's edge and leaves it a drop at a time (water: 0.079 mL), a bead down the wall;
    faster, a rivulet, one body with the vessel's surface, over the brim and down the outside at one speed and one
    width; from a raised foot, straight down as a lip's stream or drops. A stream into a full vessel reaches its brim.
  - **No drop waits on a rim** (the user's third look): a drop on a brim or over a pouring lip leaves once whole or
    after 10 s, whatever it is then; on a brim it is drawn going round it toward the rivulet's way. A tip's drop
    hangs as before.
  - **The rivulet no longer flickers** as a pour's rate changes or slows to drips: its way and width follow the brim's
    rate a little a frame, and a length that stops coming over runs on from the surface over the brim and down.

## 0.298.2 (2026-12-08, Stage 295; the rest of the lean pass's L4, measured and not built)

- `docs/TDD_295_LEAN_REST.md` (the roadmap's T-REN-LEAN-4, its last part). Findings only: no code changes; every
  digest, record, session and budget as it was.
  - **A pixel's path once a frame would gain nothing.** The GPU's parts' pass finds each part's pixel's path again
    (`path_of`). Found twice, against main's source on the GPU (two runs, the second with both results kept), it
    costs about 0.1 ms of the stood tubes close's 48 ms. Storing it per pixel would save at most that.
  - **One "what a body does at a wavelength" would gain nothing.** A flat pixel's layer (`shade_layer`) made to call
    the traced rays' formula (`body_does`) is the same bits at all 228 marks, with the same CPU work, but its passes
    compile 0.8 % larger written out. Not kept, by the user's choice.
  - L4 is complete. What is left of a heavy frame is its rays.

## 0.298.1 (2026-12-08, Stage 271; the physics knobs' walls, bath, probe and burner, and presets)

- `docs/TDD_271_KNOBS_C.md` (GAME_SPEC §13.19; the roadmap's T-KNOB-1 part C, R-KNOB-1, R-KNOB-2; T-KNOB-1 done). A lab
  with no knob set is as it was: every session and golden record the same, digest for digest. No kernel change.
  - **Seven knobs** (twenty-two in all): H2 `wall.capacity` (a massless wall: its rings held off for heat, each taken
    out of the network as a star, its column's cells joined to what is outside it), H3 `wall.conduction` (glass of no
    resistance), H4 `wall.film` (no film between glass and contents), H5 `boil.floor` (a hot floor by convection
    alone), H6 `reaction.heat` (isothermal: a bath at the room's temperature takes its reactions' heat), H8
    `probe.capacity` (a massless thermometer), H9 `burner.losses` (a spirit burner's whole heat to its vessel).
  - **Presets** (`data/knobs.json`'s `presets`): textbook ideal, no losses, instant equilibrium, closed system,
    reversible mechanics, isothermal; the command `preset`, and a tab of their own in the settings and the inspector.
  - Each knob held to its limit (`test_knobs_heat.cpp`).

## 0.298.0 (2026-12-08, Stage 298; CI's land gates counted right and started from the last land)

- `docs/TDD_298_PRELAND_WASTE.md`. Tooling only: every digest, record and session as it was.
  - **`tools/ci.py usage` counts a land's gates right.** A train's run is used when its commit landed. It had been
    counted as waste because its branch, `land/train`, never lands by name. An open branch's newest pre-land is
    reported apart, as "open". Since Stage 285: 3 % of CI's runner-hours went to nothing used, not 18 %.
  - **Every land's full gate starts from the newest trains' passes** (`ci.train_states`, a pre-land's too). A train
    right after another land had run that land's work again before main's cache was saved: the 296 train, tools
    alone, ran 95 runner-minutes on 294's code.

## 0.296.0 (2026-12-08, Stage 296; a land's waiter hears its outcome)

- `docs/TDD_296_LAND_WAITER.md`. Tooling only: every digest, record and session as it was.
  - **`make land` returns once its branch lands.** The refresh after a land forgot the landed branch's record before
    its waiter read it, so every `make land` that found a conductor running waited for ever (seven waiters, up to
    19 h). A train's outcome is now kept for a day (`land.recent_outcome`), which also restores `make land-status`'s
    last day and the banner's "landed" line. The waiter takes a queued tip that is already in main as landed.
  - **A lost train is said.** If the branch is out of the queue, no conductor runs and no outcome is written, twice
    running, the waiter says the train was lost and returns 1, so the land can be made again (Stage 288's train was
    lost, 2026-12-07).

## 0.294.0 (2026-12-08, Stage 294; a ray bent past the zoomed view comes to the room's wall)

- `docs/TDD_294_ROOM_CONTINUED.md` (GAME_SPEC §13.1). Every lab digest, save, session and golden reading as it was; at
  1x the pass is main's, bit for bit.
  - **A ray bent through the bench comes to the same background at any zoom** (the user's report: zoomed on a vessel
    of liquid, parts of it went darker where its rays were bent past the view's part of the screen). Since Stage 290
    they read the screen's own wall there, the cabinet's and the outbox's paint at 1x; now a ray from within the view
    reads the room at the view continued past it, as the view lays the whole room out, and one from a panel's pixel
    the screen's own wall, as at 1x (the scene's wall tables, the screen's after the room's).
  - **O18 at the view's edge**: a vessel at the view's right edge, at 2x and 4x, its rays landing past the view.

## 0.293.1 (2026-12-07, Stage 270; the physics knobs' kinetics and mixing, each off to its ideal limit)

- `docs/TDD_270_KNOBS_B.md` (GAME_SPEC §4.7, §13.19; the roadmap's T-KNOB-1 part B, R-KNOB-1, R-KNOB-2). A lab with
  no knob set is as it was: every session and golden record the same, digest for digest.
  - **The kernel's ideal limits** (§4.7): `CellMeta::ideal`, a bit a limit, set between steps, saved only where set:
    transport (a grain at its surface's rate alone), barrier (a supersaturated solution's excess out at once, a
    quantum a crystal), secondary (no crystals bred by stirring), bubbling (a cell's gas stirs nothing), mixed (a
    column's miscible liquids one layer), diffusion (nothing dissolved across its layers or sides by diffusion).
  - **Nine knobs** (fifteen in all): K2 `kinetics.transport`, K3 `kinetics.nucleation`, K4 `kinetics.secondary`, K5
    `kinetics.bubbling`, M1 `mixing.column`, M2 `mixing.diffusion`, M3 `mixing.jet` (a pour lands as a layer), M7
    `mixing.settling` (grains settle at once), M8 `mixing.sides` (a split vessel's sides held apart: `held`).
  - **The panels a group at a time**: heat, kinetics, mixing, mechanics, a tab each, in the settings and the
    inspector.
  - Each knob held to its limit (`test_knobs_rates.cpp`, `test_ideals.cpp`); the kernel's sweep under random ideal
    limits; guided steps converge under each knob that changes a rate.

## 0.293.0 (2026-12-07, Stage 293; the governor where the CPU's part is over the target)

- `docs/TDD_293_GOVERNOR_CPU.md` (GAME_SPEC §12.2 the budget held to what a frame costs, §18 O34; T-GPU-4). A
  behaviour change on the GPU only (what a player's frames come to); every digest, record and session as it was.
- **A frame held to its CPU's part, not left at the ceiling** (`lab::Governor`): Stage 187 lowered nothing for a frame
  whose CPU's part was over the target, and the stood tubes seen close, their scene composed in 10 ms, kept 300,000
  points at 60 to 100 ms a frame. The target a frame is judged by is now the longer of the target and its CPU's part;
  a frame its CPU's part explains still lowers nothing.
- **A judged raise where no cut answers**: kept frames and misses at the floor or held count together toward a raise;
  where any missed it is judged by what frames take past their CPU's part and taken back where they grow by an eighth
  of what it would cost a frame that is all rays (a bench whose frames no budget shortens climbs back from the floor;
  before, only a kept frame raised).
- **A judgement that reads the device's lag**: a cut or a raise is judged on eight frames after the two that are still
  the budget's before it (Stage 216: the four after it), and a hold ends where the frames grow half again.
- On the GPU (M3 Pro, governed, against Stage 187's rule on one build): the tubes close 71.9-75.2 ms to 37.0-37.8, a
  restart 34-35 to 25-33; the bench and the tubing as they were; the viewer's rest settling some 0.2 s later (a cut
  judged during a change of load: Open).
- O34 restated: (a) and (b) held to the CPU's part where it is longer; (c) a frame the CPU explains; (d) a steady
  load's mean frame within a quarter of the best budget's. Self-tests: Stage 187's rule under the tubes, a governor
  without the judged raise left at the floor.

## 0.292.1 (2026-12-07, Stage 290; the panels fixed under the zoom, an experiment opened fitted to its items)

- `docs/TDD_290_FITTED_VIEW.md` (GAME_SPEC §13.1). The view is the screen's: every lab digest, save, session and
  golden reading as it was.
  - **Only the bench zooms**: the cabinet with its trash and the outbox stay where they are at every zoom and pan,
    drawn, named, located, read aloud and lit as at 1x; the wheel over them scrolls them and never zooms; an item is
    carried across the seam either way.
  - **An experiment opens fitted to its placed items**: their box with a quarter of its size of margin on each side,
    at most 4x; an empty bench opens on its centre at 2x. Home and Ctrl/Cmd+0 go back to it; "whole" (1x, journal
    input `w`) and "fit" buttons in the view's corner.
  - **The optical pass clips the bench's bodies at the view's rect** (a tenth header vector; the panels' rays by their own depths, an eleventh), and the resample keeps
    the panels' settled pixels through a zoom.
  - **Plays and pupils press "whole"** to reach a square or an item of the bench past the view.

## 0.292.0 (2026-12-07, Stage 292; a landed worktree is its branch, files and all)

- `docs/TDD_292_LANDED_TREES.md`. Tooling only: every digest, record and session as it was.
  - **The train brings a landed branch's worktree along with it**, by a fast-forward in the tree, not by moving the
    ref alone. A ref moved alone left the files at the sign-off, so `git status` showed main's changes as the
    session's own (40 files in some), and `git commit -a` there would have undone main's version lines. Where the
    session's own changes are in the way, the branch stays put and the banner says how to bring it along.
  - **A landed branch's pre-land tree is removed at its land**, and `tools/worktrees.py prune` removes every landed
    tree. It never touches the train's or the verifier's tree, a session's tree outside `.claude/worktrees/`, or one
    made in the last three hours that is not a landed stage's (2026-12-07: 171 worktrees, 381 GB, removed by hand).
  - **A worktree on old shared tools is told at every make** to merge main, an hour after main changed them.

## 0.289.6 (2026-12-06, Stage 256; the room's water)

- `docs/TDD_256_ROOM_HUMIDITY.md` (GAME_SPEC §6, "A room's water"; `docs/DATA_SOURCES.md`, "The room's water"). **A
  behaviour change**: the room's air holds water.
  - **Humid air**: steam takes 45 % of water's saturation at the room's temperature, unless a bench's
    `room.humidity_pct` names another (0 to 100; 0 is the dry room of earlier stages). This is the middle of the
    30–60 % band that laboratories without humidity control are kept in. Copper sulfate pentahydrate now keeps its
    water in an open dish: its equilibrium with the trihydrate, about 30 % RH at 20 °C, is held to Cotti et al.
    2024's measurements. Water evaporates more slowly, and the room's air is lighter.
  - **What the humid air exposed, fixed in general**:
    - a trace makes no more gas than it holds (`boil_pressure`'s space);
    - dissolved matter crosses a tube's boundary only between two solutions (X2);
    - a parted layer takes its solvent's share of what is dissolved (T2);
    - the wall's contact memo is keyed by its liquid's matter;
    - "pour" from a vessel with no liquid tips it, nothing comes, and it is set back (gravimetric's person play).
  - **A vessel's pH and conductivity need a drop**: a probe reads a solution of 0.05 mL or more (the user's choice); a
    humid room's dew and a drained vessel's film read nothing.
  - **A solution dried out** (GAME_SPEC §8; the user's rule): a solution at the activity model's range's edge has its
    crystallizations at their balance (a second solver, the rated reactions that make a solid of the solution alone),
    and its solvent then leaves; a few passes a step. No reaction takes a cell past the range, a fast one in the
    step's own settling included (a leak: an ammine liquor's water boiled to its last quantum with 0.7 mmol of ions
    in it), nor the equilibria solved together (a drained copper sulfate film at the edge taken to 29.9). Invariant
    **X3**.
  - **New solids**: ammonium sulfate (NBS 1982; S° to the CRC Handbook's solubility) and brochantite, the basic copper
    sulfate (Zittlau et al. 2012's S°, NBS's ΔfG; log K 15.32 against the compilations' 15.22–15.44; it grows only on
    crystals of its own, which a dried-out solution gives it), each held by a measured test.
  - **A crystal whose ion is taken as it comes**: a rated reaction whose balance lies inside its first quantum (its
    product held under a quantum by the fast equilibria: brochantite's copper in ammonia, as the ammine) has its step
    judged on the cell as they leave it; brochantite dissolves into 1 M ammonia within seconds, into water only to its
    balance.
  - **The ammine experiment** is made as the sources make it (Brauer, Biltz and Hall, Horn and Taylor, the teaching
    manuals): its cake washed with 1:1 ammonia-ethanol, then ethanol, then acetone (a new bottle on the bench), dried
    on the suction until it holds under 5 mg of water, and warmed back to the room before it is weighed. The chilled
    cake takes the room's water as dew and gives it up within half an hour: 79 % collected (the sources' 76 to 96 %),
    its copper 25.92 % (pure 25.86); about 20 minutes at a person's pace.
  - **The copper ammines' pair with sulfate**: copper sulfate's Pitzer parameters (none measured for an ammine), so a
    concentrated ammine liquor's activities are a 2:2 salt's, not Debye and Hückel's alone (which let a cake's dew
    dissolve seven times the salt it does, and held its water); the salt's S° calibrated again to its solubility.
  - **A conduit's crossing takes each species' share to its nearest quantum**, so what stays keeps what crosses'
    composition: a syringe pushed to its last two quanta of water no longer keeps an ion of each of water's own in them.
  - **The guide** holds a gas's dissolved form (CO₂(aq), NH₃(aq)) to 1 % of itself a step: the iodine clock's water
    in the room's carbon dioxide converges again (0.86 of a resolution; the demo 0.2 % more steps).
  - **The guide holds a liquid's trace by its cell's measure**: a liquid under 1 % of its cell's matter changes by
    2 % of that 1 % a step, and a rate that uses such a trace up shortens no step. The room's dew freezing on ice cubes held the heating curve at 1/240 s (24,962
    steps to its 2,775); now 2,614.
  - The search, the cabinet's themes and the trust page count steam as room air.

## 0.289.5 (2026-12-07, Stage 287; a place read once, and a parts' list's room)

- `docs/TDD_287_PLACE_ONCE.md` (GAME_SPEC §12.2 A place read once, §12.3 A kept beam's parts are read apart; the
  roadmap's T-REN-LEAN-4, its first part). No behaviour: every digest, record and session as it was; the pass's
  digest the same bits as main's at 230 marks of 13 plays, in double and in single precision (`make pass-ab`).
- **A place read once, not once a wavelength** (`native/game/shader/optics_pixel.glsl`): of what a band reads of a
  layer at its point only the spectra's rows are the wavelength's. Which band of a layered or split vessel's liquid
  lies there, its temperatures there, whether it has a haze and bubbles at all, the wall behind a flat pixel, a
  group's member's frames and media at a step: each found once for the bands read there. A body with no bubbles is
  not asked for them. A band read alone (a part read apart) finds its places as it reads them, and its correction
  takes what the band just read of the beam. On the CPU the pass's work is 0.963 of main's (the room's view 0.895);
  on the GPU the room's view's frames at rest and at a restart are 8 to 14 % shorter, the bench's and a tubing's as
  they were, the stood tubes' close frame 3 % longer.
- **A parts' list has room for what a frame asks** (the Godot host): 393,216 parts a list, from 131,072. With
  bodies close together a frame asked up to 281,000 of one list, and the parts past its room were read in place on
  their pixels' lanes, the cost Stage 221 made the lists to end. The stood tubes seen close: the passes 126 ms a
  frame to 73 (the full pass 80 to 2); their restart 59 to 34; a tubing settling 46 to 34, its restart 89 to 54.
  The parts' buffer is 76 MB on the GPU, from 25.
- The source's ratchet (`tools/shader_budget.json`) rises in lines (7,072 to 7,266) and functions (282 to 300) and
  one per-thread global, said in the TDD; its written-out sizes fall.

## 0.289.4 (2026-12-07, Stage 281; what a beam's legs bring as light held to the bodies whose light it is)

- `docs/TDD_281_BEYOND_GEOMETRY.md` (GAME_SPEC §12.3, §18 O12; T-REN-3's last part, Stage 169's and 253's Open). The
  user chose the guard, then the hybrid (2026-12-07): the guard alone traced 53 % more rays in the tubes.
  - **O12 held where it failed on main**: in Le Chatelier's tubes the bath's later branches meet the tubes in it, of its
    own layer, whose colours no key held: their light was kept as it was (75 of 82 checks failed; nothing visible, 1.8
    on the eye metric at worst). A kept beam now keeps the tags of the lights of the bodies its legs brought as light,
    up to four, and is traced again where one changes (each body's light's tag: its rows exactly, its temperatures, its
    glow and bubbles; the scene's composing makes it).
  - **The body a beam's later branch meets next past its own kept as geometry**, coloured where the beam is read, as
    its own is (Stage 169); what comes from beyond it is kept as light, held by the guard. The tubes' colours moving at
    every step trace again 6 % more rays than main's (the guard alone: 53 %); a kept beam's record is 64 vec4s (59).
  - **Main's verification on Windows again**: `chem_tests.math.7` held Windows' `expm1` to 2 ulps of ours; it is 3
    (Stage 257's bound, the C library's own error with ours).
  - **The colours of what stands behind a body out of its beam key**: a change of colour traces again only the beams
    that met it, not every beam of every clear body in front of it on another layer. The history key keeps them.

## 0.289.3 (2026-12-07, Stage 269; the physics knobs, part A)

- `docs/TDD_269_KNOBS.md` (GAME_SPEC §13.19; the roadmap's T-KNOB-1, R-KNOB-1..3). A lab with no knob set is as it
  was: every session and golden record the same but bell_jar's and torricelli's, made again within resolution (below).
- **The physics knobs**: a phenomenon turned off to its ideal limit, never deleted. `data/knobs.json` (chem-knobs/1)
  holds six: H1 `loss.room` (an adiabatic outside), H7 `stir.heat` (a stirrer that mixes without heat), M4
  `exchange.diffusion` and M5 `exchange.buoyancy` (a mouth that lets nothing out by diffusion, or by buoyancy), W2
  `pump.efficiency` (an ideal pump), W3 `safety.burst` (unbreakable glass).
- **Set at a bench, at an item, or by the command** `knob {id, on, item?}` (journalled): an item's own over its bench's,
  over on. Saved and digested only when set: every knob set on is a lab with none.
- **Resolved at the step's head**: H1 and H7 hold the Heat and Work processes off along the edges they name (Stage
  266's masks), set again only when the world's edges or a knob change; the others set the values the lab sets each
  step at their limit. A loaded lab goes on as the one saved, through a knob set on again before its step.
- **On the screen**: the author mode's inspector has the bench's knob rows and an item's own; the settings have the
  lab's, set as the rules are, held in a published challenge. A sealed vessel whose glass cannot burst says so.
- **A fix to the pump's work** (GAME_SPEC §13, A bell jar): its compression is priced at the warmer of the jar's gas
  and the air, not at the jar's alone. A jar pumped down colder than the air had its pump's heat fall short of its
  gas's fall in entropy, hidden at the glassware's efficiency of a quarter and found by T2 at an ideal pump.
  bell_jar's and torricelli's records made again: every reading within its resolution, the most the jar's
  temperature in torricelli by 0.02 of it.

## 0.289.2 (2026-12-07, Stage 286; a GPU run on a snapshot: the tree free while it waits and plays)

- `docs/TDD_286_GPU_SNAPSHOT.md`. Tooling only: every digest, record and session as it was.
  - **Every GPU run plays from a snapshot of the project taken when it is asked** (`tools/gpu_snapshot.py`: an APFS
    clone of `engines/godot`, its extension, data and shaders as built then, removed after): `make screenshots`,
    `gpu-parity`, `pass-cost`, `prism-shots`, `pass-times` and `compile-cost`. The tree edits and builds (`make
    native`) while a batch waits for the GPU and plays, and what plays is what was asked.
  - **`pass-times` and `compile-cost` put their versions' sources into the snapshot's copy**, never the tree's: a
    build meanwhile no longer writes over a version being timed, and nothing is put back.

## 0.289.1 (2026-12-07, Stage 285; CI spent once on what lands)

- `docs/TDD_285_CI_ONCE.md`. Tooling only: every digest, record and session as it was. Measured first: the long tier
  on every push (approved) would raise CI's spend by about half for 3 of 12 failed pre-lands, so the user chose to cut
  the waste instead: 32 % of CI's runner-hours since the train went on pre-lands whose merge never landed.
  - **A pre-land under the train runs once**: a main that moved after it is checked by a merge alone (`git
    merge-tree`: still clean, or the files in conflict), not CI's full gate again.
  - **A train's CI gate starts from its branches' pre-lands' gate states** (`tools/ci.py train-states`,
    `tools/gate_cache.py union`: artifacts, as a cache is its branch's alone): it runs only what they did not pass.
  - **The land queue's every change is noted** in `land/queue.log`; a pre-land keeps the train's outcome in its state.

## 0.289.0 (2026-12-07, Stage 289; a11y_twins' syringe case holds its view)

- `docs/TDD_289_TWINS_VIEW.md`. A test's fix after Stage 278 (main's sanitizers on Linux): every digest, record and
  session as it was. `lab_tests.a11y_twins.3` read the syringe's id through a pointer into a temporary view's items,
  after the view was gone. It now holds the view.

## 0.284.2 (2026-12-07, Stage 282; the first-year canon: boiling-point elevation, sulfate by weight)

- `docs/TDD_282_CANON.md` (GAME_SPEC §8, §10, §13.7; R-Y1-1, the roadmap's T-Y1-1). No kernel or lab code changes:
  every digest, record and session as it was; the new experiments add their own.
  - **The experiment `boiling_point`** (experiment 32): a beaker of water and one of 1.00 mol/kg sodium chloride
    heated side by side on quarter-open flames, their temperatures logged. The water holds near 100 C; the solution
    flattens 0.97 K higher and climbs as its water boils away. Its report: the elevation (guessed first) and the
    ebullioscopic constant (0.48 against an ideal 0.512). The first bench with two burners.
  - **Boiling points held to a measurement**: the model's elevation against Clarke and Glew 1985 at 0.5, 1 and
    2 mol/kg, within 0.7 % (`measured:`, DATA_SOURCES "Boiling points of solutions").
  - **The experiment `sulfate`** (experiment 10): an unknown sodium sulfate's barium sulfate, brought out by barium
    chloride in dilute acid, filtered into a weighed crucible, washed, dried to constant mass and weighed (0.04204 M
    found against 0.04205).
  - The first year's status refreshed: 10 and 32 shipped; 48 partial (no Nernst or concentration cell); 49 and 51
    shipped.

## 0.284.1 (2026-12-07, Stage 268; cells by role, each walk over its role's list)

- `docs/TDD_268_CELLS_BY_ROLE.md` (GAME_SPEC §4.9; the redesign's T-CORE-8, its last part; R-CORE-2).
  **Every digest, record and session as it was.**
- **A cell's roles follow from its fields** (`CellRole`, `cell_roles`): reservoir or matter, rigid, elastic, layer,
  column, piston, tube, passing, split, the world's own.
- **The world keeps each role's cells in index order** (`World::cells_of`) at every change, exactly (`roles_kept`,
  asked by the random sweep).
- **Each walk over one role walks its list:** the rated reactions, the plungers, the overflow, the gas tree's roots and
  sealed groups, the closure's tops, the layers' equilibria, the columns' heads, gravity's and the surface's cells.
- T-CORE-8 is complete: the base of the physics knobs (T-KNOB-1).

## 0.284.0 (2026-12-07, Stage 284; outcomes that cannot be misread: the sessions' dev pains, second part)

- `docs/TDD_284_CLEAR_OUTCOMES.md`. **Tooling only**: every digest, record and session as it was.
  - **A pre-land ends with its verdict**, `PRE-LAND OK` or `PRE-LAND FAILED` with what failed, and every make says a
    failed one until the branch moves on (a failed CI gate read as a pass cost a session 37 minutes).
  - **A remote run's failed shard** has its log fetched and its failed tests said as soon as it ends, not when the
    whole run does.
  - **`make verify-record` names the readings that moved** and by how much of their resolution, for the TDD's table.
  - **A test filter that matches nothing fails** (a comma in it, which the test runner splits at), and the goldens
    step says to stage a re-record that was meant.

## 0.283.0 (2026-12-07, Stage 283; slots told at once: the sessions' dev pains, first part)

- `docs/TDD_283_SLOTS_AT_ONCE.md`. **Tooling only**: every digest, record and session as it was. Every session put
  first a run that waited five minutes for this machine's slots and was then refused (a day: 18 of them, 90 minutes
  waited for nothing).
  - **A run is told at once** when its wait would pass five minutes, with who holds the slots and their time left;
    a wait that ran past it anyway is kept while the slots are a minute off.
  - **A build takes no more slots than it has files to compile**, and **a short run takes free slots** the runs
    ahead of it cannot use yet, where it ends before they could start.
  - **`make gate` with documents alone** changed takes no slots; a refused gate says CI's commit gate takes it.
  - The GPU's lock says how long its holder has left.

## 0.280.1 (2026-12-07, Stage 278; accessibility: every drag a twin, every control a key, targets of 24 pixels)

- `docs/TDD_278_ACCESSIBILITY_TWINS.md` (GAME_SPEC §13.18, its third part; §18 D30; the roadmap's T-COM-A11Y, its
  third part; R-TEACH-5). **Every digest, record and session as it was.**
  - **A handle's line by two clicks**: a part's signal port, a monitor's sensing port or a condenser's outlet clicked
    holds its line, which follows the pointer (or the keyboard's focus) until the next press ends it there; Escape
    lets it go. (Stage 134's click on the item is replaced: a part is picked up by its middle.)
  - **Targets of at least 24 pixels**: every item's and handle's press area, drawing unchanged; where they overlap,
    the nearest centre takes the press.
  - **Into a square by Tab**: on a bench square, Tab goes through its item's own controls (a plunger, an outlet, a
    probe, clips, jacks, a tube's ends), then on; Shift+Tab and Escape back to the square.
  - **A syringe's plunger by the arrows**, a graduation a step, the hand holding it there until the focus leaves; and
    held at a typed volume from its readout ("hold at 60 mL", "let go").
  - `data/plays/keyboard_twins.json` (a monitor sensing the fizz flask, wired to an alarm) and
    `data/plays/keyboard_plunger.json`, by keys alone. A play sends the pointer nothing until it points.

## 0.280.0 (2026-12-07, Stage 280; a play's frames on the screen's clock)

- `docs/TDD_280_FRAME_CLOCK.md` (GAME_SPEC §12.3; Stage 253's Open). Every digest, record, session and picture as it
  was (`make pass-ab`: the same bits, 230 marks of 13 plays).
  - **The view's rest and the probes' scene go by the screen's clock**, its frames' seconds summed, not the machine's
    (`Impl::screen_ms`). Live play is as it was. A play's view rests after the same frames on every run, under any load,
    with no tool setting a clock. `Ui::set_clock` now sets only what a frame's work costs (the steps' budget, the
    probes' rays).
  - **The host's exposure steps by the frame's seconds** (`OpticsCompute::set_frame_seconds`: 1/120 s in a play), not
    the machine's time between two runs.
  - A test runs a play under a machine clock that stands and one that leaps a second a frame, frame for frame alike.
    Stage 42's O20 and Stage 187's play at rest give frames instead of moving a clock.

## 0.279.6 (2026-12-07, Stage 272; each pass's milliseconds on the GPU, by a play's mark)

- `docs/TDD_272_PASS_TIMES.md` (GAME_SPEC §12.3 The pass's digest; the roadmap's T-REN-LEAN-0, its fifth part).
  **No behaviour: every digest, record and session as it was.** The per-pixel source is untouched; the host prints
  only under `LAB_PASS_TIMES`.
  - **`make pass-times`** (`tools/pass_times.py`; ctest `pass_times_self_test`): a play in a window, the governor
    off, the host's list ended after each kind of pass and the device waited for; each mark's median frame by pass
    (the screen's, the corners', the lean beams', the full beams', the parts apart, the meter), the pixels listed
    and the corrections put apart. `BASE=<commit>` and `STUB=f,g` play another source turn about with the tree's:
    a mark is "apart" only where the turns do not meet. `WHOLE=1` one wait a frame, `PLAIN=1` and `GOVERNED=1` the
    frame's own (a play's rows now give each mark's mean), `RAYS=`, `FPS=`.
  - **Code a frame does not reach costs it nothing**: the screen's pass at under half its written-out size and the
    lean passes at two thirds run in the same milliseconds at every mark. A smaller source is for its readers (and,
    where a stub shows it, the first compile: TDD 259), not for the frame.
  - **Tracing is 55 to 90 % of a heavy mark's passes**, the corrections a quarter to a third of the moving marks;
    the drawn bubbles' test costs the stir's lean pass 1.4 ms with no bubble drawn.
  - **On the bench a player's frame is the CPU's**: with all tracing stubbed no unwaited frame moves. Pour and rest
    (19 to 20 ms, over the 8.3 ms budget) are the lab's own frame: the hand's pour solved for the hand and again
    for the view, the scene composed. The pass binds a frame with bodies close together (the tubes close: 117 to
    128 ms, 82 to 98 governed), a scene settling and a restart.
  - **A waited mark's milliseconds belong to its run's rate**: the device took 7, 21 and 11 ms for the stir's same
    lists as its frames came (unwaited, waited, held to 15 a second); why is open. They compare versions and
    passes; a player's frame is the unwaited one.
  - Beside: `shader_compiles` without its tools fails on the gates' Linux runners alone, and the Mac runners
    install no `glslang` (macOS on CI is main's smoke: Stage 263); `tools/slots.py` takes a Godot by its program,
    not by a line that names the project's folder.

## 0.279.5 (2026-12-07, Stage 277; records re-made on the train, each session told: the merge train's third part)

- `docs/TDD_277_TRAIN_RECORDS.md`. **Tooling only**: every digest, record and session as it was.
  - **A train re-makes the sessions' records** where a branch's merge marks them: played on the train's build and
    re-recorded where every reading is one side's or within its instrument's resolution, the branch landing in the
    same train; a reading beyond leaves it out for the user's approval, as before.
  - **Every make says its branch's land outcome**: a land once, a conflict, a records' move or a failure until the
    branch moves on.
  - **`make land-status`**: the land queue, the train on its way, the last day's outcomes.

## 0.279.4 (2026-12-07, Stage 276; lands by a queue and a train: the merge train's second part)

- `docs/TDD_276_LAND_TRAIN.md`. **Tooling only**: every digest, record and session as it was. The user: no session's
  time spent waiting its turn to land, and no CI spent on what is not used; a failed train halved.
  - **`make land` queues the branch** (`tools/train.py`), and a conductor lands every queued branch together: merged
    on main's tip one after another, one fast tier and **one CI full gate** for them all, then main and the branches
    pushed at once. A branch that conflicts, or whose records the merge would move, is left out with its reason.
  - **A failed train is halved**: the first half is gated alone next, the rest after it; a branch failing alone has
    its failed jobs run once more, then leaves the queue with its log.
  - **A refresh after a land pushes nothing to CI**: the train's gate is the one a land waits for.
  - `LAND_TRAIN=0`: one land at a time, as before.

## 0.279.3 (2026-12-07, Stage 267; links by kind, each process walking its own list)

- `docs/TDD_267_LINKS_BY_KIND.md` (GAME_SPEC §4.8; the redesign's T-CORE-8, its second part; R-CORE-2).
  **Every digest, record and session as it was.**
- **An edge's kinds follow from its fields** (`LinkKind`, `link_kinds`): drain, work, column, side, mouth, conduit,
  tube, pump.
- **The world keeps each kind's edges, and each cell's own, in index order** (`World::links`, `World::edges_of`) at
  every change, exactly: a kind set back to nought leaves its list (`links_kept`, asked by the random sweep).
- **Each process walks its own list**, and a walk from a cell its own edges: the work, pumps, drains, mouths, conduits,
  columns and sides; an electrode's contacts, a tube's ports, the gas tree, the circuit's paths and energy tree.
- **A circuit's elements are links of the graph** (`World::circuit_links`); `World::joined` gives the cells one part
  of the bench is.

## 0.279.2 (2026-12-07, Stage 274; the impact map on Linux, nightly again)

- `docs/TDD_274_IMPACT_LINUX.md`. **Tooling only**: every digest, record and session as it was.
  - **`impact.yml`** (what each test entry reaches: the result cache's keys, the sanitizers' cover) runs on Linux's
    runners, nightly when main moved, in 8 shards. Stage 263 had left it by hand alone (macOS's runners).
  - The reads' tracer (`tests/support/trace_reads.c`) on Linux by `LD_PRELOAD`; `tools/impact.py` finds llvm's tools
    of clang's version; `impact.py check-map` fails a shard whose map traced no reads or ran no sources.

## 0.279.1 (2026-12-07, Stage 275; CI's waste cut: the merge train's first part)

- `docs/TDD_275_CI_WASTE.md`. **Tooling only**: every digest, record and session as it was. The user: land every
  session's work as fast as possible, and spend CI on nothing unused. 2026-12-05 to 07: 440 runner-hours for 74 lands,
  182 of them (41 %) on runs cancelled or superseded (`tools/ci.py usage`).
  - **The commit gate** (`stage.yml`): a newer push replaces a run still waiting, never one running; no runner asleep
    for 3 minutes before each gate (16 runner-hours), no gate cancelled part way (42); none for documents alone over
    a commit whose gate passed.
  - **The smoke and the determinism probe** run from main's verification once main is quiet, not after every land.
  - **`docs/ARCHITECTURE.md` and `docs/roadmap/REQUIREMENTS.md`** merge by themselves where two stages added lines
    at one place (`tools/merge_added.py`): a refresh no longer stops on them.
  - `tools/ci.py usage`: what CI spent, by workflow and by land, and what of it nothing used.

## 0.279.0 (2026-12-07, Stage 279; the passes' budget held alike on every machine)

- `docs/TDD_279_PASS_BUDGET.md` (GAME_SPEC §12.3 The pass's digest). **No behaviour**: a test's rule and its record.
  ctest `shader_compiles` (Stage 259) failed on this Mac on main's own tree: it held a pass's counts to the
  instruction where the tools are the record's and within 2 % on the runners, whose tools are others, so Stage 255's
  six instructions more a pass landed there and then failed every session's commit gate here.
  - **One allowance on every machine**: a pass may be up to 2 % over `tools/pass_budget.json`, whatever the tools;
    the entry's line says when the counts are no longer the record's. A stage that adds to a pass still re-records
    (`tools/pass_compile.py --write`); over 2 % it must.
  - **The record made again** at main's tip (Stages 255 and 253: eight or nine instructions more in seven passes).

## 0.273.0 (2026-12-07, Stage 273; accessibility: colour named, every slider by the arrows, readings said)

- `docs/TDD_273_ACCESSIBILITY_COLOUR.md` (GAME_SPEC §13.18, its second part; §18 D29; the roadmap's T-COM-A11Y, its
  second part; R-TEACH-5). **Every digest, record and session as it was**: the reader reads the scene, never the lab.
  - **A vessel's colour named as drawn**: what the optical pass shows at the middle of what it holds, under the room's
    light, named by ISCC–NBS's 29 Level 2 names (the nearest of Kelly 1958's 267 centroids by CIEDE2000) with its
    lightness 0-100 (`lab/colour_names.hpp`; `data/colour_names.json`, made ahead by `tools/colour_names.py` through
    the 1943 Munsell renotation; ctest `colour_names_source`). In the readout ("colour: blue, lightness 86"), the
    tree's value and what is said.
  - **Every slider by the arrows**: a burner's valve, a tap's or cap's share, a wavelength, the pour panel's share,
    a stop at a time (the press a click at that value makes); its setting the element's value and said. The clock by
    Up and Down too.
  - **A focused reading said once it settles**: held a second, at most every two; an item's value its readout's
    headline; a bench square's words carry what stands on it.
  - `data/plays/keyboard_colour.json`: the fizz experiment by keys, the flask's colour heard.

## 0.266.2 (2026-12-06, Stage 260; the simulation's rates over their own step)

- `docs/TDD_260_STEP_RATES.md`. **A behaviour change** (the user's decision at Stage 233's look): a spirit burner's
  light and a vessel's mouth's buoyant exchange read the last step's burning and outflow over that step's own length
  (`Simulation::flows_seconds()`), not over the length set since: a short step after a long one no longer radiates
  the long one's burning at the short one's rate, and a cooling flask's long step no longer floods its mouth's
  exchange in the step after. A cell's report reads its reactions' rates so too.
- Records: the demo's session re-made (every reading within resolution); 22 golden records made again on macOS, 20
  within resolution, and hydrate and alum (an open dish over a flame 0.4 and 1.1 °C cooler at 500 °C, its air
  exchanged at its true rate) with the user's approval.

## 0.266.1 (2026-12-06, Stage 253; what a re-keyed frame of the close-up costs, and two fixes)

- `docs/TDD_253_REKEYED_FRAMES.md` (the roadmap's T-GPU-4). **Every digest, record, session and picture as it was.**
  - **`LAB_TWICE=k`** (the source's `OPTICS_TWICE_ASKED`, a study's): a part of the full pass run twice, the second kept
    only where it never can be. At the close-up's re-keyed frames the full pass's 35 ms is some 6 of tracing and 15 of
    the fixed estimate's colour, with up to 15 more where its walls are found afresh.
  - **Measured and not kept**: the fixed estimate across lanes and the step split (the pass is bound by its steps'
    count); skipping unchanged re-reads (it never fired); the rows a beam's rays meet kept body by body (4 of some 200
    beams traced at the bath's changes clear: their rays cross the bath's own changed rows).
  - **A cabinet picture leaves the screen's scene as it was**: a supply's picture was composed into it, and the next
    scene of the screen, told from the picture's, had every body new (on the GPU every kept beam traced again).
  - **`lab_tests.rekey.2` on its frames' clock**: the play's `rest` waited on the machine's clock, so the lab met the
    bath's changes in 1 to 7 of its 40 frames (it failed under load); now 4, at every run.

## 0.266.0 (2026-12-06, Stage 266; the step's parts as a list, each entry named by its part, parts held off)

- `docs/TDD_266_PARTS_HELD_OFF.md` (GAME_SPEC §4.7; §18 K0; the redesign's T-CORE-8, its first part; R-CORE-2).
  **Every digest, record and session as it was.**
- **The step's parts are one table** (`STEP_PARTS`) in §4.5's order. The circuit is a process of its own, the ninth;
  `StepFlows` keeps its eight rows.
- **Each ledger entry names the part that made it** (`LedgerEntry::process`).
- **A process may be held off in a cell or along an edge** (`CellMeta::off`, `Edge::off`, `World::set_off`), and then
  moves nothing there. The settling's mask holds a cell's fast equilibria.
- **K0 checks it** on every step. The checks that ask for what a process does (P1, V1, V2, L1, L2's shares) pass by
  where that process is held off.
- **Saves:** a cell's and an edge's `off` are saved and digested only where set.
- **The base of the physics knobs (T-KNOB-1).**

## 0.263.5 (2026-12-06, Stage 262; accessibility: the element tree and the keyboard)

- `docs/TDD_262_ACCESSIBILITY.md` (GAME_SPEC §13.18; §18 D28; the roadmap's T-COM-A11Y, its first part; R-TEACH-5).
  **Every digest, record and session as it was**: a press by key is the press a click makes.
  - **The element tree** (`lab/a11y.hpp`, `Ui::elements`, `cg_ui_elements`): every element of the screen now, in
    reading order by group, each with its name (the screen's own), role, label (what is drawn within it), value,
    state, actions and rectangle; the bench one grid of squares. Only the top layer's (the closing question, side by
    side, the replay bar, the list, the lab); what an open panel covers left out.
  - **The keyboard**: Tab and Shift+Tab between the groups and controls (a grid group one stop); the arrows square by
    square on the bench, box to box in the cabinet and Storage, row to row in the lists, the clock's speed a stop at a
    time; Enter or Space presses, Shift+Enter (or the menu key) the right button; a ring at the focus, gone at a
    pointer's press.
  - **Speech**: what the focus comes to is said (`Ui::take_spoken`); the settings' "read aloud" says it through the
    platform's text-to-speech; the host publishes the tree as AccessKit nodes, so a screen reader reads it and
    presses through it.
  - **Plays by keys**: chem-play/1's `key`, `until`, `arrows_to`; `data/plays/keyboard.json` plays the fizz
    experiment to its end by keys alone.

## 0.263.4 (2026-12-06, Stage 255; each side-by-side screen its own optical pass)

- `docs/TDD_255_SIDE_PASSES.md` (GAME_SPEC §13.17; §18 O18 below 1; the roadmap's T-COM-4, R-COM-4). **Every digest,
  record and session as it was**: what a screen's pass is made at is not the lab's.
  - **Side by side, each screen is lit by its own optical pass** at half the pixels each way, beside the lab's (its
    passes compiled once): glass, liquids and flames as on the lab's own screen. Flat until the lab's passes are
    compiled, and with no pass at all.
  - The scene of a screen at its pass's scale (`Ui::set_pass_scale`, `cg_ui_set_pass_scale`): the same room smaller
    (O18 at 0.5). `LAB_PASS_SCALE=0.5`: the lab's own pass so, a probe held to the truth on its pixels.
  - **A level pack's replays** (Stage 245) can be compared and watched side by side, as a folder's.

## 0.263.3 (2026-12-06, Stage 259; every pass of the optical shader compiled off the GPU, and its cold compile measured)

- `docs/TDD_259_PASS_COMPILED.md` (GAME_SPEC §12.3 The pass's digest; the roadmap's T-REN-LEAN-0, fourth part).
  **Every digest, record, session and picture as it was**: the per-pixel source and the renderer's key are untouched.
  - **ctest `shader_compiles`** (`tools/pass_compile.py`): each of the Godot host's thirteen passes' sources,
    assembled as the host assembles it, compiled by `glslang` at every gate and on the runners; before, the shading
    language's compiler saw the shader in a window alone. A compiler's line is said in the file a person edits. Held
    to the host on a GPU: `LAB_DUMP_SOURCE` and `--against` (the same text, thirteen passes), and the host's own
    SPIR-V (the same counts).
  - **What a pass holds, held** (`tools/pass_budget.json`; `make shader-profile`): its SPIR-V's functions and
    instructions, and its `main` with every call written out where it is made, counted after `spirv-opt` has carried
    constants through (what the device's compiler is left with). `--table`, `--callers F`, `--stub f,g`.
  - **`make compile-cost`** (`tools/compile_cost.py`): each pass's cold compile on the device, a base's per-pixel
    source and the tree's with functions stubbed beside it.
  - **Found**: a first opening compiles its thirteen passes in 4 to 5 minutes on an M3 Pro, the two full beams
    passes 85 % of it; about two thirds of those two is the corrections' tracing they carry for themselves beside
    the correction passes (said to Stage 253's session); the drawn bubbles cost no compile seconds; a pass's seconds
    do not follow its size, so a change's gain is measured with a stub. glslang already leaves out of a pass what
    its `main` does not call (the meter's pass: 17 functions of 280): the split into modules brings no compile time.
  - New build tools: `glslang` and `spirv-opt` (`brew install glslang`; apt `glslang-tools spirv-tools`).

## 0.263.2 (2026-12-06, Stage 257; the lab off the C library's math: the same bits everywhere)

- `docs/TDD_257_PORTABLE_MATH.md` (R-CORE-3, met). **A change of behaviour in the last bits**: every session, golden
  record and pinned digest made again; every reading within its instrument's resolution but alum's and ammine's,
  re-recorded with the user's approval.
  - **`chem::portable`** (`chem/math.hpp`): the C library's functions built from the core's own kernels; the lab
    calls them, never libm (ctest `lab_no_libm`; the renderer's files apart), and so does `chem_glassgen`.
  - **The same bits** on the Mac, Linux x64 and wasm32, with one thread and four: the determinism probe is strict,
    and every entry runs on Linux's runners (`tools/ci/mac_only.txt` empty).
  - `hypot` is correctly rounded: one ulp of a vessel's diagonal moved ammine's ethanol pour by 1.2 g.
  - **Open**: alum's and ammine's outcomes amplify any last bit by percents (crystals, heating until dry, pouring
    to the mark); reproducible now, not yet robust.
  - The step's cost: demo +4.3 %, pressure +1.8 % (instructions).

## 0.263.1 (2026-12-06, Stage 246; a dry supply an acid or a base in the cabinet's tabs; its parts as the bench shows them; what each thing is)

- `docs/TDD_246_DRY_ACIDS.md` (GAME_SPEC §13.1 Supplies: its tabs). **Every digest and session as it was**: the
  screen's tabs alone.
  - **A dry supply is an acid or a base** by the pH of 1 g of it in 100 g of water at 25 C (a supplier's sheet's
    10 g/L), its fast reactions and its crystals' dissolving solved together: KHP under acids, sodium carbonate,
    chalk and slaked lime under bases; ammonium chloride, sodium acetate, bicarbonate and salt neither.
  - Worked out once for each supply's template, as the bench is first viewed, never at a frame.
  - Where the open file withholds pH, no supply is an acid or a base (Stage 241's liquids too): the tabs would tell it.
  - **A part's box as the bench shows it** (the user's addition): its face, lamp, ports and a timer's strip drawn by the
    optical pass at the box's size, the glass tubing's a stretch of tubing; pictures like the supplies', built ahead.
  - **What it is**: the right button on a cabinet's supply, part or tubing shows what it is and how it is used
    (`data/about.json`, `chem-about/1`: one text for every kind and glassware the cabinet can hold).

## 0.263.0 (2026-12-06, Stage 263; macOS on CI only as main's smoke)

- `docs/TDD_263_MACOS_CI_MINIMAL.md`. **Tooling only**: every digest, record and session as it was. The user: macOS
  runs at a bare minimum, the smoke in main's verification and nothing else; anything more by hand.
  - **The gates** (`gate.yml`) run on Linux alone: no `macos` job in a pre-land, a land's `main` or `verify-main`.
    The Mac's share (`tools/ci/mac_only.txt`: the records' digests) is this machine's: `make gate` before each commit.
  - **Remote runs** (`remote.yml`, `tools/remote.py`): Linux alone; `OS=macos` and a command that writes a record are
    refused; a check says how many Mac entries it left here.
  - **The smoke** (`smoke.yml`): Windows and Linux after a land; macOS only from `verify-main.yml` (`macos smoke`) or
    by hand (`-f os=macos`). `impact.yml` no longer nightly: by hand.

## 0.261.0 (2026-12-06, Stage 261; a vessel's layers painted flat)

- `docs/TDD_261_FLAT_LAYERS.md`. **Every digest, record and session as it was**: the room drawn flat alone (before the
  GPU's passes compile, or at OFF). A vessel's layers are painted between their own levels, inside its glass: the band
  table's ends that are none (−1e9, 1e9, the tracer's) were painted as heights, a billion centimetres up and down, and
  Godot could not cut those polygons into triangles ("Invalid polygon data, triangulation failed"). The surface line at
  the liquid's top; a part under a quarter pixel not painted. Every bench painted flat is held to what a host can draw.

## 0.258.2 (2026-12-06, Stage 250; two replays side by side on one transport)

- `docs/TDD_250_SIDE_BY_SIDE.md` (GAME_SPEC §13.17; §18 D26; the roadmap's T-COM-4, R-COM-4). **Every digest, record
  and session as it was**: it plays journals and writes none.
  - **"watch side by side"** in a comparison shows the two runs' replays across the screen, A left and B right, on
    one transport: play, speed, the track, back.
  - **In step by their steps**: each step both took begun together, the faster run waiting at it; or **by their labs'
    clocks**: each where its clock is.
  - Under each screen, the step it is in and its lab's clock. Each screen is drawn flat for now.

## 0.258.1 (2026-12-06, Stage 245; level packs)

- `docs/TDD_245_PACKS.md` (GAME_SPEC §13.15 Level packs; §18 D24; the roadmap's T-ED-5, R-ED-6). **Every digest,
  record and session as it was**: the list and the host alone.
  - **A pack** is a zip of stored entries (`zip -0`; a compressed one refused, saying why): `experiments.json` and the
    benches and tutorials it names, and optionally replays (`lab/pack.hpp`). Refused whole where a path leaves it, an
    entry is missing or a level does not open.
  - **Read at start** from `user://packs/`; "import a pack" in the list's packs panel chooses a zip with the system's
    dialog and copies it there. A pack's levels follow the game's and the player's own, each marked "pack: <name>"
    and named `<name>/<id>`, each with its files' identity: a published challenge, its replays judged as the game's.
  - **"Make a pack"** from the player's own levels, ticked and named, written to `user://packs/`;
    `chem_tool pack make DIR NAME [ID ...]` and `chem_tool pack check FILE.zip` the same headless.
  - **"With my replays"**: the player's own journals of each ticked level, by its identity, go in; a pack's replays
    are rows of the replay library (Stage 243) "from pack: <name>", played as any replay.
  - `data/plays/packs.json` at a person's pace; the host's suite reads a pack from its folder.

## 0.258.0 (2026-12-06, Stage 258; the sanitizers' CI share)

- `docs/TDD_258_CI_SHARE.md`. **Tooling only**: every digest, record and session as it was. Main's verification failed
  at 16d48c9b0: `main (asan)`'s jobs died writing `.ci/share.txt`, `.ci` made only by a cache restore that found no entry.
  `tools/remote.py`'s `write_share` makes the directory first; `remote_self_test` holds it.

## 0.254.0 (2026-12-06, Stage 254; the web build's determinism, checked)

- `docs/TDD_254_WASM_DETERMINISM.md` (R-CORE-3). **Every digest, record and session as it was.**
  - **`determinism.yml`'s `wasm` job**: `chem_tool` built for wasm32 as the page's extension is (Emscripten 4.0.20,
    threads, wasm's exceptions, musl's libm) and run by Node, every session against the Mac's record with one thread
    and four, beside the Linux probe (one script, `tools/ci/sessions_vs_records.sh`). Never a gate.
  - **`chem_tool run SESSION --save-at N FILE`** (the lab's save after command N, -1 as opened) and
    **`tools/save_diff.py`** (two saves field by field, in units in the last place): what two builds differ by.
  - **Found**: wasm's readings all within their instruments' resolution of the Mac's, threads changing nothing; its
    bits the Mac's nowhere. The cause is libm, from the lab as opened: a wall's convection (`pow`, 38 ulp) and the
    glassware table, which `chem_glassgen` makes with the builder's libm. The lab off libm is the next stage.

## 0.252.0 (2026-12-06, Stage 252; what of the per-pixel source the study's plays run, and five plays more)

- `docs/TDD_252_PASS_COVERAGE.md` (GAME_SPEC §12.3 The pass's digest; the roadmap's T-REN-LEAN-0, third part).
  **Every digest, record, session and picture as it was**: the per-pixel source and the renderer's key are untouched.
  - **`make pass-coverage`**: the study's plays through the coverage tree's `chem_tool`, each line of the source
    held or not by the CPU's builds and run or not by a play (`tools/pass_coverage.py`); `TRY=` says what a further
    play would add (`chem_tool study pass --play FILE`). On one thread: with more, the coverage's counters race and
    lines show as run that were not.
  - **What it found**: the eight plays of Stage 242 ran 91.2 % of the lines the frames' entries reach and never ran
    ten of the functions they reach (a tube's path and a liquid's face in it, a beam cut by an edge, the profile
    across a split vessel among them): `make pass-ab` held no change there.
  - **Five plays added to the study** (`tubing`, `lamps`, `free`, `iodide`, and `barometer`, new): 95.3 % of those
    lines, three functions still run by no play (`chord_of_part`, `inside_between`, `tube_normal`). The study is
    thirteen plays.
  - `pass_ab.py` holds two commits whose studies have other plays on the plays both have, and says the rest.
  - Corrected: Stage 247 read "no play has tubing" from its sampler; the plays ran most of the tubing functions.

## 0.251.2 (2026-12-06, Stage 233; bubbles as a moving texture)

- `docs/TDD_233_BUBBLE_TEXTURE.md` (T-LIQ-5, R-LIQ-5, R-LIQ-8; GAME_SPEC §11 Bubbles as a texture, §12.2 Bubbles
  cached as two colours, §20 `bubbles_drawn`). **No behaviour changes in the lab**: every digest, record and session as
  it was; the picture draws the bubbles.
  - **Bubbles drawn as bubbles**: each source's haze (a floor's steam, a reaction's gas, an electrode's plume) times a
    weight of mean one, a closed form of the phase and of the state's number, size and rise: soft discs at their true
    size on a lattice fixed in the vessel, rising at the model's speed, steam's shrinking as it says, growing from
    nothing as a rate rises past them and shrinking to nothing as it falls. They fill the vessel's volume: each there by
    the round section's chord at its own place, so more are seen through the middle than at the sides.
  - **The animation's phase**: the lab's clock at the frame's, wrapped at 64 s; never state (`OpticsScene::phase`,
    `cg_optics.phase`, the GPU's push constants).
  - **Bubbles cached as two colours** (the user's design): a pixel steps and settles in the mean scene; its estimate is
    read once more with none of its bubbly body's bubbles, and it is shown at the phase by a straight line between the
    two (the light is affine in the haze through whatever lies in front: a coloured liquid, a lens, the long-wave
    signal). A boiling frame costs its showing alone (the first design, drawing such pixels again each frame: 22 ms on
    the GPU against 6.7 still). An instrument and the meter read the mean scene.
  - **A boil's bubbles no longer follow the clock's speed** (the user's look): the bubbles read the last step's heat and
    gas over the step's length set since, not the step's own (slowed, a tenth of the boil; sped up, ten times it). The
    flows now carry their step's seconds (`StepFlows::seconds`, a save's `flows_seconds`, not digested); the bubbles
    and a cell's report read over those. Two simulation rates read the same way are Open (behaviour).

## 0.251.1 (2026-12-06, Stage 248; what re-keys the close-up, and the rows a parted beam passes)

- `docs/TDD_248_PARTED_ROWS.md` (GAME_SPEC §12.3; §18 O12; the roadmap's T-GPU-4). **Every digest, record and session
  as it was; the picture value for value**: fewer beams traced.
  - **The cause**: Le Chatelier's bath seen close re-keys when a level falls by a hair; a beam whose rays part said it
    passed every row, so a sixth of the bath's pixels were traced again at each such step.
  - **A parted beam keeps the rows its rays and its corrections' rays pass** (`correction_span`; the parts pass's job
    and the finishing pass carry them), and is traced again only where what lies there changed on those; held, it is
    taken as traced (its history starts again). At the close mark 25,600 pixels traced at a re-key to 8,000; the
    re-keyed frames 62.5 to 55.9 ms, the mark's frame 41.2 to 38.0.
  - **O12**: the rows kept contain the rows traced; it fires on a record's rows said narrower (`corrupt_walls` 2).
  - `test_rekey.cpp`: the study (`LAB_REKEY_STUDY`, `LAB_REKEY_PIXELS`; `OPTICS_KEEP_HOOK`) and its regression test.

## 0.251.0 (2026-12-06, Stage 251; the web build, at OFF)

- `docs/TDD_251_WEB.md` (the community area's T-COM-DEPLOY, third part; R-TEACH-7). **Every digest, record and
  session as it was**; the host no longer reports a missing RenderingDevice as an error (OFF is a tier since Stage
  244), and its `--smoke` line says a malformed bench was refused.
  - **The page**: `release.yml`'s `web` job builds the extension as a side module of Godot's threaded web template
    (Emscripten 4.0.20, wasm32, threads, wasm's exceptions with their own runtime linked in: the template has none),
    exports `chem-game-<v>-web.zip`, holds the extension's imports to the template's exports, and opens the page in a
    headless Chromium, where it must open its lab and catch a refusal. Artifacts only: nothing is published.
  - **`make web-serve`**: the branch's newest page served on this machine cross-origin isolated (a threaded page's
    need), opened in the browser; the page's own service worker isolates it on a host that cannot.
  - `release.yml` takes `os` when run by hand (one platform's package alone).
  - A tutorial holding the clock no longer shows "keeping 1/infkx" (every host).

## 0.249.0 (2026-12-06, Stage 249; two runs compared: steps aligned, plots overlaid, readings at one moment)

- `docs/TDD_249_COMPARISONS.md` (GAME_SPEC §13.16; §18 D25; the roadmap's T-COM-5, R-COM-5). **Every digest, record
  and session as it was**: the comparison reads journals and writes none.
  - **"compare"** on two rows of the replay library shows them side by side in its place: each run read by playing
    its replay once, a little each frame.
  - **Their steps aligned**, a row a step of each or of one alone, with where they part outlined and how far apart.
  - **Their notebooks' plots overlaid**, A orange and B blue, on axes chosen from either notebook's labels or the clock.
  - **Their readings at one moment**: on the clock (a slider) or as a row of the steps begins (a row pressed); either
    run watched from there.

## 0.247.1 (2026-12-06, Stage 244; the room flat, with no optical pass)

- `docs/TDD_244_OFF.md` (the roadmap's T-GPU-1, the OFF tier, `docs/roadmap/GPU_QUALITY.md` §3.1; R-GPU-2, R-GPU-3;
  T-COM-DEPLOY's second part). **Every digest, record and session as it was**: a screen with a pass draws as before.
  - **`Ui::set_flat`** (`cg_ui_set_flat`): with no pass, the screen composes the room in its own draw, once a frame,
    so every instrument reads (a flat probe's counts equal a passed one's), and paints each body flat
    (`ui_flat.cpp`): a slab or a lamp a rectangle, a flame a triangle, a screen its picture, a vessel its glass's
    outline, its layers and liquid in the colour of the room's light through a chord of each, its surface's line,
    its sediment, a balloon its rubber's ellipse.
  - **The host** draws flat whenever its pass is not ready: no RenderingDevice (Godot's Compatibility renderer, a
    headless run), or its shaders still compiling. The project falls back to OpenGL where there is no Vulkan,
    D3D12 or Metal: that machine showed a blank bench before.
  - **A supply's picture is the visible's** whatever the debug view: captured with the infrared view on, it was
    the long-wave range's (one dark colour), kept by the host and shown by every renderer after. Flat, it is
    captured against the wall without the flat bodies.

## 0.247.0 (2026-12-06, Stage 247; where the pass's time goes on the CPU, and the fresh globals under their conditions)

- `docs/TDD_247_PASS_CPU_PROFILE.md` (GAME_SPEC §12.3 The pass's digest; the roadmap's T-REN-LEAN-0, second part).
  **Every digest, record, session and picture as it was**: the per-pixel source and the renderer's key are untouched.
  - **A per-thread global under a condition is set under it**: the generator of the fresh globals' statements
    (`native/cmake/optics_globals.cmake`, Stage 242) carries the source's `#if`, `#elif`, `#else` and `#endif` lines
    around each statement, so a global declared in some builds only (a counter under `#ifdef`) no longer breaks the
    others. ctest `optics_globals_self_test`.
  - **`make pass-cpu-profile`**: the study's plays through a build that keeps the source's functions as functions
    (`native/build-prof`), under the system's sampler, each sample given to the function of the source it is in
    (`tools/pass_profile.py`; `chem_tool study pass --build single`). A corner's samples are weighed a quarter: the
    study's sampled pixels have four corners each, a whole screen one.
  - **What it found** (single precision, eight plays): the time is spread thin (no function over 5.4 % as its own,
    the thirty largest 68 %); following rays is about 37 % of the pass and half where bodies stand in each other; the
    room's view and the long-wave camera spend it shading layers and asking what lies at a pixel (`shade_of` 35 %,
    `path_of` 18 to 27 %), not on rays; the corners' pass is 6 to 24 %; the functions the device writes out most
    (`wall_at`, `inside_medium`, `face_span`) are under 6 % of the time together.
  - **Stage 242's instruction counts corrected**: its frames hold four corners a pixel, so a whole screen's cost a
    pixel is about a third lower than they say (TDD 247 §4).

## 0.243.0 (2026-12-06, Stage 243; the replay library: a level played a row, sorted, filtered, opened at a chapter)

- `docs/TDD_243_REPLAY_LIBRARY.md` (GAME_SPEC §13.14; §18 D23; the roadmap's T-COM-3, R-COM-3). **Every digest,
  record and session as it was**: journals gain the screen's work beside records they already flushed.
  - **The replays** in the experiments list are a library: the player's own and the folders of others' added ("add
    a folder of replays", kept in the settings), a level played a row with the player, the level and what it is to
    this game, its length, how it ended and its rules. Sorted by a column, filtered by typed words, opened where the
    level begins; its chapters (each step, each level begun), each opened where it begins.
  - **"next step"** on the replay's bar: on to the next chapter, said on the bar.
  - Journals now carry the screen's work as a level is left, as one is placed, and at the end, so the library
    reads how each level ended; a journal kept before still replays.

## 0.242.1 (2026-12-06, Stage 221; what the close-up costs, and a kept beam's parts read apart)

- `docs/TDD_221_CLOSE_UP_COST.md` (GAME_SPEC §12.3 A kept beam's parts are read apart; §18 O37; the roadmap's T-GPU-4,
  T-GPU-5). **Every digest, record and session as it was**: the optical pass alone, its pictures to rounding.
  - **The cause**: Le Chatelier's bath seen close spent 57 ms a frame in the full pass over some 2,000 pixels the lean
    pass left; each pixel's batch (up to 16 bands, each its walls, colours and a correction's ray) ran serially on one
    lane. Not the code's size, the groups' placement, contention or neighbours (each tried; the knobs kept for
    diagnosis); confirmed with Instruments attached to the game.
  - **The parts pass**: the full pass puts each part of a kept beam's bands in a list; a thread a part reads its light
    and its correction (`CORRECT`, `CORRECT_GROUPS`); a finishing pass (`FINISH`) sums each pixel's parts and takes
    its history. A sensor's display, a beam traced in the frame and the lean pass read in place; `LAB_APART=0`: all.
    The close mark settled 57 + 0 ms to 7.4 + 10.9 (the frame 69 to 37); the cost play's stir after a restart 26 to 7.
  - **On the CPU** (`OpticsFrames::apart`) the same, and O37 holds it to the parts read in place.
  - Diagnostics: `LAB_PASS_TIMES`, `LAB_COUNT`, `LAB_FULL_SPREAD`, `LAB_FULL_SAME`, `LAB_FULL_DEAL`,
    `LAB_FULL_GROUPS`, `LAB_BATCH_MOST`, `LAB_TRACE_MOST`, `LAB_LEAST_BATCH`, `LAB_DUMP_SPIRV`; the CPU's study of
    the listed pixels (`test_listed.cpp`, `LAB_LISTED_STUDY`).

## 0.242.0 (2026-12-06, Stage 242; the optical pass measured: its digest, two commits held to each other)

- `docs/TDD_242_PASS_MEASURED.md` (GAME_SPEC §12.3 The pass's digest; the roadmap's T-REN-LEAN-0). **Every digest,
  record, session and picture as it was**: the per-pixel source is untouched. (The renderer's key moves with the
  CPU host's new mode, so each supply's picture is captured again once, the same picture.)
  - **The pass's digest**: `chem_tool study pass` steps the pass's own frames through eight plays of `data/plays`
    (80 marks, 1,339 frames, in double and in single precision, the lean pass's step first, on a clock that counts
    the play's frames so a run is the run before it) and prints at each mark a
    digest of every sampled pixel's bits and the work its frames took (pixels read, rays, corrections, walls found,
    pixels the lean pass stepped, and the instructions those frames retired on the CPU: 175 million a frame of
    32,400 pixels over the plays, 45 to 57 million where almost nothing is traced, 2,054 million in the room's view
    at rest). About 70 s of one machine's CPU.
  - **Two commits held to each other**: `make pass-ab BASE=<commit>` builds the base's per-pixel source in this
    tree (or the base whole), runs both and says "same bits", "same picture" (no pixel over 1 on the eye metric) or
    "another", with the first mark whose bits moved, what the work came to on each side, and the new side's
    instructions as a part of the base's (two runs of one source are within 0.2 % a mark).
  - **The source's size held** (ctest `shader_budget`): its lines of code (6,540), functions (264), per-thread
    globals (31), the large functions' call sites, and each entry with every call written out as the device's
    compiler writes them (a pixel's step: 1,071,844 lines, which the device's own output confirms). A stage that adds
    raises its number in `tools/shader_budget.json`; `check_shader_budget.py --table` says what the size is made of.
  - **A pixel begun as a GPU's invocation begins** (`OpticsFrames::fresh`, `chem_tool study pass --fresh`): the
    source's 31 per-thread globals set to what they are declared as before each corner and pixel, where the CPU's
    builds keep what the last pixel left. Every mark of every play comes to the same bits with it: the source reads
    nothing another pixel left. A global declared with no initialiser (garbage on the GPU) stops the build.
  - What it is for: the refactor of the per-pixel source (the roadmap's T-REN-LEAN), each change of which says
    whether it moves bits and is held to it.

## 0.241.0 (2026-12-06, Stage 241; the parts in the supplies cabinet, and its tabs)

- `docs/TDD_241_CABINET_TABS.md` (GAME_SPEC §13.1 Supplies: its parts, its tabs; §13.3). **Every digest and session as
  it was**: the screen alone.
  - **The parts are the cabinet's** (the user: "merge the parts menu into the supplies"): a box for each signal part
    and one for glass tubing, after the supplies; the drawer beside the outbox is gone, and Storage spans the bench
    (ten slots in sight), "create circuit" on its top.
  - **Tabs** over the cabinet's boxes, two rows of four: all, glass, materials, acids, bases, heat, instruments, parts
    (`lab/themes.hpp`; acids and bases by the solution's pH); a tab with nothing in it hidden; the search within the
    tab; kept in the screen's work.
  - Plays, the pupil and the host's `reveal` press the tab that holds what they take; the tutorials' texts name the
    parts' tab. `data/plays/cabinet.json` at a person's pace.

## 0.240.0 (2026-12-06, Stage 240; the report, the results and the goals authored in the author mode)

- `docs/TDD_240_REPORT_GOALS.md` (GAME_SPEC §13.11 The report, the results and the goals; §18 D21; the roadmap's
  T-ED-4, R-ED-2, R-ED-3). **Every digest, record and session as it was**: the author's screen alone.
  - **The tutorial panel's tabs**: "steps" (Stage 237's), "report" and "results".
  - **The report**: questions made ("+ a number", "+ a choice"), moved and taken out; a number's label, unit,
    truth, tolerance (absolute or a share of it), why and whether it is predicted; a choice's choices, each a label
    and a truth, and whether one answer only. Every edit opened again with the tutorial, refused as it was.
  - **The quantity picker**: a truth's or a results line's quantity built in steps (item, kind, quantity, measure)
    from the bench's items, its supplies and its named tubings; a species not there yet found by the search; a
    vessel's pH and a solid's count offered before there are any. Every quantity the game's tutorials name is
    offered on its bench, and every one offered reads there (D21).
  - **The values at the last test**: "test" keeps its strict run's lab as it ended; each truth is read there as it
    stands ("at the last test's end: 2.97 C"; a choice holds or not), with its tolerance's warning.
  - **The results**: lines made by the picker, labelled, their figures toggled, moved and taken out.
  - **The goals**: in the author mode the outbox's editor writes the bench's goals (the game's own edited too), the
    file opened again; locked in play once kept.
  - `lab/quantity_pick.hpp`; `VerifyOptions::keep_end`, `VerifyRun::end`; a tubing's quantity with no value yet "has
    none now". `data/plays/report_goals.json`: all of it at a person's pace.

## 0.239.0 (2026-12-06, Stage 239; packages for macOS, Windows and Linux)

- `docs/TDD_239_PACKAGES.md` (the community area's T-COM-DEPLOY, first part; R-TEACH-7 partial). **The game's
  behaviour does not move**; the host takes `-- --smoke`, which no play passes.
  - **`release.yml`** (on dispatch, or a push to `package/**`): each desktop's package from the extension's release
    template and Godot's export (`engines/godot/export_presets.cfg`), its game started once headless; a `.dmg`
    (arm64, ad hoc signed), a `.zip` and an `.msi`, a `.tar.gz`, kept as the run's artifacts. Nothing is published,
    and signing turns on with its secrets (the user's choices, 2026-12-06).
  - **`tools/package.py`**: the data copied in, the platform's export template fetched once, the version stamped,
    the export packaged, the C++ runtime's DLLs carried on Windows, the packaged game's `--smoke`; ctest
    `package_self_test` (every `res://` file the host reads in each preset's export).
  - The project imports ETC2/ASTC textures (the Mac's arm64 export asks for them).
  - TDD 235's short sanitizer tier measured at its land: 25 min, its Linux build's cache cold.

## 0.238.0 (2026-12-06, Stage 238; the settings: the player's preferences and a lab's rules in one panel)

- `docs/TDD_238_SETTINGS.md` (GAME_SPEC §13.13; §18 D22; the roadmap's T-COM-2, R-COM-2). **Every digest, record
  and session as it was**: the new command runs only where the player sets a rule.
  - **"settings"** in the experiments list: the player's name (written into each journal's header), the lab's steps
    on a thread, the frame's governor, a session's journal as the game closes (asked, always kept, never kept), the
    export's formats. Kept by the host as `chem-settings/1` (a file of the export's formats alone read as before).
  - **The rules** of the lab shown: the debug panel, readings, sensing, the cards' values, the report's truth, the
    clock's most. Set in the free lab, a level of the player's own and an open bench (a published level with no
    tutorial) through the lab's new command `rules {limits}`, journalled; a reset keeps them; a level so changed is
    an edited copy of it. Held in a published challenge, with "edit a copy".

## 0.237.1 (2026-12-06, Stage 236; a level as a challenge: its identity, recorded with its files, said by its replay)

- `docs/TDD_236_LEVEL_IDENTITY.md` (GAME_SPEC §13.12; §18 D20; the roadmap's T-COM-1, R-COM-1). **Every digest,
  record and session as it was**: the lab is untouched.
  - **A level's identity**: SHA-256 over its files as played (the bench, the entry's rules and seed joined, and its
    tutorial), canonical; two ids with the same files are one challenge. `chem_tool levels` prints each.
  - **Recorded with its files**: the screen's work (and so every journal and resume point) names the level shown,
    `level: {id, title, sha256, from?}`, beside its bench and tutorial.
  - **A replay says what its level is** on its bar: the published challenge, your level, an edited copy of X, another
    version of X, a level you do not have (it still plays, from its own files); one whose files were changed after
    it was recorded is said.
  - **"edit a copy"**: the list's button on a published level (on yours, "edit"); the author's bar says it is a copy
    and another challenge; kept under the player's name, its entry records `from: {id, sha256}`.

## 0.237.0 (2026-12-06, Stage 237; the tutorial's texts written in the author mode, and "test")

- `docs/TDD_237_TEXT_PANELS.md` (GAME_SPEC §13.11 The tutorial's texts and "test"; §18 D19; the roadmap's T-ED-4,
  R-ED-2). **Every digest, record and session as it was**: the author's screen alone.
  - **"tutorial"** on the author's bar shows the bench's tutorial in the readout: its title; its steps listed, each
    moved up or down or taken out; the chosen step's part, title, text and why typed in place (a long text added to
    at its end, shown wrapped as the card shows it), and each check's text (a check taken out). Nothing but text
    and order moves (D19, over every tutorial of the game).
  - **"test"** plays the bench and its tutorial as `chem_tool verify` does, on a thread of its own: strict, at a
    person's pace and free, then each range's ends and middle and each alternative, strict. Its progress and verdict
    in the readout, a run a line; an edit while it runs stops it.
  - `lab::VerifyOptions` gains `stop` and `progress`; `play_as_person` tells each step passed.
  - `data/plays/text_panels.json`: all of it at a person's pace.

## 0.235.0 (2026-12-06, Stage 235; main's sanitizer runs on Linux, their Mac share on macOS)

- `docs/TDD_235_SANITIZERS_ON_LINUX.md` (the redesign's T-DEV-15). **The game's behaviour does not move**: the
  workflows alone.
  - **`gate.yml`** builds, plans and shards either tree on Linux (the sanitizers' with ASan's leak check off, as the
    Mac's find none); the Mac share of the sanitizers' tree in the one macOS job at every level; the macOS `build` and
    `shard` jobs gone, `linux-shards` for every caller (`main.yml` 4, `verify-main.yml` 10).
  - **A Linux compiler cache for the sanitizers' tree**, `ccache-asan-linux-` (`setup-linux`'s `cache`), restored by
    a remote sanitizer check too (`remote.yml`, `tools/remote.py plan`'s `tree`).

## 0.234.0 (2026-12-06, Stage 234; the tutorial recorder: a tutorial authored by playing it)

- `docs/TDD_234_RECORDER.md` (GAME_SPEC §13.11 The tutorial recorder; §18 D18; the roadmap's T-ED-4 part 4, R-ED-2).
  **Every digest, record and session as it was**: the recorder reads the screen; the game's play does not move.
  - **Record**: the author's bar's "record a tutorial" opens the file as it is played (its limits applied, the clock
    running); every gesture is recorded by its name on the screen (`Ui::name_at`, the inverse of `locate`).
  - **End step**: the clock held, the step's checks proposed from what changed (each false as it began, true as it
    ends), the first ticked; its title and text drafted from the gestures; "next step" goes on.
  - **Stop**: the recording played back strictly from the bench on a thread of its own; kept with the bench where it
    plays to its end ("keep" writes `name/tutorial.json` beside `name/bench.json`), else refused with its step said.
    "discard" leaves it.
  - The pour panel is 40 px taller: its salt bridge's button lay over "cancel".
  - A play's typing plays Enter, Backspace and Escape as keys in a tutorial's `type` too.
  - `data/plays/recorder.json`: a recording at a person's pace.

## 0.232.2 (2026-12-06, Stage 231; the community pivot: the class layer retired, limits a level's rules)

- `docs/TDD_231_COMMUNITY_PIVOT.md` (GAME_SPEC §13.9, §13.10, §13.11; §18 D10, D11, D13, D15, D17 retired, D12's seed
  half; the roadmap's T-COM-0, `docs/roadmap/COMMUNITY.md`). The game is a community sandbox, not a classroom tool:
  replays, levels as challenges, side by side, settings; nothing tied to a class.
  - **Retired**: the notebook's "submit" and its bundle (`chem_tool submit`, `submission`); what the instructor saw
    of a class and the class panel (`chem_tool class`, the class's tables, mistakes and deviation); the seeds per
    student and per group, the list's id prompts, `chem_tool seed`, `verify --student` and `--group`; the notebook's
    "merge"; the catalogue's `beer_assignment` and `beer_group` (and their golden records).
  - **Kept**: the journal, its replays and the visual replay; the author mode, inspector and unknowns; tutorials and
    goals; the limits, now a level's **rules** on the screen; exports and the lab report in every format; the trust
    page and each level's time. A run as steps and two runs' edit distance moved to `lab/procedure.hpp`, for the
    replays' comparisons.
  - The author's "as a student" is **"as played"**: the file as a player opens it, its rules applied.
  - A bench, tutorial or entry that names a retired key (`seed`, `course`, `assignment`, `student`, `group` in
    `limits`) or the command `merge` is refused by the strict schema; a save from before opens, its retired keys
    passed over.
  - **Every other digest, record and session as it was.**

## 0.232.1 (2026-12-06, Stage 193; a land waits for CI's full gate on its pre-land's merge)

- `docs/TDD_193_LANDS_WAIT_FOR_CI.md` (the redesign's T-DEV-9, the switch). **The game's behaviour does not move**:
  the landing tool alone.
  - **`LAND_CI=1`, the default** (`tools/land.py`): `make pre-land` runs the local fast tier on its merge, then waits
    for CI's full gate on it (`land/<branch>`, `preland.yml`; `LAND_CI_WAIT_S`, 90 minutes at most); `make land`
    lands only a merge CI passed, or one whose tree differs from it by the stage's CHANGELOG entry and TDD doc alone
    (a sign-off: no second run). The wait is before the landing lock; a refresh pushes and does not wait.
  - The machine's slots for the local tier alone: `make pre-land` and `make land` hold none while CI runs.
  - `tools/ci.py preland SHA`: the pre-land's workflow run on a commit.
  - Stage 192's shadow: 37 pre-lands with both verdicts, 7 apart, in each CI right (stale golden records, Godot's
    import crash, two fixes on main). `LAND_CI=shadow` keeps it; `LAND_CI=0` the local tier alone.
  - CLAUDE.md and `docs/WORKFLOW.md` ("Landing", "CI") say so.

## 0.232.0 (2026-12-06, Stage 232; the author tests keep the report they read)

- `docs/TDD_232_AUTHOR_HOLDINGS.md`. **No behaviour changes**: a test alone. Main's ASan failed `lab_tests.author.1`
  to `.4` and `.6` (a heap-use-after-free): `holdings` read the items of `json::parse`'s temporary, freed before the
  loop's body in C++20, so D14's check of each item's holdings had never run. It runs now, over every species either
  side holds, within two of the amounts' units: a limewater made again at the opening holds a unit of ammonia the one
  taken lacks (the fast equilibrium's rounding).

## 0.230.0 (2026-12-06, Stage 230; the inspector's unknowns: ranges, alternatives, the seed rolled, the bench's own values, as a student)

- `docs/TDD_230_UNKNOWNS.md` (GAME_SPEC §13.11 The unknowns; §18 D14 extended; the roadmap's T-ED-4 part 3, R-ED-3).
  **Every digest, record and session as it was**: the lab's rolls are named (`lab/unknowns.hpp`: `rolled`,
  `rolled_pick`, `next_seed`), not moved.
  - **Ranges**: a species row's "range" makes its amount a low and a high (the amount and half again), each typed or
    nudged; what the bench's seed rolls of it is shown beside it; a low above its high is refused and said; the
    toggle turned back leaves the middle.
  - **Alternatives**: "alternatives" makes an item's contents its first; tabs A, B, C (in rows of five) choose the one
    the rows edit, the seed's marked "*"; "+ alternative" copies the shown one; each tab's "x" takes it out, and the
    last one left is its contents again.
  - **The seed rolled**: "roll another seed" (on an item and on the bench) takes the next of a fixed sequence.
  - **The bench's own values**, with nothing chosen: its seed typed or rolled, its readings, and its limits (the seed
    shared, per student or per group, readings, sensing, the report's truth, the debug panel, a course, an
    assignment, the speed at most); a limit at its default is left out of the file.
  - **As a student**: the author's bar's "as a student" opens the file as the screen's student would (its limits
    applied, their seed), nothing done in it the file's; pressed again, the author's file.
  - The inspector is laid out once as widgets, from which it is painted, pressed, typed and located.
  - `data/plays/unknowns.json`: all of it at a person's pace.

## 0.229.3 (2026-12-06, Stage 194; the convergence survey on GitHub's runners, merged into its table)

- `docs/TDD_194_STUDIES_ON_CI.md` (the redesign's T-DEV-10). **The game's behaviour does not move**: a tool alone.
  - **`tools/converge_survey.py --remote linux|macos [ID ...]`**: the survey's experiments in groups of about the
    same wall (by a survey kept), a group a shard on the runners (`tools/remote.py cmd`), the rows merged into `--out`
    and its table: the whole survey on Linux in 13 minutes from the push (here, under load: 45 to 60).
  - **`--compare A B`**: two surveys experiment by experiment; **`--show`** over several files or directories.
    Linux's survey against macOS's: 67 of 73 experiments alike in every step and reading, 6 a little apart (libm),
    none judged otherwise;
    a number a stage records for the user is the Mac's (`--remote macos`).
  - `tools/remote.py`: an item's directory past 100 characters named by its start and a hash.
  - The truth's pictures and the recolour frames need nothing new: `make remote CMD='...chem_tool study frames...'`.
  - ctest `converge_survey_self_test`.

## 0.229.2 (2026-12-05, Stage 226; one shape at any turn: no jump as a vessel tips)

- `docs/TDD_226_ONE_SHAPE_TURNED.md` (T-LIQ-9, R-LIQ-10; GAME_SPEC §11 One shape at any turn). **No behaviour changes
  in the lab**: it reads a level surface, so every digest as it was; the picture alone. Stage 215's sliding shape at
  every turn: the glass's outline one loop, brim to brim and back across the mouth, the liquid's two feet sliding
  apart along it from where it is lowest (a mean weighted by `exp(−rise / l)`, so it moves smoothly as a floor tips)
  to where they meet; the mouth holds a foot at a lip that leans over the liquid, and is a floor facing down (a
  bottle upside down holds its acid in its mouth). The sole is level where the feet meet and turns to the line
  through them as they part; at the brim the lip's bound eases in by the foot's distance from it. Stage 172's
  gathered pool and the turned level edges are gone, and with them the step at no turn (up to 0.48 cm in a little
  liquid's reach, Stage 215's Open): at a milliradian the most anything moves is 0.07 cm (a pool on a level floor
  creeping to its low side), at a tenth of that a tenth; from upright to 1.5 rad by 0.002 rad no step moves anything
  more than 0.14 cm, none of it a jump. `surface::arc` at no inclination is 2 l wide (its limit). O9 holds a chord of a
  ray thrown off a rim to a thousandth of itself where it is longer than a centimetre (`LAB_O9_PRINT=1`: each ray that
  goes another way). Open: past its side, a liquid moves from one hollow of the glass to another at once (as the level
  surface's does).

## 0.229.1 (2026-12-05, Stage 213; a cell's rated reactions go together over a step, and a stirrer stirs a step by its mean)

- `docs/TDD_213_WHAT_THE_HIDDEN_HEAT_HELD.md` (GAME_SPEC §7 A cell's reactions together, §6 The turning's energy; the
  redesign's T-CORE-3 and T-CORE-9, after Stage 178; R-CORE-1). **Behaviour changes**, with every guide limit as it was:
  - **What the hidden heat held**: foretelling a rated phase change's heat (the user's choice to begin with) moved
    no reading. What the guide's `hidden` limit was holding short were two first-order splittings, and the stage
    fixes them.
  - **A cell's reactions together** (`Simulation::react`, `rate_driver`): once a reaction of a cell moves it, the
    later reactions' rates, nuclei and the trapezoid's began driver are read from the cell as the step began; what
    each may take is read from the cell as it stands. Salt on an ice bath after 10 s: its water 0.0095 g from short
    steps' at the lab's steps, 0.031 g at three times the limits; now 0.0002 g and 0.0007 g.
  - **A step's stirring its mean** (`set_stirring`): the swirl's mean over the step along its exponential, not its
    end's. Ice in a stirred cup: 0.0023 g and 0.0069 g; now 0.00013 g and 0.0002 g.
  - The convergence survey, all 72 at the 100x cap: 115,282 steps to 114,682; points beyond a resolution 191 to 176;
    freezing_point 14 to 0.
  - The golden records against short steps:
    - separate's and copper_cycle's large misses are mended;
    - hydrate's "until it is white" ends 20 K late, a chain of rated reactions (Open);
    - two stirred beakers a moment after the stirrer starts read 6 % and 19 % less conductivity at every step
      length;
    - the rest is a pour's timing.
  - `pace --converge`'s scales multiply in a row (`h10s0.5`); `CHEM_DEBUG_CELL`, `CHEM_PACE_SERIES_ITEM` (debug); the
    guide's note `pinned` named so.

## 0.229.0 (2026-12-05, Stage 229; groups: one unknown for a group, its members' notebooks merged; each experiment's time)

- `docs/TDD_229_GROUPS.md` (GAME_SPEC §13 the notebook's `merge`, §13.7 How long it takes, §13.10 a seed per group;
  §18 D17; the roadmap's T-TEACH-7, R-TEACH-9, R-TEACH-10). **Every digest, record and session as it was**: a bench
  without `per_group` opens as before, the notebook is not digested, and a time is read beside the golden records.
  - **A seed per group**: `"seed": "per_group"` and `limits.group`; the seed from (course, assignment, group)
    (`group_seed`, `chem-group-seed/1`); the list asks the group's id, then the student's; `chem_tool seed ...
    --group`, `verify --group`. Every member opens the same bench (D17).
  - **A member's notebook merged**: the lab command `merge {member, entries}` (journalled, replayed; not twice; the
    lab's own entries and world untouched); `NoteEntry::member`; the notebook's "merge" (the host's open dialog), a
    merged row's member on the page; the plot's moments a member's, the fit every row's; `notebook.json`'s `student`,
    `group`, `member`, the CSVs' `member` column.
  - **`beer_group`**: Beer's line as a group's assignment in the catalogue (its golden record new; the same
    readings as `beer_assignment`'s at the bench's own seed).
  - **The class by group**: `class.csv` and `items.csv` gain `group`, `student` and `merged`; `class.html` a table of
    the groups; the class panel lists a group's members together.
  - **Each experiment's time**: verify's person run counts the screen's seconds, its cards read at 120 words a minute
    (`lab/times.hpp`); kept in `data/times.json` (`chem-times/1`, `make times-record`), held beside each golden
    record (`verify --times-check`, `verify_golden.ID`); "about N min at a person's pace" in the list and on the trust
    page.

## 0.227.0 (2026-12-05, Stage 227; the author mode's inspector: a vessel's label, temperature and contents)

- `docs/TDD_227_INSPECTOR.md` (GAME_SPEC §13.11 The inspector; §18 D14 extended; the roadmap's T-ED-4 part 2,
  R-ED-1). **Every digest, record and session as it was**: no lab behaviour moves.
  - **The inspector**: while authoring, a chosen vessel, balloon or stopper of the file shows its file's own values in
    the readout: its label and a vessel's temperature typed (or nudged by 1 and 10 C), and its contents a row a
    species, its amount typed or nudged by the unit's steps, its unit turned between g and mol by its molar mass, taken
    out by its "x"; a species added by a search (the game's soft matching) at its palette jar's amount
    (`lab::jar_amount`, `jar_holds`). Each edit is the file's, opened again; refused, the file is as it was and why is
    said. A range, and an item of layers, sides or alternatives, is shown and left to the unknowns' stage.
  - **An overfilled vessel's refusal names it**: "the rigid cell \"b\" holds 501 mL of solids and liquids: more than
    its 75 mL" (the kernel's builder; before: "a rigid cell's solids and liquids do not fit in it").
  - `data/plays/inspector.json`: the inspector at a person's pace.
  - The palette offers Stage 215's round-bottomed flask (main's `lab_tests.author.7`).

## 0.225.3 (2026-12-05, Stage 224; the CI gates run on Linux, macOS keeps the Mac's records and a smoke, and the GPU is one run's at a time)

- `docs/TDD_224_LINUX_GATES.md` (the redesign's T-DEV-14). The user, 2026-12-05: most of CI on one OS, the more
  abundant and faster one, Linux, with a smoke for macOS. **The game's behaviour does not move**: the workflows and
  the tools alone.
  - **`gate.yml`**: the release tree built and sharded on Linux (every entry but the Mac's: `tools/remote.py share`);
    the 109 entries whose records hold the Mac's digests built and run in one macOS job at the full level (a land's;
    a push's commit gate is Linux's alone); the Godot suite on Linux;
    the verdict over both (`gate_cache.py merge-state --plan` each). The full gate on this branch: 28 minutes from
    the push (the 20 pre-lands before it: a median of 77, a 90th percentile of 121). The sanitizers' tree as before.
  - **Main fixed**: `data/palette.json` gains the 250 mL round-bottomed flask (Stage 215's) that Stage 220's palette
    test asks for (`lab_tests.author.7` failed on main); its wall the round flask bench's 60 g.
  - **`smoke.yml`'s macOS job** after every land: the release tree, the smoke's entries, the demo digest for digest,
    the Godot extension and its suite.
  - **The GPU alone** (`tools/slots.py gpu`): `pass-cost`, `screenshots`, `gpu-parity` and `prism-shots`' windowed
    runs one at a time across every worktree, a Godot outside the lock said (a peer's timings had overlapped another's
    screenshots).

## 0.225.2 (2026-12-05, Stage 223; how far to trust each experiment: its page, written from data)

- `docs/TDD_223_TRUST_PAGE.md` (GAME_SPEC §13.7 How far to trust it; §18 D16; §20 now written from data; the roadmap's
  T-TEACH-3, R-TEACH-8). **Every digest, record and session as it was**: the lab moves nowhere; a page is read of the
  data.
  - **§20 as data**: `data/simplifications.json` (`chem-simplifications/1`, its schema in `data/schema/`), each of the
    120 rows' text and error, what it is about (`model`, `picture`, `instrument`) and the facts of an experiment it
    touches; GAME_SPEC §20 written from it (`tools/simplifications.py --write`, ctest `simplifications_drift`), a row
    untagged refused by the schema.
  - **The page** (`lab::trust`): an experiment's facts from its bench and tutorial (kinds, glassware, species with a
    salt's ions and the air, every reaction the lab can make of them, phases, tubing, a divided vessel), then six
    sections: what it models, where it differs from the textbook as reality does (its tutorial's `why`), where it
    differs from reality (§20's rows that touch it), the data behind it (`data/sources.json`), what the pictures are
    not, its instruments' errors (`data/instruments.json`).
  - **Where it is**: `chem_tool trust [ID...] [--format html|md|tex|docx] [--out DIR]` (every experiment's page where
    none is named; ctest `chem_tool_trust`); in the game, the experiments' list's "how far to trust it" on each row,
    saved through the host's save in the export panel's document formats (HTML where none is chosen).

## 0.225.1 (2026-12-05, Stage 220; the author mode: a bench arranged in the game and kept under a name)

- `docs/TDD_220_AUTHOR_MODE.md` (GAME_SPEC §13.11 The author mode; §18 D14; the roadmap's T-ED-4 part 1, R-ED-1).
  **Every digest, record and session as it was**: no lab behaviour moves; what is added is a form of the bench
  written back, the screen's author mode, its palette and the files it keeps.
  - **The items form** (`Lab::bench(why, BenchForm::items)`, `cg_lab_bench_items`, `chem_tool run --bench FILE
    --items`): the commands taken before any time passed folded into the bench's items, in order (a take onto a
    square, a take then a place, a place or a move: an item's spec and square); the first that cannot be stays in the
    `setup` with every one after it. D14: opened, the same items at the same squares holding the same, written again
    the same text, the digest the same where no copy was taken. `Lab::open` lets an item bear a supply's name.
  - **The author mode**: "author a new bench" or "author" on any entry of the list; the clock held; after each
    gesture the lab written as items and opened again (a gesture that would pass time refused: "arranging passes no
    time"); a bench item dropped on the cabinet a supply, on the outbox or trash out of the file; "keep" under a
    name, "leave" asking once when unkept.
  - **The palette** (`data/palette.json`, `lab::palette`): every kind of item, every glassware size, and a jar of each
    of 71 species (design values), offered as the bench's supplies (built with the bench: 0.08 s), the file keeping
    only what was taken.
  - **Kept** in `user://authored/<name>/bench.json` with the author's `experiments.json` (`cg_ui_take_authored`, the
    Godot host's `keep_authored`), read at start (`cg_ui_authored`) and listed under "Yours", played and authored
    again.
  - A play's typed text may hold Enter, Backspace and Escape (`\n`, `\b`, `\u001b`); `data/plays/author.json`, the
    author mode at a person's pace.

## 0.225.0 (2026-12-05, Stage 225; every search a soft match: a part of a word, a slip or two of spelling)

- `docs/TDD_225_SOFT_SEARCH.md` (GAME_SPEC §13.1 Search, §13.7). The user, 2026-12-05: "I want all search
  capabilities in this game to be a fuzzy soft partial match, which will help with small changes and mistakes in
  spelling." **Every digest, record and session as it was**: a search filters what the screen shows, and no session,
  play or tutorial types into one.
  - One matching for every search (`lab::search::matches`: Supplies, Storage, the experiments' list, the author's
    palette). A typed word matches a keyword it starts (as before); one it lies within, three characters or more from
    a letter; or one a slip or two of spelling from its start, its first letter as typed (a letter in, out, changed,
    two neighbours swapped: one slip from five characters, two from eight).
  - A word under five characters or with a digit in it has no slips: "titr" met "litres" and "nitrate" with one; a
    capacity or a formula is meant as typed ("250ml" no 200 mL flask, "h2so3" no sulfuric acid).
  - The experiments' list ranks its rows, the nearest first (the user: "rank exact matches first in the experiments
    list"): each word's nearest keyword summed (itself, one it starts, within one, a slip, two), the catalogue's
    order among equals; "cell" the galvanic cell before Torricelli's barometer. Supplies and Storage keep their order.
  - Its cost a frame 36-76 µs over the demo's 50 supplies,
    against 1.9 ms for their keywords (unchanged).

## 0.222.2 (2026-12-05, Stage 215; one surface from a drop to a level, and a round-bottomed flask)

- `docs/TDD_215_ONE_SURFACE.md` (T-LIQ-9, R-LIQ-10; GAME_SPEC §11 One shape from a drop to a level). **No behaviour
  changes in the lab**: it reads a level surface, so every digest as it was; the picture alone. In an upright
  vessel a liquid is one surface at every amount: its edge's foot slides along the glass's inside from the floor's
  middle, round its corner and up the wall to the brim, the edge Laplace's for the glass's slope there and an angle
  between dry glass's and wetted glass's by that slope, the middle held where Laplace's would fall (rising by half
  what the foot does). Stage 165's floor pool and its blend into the level surface are gone. `surface::Arc::area` and
  `moment` keep their digits for an arc barely turned. The round-bottomed flask (`round_flask`, DURAN's 250 mL to
  ISO 1773: a sphere 85 mm across on its lowest point, a neck 34 mm, 144 mm high), the user's test. O9's bound is
  now 1e-5 of the way a ray goes (one ray landing 2223 px away, 1.7e-3 apart). Open: a turned vessel keeps Stage
  172's gathered pool, a step of up to 0.5 cm in a little liquid's reach at no turn.

## 0.222.1 (2026-12-05, Stage 212; the game builds and runs on Windows and Linux, smoke-tested on CI after every land)

- `docs/TDD_212_SMOKE.md` (the redesign's T-DEV-13). The user, 2026-12-05: Linux and macOS the platforms the tests run
  on by default, a smaller smoke test for each other one. **The game's behaviour does not move on macOS**: every
  digest, record, picture and session as it was (the renderer's key the same); includes, Windows's own branches and
  the build's commands.
  - **The first Windows build** (LLVM's clang with the Mac's flags, `-ffp-contract=off` among them): the C API's DLL's
    import library its own name; the direct includes libc++ had hidden (`<algorithm>`, `<iterator>`); `getenv`,
    `M_PI` and doctest's `<ostream>` (`_CRT_SECURE_NO_WARNINGS`, `_USE_MATH_DEFINES`, `DOCTEST_CONFIG_USE_STD_HEADERS`);
    the thread's CPU time (`lab::thread_cpu_ns`, `GetThreadTimes`); the stepper's 8 MB stack (`_beginthreadex`, where
    `std::thread` would give 1 MB); the renderer's key's file lists through any shell; glassgen's guard on a vessel's
    size by its standard library (504 bytes on libstdc++ and MSVC's); the tests' repository root
    (`GetModuleFileNameW`); every text file checked out with LF (`.gitattributes`).
  - **`smoke.yml`** (never a gate; after every land, and on a push to `smoke/**`): on Windows, the engine-free tree,
    `tools/ci/smoke.txt`'s 65 entries and the demo against its record (every reading within its instrument's
    resolution, as on Linux); the Godot extension and the Godot suite headless on Windows and on Linux (there on
    libstdc++, Godot's own); on Windows, godot-cpp's method binds typed and its MinGW link options left out.
  - **The optics' tables unimported by Godot** (`data/optics/.gdignore`, `make godot-data`): Godot took each CSV for a
    translation, and its import of them aborted Godot now and then (a heap corrupted; on Linux one import in three
    to five, and once CI's Godot job on macOS); they are the build's, embedded by datagen.

## 0.222.0 (2026-12-05, Stage 222; the class's mistakes, the instruments used, a procedure's deviation from a reference)

- `docs/TDD_222_CLASS_MISTAKES.md` (GAME_SPEC §13.9 The class's mistakes, the instruments, the deviation; §18 D15;
  the roadmap's T-EXP-6 part 3, R-EXP-5, R-TEACH-3). **Every digest, record and session as it was**: the lab moves
  nowhere; what is read of a submission grows, still all of it its replay's.
  - A student: refusals by reason (with their words), readings by instrument, loggers, the plot and its fit, the
    procedure as steps; its deviation from its experiment's reference (the edit distance, the steps missed and added).
  - The reference: a student marked ("use as the reference"), else `reference.zip` in the folder, else the experiment's
    tutorial played strict by its own gestures beside the screen (`lab::Pupil` gains a stop).
  - The class's mistakes by experiment: refusals, dangers and warnings, invariant stops, rollbacks, the tutorial's
    steps (entered, failed, time in each), wrong answers grouped, a power of ten marked. `class.html`, `class.csv`,
    `mistakes.csv`; the panel's "the class's mistakes".
  - `Ui::experiment_files` (an experiment's bench and tutorial, from the catalogue).
  - D15: the class's figures are its students'.

## 0.219.2 (2026-12-05, Stage 218; the instructor in the game: a class read by replay over the bench, each student watched from any moment)

- `docs/TDD_218_INSTRUCTOR.md` (GAME_SPEC §13.9 The instructor in the game; §18 D13, D11 extended; the roadmap's
  T-EXP-6 part 2, R-EXP-5, R-TEACH-3). **Every digest, record and session as it was**: the lab moves nowhere; the
  screen gains a panel whose presses are not journalled.
  - The replays' "a class's submissions...": the host asks for a folder (the platform's dialog; headless, its
    `class_folder`), every `.zip` in it read into the class, a little each frame (`SubmissionCheck`,
    `analytics::Reading`, `analytics::Class`: within 6 ms a frame, the same byte for byte however it is cut).
  - The class's panel over the bench: its table (paged), a student's items, the tutorial's steps as bars, the events.
    A step or an event chosen: the student's journal opened as a visual replay, sought to that moment and paused;
    "back to the lab" returns to the class. A submission not verified: why, counted nowhere, watched to where it
    differs.
  - The C API's class (`cg_ui_class_open`, `cg_ui_class_add`, `cg_ui_class_state`, `cg_ui_take_class_watch`,
    `cg_ui_class_journal`, `cg_ui_class_close`, `cg_ui_take_class_asked`); the Godot host's `class_folder`.
  - D13: watching is the analysis's moment (each step and event kept with its frame; sought there, the moment before
    it, and a frame on the moment itself).

## 0.219.1 (2026-12-05, Stage 214; limits a file declares, and a seed per student)

- `docs/TDD_214_FILE_LIMITS.md` (GAME_SPEC §13.10, §18 D12; the roadmap's T-ED-3; R-ED-7, R-ED-8, R-TEACH-1). No
  behaviour changes: no file declared limits before, so every digest, session record and golden record is as it was;
  the bench's, tutorial's, catalogue's and save's schemas gain `limits` (and the save `sensing`).
- **A bench, a tutorial or a catalogue's entry may declare `"limits"`**, the strictest of them holding while it is
  open and no longer: `debug: false`, `readings`, `instruments: {quantity: false}`, `card_values: false`,
  `sensing: "instruments"`, `report_truth: "never"`, `speed_most`, `supplies`. The lab holds them (saved, written
  back, carried by journals and resume points); the screen applies them; the C API and saves keep the truth.
- **A seed per student**: `"seed": "per_student"` with a `course` draws the seed from the course, the assignment and
  the student's id (asked once in the experiments' list, kept by the Godot host); `chem_tool seed`, `chem_tool verify
  --student`, `cg_ui_student`, `cg_ui_set_student`.
- An example: the catalogue's `beer_assignment`.

## 0.219.0 (2026-12-05, Stage 219; the stream tests read the frame's clock)

- `docs/TDD_219_STREAM_TESTS_AT_THE_FRAME.md` (a fix to main). **No code changes**: every digest, record and picture
  as it was. Main after Stage 208 failed `lab_tests.stream.1`, `.4` and `.5` deterministically: Stage 208 draws what
  is in the air at the frame's clock, 3.4 ms behind the lab's in these tests (its last step ran over), and the tests
  read the lab's (a drop's time aloft) or took a stream as landed after a fixed count of frames. They read the
  frame's now (`ahead_s`, from `Ui::frame_debt()`), a held vessel's stream is waited for until its front has come
  down, and a whole stream's front still coming down is short of the surface by what it falls in that time.

## 0.217.3 (2026-12-05, Stage 208; a layered vessel pours as layers, seen so)

- `docs/TDD_208_LAYERED_POURS.md` (T-LIQ-8, R-LIQ-9; GAME_SPEC §6 A column, §12.3 The air between). **No behaviour
  changes in the lab**: every digest as it was. What is in the air carries what it is made of (`Item::Aloft::made`,
  saved as `"made"`, not digested), and a stream is drawn of it: a layered vessel's stream is its top layer's colour,
  the next layer's coming down it from the lip; its drops their own; what hangs or stands out over a lip, the layer
  it leaves from (`ItemView::leaving`). What is in the air is drawn at the frame's clock, not by the lab's whole
  steps (at 45 frames a second they moved by a step and then two). A layered vessel's bands at its surface's own
  shape (a thin top layer was drawn under the ones beneath it as it ran out). The readout's, the report's, a
  refusal's and the multimeter's counts printed as 0 (`%d` of a double).

## 0.217.2 (2026-12-05, Stage 210; no session waits more than five minutes for this machine: what is longer runs on GitHub's runners)

- `docs/TDD_210_LOCAL_WAITS.md` (the redesign's T-DEV-12). **The game's behaviour does not move**: every digest,
  record and session as it was; the tools and the workflows alone.
  - **The survey** (every session's transcript since 2026-12-04, six sessions): 192 local runs over five minutes, 51
    hours of 66; about 85 % of them needed no part of this machine but its CPU (builds and test runs, verify and the
    surveys, the sanitizers), the GPU's 2.9 hours and a profiler's 0.5 the rest; main's verification still ran here
    (an 81-minute map at every core).
  - **The machine's slots** (`tools/slots.py`): every build and test run of the Makefile takes slots first, the cores
    less two between every worktree, admitted in order; a test run refused (exit 75) when its history and its wait say
    it would pass `LOCAL_MOST_S` (300 s), any run whose wait passes it, with its remote run said; `LOCAL=gpu` and
    `LOCAL=only REASON=` excepted. `JOBS` and `CTEST_JOBS` half the cores. `make local-waits`: the report.
  - **Remote runs** (`tools/remote.py`, `remote.yml`; `make remote-check`, `make remote`, `make remote-wait`): the
    worktree pushed to `run/<branch>/<sha>`, built and run in shards on Linux (checks) or macOS (records, the Mac's
    digests: `tools/ci/mac_only.txt`), its files fetched into `wip/remote/`. A command after an edit: 1.7 minutes
    from the push to its files.
  - **`make quick`** runs here what fits `LOCAL_MOST_S` and names the rest for a remote run (`gate_cache.py --local`).
  - **Main's verification on CI alone**: `tools/verify_main.py`'s loop retired (`VERIFY_LOCAL=1`: as before), its
    banner reads `main.yml`'s and `verify-main.yml`'s newest verdicts; the map of what each entry reaches made nightly
    on CI (`impact.yml`, four macOS shards) and fetched by `make quick` (`tools/impact.py fetch`).

## Stage 209 (2026-12-05; GAME_SPEC stays 0.205.0: CI's workflows only, no behaviour of the game changes)

- `docs/TDD_209_CI_CANCELLED.md`: Stage 192's CI, two faults found in its first hours. **A pre-land run that a newer
  push to `land/<branch>` cancelled reported its verdict as a failure** (the verdict ran `if: always()`): it now
  runs only for a run not cancelled (`!cancelled()`), and `tools/ci.py compare` reads the pre-land's workflow run,
  which says cancelled (no verdict, not a disagreement; the two logged as failures are read again). **Main's run
  did not wait for a pre-land still running** (`tools/ci.py landed` looked for its verdict's check, which is made
  only once that job starts, and ran every entry again: 1,688 in 24 minutes): it finds the pre-land's workflow run by
  its commit and waits for it.

## 0.217.1 (2026-12-05, Stage 216; the governor lowers a load that misses every other frame)

- `docs/TDD_216_GOVERNOR_WINDOW.md` (GAME_SPEC §12.3 The budget is held, §18 O34; the roadmap's T-GPU-4; R-GPU-5).
  **Behaviour changes on the GPU only**: what each frame traces, not what the rays find; no digest, record or CPU
  picture moves.
- **`lab::Governor` counts misses over the last ten frames**: two of them lower the budget (Stage 187 asked two in a
  row, which Le Chatelier's bath seen close never made: re-coloured at each lab step and at rest between, its budget
  stood where its first frames left it, 29 to 55 ms a frame run to run). A cut is judged by the frames after it that
  still miss. O34 gains a periodic load (`check_governor`'s `period`, `light_ms`) and a self-test on the old count
  (`Rules::in_a_row`).
- On the M3 Pro, busy (both rules on one build, back to back): the close mark 93, 88, 158 → 74, 74, 58 ms a frame; the
  budget at the floor within 16 frames, where it stood at the ceiling for 120.

## 0.217.0 (2026-12-05, Stage 217; the golden records made again after Stage 195)

- `docs/TDD_217_GOLDEN_AFTER_195.md` (a fix to main). No code changes. Stage 204's golden records were made on a
  build without Stage 195 (a gas 6 % a step, approved), which landed beside them: 14 of the 72 moved beyond their
  readings' resolution on main, all Stage 195's (main with its merge reverted plays them digest for digest). Made
  again with the user's approval; `verify_golden.*` all pass.

## 0.211.0 (2026-12-05, Stage 211; what the instructor sees of a class, read from each submission's replay)

- `docs/TDD_211_ANALYTICS.md` (GAME_SPEC §13.9 What the instructor sees; §18 D11; the roadmap's T-EXP-6 part 1,
  R-EXP-5, R-TEACH-3). **Every digest, record and session as it was**: nothing in the lab or on the screen moves.
  - `lab::analytics` (`lab/analytics.hpp`): a submission verified (D10) and read in the same replay, after every
    record it plays and at the mark. The outcome: each report item's answer, truth (checked or not), distance, within,
    and the student's own check; the tutorial's state and step; the invariants. The timeline: screen, lab and active
    time; each tutorial step entered and left; the time to the first reading; the notebook; commands by item,
    refusals, rollbacks, warnings and dangers, checks, by time. A submission that does not verify: why, and nothing else.
  - `chem_tool class FOLDER [--catalogue F] [--out DIR]`: `class.html` (one page, no script), `class.csv` and
    `items.csv`; the exit 1 where any did not verify (ctest `chem_tool_class`). A submission read with a catalogue other than the
    student's is not verified, and its why names both experiments; `chem_tool submit` presses "submit" with the
    notebook open or shut.
  - The screen gains what the instructor reads of it, without changing it: `Ui::report_judged` (each item judged, a
    checked one as its check judged it), `Ui::report_checks_made`, `Ui::lab_view`; `ScreenReplay::inputs`;
    `verify_submission` told after each record and at the end, and its files and build returned.
  - D11: analytics are a replay's: the analysis says what the bundle's own report, screen work and notebook say, and
    is the same byte for byte from the same bundle.

## 0.207.3 (2026-12-05, Stage 197; the game opens at once, its optical pass compiled behind it)

- `docs/TDD_197_FAST_LAUNCH.md` (the redesign's T-DEV-11; the user, 2026-12-04: "`make run` takes long to open the
  game"). **A behaviour change of the Godot host's launch, nothing of the lab's**: no digest, record or format moves.
  The optical pass's ten passes (Stage 201's lean two among them) compile off the main thread, two at a time, the screen's first: the window and the
  lab open at once (they waited for every pass: 3.5 minutes cold under a load of 44, the window blank), the picture
  comes once the screen's passes have compiled (seconds), a body read by its own rays once its passes have (the beams',
  minutes cold; the screen's pass takes its pixels meanwhile, plainer), and a card over the top bar says how far on
  (`Ui::set_preparing`, `cg_ui_set_preparing`). Measured: Metal's own cache keeps a compiled pass minutes at most on
  this machine (its files rotate as the sessions' sources fill them) and Godot 4.7's Metal driver keeps no pipeline
  cache, so warming ahead in `make play-ready` would not reach `make run`.
- A close while the pass compiles minimizes the window and quits once it has (Metal's compile cannot be stopped);
  `make screenshots`, `pass-cost` and `prism-shots` wait for every pass (`LAB_COMPILE_WAIT`).

## 0.207.2 (2026-12-05, Stage 201; a re-colouring's cost on the GPU: the wall kept under a beam, and a lean pass)

- `docs/TDD_201_LEAN_PASS.md` (GAME_SPEC §12.3, §18 O35 and O36; the roadmap's T-GPU-4 and T-REN-3; R-GPU-5).
  **Behaviour changes on the GPU only, in cost**: what each pixel's step is, and every picture, as they were; no
  digest, record or CPU picture moves.
- **The study first** (`test_grid.cpp`, `LAB_GRID_STUDY`): a zoomed view traced on an adaptive grid could fill at most
  41% of the bath's pixels unseen (53% with one visible); not built. **The floor measured, pass by pass** on the GPU:
  the corners about 1 ms, the beams' pass ~52 ms at a lab step, the re-colouring of 120,000 kept beams, its cost its
  shader's size.
- **A kept beam keeps the wall under it**: its record a head and 16 vec4s more (`KEPT_VECS`, `CG_OPTICS_KEPT_VECS`
  59), the walls its fixed estimate read at each step under a signature of the bands' edges and the wall's table,
  read back at a re-colouring. O35 and its self-tests.
- **A lean pass first**: the beams' pixels stepped by the source compiled without its tracer (a stub that says the step
  missed); a step that missed stores nothing and is listed, and the full pass steps the listed pixels alone, packed
  (dispatched indirectly). `LAB_LEAN=0`: the full pass alone. On the CPU, `OpticsFrames::split`; O36 and its
  self-test; a test that the GPU source's heads test no pass's define.
- On the M3 Pro (windowed, ms a frame, without against with): Le Chatelier's bath seen close at the floor's budget,
  ungoverned, 52.5 → 13.3; settled 14.4 → 7.2; a restart 55 → 30; governed, settled 11.6 → 7.0, a restart 48 → 30, the
  close mark 54 → 29 to 55 (the governor's cuts on alternating frames: Open).

## 0.207.1 (2026-12-05, Stage 204; an experiment's golden record)

- `docs/TDD_204_GOLDEN_RECORD.md` (GAME_SPEC §13.7, A golden record; the roadmap's T-ED-2, its last part; R-ED-5). No
  behaviour changes: every digest, session record and format as it was.
- **Each experiment's strict run kept** (`bench/verify/ID.jsonl`, its readings beside it): after each tutorial step
  its digest and what instruments read, last the report's truths and answers. Held to by its readings: a digest moved
  with every reading within its resolution is the outcome as it was; a reading beyond it is a change in behaviour.
- `chem_tool verify --record DIR | --check DIR`; ctest `verify_golden.ID` (the long tier); `make verify-check`,
  `make verify-record` (`APPROVED=1` where a reading moved beyond its resolution); `bench/verify/*.jsonl merge=keep`.

## 0.207.0 (2026-12-05, Stage 207; a hand's pour asks its vessel's law at a few tilts, not forty)

- `docs/TDD_207_POUR_SEARCH.md` (the T-LIQ track; GAME_SPEC §13 A hand's pace). **No behaviour changes**: the lab's
  law and every digest as they were. Stage 174 left a strong pour at 37 ms a frame on the GPU; it was not the GPU's:
  a hand's pour asked the tilt its vessel's law gives the rate it means by forty halvings a frame, each tilt building
  the vessel's volumes afresh (5,300 integrals, 30 ms of the CPU a frame). `Lab::pour_tilt` now looks from where it
  was a moment ago (`near`) and closes in by false position: four or five tilts a frame, to a millionth of the full
  tilt; `Lab::pour_starts` sixteen halvings, on the side at which nothing leaves yet. A pouring frame on the GPU 14.7
  ms where it was 39.2 (settled 5.1). New: `contents::pour_tables_built()`; `plain_pour` keeps eight tables.

## 0.206.1 (2026-12-05, Stage 195; a gas may change by 6 % a step, held at 2 % under a pump and as a vapour over its liquid)

- `docs/TDD_195_GAS_SHARE_BY_READER.md` (GAME_SPEC §3; T-CORE-4; R-CORE-1). **A behaviour change: steps grow where
  a gas held them.** Stage 166's measures of a gas (its fraction in an open vessel, the whole gas in a closed one,
  itself elsewhere) now allow 6 % a step (`chem::GUIDE_GAS`, `GuideLimits::gas`), not the 2 % of a dissolved
  species: every reader of a gas integrates it over the step. Two cases keep 2 %. One is every gas in a vessel a
  pump draws on, and in any vessel within it. The other is a vapour whose own liquid lies in its cell or in a
  vessel within it, since its evaporation carries the heat the liquid's temperature reads. The convergence survey
  of all 72 experiments: 129,625 steps → 116,746; fizz 831 → 347, carbonate_curve 1231 → 564, crystal_violet
  1050 → 506, yield 3386 → 1941. Every reading stays within one resolution of where it was, and the same 18
  experiments are over one resolution as before. `chem_tool pace --converge gN` scales the gas's share alone. A
  journal's `guide` record gains an optional `gas` (`data/schema/chem-journal-record.json`).

## 0.206.0 (2026-12-05, Stage 206; the lab report as a Word document, its figures Word's own charts from the data)

- `docs/TDD_206_WORD.md` (GAME_SPEC §13.9, §18 A1; the roadmap's T-EXP-5, R-EXP-4). **Every digest, record and session
  as it was.**
  - `lab::doc::docx`: Office Open XML (transitional), written by the core into Stage 205's zip: Word's own styles
    (Title, Heading 1–3, Caption, a table style of booktabs' rules, the header row repeated), its own numbered lists,
    a name in a monospaced style, a quantity on one line. Each figure is Word's own scatter chart from the plot's
    points and fit, its data cached and in a workbook embedded beside it (`xlsx_of`), so "Edit Data" opens it. No
    time in the package: the same document gives the same bytes, so D10 holds a submission's `lab-report.docx`.
  - The export panel gains "lab report: Word" (first); a submission holds `lab-report.docx`; the Godot host keeps the
    formats turned off (`export_formats_off`), so a format added later is on; the C API's
    `cg_ui_export_format_names` and `cg_ui_lab_report_file` (any format's bytes).
  - A1 extended: the package's parts well-formed, typed and related, an embedded workbook too; the body says what the
    document says; a chart caches the plot's points (`tests/support/doc_check.hpp`: `xml`, `package`).

## 0.205.0 (2026-12-05, Stage 205; the lab report a student hands in, in the formats people read, and the submission an instructor verifies by replay)

- `docs/TDD_205_LAB_REPORT.md` (GAME_SPEC §13.9 The lab report, and the submission; §18 D10, A1; the roadmap's
  T-EXP-5, R-EXP-4, R-EXP-6). **Every digest, record and session as it was**: nothing in the lab moves; the journal
  keeps the procedure beside its records, and a submission's mark is one record more.
  - **One document, a writer a format** (`lab/report_doc.hpp`): HTML (one file, its figures inline), Markdown,
    LaTeX (`siunitx`, `booktabs`, `pgfplots` from the data), each escaping its own specials (A1); a quantity by its
    uncertainty's digits. Word is Stage 206's.
  - **The procedure** (`lab/procedure.hpp`): each command as it ran, with what the vessels it named held before and
    after; written as merged steps with the lab's time ("0:02–0:07 poured 237.6 mL of solution from *acid* into
    *flask*"); refusals in the appendix. Kept with the screen's work (`chem-screen/1`'s `procedure`).
  - **The lab report** (`Ui::lab_report`): title, aim, equipment and materials, the instruments' `a`, `r`, `u`, the
    procedure, the notebook's data and plot, the results, a discussion and a name left for the student, the appendix.
  - **The export panel** (the user's choice: every format, the player choosing which and where): the notebook's
    "export" opens a box a format and "save to…"; the Godot host asks for a folder (its platform's dialog) and keeps
    the formats and the folder in `user://settings.json`.
  - **"submit"**: the journal marked, the files made at the press; the bundle (`chem-submission/1`, a zip stored:
    `lab/zip.hpp`) with its manifest of hashes, the journal to the mark, the lab report, the exports and where the
    game stood; saved where the player says, the run's journal kept unasked. **Verified by replay** (D10):
    `chem_tool submission BUNDLE`; `chem_tool submit BENCH PLAY OUT` makes one headless.
  - The C API: `cg_ui_export_formats`, `cg_ui_set_export_formats`, `cg_ui_lab_report`, `cg_ui_take_submit_asked`,
    `cg_ui_submission`.
  - One fix found by D10: a replaying screen wrote a submission's mark twice (the replay's own and the press's); the
    mark now says it is the press's (`"by": "submit"`), and the replay leaves it to the press.

## 0.203.0 (2026-12-05, Stage 203; a report's answer from the notebook, the lints, the unknowns' sweep)

- `docs/TDD_203_UNKNOWNS.md` (GAME_SPEC §13.7, A report's answer, The lints, The unknowns' sweep; the roadmap's T-ED-2;
  R-ED-5). Every digest and record as it was. The tutorial format gains `answer` (its printed schema with it).
- **A report's `answer`**: what a student works out from the notebook, an expression over its entries (`first`,
  `last`, `entry`, `least`, `most`, `count`; a curve as the plot pairs it: `endpoint`, `x_at_least`, `x_at_most`,
  `at`). Verify holds the truth within its tolerance of it; a `single` choice must have one choice holding.
- **The lints**, before playing: a vessel holding something on a bench read by instruments has a label (vapour's flask
  had none: labelled), every item a gesture names is on the bench; a warning where a tolerance is tighter than the
  readings support.
- **`chem_tool verify --unknowns`**: each range at its ends and middle, each `one_of` entry, the others held, each
  played strict. Answers written for the 12 experiments with unknowns that record what they need.
- **qualitative's anion choices fixed:** its carbonate choice held for every salt (the room's carbon dioxide gives any
  water a trace of hydrogen carbonate), so the right anion alone was marked wrong for 11 of its 12 salts. Each choice
  holds above a tenth of the salt.
- **standardise's drops at 10x:** the clock was left at 60x from dissolving the KHP, and a free screen's frame ran
  0.4 mL past the end point; the drop-by-drop step now slows the clock to 10x.

## 0.202.5 (2026-12-05, Stage 192; CI in shadow beside the local gates)

- `docs/TDD_192_CI_SHADOW.md` (the redesign's T-DEV-8). **No behaviour changes**: the game, its digests and what a
  land passes as they were; GitHub's runners now gate every push beside the local gates, which still decide.
  `.github/workflows/stage.yml`: a branch's push runs the commit gate (`gate (commit) / verdict`) after three minutes
  without a newer push. `preland.yml`: `make pre-land` pushes its merge to `land/<branch>` (`LAND_CI=shadow`, the
  default; `0` pushes nothing) and the full release gate runs on it (`gate (full) / verdict`). `main.yml`: a merge
  to main runs the full gate from the pre-land run's gate state (`tools/ci.py landed`: main differs from it only by
  the version), then the sanitizers' short tier. `verify-main.yml`: the sanitizers' full run once main has been quiet
  half an hour, every entry uncached on Sundays. The Godot host's suite runs only when what it reads changed since it
  passed. `make ci-compare` (`tools/ci.py compare`): every pre-land's local verdict beside CI's on the same merge.
- `ci-bringup.yml` is now `dispatch.yml`, by hand only; the determinism probe runs after every land.

## 0.202.4 (2026-12-05, Stage 174; drops, and one model of what leaves a lip or a tip: through the air to where it lands)

- `docs/TDD_174_DROPS.md` (GAME_SPEC §11 Drops and The air between, §12.3 The air between, §13 A hand's pace, §6;
  the roadmap's T-LIQ-3, R-LIQ-3). **What leaves an outlet's tip or a pouring lip is in the air for its fall, and
  lands; under a stream's rate it leaves in whole drops. No session's record moves** (none is of an outlet or a
  hand's pour; a script's pour is as it was; every tutorial's checks hold).
  - The laws, pure, each held to its source (`lab/drops.hpp`, `data/drops.json`, `docs/DATA_SOURCES.md` "Drops
    (Stage 174)"): a tip's drop by Tate's law with Lando and Oakley's fit of Harkins and Brown (a stalagmometer's
    74.36 mg drop of water to half a percent), dripping or a stream by Clanet and Lasheras's Weber number, a
    stream's length before it breaks by Weber's law at Lienhard and Day's water, the drops a thread breaks into by
    Rayleigh's relation. A lip's drop: its liquid's capillary length its rim (0.07 mL of water: chosen, not
    measured).
  - **One model** (`lab/stream.hpp`, `Lab::Impl::aired`, `Item::aloft`; after the user's looks, 2026-12-04): a
    stream's lengths and drops alike leave their vessel for a cell of the air (`CellMeta::passing`) in the step
    they leave, and land from it when their fall along the stream's own path is over. The vessel under a pour
    gains nothing until its front has landed; a burette's tap barely open delivers 0.043 mL at a time; a pour
    ended with liquid in the air lands all the same; a lip holds a film too thin to make a drop a second.
  - **In the picture**: only what the lab has in the air. A stream's stretch along its path from its last bit to
    its first, as wide along it as what left when (`trace::stream` takes where it begins and ends, and a profile);
    a tip's drop that hangs and falls; at a lip what is owed standing out over it, and let go, on the stream's own
    path; a thin stream's foot broken into drops that grow out of its end. At a hundredth of the clock's speed
    every motion is a fraction of a pixel a frame.
  - **A hand's pour is four moves** (after the user's third look, 2026-12-05), each from the speed the last left
    it with: to the pouring place in half a second of the screen's, fast and slowing as its liquid comes to the
    lip (`Lab::pour_starts`); then by the lab's clock all that is in the vessel in five seconds **from the press**,
    a smooth step of flow up for 2.5 s and down for 2.5 s, the vessel following the tilt its law gives the rate
    meant (`Lab::pour_tilt`), critically damped and never back while held, and where it is held following its
    stream's reach the same way (no jump after the last drop, the user's fourth look); let go, what runs dies away over 0.6 s;
    back in the hand in half a second. The clock's speed a stop down by `[` or `-`, up by `]`, `+` or `=`.
  - **Two speed records made again** (the user's approval at the sign-off): `pace_ksp` and `pace_vinegar`, the most
    steps in a sample 11 to 12 % more while a pipette's liquid falls into the flask (its headspace takes the room's air
    and steam for the fall's time). No session's record moves.
  - The kept beams (O12) look at a body's heap as the flat read has it: a heap dissolving under a vessel held over it
    is traced again.
  - A stream's steps in both tracers are by its section as it is, 320 a stretch and 400 turns.
- New: `lab/stream.hpp`, `lab/drops.hpp`, `data/drops.json`; `Lab::pour_tilt`, `Lab::pour_starts`; `ItemView::aloft`, `lands_into`,
  `drips_ml_s`, `hangs_ml`, `drop_ml`, `drop_rim_cm`, `breaks_cm`, `viscous_cm`; a save's item `air` and a cell's
  `passing`; `trace::Stream::profile`. The cost play pours for four seconds and waits for the bottle to be upright.

## 0.202.3 (2026-12-05, Stage 199; an experiment verified by playing it)

- `docs/TDD_199_VERIFY.md` (GAME_SPEC §13.7, Verified by playing; the roadmap's T-ED-2, its second part; R-ED-5). Every
  digest, record and format as it was. **One fix:** combustion's report could not be worked out (since Stage 124, a
  spirit burner measured nothing); a spirit burner is now measured by what its bottle and its wick hold.
- **`lab/verify.hpp`**: the pupil that plays a tutorial by its own gestures, moved into the game from the tests, and
  `verify`, which checks and opens a catalogue's experiments and plays each tutorial to its end. The modes are strict, at
  a person's pace, and free. A run fails on a gesture missed or refused, a step that never passes, a clock that stands,
  a failed invariant or tutorial, totals not conserved, or a report truth not worked out at the end.
- `chem_tool verify [ID...] [--modes ...|--static] [--json]` (ctest `chem_tool_verify`), `cg_verify` (C API). The
  experiments' tests play through the same pupil.
- Every experiment verified in its three modes: 79 pass (the report checks of 13 test files now also hold that each
  truth is worked out).

## 0.202.2 (2026-12-05, Stage 191; the gates on GitHub's runners, brought up)

- `docs/TDD_191_CI_BRINGUP.md` (the redesign's T-DEV-7). **No behaviour changes**: the game, its digests and the local
  gates as they were; the workflows run on the `ci-bringup` branch and by hand only (Stage 192: in shadow beside the
  local gates). `.github/workflows/gate.yml`: one macOS build of a tree, its ctest entries planned in shards
  (`tools/gate_cache.py ctest --plan-out`: the result cache's skips, whole fixture groups, the longest first; an
  entry's cost its measured, else `tools/ci/costs_seed.json`'s), each shard a runner on a kit of the build checked
  against the plan (`--plan --index`), the Godot host's suite, and a verdict that merges the shards' results into the
  gate state (`merge-state`). Measured on the runners: every release entry in 4 shards in 9 to 12 minutes; a commit
  gate on a `lab_tests` change 4 minutes from push to verdict. `CHEM_PACE_CPU=off` (a pace entry's CPU floor, the
  Mac's, a note on a runner); the monitors' cost (`signals.12`) held where the work is counted in instructions.
- **The determinism probe** (`.github/workflows/determinism.yml`, R-CORE-3): Linux x64 on libc++; every session
  differs from its record from its first command, every reading within its instrument's resolution (the lab's libm
  calls), one thread and four the same.
- `make core-run`, `make asan-run` (the runs alone; `GATE_ARGS`); `tools/ci.py`.

## 0.202.1 (2026-12-05, Stage 200; the journal's screen layer, the visual replay, kept with the player's approval)

- `docs/TDD_200_VISUAL_REPLAY.md` (GAME_SPEC §13.9, §14, §18 D9; the roadmap's T-EXP-4; R-EXP-3). **A behaviour
  change** (the user's choice): the Godot host keeps a session's journal only when the player says so, asked as the
  window closes. No digest, record or lab format moves: the journal gains records, the screen's work three fields.
- **The screen's layer** (`chem-journal/1`): every input as given (`in`) and the frames (`f`: run-length, a cut
  frame's ticks); the first `open` carries the screen's work; checkpoints wait for a quiet moment and carry the
  frame's debt and the screen's clock. The screen's work keeps the selection and the cabinet's and Storage's scroll
  and search.
- **`lab::ScreenReplay`**: a journal played on a screen of its own, each lab record held to the recorded one (D9, with
  its self-test); seeking back from the replay's own copies at each checkpoint, ahead by playing on. Seeking from a
  checkpoint's own save is exact too: the D2 gap found here (a save mid-reaction) was closed by Stage 202.
- **On the screen**: the closing question (Keep, Discard); the experiments' menu's replays (the menu there with no
  catalogue once one is kept); a replay's bar (play, speed 1x to 32x, a scrub bar with the checkpoints, the time,
  back to the lab) and the hand drawn.
- **C API**: `cg_ui_ask_keep_journal`, `cg_ui_take_keep_answer`, `cg_ui_set_journals`, `cg_ui_take_replay_asked`,
  `cg_replay_*`. **`chem_tool replay JOURNAL --screen`** (ctest `chem_tool_replay`).
- **The Godot host**: `<time>.jsonl.part`, kept on "keep" as `.jsonl`, deleted on "discard"; a run with nothing done
  discarded unasked; a `.part` left by a crash asked about at launch; the kept ones replayed from the menu.

## 0.202.0 (2026-12-05, Stage 202; a lab loaded from a save goes on as the lab it was saved from, its bubbles' stirring saved)

- `docs/TDD_202_BUBBLES_SAVED.md` (GAME_SPEC §7, §13 Save and load, §18 D2). **No behaviour changes in a run played
  straight through: every digest and record as it is.** What a cell's bubbles stir it by on the next step (Stage 92:
  the gas its rated reactions made, rising through its liquid; read by the next step's transport to a surface) lived
  in the simulation and was in no save: a loaded lab's first step stirred its surfaces at nothing, and while a metal
  or a carbonate fizzed in acid it went on otherwise than the lab it was saved from (found by the stage-200
  session's screen replay, seeking from a checkpoint). The save now holds it (`remainders.bubbling`, written where
  any cell bubbles; `data/schema/chem-save-2.json`); an older save reads as none. `test_copy.cpp`: magnesium fizzing
  in acid, copied and loaded mid-run, goes on as it does, digest for digest.

## 0.198.1 (2026-12-05, Stage 187; the frame's ray budget held to what a frame costs)

- `docs/TDD_187_GOVERNOR.md` (GAME_SPEC §12.3 The rays have a budget, §18 O34; the roadmap's T-GPU-4, GPU_QUALITY §4's
  governor; R-GPU-5). **Behaviour changes on the GPU only**: what each frame traces, not what the rays find; no digest,
  record or CPU picture moves.
- **`lab::Governor`**: a host gives it each frame's time and its CPU's part and traces the next frame's rays under what
  it gives: lowered after two frames in a row miss a refresh at 120 Hz (a tenth over) while the CPU keeps it, by what
  they missed by (to a half at most, never under 30,000 points); a cut judged by the four frames after it and taken
  back, the budget held 120 frames, where it shortened nothing; raised by a quarter after eight frames kept, the wait
  doubled after a raise that missed. Through the C API (`cg_ui_set_governor`, `cg_ui_frame_cost`,
  `cg_ui_governor_lowered`); the Godot host on at 120 Hz (`LAB_GOVERNOR=0`: off). O34 and its self-test.
- On the M3 Pro (windowed, ms a frame, off against on): Le Chatelier's bath seen close 181 → 64, a restart 90 → 23, set
  down 27 → 22, the whole view after the zoom 37 → 26, settled 14.5 → 13.2; the cost play within a run's noise (pour
  12.8 → 13.0, stir 12.0 → 10.4 and 12.1).
- **A play's step at rest** (`"rest": true`): its frames begin once the view is at rest. The marks after a zoom timed a
  moving view (120 ms of the clock, nothing traced: Stage 170's "whole view 28 → 3 ms" was so); every play's are now
  at rest. `LAB_PLAY_SERIES=1` prints each mark's budget.
- GAME_SPEC §18: O33 reserved for Stage 170's routes (built, not landed: no gain on main, `docs/TDD_170_ROUTES.md` §6).

## 0.198.0 (2026-12-05, Stage 198; a lab written back as a bench)

- `docs/TDD_198_BENCH_WRITTEN_BACK.md` (GAME_SPEC §13, A bench written back; §18 D8; the roadmap's T-ED-2, its first
  part; R-ED-1). **No behaviour changes:** every digest, record and format as it was.
- **`Lab::bench()`**: a lab before any time has passed in it, written as the bench it was opened from with every command
  it took since in its `setup`; opened, the same lab (D8, over every bench of the game and arranged ones). After a
  step, or loaded from a save, refused: its save holds it.
- `cg_lab_bench` (C API); `chem_tool run SESSION --bench FILE` (ctest `chem_tool_bench_out`).

## 0.196.0 (2026-12-04, Stage 196; the screen's work kept, and the game resumed)

- `docs/TDD_196_SCREEN_WORK.md` (GAME_SPEC §13.6, §13.9, §14, §18 D7; the roadmap's T-EXP-2; R-EXP-4, R-TEACH-2).
  **A behaviour change** (the user's choice): the game opens where it was closed. Nothing of the lab's own behaviour
  changes: every digest and record as it was.
- **The screen's work** (`chem-screen/1`): the tutorial and where it stands, the report's answers, guesses,
  predictions and latest checks, the notebook's plot and unwritten row, the calculator, the clock's speed, the view and
  the panels. **A resume point** (`chem-resume/1`): the lab's save and the screen's work (`Ui::resume_point`,
  `Ui::resume`, `Ui::open`); a tutorial or report that does not fit is refused, the screen left as it was.
- **D7: a resumed screen continues as the one it was taken of**, with its self-test.
- **The debug panel's export** is a resume point; **the journal's checkpoints** carry the screen's work.
- **A fix to Stage 186:** a refused command that would take a supply out kept the lab as it was but lost its journal
  (nothing after it recorded) and its step's length, guide limits and cost clock; they go on with the lab now.
- **The host** keeps a resume point at `user://resume.json` every five minutes and as it closes, and opens from it at
  launch (one that does not open set aside as `.bad`). C API: `cg_ui_resume_point`, `cg_ui_resume`.

## 0.190.0 (2026-12-04, Stage 190; cheaper rebuilds)

- `docs/TDD_190_CHEAPER_REBUILDS.md` (the redesign's T-DEV-6). **No behaviour changes**: the libraries and the tools
  are built as they were. The test binaries' own code at -O1 with line tables (`CHEM_TEST_OPT`, `CHEM_TEST_DEBUG`;
  their compile was 62 % of a tree's, now a quarter cheaper; at -O0 the tests ran up to four times as slow, at -O1 as
  at -O3). The renderer's key from one unit (`renderer_key.cpp`) and its generated header written only when it
  changes: an optics edit no longer rebuilds 15 screen units. `make lab-tests`, `chem-tests`, `chem-tool` (one binary),
  and `make check LTC=`/`LSF=` (lab_tests' filters); a filter builds its binary alone. The roadmap's T-DEV-11 (Stage
  197: `make run` opens the game at once).
- **The gates' ctest ran nothing past 1,500 entries**: `tools/gate_cache.py` named its entries in one regular
  expression; past about 1,500 names ctest found it too big, ran no test and returned 0. Main's verification ran no
  release entry from 2026-12-03 11:28 on (about twenty verifications, each "ok"). The entries now go by a file of their
  names (`--tests-from-file`; `tools/impact.py`'s coverage runs alike), and a run fails when an entry it asked for did
  not run.

## 0.189.1 (2026-12-05, Stage 188; a lab copied cheaply, supplies as patterns)

- `docs/TDD_188_COPIES.md` (GAME_SPEC §13, Save and load, Supplies; the redesign's T-LAB-4). **No behaviour changes:**
  every digest, record and refusal as it was.
- **`Lab::copy()`**: a lab copied member by member, not saved and loaded: the same digest and save, and it goes on as
  the original would. A controller's trial, a refused take's rollback, the screen's rollbacks, the menu's try and
  `chem_tool pace` copy so. The demo after 600 steps: 6-12 ms a copy before, 0.07 ms after.
- **Supplies as patterns**: a supply's template built once and shared by every lab of the process that holds it. The
  free lab (`lab.json`) after 600 steps: 54-97 ms a copy or a load before, 0.10 ms a copy and 0.9 ms a load after.

## 0.189.0 (2026-12-04, Stage 189; the long runs yield to the people on the machine)

- `docs/TDD_189_QUIET_MACHINE.md` (the redesign's T-DEV-5, the first of six stages that put every gate but the GPU's
  on GitHub Actions). **No behaviour changes.** Long runs go in the scheduler's utility class (`tools/qos.sh`: on
  macOS `nice` keeps no run off the performance cores): the sanitizers' gate (`GATE_ASAN_QOS`), `make impact-map`,
  `tools/converge_survey.py` (`CHEM_SURVEY_QOS`); never what measures CPU time (`pace_*`). Main's verification starts
  half an hour after the last merge (ten minutes before), once the machine's load is under its cores or two hours have
  passed waiting; under the sanitizers it leaves the entries over 600 s there (8 of 1,565) to the week's uncached run;
  its time limit 6 hours. On 2026-12-04 it ran 9 hours of 24 on 4-5 cores at a load of 42-48. `docs/WORKFLOW.md`: the
  classes, `wip/` for evidence that must outlive a reboot, and the queue as the code has it. The roadmap's
  T-DEV-5..10 (`REDESIGN.md`, `ROADMAP.md`).

## 0.186.0 (2026-12-04, Stage 186; the lab journal and its replay)

- `docs/TDD_186_JOURNAL.md` (GAME_SPEC §13.9, §14, §18 D5; the roadmap's T-EXP-3; R-EXP-2). **No behaviour changes:**
  a journal changes nothing in the lab it records; every digest and record as it was.
- **The lab journal** (`lab/journal.hpp`, `chem-journal/1`): every command, run, advance and step setting a lab takes,
  and every lab the screen places (opened, chosen, reset, a supply's copy taken back) with its save; a checkpoint every
  five minutes of the screen's clock; a mark where it ends. Runs of whole steps at one longest are one record (D1).
- **Its replay** (`lab::Replay`, `chem_tool replay`): every record held to what it recorded, bit for bit, checked or
  not; the first difference named, with the last record that agreed and the checkpoint before it; seeking by the clock.
- **D5: a journal replays to its marks**, with its self-test (a run a tick too long, a command's digit, a refusal that
  would run, a mark's save). Held on the demo's bench, the cost play through the screen (on the screen's thread and on
  the steps' own) and an experiment chosen; ctest `chem_tool_replay` (`chem_tool record`, then `replay`).
- **Its cost:** a command's digest (about 2 ms) a quarter of the lab's second at most on the screen, and after every
  refusal: the cost play's 462 commands give 19 digests, its frames' time as without; its journal 87 KB.
- **The host** records from its first frame into `user://journals/<date>_<time>.jsonl` (C API: `cg_ui_record`,
  `cg_ui_take_journal`, `cg_ui_mark_journal`).

## 0.185.0 (2026-12-04, Stage 185; the instruments' screen side as their components)

- `docs/TDD_185_INSTRUMENT_SCREEN.md` (GAME_SPEC §13; the redesign's T-LAB-5, its fourth part; R-LAB-1). **No
  behaviour changes** (851 lab, session and lint entries; 57 optics entries as they were).
- The balance, the spectrophotometer, the spectral viewer and the thermal camera get screen entries
  (`ui_kinds.cpp`): what stands on them, the spectrophotometer's slider, an instrument's screen, a bare label, the
  reading a record button offers.
  - The screen asks the entries, and the lab's, wherever it tested the four.
  - No screen file names any of the nine kinds; each is in two or three files (ctest `lab_kinds`).

## 0.184.1 (2026-12-04, Stage 178; a boil's heat foretold in the heat solve, and ice melting in the step its heat comes in)

- `docs/TDD_178_HEAT_FORETOLD.md` (GAME_SPEC §5 Conduction, §7 Asked again after the heat, §3 The step's length; the
  redesign's T-CORE-9, a first part; R-CORE-1). **Behaviour changes.** As a step begins, each cell's share of the
  last step's conducted heat that its fast equilibria hid (a boil's, an evaporation's, a condensing's) is found from
  that step's flows, and the heat solve takes the cell's capacity as `C / (1 - share)`: a cell at a boil keeps its
  temperature as heat comes (`Simulation::foretell_hidden`; the solve's bound, by the cell's own state, as it was).
  The guide counts the hidden heat that share did not foretell, and holds a foretold cell to 0.025 of its driving
  difference a step (`GuideLimits::pinned`). The rated reactions are asked again after the step's heat
  (`react(true)`): one that stood at its balance as the step began, or was cut at its affinity's end, takes the
  step's heat in the step, by its own law (an ice bath's water stood a step's melting behind short steps', 0.03 g
  at steps of a second). On Stage 173's measure, nothing foretold against this stage at the same 1,957 points:
  137,478 steps to 130,952; experiments with a point beyond a resolution 20 to 18 (demo and vacuum leave, none
  joins); points beyond one 287 to 159 (alum 182 to 93, the ammine 51 to 15); demo 28 % fewer steps and 1.5 to 0.7
  of a resolution, dumas 29 % fewer. Water boiling over a burner boils off 0.0008 g from short steps' in 27 steps
  where it stood 0.014 g off in 68. Tried first and dropped: the hidden heat weighed by a cell's coupling, in three
  forms (each read worse somewhere). Both sessions' records are made again: the pressure session's stoppered flask
  36.599 kPa to 36.776 (its converged reading 36.800, Stage 166); the demo's receiving beaker 45.745 C to 45.323
  and its condenser 56.360 to 56.256 (the condenser's vapour, a cell faster than the least step, was never cooled
  at its dew point's rate: foretold, it reads the same at every step).
- A pour typed on the screen is a hand's, its miss drawn by the world's count of steps: the ammine's tutorial
  takes its ethanol bottle under 186 g after its pour (185: a quarter of a hand's draws failed it), alum's its
  beaker under 26 g (24).

## 0.184.0 (2026-12-04, Stage 184; the instruments as their components, on the lab's side)

- `docs/TDD_184_INSTRUMENT_KINDS.md` (GAME_SPEC §13; the redesign's T-LAB-5, its third part; R-LAB-1). **No behaviour
  changes** (847 lab and session tests as they were).
- The balance, the spectrophotometer, the spectral viewer and the thermal camera are entries of components.
  - The entry gains what stands on it and how high, whether it holds matter, its name in a refusal, the commands that
    act on it and its search words; `measure`, `step` and `release`.
  - The lab asks the entries wherever it tested the four: outside the screen's files they are named in `kinds.cpp`
    and their state record alone (ctest `lab_kinds`).
  - Their screen's side is Stage 185.

## 0.183.1 (2026-12-04, Stage 171; a liquid's surface row drawn to a grain: slow changes of volume keep the pixels' histories)

- `docs/TDD_171_SURFACE_GRAIN.md` (GAME_SPEC §12.2, §12.3; the roadmap's T-REN-3, Phase 3's first part; R-GPU-5).
- A vessel's surface row (where its liquid's core begins) is drawn to a sixty-fourth of a pixel, as what lies in it is
  (Stage 33).
  - It crept with the liquid's volume at every step (a bath warming, malachite dissolving), and each creep traced
    again the beams of the pixels whose rays pass near it and started their histories again.
- **The frames' cost** (CPU, rays a frame): the stir 27,592 to 10,136, the steaming bath settled 60,838 to 6,068, set
  down 113,299 to 16,511. GPU (M3 Pro): the stir 28 to 11-13 ms a frame, the bath settled 34 to 14.
- **The zoomed bath spends more** (its pixels now kept and corrected, not started again every other frame):
  `docs/TDD_171_SURFACE_GRAIN.md`, Open.
- O4 on the GPU as Stage 169's at all 15 moments. No digest or record changes (the picture only).

## 0.183.0 (2026-12-04, Stage 183; the circuit's kinds as their components, on the screen's side)

- `docs/TDD_183_SCREEN_KINDS.md` (GAME_SPEC §13; the redesign's T-LAB-5, its second part; R-LAB-1). **No behaviour
  changes:** every picture, readout, digest and record as it was (847 lab and session tests).
- The screen's side of the electrode, the multimeter, the supply, the LED and the resistor is each one entry
  (`ui_kinds.cpp`): its drawn size, its jacks named as its lab entry's ports, its body in the picture, its readout,
  what a drag of it does.
  - The screen asks the entries wherever it tested the kind.
  - A circuit kind is now written in its two entries, its circuit code and its state record (2-3 files, from 18-24).
  - ctest `lab_kinds` holds it there; `test_ui_kinds.cpp` holds the jacks to the ports.

## 0.182.0 (2026-12-04, Stage 182; the circuit's kinds as their components, on the lab's side)

- `docs/TDD_182_KINDS.md` (GAME_SPEC §13; the redesign's T-LAB-5, its first part; R-LAB-1). **No behaviour
  changes:** every digest, record, schema and refusal as it was.
- The electrode, the multimeter, the supply, the LED and the resistor are each one entry of components
  (`kinds.cpp`): its footprint, cell, terminals, what it reads and is set to; how a bench builds it, what it is in the
  circuit, its view, report and stated error.
  - The lab asks the entry wherever it tested the kind.
  - On the lab's side a circuit kind is now written in two or three files, where it was in 18 to 24 (the screen's
    are Stage 183's).
  - ctest `lab_kinds` holds it there.

## 0.181.0 (2026-12-04, Stage 181; the digest made from the records: every digest made again, no reading moved)

- `docs/TDD_181_DIGEST.md` (GAME_SPEC §13 The digest, §18 D4, D6; the redesign's T-LAB-2, its second part).
- **Every digest changes, once; no reading does.** The demo's and the pressure session's records are made again:
  0 readings moved, the most by 0 of a resolution. `test_state.cpp`'s three digests are made again too.
- `Lab::digest` is the SHA-256 of the lab's state as its records write it for the digest: every field declared
  digested.
  - **Not read (the user's choice):** where things stand, names, what happened (events, notices, the notebook,
    goals, the controls' log, the C9 ledger), a camera's display and the save's own head.
  - **Read now, missed by the hand-written digest:** a cell's kind and volume, an item's links and settings, the
    room's pressure, the last step's flows.
  - **Its forms:** a list of numbers by its places not nought; the signals' parts but circuits; a trial's copies by
    their digests.
  - **Its cost:** 0.61 ms on the demo near its end, against 0.29 ms.
- The balance's, the thermal camera's and the viewer's tests compare the world, not the digest. The lint's static
  reading of the digest's code is gone: what is declared digested is read by construction.

## 0.180.0 (2026-12-04, Stage 180; each command an entry, each refusal a reason)

- `docs/TDD_180_COMMANDS.md` (GAME_SPEC §13; the redesign's T-LAB-2, its first part; R-LAB-1). **No behaviour
  changes:** every digest, record, printed schema and refusal's text as it was.
- The lab's 70 commands are listed once (`lab_commands.cpp`'s `COMMANDS`: a name, its handler, its marks), each a
  handler cut from the 2,580-line chain as it was, found by name. The trash's allow-list and `Lab::command`'s wait
  are marks. The command format's variants and the list are held to the same names (TDD 143's Open).
- A refusal is a reason (`lab/reasons.hpp`): an id, its values, the English its text is made from at its site.
  - 314 refusals on the commands' paths, rewritten by a converter, are 277 reasons, their text byte for byte.
  - `Lab::refusal()` gives a refused command's reason, for the analytics and a later language's table.
  - ctest `lab_reasons` holds each id to one set of words.

## 0.177.0 (2026-12-04, Stage 177; the lab's state declared once: a save made from it, chem-save/2 by id)

- `docs/TDD_177_DECLARED_STATE.md` (GAME_SPEC §13 Save and load, §13.8, §18 D6; the redesign's T-LAB-1; R-LAB-1).
  **No digest changes** (every session's record and every digest in a test as it was); the save's text does: it is
  `chem-save/2`, and `chem-save/1` still loads.
- Every field of the lab's state is declared once, in a record of its struct (`native/game/src/state_tables.cpp`):
  its member, its encoding, its default (written only where it differs, unless always), the stage that added it and
  whether the digest reads it. Save and load are made from the records. `lab_save.cpp` keeps the order a save is built
  in (1,100 lines to 400).
  - While the hand-written code stood beside them, the records wrote `/1` byte for byte. `LAB_SAVE_COMPARE=1` made
    every save and load both ways, and 814 lab and session tests passed so.
- `chem-save/2`:
  - its head names the tables by id: the species in order; the rated reactions and the equilibria as a simulation
    orders them; their hash (`lab::table_ids`);
  - every list by species or by reaction follows those orders;
  - a save on another species table is laid in the lab's by id, and a species it holds that the tables have not is
    refused by name;
  - other reactions are refused, the first that differs named;
  - an item's kind and place are written by name;
  - it is a declared format (`data/schema/chem-save-2.json`), and every save is checked against it as it loads;
  - a `/1` save migrates first.
- Saved now: the C9 ledger (what the world began with, was supplied, retired: a loaded lab began it again before) and
  an oven's square.
- D6: every member of an item's, a part's, a cell's, an edge's and the lab's own state is declared, or derived with
  what makes it again; each field's digest class is what `Lab::digest` reads. `tools/check_lab_state.py` holds both,
  through ctest `lab_state_declared` and `chem_tool state`, with a self-test.
  - It found what the digest does not read: the world's structure (a cell's kind, an edge's column, frozen marks),
    an item's references and settings, the bench's moments and supplies. These are left for T-LAB-2's digest made
    from the records.

## Stage 179 (2026-12-04; GAME_SPEC stays 0.176.3: a test's fault, no behaviour of the game changes)

- `docs/TDD_179_STREAM_TEST.md` (a fix of main after Stage 172: main's verification failed in the sanitizers' run).
  A test of Stage 172's kept a reference into a temporary view and read it after it was freed
  (`native/tests/game/test_stream.cpp`: its `item` helper now gives a copy). Nothing of the game changes.

## 0.176.3 (2026-12-04, Stage 175; a rated reaction held by what its step held: its driver read at both ends of the step)

- `docs/TDD_175_RATES_MEASURED.md` (GAME_SPEC §3 The step's length, §7 A rate read at both ends of its step, §18 P1;
  the redesign's T-CORE-7 and T-CORE-15, each a first part; R-CORE-1). **Behaviour changes.** Every rated law
  integrates its own species over a step and holds the rest, its driver, as the step began. A reaction that took what
  its rate asked now has its driver read again as the step ends (`Simulation::rate_driver`, `close_rates`): the step
  is made the trapezoid's (half the driver's change of what was asked, carried in the reaction's remainder), and the
  guide holds the driver to 2 % of itself a step, by how much of the cell the step's extent was, in place of every
  amount in the cell to a fiftieth (`GuideLimits::rate`; what is condensed there to a tenth, `measured`). The guide's
  rule for a reaction that asked more than its cell held (Stage 125) counts only what took 1000 quanta or more: a
  dried cake's last film held alum's and the ammine's crucibles at 1/240 s for 28,691 and 55,953 steps. P1 takes a
  direction with no more left than its slack as spent (alum's dish, a film at the activity model's edge, reproduced
  alone). On Stage 173's measure, every experiment at 100x: 163,978 steps to 140,275; 20 experiments with a point
  beyond a resolution to 19, none new; at their worst points rate 132 steps to 32, rates 237 to 50, iodine_clock
  130 to 34, solubility 290 to 94, standardise 203 to 45, the ammine 2397 to 797; freezing_point a quarter more
  steps for a fifth of its error. The blue salt dissolving reads 0.0002 g from short steps where it read 0.010 g.
  The demo's record is made again (one reading beyond its resolution, the crystals' 9.5745 g to 9.5637, 0.85 of a
  resolution from its converged run where main stood 0.23); the pressure session's stands. Copper hydroxide's
  blackening converges from 1/480 s (it had not, on main, to 1/1920 s): its test restated. Alum's tutorial asks
  the beaker's water under 24 g after its pour, for 22.

## 0.176.2 (2026-12-04, Stage 172; a lip holds its liquid, a hand pours at a hand's pace, and a stream is one body with its vessel's liquid)

- `docs/TDD_172_LIP_STREAM.md` (GAME_SPEC §13 A pour by hand: A lip holds, A hand's pace; §12.3 A stream; §11 A pool
  on any glass; §20; the roadmap's T-LIQ-2, R-LIQ-2). **A pour by hand changes; no record moves** (the sessions'
  pours are scripts', which are as they were).
  - A dry lip holds its liquid back until it stands a puddle's thickness over it (water 1.7 mm, by the law of
    Stage 165), then lets go and runs on down to the lip.
  - **A hand's pace.** A held vessel is turned fast while its liquid is far under the lip, slowly as it arrives, and
    then by what the stream is short of a hand's rate (its nominal volume in 8 s): the bottle pours at 30 mL/s where
    it ran at 300.
  - **A stream over a lip is one body with its vessel's liquid** (the user's first look, 2026-12-04): a new surface
    in both tracers, a path's shape whose section is an ellipse that changes along it, as deep as the mouth is wet
    and as thick as the liquid stands over the lip where it leaves, a thread as it falls; of its vessel's complex,
    begun under its surface, so nothing stands between them. It comes down on the middle of the first surface under
    it (the liquid's, a vortex's foot, a pool's top, a pile's, the floor), the pouring vessel standing so that it
    does; drawn no thinner than a pixel. A burette's, a pipette's and a funnel's outlets have their streams.
  - **A little liquid in a turned vessel gathers** where its glass is lowest, a pool as thick as a puddle, where it
    was drawn lying level, thinner than a pixel. The picture only.
- New: `ItemView::drains_ml_s`; a save's `pours.runs` (written when set); `trace::stream`, `trace::Stream`,
  `Patch::stream`; `OpticsTube::stream`; `contents::Lying::gathered`; `surface::Liquid::runs`.

## 0.176.1 (2026-12-04, Stage 173; what every experiment reads at 100x against short steps, measured)

- `docs/TDD_173_CONVERGED_AT_100X.md` (GAME_SPEC §3, §18 M4, §19; the redesign's T-CORE-15, its measure; R-CORE-1).
  **No behaviour changes: every digest, record and golden as it is.** `chem_tool pace EXPERIMENT --converge SCALES`
  plays ten seconds from each of an experiment's points near short steps (the guide's limits a tenth, 1/120 s at
  most), again at half of both (the model's own spread) and at the 100x step's cap with the limits times each scale
  (all, or the temperature's, the hidden heat's or the share's alone), every play to the ten seconds exactly, and
  tells each scale's steps, what held them and how far the instruments then read from the short steps'
  (`lab::converge_apart`); `tools/converge_survey.py` does it of every experiment. As built, 52 of 72 experiments
  read within a resolution at every point and 20 have a point beyond (a liquid running through paper or a tip, ice
  or a boil holding a temperature, a gas's vessel warming or pumped, alum's bath). The amount's share tenfold costs
  nothing in 22 experiments (their steps 23,782 to 9,720) and is what keeps 28; the hidden heat's costs nothing in
  7 and keeps 11: the stages that change the guide are named by it and will be shown on it.
- A search that asks no word asks no supply its keywords (`Ui::Impl::composed`): they were made of every supply at
  every frame. The demo's whole play 121.0 thousand million instructions to 47.7; the view the same.

## 0.176.0 (2026-12-04, Stage 176; a kept beam's later branch read between its nodes)

- `docs/TDD_176_BRANCH_BETWEEN_NODES.md` (GAME_SPEC §12.3, §18 O7; a fix of main after Stage 169). **The picture
  changes where a beam's later branch is read between nodes that do not all have one**: each node keeps the branch's
  geometry times its share, and the beam reads its light linearly in its share between them, as its mirror's share is
  read (a little under nought beside a node, where the cubic's weights are). Stage 169 read the share and the light
  apart and left a share under nought out: a uniform wall through six layers read 0.562 of itself (`lab_tests.layers.8`,
  `rays.4`).

## 0.169.0 (2026-12-04, Stage 169; a later branch kept as geometry)

- `docs/TDD_169_BRANCH_GEOMETRY.md` (GAME_SPEC §12.2, §12.3; the roadmap's T-REN-3, its Phase 1; R-GPU-5). **The
  picture changes where a kept beam's reflections were stale**: a later branch (Stage 133) is kept, by a ray and by a
  beam at its nodes, as the body that turned it (its pass, chord, where and how it met it) and what it brings from
  beyond it, and coloured where it is read (`branch_light`, `slot_does`, `ray_shade_from`); a beam's record is 42 vec4s
  (`CG_OPTICS_KEPT_VECS`, from 30). A bending body's colours are out of its shape tag: a change of its colours alone
  traces none of its beams. A branch that meets its body again past its first meeting (0.7 % where tubes stand in a
  bath) keeps that body's colour signature and its beam is traced again where it changes. Measured first: the mirror
  meets no body; a later branch meets the body that turned it first in 96 to 100 % (`OPTICS_BRANCH_HOOK`,
  `LAB_RECOLOUR_LEGS`).

## 0.168.0 (2026-12-04, Stage 168; a step's cost: the same steps for a fifth to a third fewer instructions)

- `docs/TDD_168_STEP_COST.md` (GAME_SPEC §19; the redesign's T-CORE-2, its first part; R-CORE-1, R-CORE-2). **No
  behaviour changes: every digest, record and golden as it is.** What a cell holds is kept by its matter revision
  (`Simulation::present`: its species that are not nought), and the rated reactions, the settling and the guide ask
  those few, not the table's every species; a step's reaction extents are cleared and read by the cells that wrote
  them. The heat network's elimination runs over the entries that are not nought (a row's entries as bits), each
  network reads its own links, and a plain cell's bound after the solve is its own line `T0 + (E - formation) /
  capacity` (`Thermal::plain`, `formation`), no copy of the cell. Each the same numbers by the same operations:
  the old heat pass and the new were compared bit for bit through eight experiments' plays. A whole play's
  instructions: titration 14.06 to 10.01 thousand million, ksp 352 to 241, standard 5.55 to 4.19, heating_curve
  12.7 to 10.4.

## 0.167.1 (2026-12-03, Stage 165; a liquid's surface as a shape: a meniscus at the glass, a pool on a floor)

- `docs/TDD_165_SURFACE.md` (GAME_SPEC §11 A liquid's surface at rest, §18 H1 and H3, §20; the roadmap's T-LIQ-1,
  R-LIQ-1 and R-LIQ-8). **The picture changes; nothing of the simulation does: no digest and no record moves.** A
  liquid's surface is no longer level where it meets glass. One law, Laplace's first integral
  `z² / 2l² = 1 − cos(β − θ)`, gives the edge's height at glass of any slope: water climbs clean upright glass by
  3.86 mm and mercury stands 1.4 mm lower at it; on a level floor a liquid is a puddle's thickness and no thinner
  (water on dry glass 1.7 mm, mercury 3.5 mm), so a little of it in an upright vessel is a pool on the floor's
  middle, which grows to the floor's end and goes over to the level surface with no step. The liquid's own tension,
  density and angles, at its temperature and as it is mixed. Both tracers meet the edge at the same places (O9).
- New: `lab/surface.hpp`; `data/surface.json` (water's advancing angle on dry borosilicate glass, 36.1°: Aouad et
  al. 2016, `docs/DATA_SOURCES.md`); invariant H3 (a surface does not jump as a vessel fills or turns); the shapes'
  head 15 vec4s a body (`SURFACE_LIE`), so the renderer's key and every supply's picture are made again.
- The track's requirements and stages: `docs/roadmap/REQUIREMENTS.md` (R-LIQ-1 to R-LIQ-8, the user's of
  2026-12-03), `docs/roadmap/ROADMAP.md` (T-LIQ-1 to T-LIQ-7).
- The GPU (`docs/TDD_165_SURFACE.md`, What was measured): O4 at its known counts or fewer; settled, poured and
  restarting frames cost what they did; a stirred frame 3.4 ms more (20.4 to 23.8 ms) and the fast mark 1.0.
  New ctest `shader_words`: the per-pixel source names nothing by a word GLSL reserves (`half` passed every
  engine-free gate and stopped the pass compiling in a window).
- Open (TDD 165): stirring's cost; the simulation reads the level surface (a pool's wetted floor and its surface are
  the picture's alone); the tray's liquid is not drawn; a pool only upright, on a level floor.

## 0.167.0 (2026-12-03, Stage 167; re-colouring from stored geometry: its study)

- `docs/TDD_167_RECOLOUR.md` (GAME_SPEC §12.2; the roadmap's T-REN-3, its Phase 0; R-GPU-5). **No behaviour
  changes: no digest, no record, no golden moves; nothing in the pass reads what is added.** A study of whether a
  pixel that bends light could keep its correction rays' geometry in place of their light, and colour it anew when
  only a spectrum changes (`optics_recolour_study`, `src/optics_recolour.inc`; `test_recolour.cpp`, printed with
  `LAB_RECOLOUR_STUDY`), and of what changes frame by frame and what the pass spends on it (`LAB_RECOLOUR_FRAMES`;
  `OpticsFrames::corrections`). Found: a pixel's rays kept as each route's mean geometry at eight nodes of the
  spectrum and coloured anew come within 1 of the eye metric of each ray coloured anew (2 with every liquid sixteen
  times as dark), where not colouring them anew is up to 51 apart; the stir's and the steaming bath's frames change
  only a colour in about half of them, and 83 to 90 % of their rays are corrections.

## 0.166.0 (2026-12-03, Stage 166; a gas held by who reads it: a draining pipette's air, a syringe's steam)

- `docs/TDD_166_GAS_SHARE.md` (GAME_SPEC §3 The step's length; the redesign's T-CORE-4, the guide's part, its
  second piece; R-CORE-1). **Behaviour changes** (fewer steps where a gas no rate read held them; readings within
  their instruments' resolutions). The guide's 2 % of a species a step, for a gas: in a vessel open to its parent
  (made up to its free volume as every step ends) it is the gas's fraction of the gas that may change by 2 % of
  itself, not its amount; in a vessel no mouth exchanges gas with (a syringe, a stoppered flask) a gas may change
  by 2 % of all the gas the cell holds, and of itself only by what the cell's own reactions made of it; of itself
  as before in every other cell and wherever a rated reaction with a gas in it had a rate. A titration's worst ten
  seconds: 163 steps to 116; ksp's 263 to 117; peroxide's 533 to 188; molar_volume's 521 to 292.

## 0.164.0 (2026-12-03, Stage 164; the lab's steps on a thread of their own)

- `docs/TDD_164_STEPPER.md` (GAME_SPEC §13.1 The steps on a thread of their own, §19; the redesign's T-CORE-14;
  R-CORE-1). **No behaviour of the lab changes: no digest, no record, no golden moves.** Where a host asks
  (`Ui::set_threaded`, `cg_ui_set_threaded`; the Godot host wherever there is a second core, `LAB_THREADED=0` for
  the old way) a frame asks its steps of one thread, the stepper, and returns: the screen is painted and its optical
  scene made while they run, from the lab's view as the frame before left it. Whatever is next asked of the screen
  that could read or change the lab first waits for them at the end of a step and then makes of them what a frame
  makes; what a host paints with never waits (`Ui::waits`, `cg_ui_waits` count the waits). The same steps (D1):
  under no budget a frame holds the steps it held, a tutorial's frame among them. Under a budget the steps have it
  whoever waits, and past it go on while nobody waits for the lab, to the thread's most: in the host three quarters
  of the display's frame (6.2 ms of a 120 Hz display's 8.3 where the budget is 3: 2.1 times the steps a second of
  the screen), and the screen's own thread has the 3 ms back for its painting. By the recorded pace floors at the
  100x step's cap, 38 of 72 experiments reach 100x with that share, 24 with the old one. `chem_tool study speed`
  has a row for it.

## 0.163.1 (2026-12-03, Stage 161; what a rate reads and what an instrument reads: a titration's steps, a film's pH)

- `docs/TDD_161_READ.md` (GAME_SPEC §3 The step's length, §8 A cell's speciation; the redesign's T-CORE-4, its
  guide's part, and T-CORE-6, its third; R-CORE-1). **Behaviour changes; the demo's record is made again.**
  (1) The guide's 2 % of a species a step is a half for what is condensed in a cell that took liquid from an outlet
  and that no rate read (no rated reaction with a rate in it, no circuit, nothing given, not sealed, nothing the
  closure moved): a flask under a burette was held by its sodium, growing from none, to a fiftieth of what had run
  in at every step. (2) Hidden heat is the cell's own transforms' (each reaction's extent times its enthalpy), not
  what was left over of its temperature, which in a cell taking matter is the stream's own heat. (3) A vessel's pH
  and conductivity are read of its speciation (`Simulation::speciation`: the solve's answer in real numbers): a
  condenser's film holds six quanta of each ion, and read whole its conductivity went by a sixth with one of them.
  (4) `LAB_GUIDE_SCALE` measures a session against its converged run; the pace tool waits on a step as long as the
  tests do (alum's last wait). Moved: the demo's condenser's conductivity, 0.834 to 0.847 µS/cm (3 resolutions:
  onto its converged value; against a run at steps a tenth as long the demo's worst reading goes from 2.9
  resolutions off to 1.5); every other reading of both sessions within 0.7 of a resolution; one expectation
  (standardise's titration, 0.42 % to 0.50 % off: a division of the burette's later). Sixteen experiments take
  fewer steps in their worst ten seconds; the six titrations about 290 to 164.

## 0.163.0 (2026-12-03, Stage 163; the pace floors under a gate's load)

- §3, **the pace floors under a gate's load** (Stage 163, `docs/TDD_163_PACE_LOAD.md`; the user, 2026-12-03: "Record
  slowest + rerun", after consulting the redesign session, whose Stage 160 found two floors failing under the gate's
  load at 0.47 of a quiet survey's record): `tools/check_pace.py --record` takes several surveys of one build and
  keeps each experiment's slowest CPU, refusing steps that differ between them; a `pace_<id>` run short in its CPU
  alone is run once more and fails only if that run misses too (a miss in the steps fails at once). No behaviour of
  the game changes; no record moves. Signed off by the user: "Approved, land".

## 0.162.0 (2026-12-03, Stage 162; main's verification after Stage 160: a cell at the activity model's range settled within it)

- `docs/TDD_162_RANGE_EDGE.md` (GAME_SPEC §8, A cell settled by its solve). Main's verification failed after Stage
  160 in the sanitizer gate (`chem_tests.solution.14`, P1): a flask of copper sulfate boiling down at the activity
  model's range was settled 0.004 of a quantum of water past the range's edge, where nothing holds a cell. The
  solve stands at the edge to a part in 1e13 and rounding to the range's side gains a fraction of a quantum; now the
  whole state's ionic strength is read by the measure the step and P1 read, and brought within the range a quantum
  at a time. A release build reports an invariant and goes on, so the stage's own sweeps had not seen it.

## 0.160.0 (2026-12-03, Stage 160; the solve in the step: a lab's open cells settled by it, and a floor's contact with a film)

- `docs/TDD_160_SOLVED.md` (GAME_SPEC §6 a vessel's walls, §8 A cell settled by its solve, §18 P1; the redesign's
  T-CORE-6, its second part; R-CORE-1). **Behaviour changes; the sessions' records are made again.** (1) A lab's
  open cells are settled by their solve (`Simulation`'s solving on as it is made; `LAB_SOLVE=0` for the step's own
  settling alone, which stays for sealed cells, pressed layers and what the solve has no answer for). (2) A floor
  is the liquid's by how much of it the liquid covers (all of it from a micron's depth), where it was the liquid's
  from the liquid's first quantum: a flask of vapour cooling to its dew point took 68 times the heat from its floor
  at the first quanta of dew and blew out 3 % of its vapour (Dumas, with the solve on; with it off a stray quantum
  of liquid had hidden the rule, and coupled every dry flask's gas to its floor as a liquid is). (3) The whole
  state's sums are each kept by their largest species, a divisor a sum, so no small species is made by difference
  from a large one; a solvent's last quantum stays under what is dissolved in it (X2); the solve gives up at 64
  rounds or sixteen that crawl. (4) P1 has a floor: an affinity under 1e-10 RT is none. Moved: the demo's distillate
  (pH 6.56 to 5.84, 0.23 to 0.83 µS/cm: by the floor's rule, the solve on or off), every other reading of both
  sessions within half an instrument's resolution; of 1,518 test entries only the records' own; one expectation
  (copper in excess base: 0.17 % stays as its hydroxo complexes). The pace: the median experiment 1.06 of main's
  speed; precipitate 16x to 69x, mixtures 21x to 80x, copper_cycle 5.0x to 10.1x, ammine 1.0x to 2.3x; dumas,
  combustion and the demo a tenth to a quarter slower. At the 100x step's cap 26 of 72 experiments reach 100x
  (23 on main); the document lists the other 46 against the stage that answers each.

## 0.159.0 (2026-12-03, Stage 159; an electrode's plume of bubbles; signed off by the user: "Land it, glints Open")

- §12, **an electrode's plume** (`docs/TDD_159_PLUME.md`; the user's follow-ups, 2026-12-03): the hydrogen a cathode
  makes rises in a column about its rod, not through the whole liquid: a body's ninth vec holds a vessel's plume (its
  extinction, its axis, its radius, its foot), and every read of the bubbles adds its chord through the column in
  closed form, the CPU's truth and the GPU's alike. Faint as drawn (a haze of 1 − g); glints Open (the user: "Land it,
  glints Open").

## 0.158.0 (2026-12-03, Stage 158; an open cell settled by its solve, behind a switch that is off)

- `docs/TDD_158_SETTLED.md` (GAME_SPEC §4.3, §8 A cell settled by its solve, §18 T1; the redesign's T-CORE-6, its
  first part; R-CORE-1). The solve of Stage 152 gives a state: whole amounts that keep every conserved sum to the
  quantum (`settle_open`, `EquilibriumSolver::settle`), made whole in two tiers (the minor species, then each
  mixture's main species solved again against them), rounded to the range's side at the activity model's edge.
  `World::settle` is transform's second form: a change of several reactions at once, refused unless it keeps every
  element and the charge, one ledger entry of no one reaction; invariant T1 holds it to the cell's entropy. With
  `Simulation::set_solving` (off as a simulation is made; `LAB_SOLVE=1` for measuring) an open cell is settled by
  it, the change told in the flows as whole extents of the cell's reactions. One solver a simulation keeps a plan
  for each holding; its rounds take a strong solution's series at once. **With the switch off nothing changes: every
  digest stands.** With it on: both sessions and every test that checks invariants pass (P1 as it stands); the
  sessions' readings move within the instruments' resolutions but for the demo's distillate (pH 6.56 to 5.83: water
  at its balance with the air's carbon dioxide); one result moves past its tolerance (Dumas: the tube's gain 522 to
  502 mg, not yet explained); the pace's median is unchanged, precipitate goes from 17x to 85x, mixtures from 22x to
  96x, copper_cycle from 5.5x to 11.4x, ammine from 1.0x to 2.4x, and combustion from 25x down to 16x (its wick is a
  cell the solve has no answer for). Turning the switch on is the next stage's.

## 0.157.1 (2026-12-03, Stage 155; electrochemistry's follow-ups: a divider for the iodide, the battery's discharge, 0.3 A; signed off by the user: "Approved, land and proceed")

- §4, §9, §13 and §18, **electrochemistry's follow-ups** (`docs/TDD_155_ELECTROCHEMISTRY_FOLLOWUPS.md`; the user,
  2026-12-03): `iodide_electrolysis` lays a **porous divider** between its rods, its two colours apart for minutes (the
  pink 126 times on the cathode's side); `battery` goes on to a **discharge** through 10 Ω and the multimeter for ten
  minutes, the first zinc weighed before and after (30 mA, 18 C, 6.2 mg, Faraday's). **0.3 A through potassium iodide**
  holds every invariant: heat conduction holds back a network that would leave any cell past its extremes by its own
  state (Stage 100's guard for every cell, within T1's slack: the demo and the sessions unchanged); the circuit's solve
  finished within 10⁻¹⁰ of its largest current, a stalled one taken within 10⁻⁸; a segment's remainders a unit at a
  time; J2's rounding the interfaces' electrons together, J3's a divalent ion's odd unit. A bubble plume at the rod:
  Open, a renderer stage of its own.

## 0.157.0 (2026-12-03, Stage 157; the pace at the target's step; signed off by the user: "Approved, land")

- §3, **the pace floors at 100x's step too** (Stage 157, `docs/TDD_157_PACE_100X.md`; the roadmap's T-DEV-4; the user,
  2026-12-03: R-CORE-1 is 100x in every experiment while no hand is at work, and "Take it"): at each point a second
  sample at the 100x step's cap (1.67 s), checked as the screen checks at 100x; its record beside the 10x one
  (`data/pace.json`'s `x100`), held alike by `tools/check_pace.py`. At 100x's cap: 20 of 72 experiments at 100x or
  more, 23 at 30x to 100x, 24 at 10x to 30x, 5 under 10x. The 10x figures' steps unchanged.
- The `pace_<id>` entries are the release tree's alone: under the sanitizers their CPU fell under 24 floors (main's
  verification after Stage 148).

## 0.154.1 (2026-12-03, Stage 152; an open cell's fast equilibrium as one solve, held to the step's settling and to the corpus; signed off by the user: "Approved, land 152 and proceed")

- `docs/TDD_152_EQUILIBRIUM.md` (GAME_SPEC §8, A cell's equilibrium as one solve; the redesign's T-CORE-5, its
  open cell; R-CORE-1): `chem/equilibrium.hpp`'s `equilibrium_open` finds an open cell's fast equilibrium in the
  potentials of what its reactions conserve, with the step's own activities (`detail::activities`), solids and
  mixtures joining where they would form, the ionic strength within the model's range. On cells made by hand it
  agrees with the step's settling within three quanta of every species (evaporation, carbon dioxide and ammonia
  over water, an acid and a base, a hydroxide coming down, water boiling from none, steam coming down). Of the
  corpus's 1,429 open cells it solves 1,420 in 7.4 rounds a cell; 943 are within two quanta of what the settling
  left, and where they differ the solve's state has the more entropy at the same matter and energy (395 cells,
  never less beyond rounding): the settling leaves a cell short of its balance where the way between two species
  passes through one of a quantum (183,171 quanta of a copper hydroxo ion standing in a strong base). The document
  also writes down the fast equilibria's model as the code has it, and eleven places where it is not of one mind.
  Nothing in the step reads the solve: no behaviour changes, no record moves.

## Stage 156 (2026-12-03; GAME_SPEC stays 0.154.0: documents only, no behaviour of the game changes)

- `docs/roadmap/` (the user, 2026-12-03: "With your refactor, I expect to reach x100 for all experiments"; then
  "Approved, make those plan changes and proceed"): the redesign's speed requirement, R-CORE-1, is 100x in every
  experiment while no hand is at work, where it was 10x. Where the experiments stand against it, from
  `data/pace.json` after Stage 154: 10 of 71 at 100x or more in their worst ten seconds, 22 at 30 to 100x, 33 at 10
  to 30x, 6 under 10x. Three stages are added to `REDESIGN.md` and `ROADMAP.md`: T-CORE-14, the lab's steps on a
  thread of their own (a whole core in place of 3 ms of a frame, the same steps); T-CORE-15, a step of higher order
  with its own error estimate in place of the guide's calibrated limits (the user's decision at its stage);
  T-DEV-4, the pace survey's samples also at the 100x step's cap. What is least sure of reaching it is written down
  (`REDESIGN.md` §8: the flame's scenes, the bell jar, the ammine salt).

## 0.154.0 (2026-12-03, Stage 154; a pace sample checks as the screen does; signed off by the user: "Approved, land")

- §3, **the pace floors measured as a player's frames run** (Stage 154, `docs/TDD_154_PACE_CHECKS.md`; found by the
  refactor session's Stage 149; the user, 2026-12-03: "Mirror the screen"): a sample checks the first step of each
  frame against every invariant (a frame at 10x spans the cap), as `Ui::frame` does, not every step. The steps are the
  same, step for step; `data/pace.json`'s CPU recorded again. 6 of 71 experiments under 10x (22 of 69 before): ammine,
  alum, bell_jar, copper_cycle, activity_series, peroxide.

## 0.153.0 (2026-12-03, Stage 153; main's verification after Stage 145; signed off by the user: "Approved, land")

- Main's verification after Stage 145 (45b6f409a, and at 897955940): `gate asan` found a heap use after free in
  `lab_tests.export.8`, Stage 145's person-paced export test. It kept a pointer into the set `Ui::exports()` returned,
  a temporary destroyed at the end of its statement, and read it on the next line. The test now keeps the set, and the
  test's `named` refuses a temporary set when compiled (its overload for one is deleted). All eight export tests pass
  under ASan. The game's code is unchanged.

## 0.151.3 (2026-12-03, Stage 140; a battery of Daniell cells lights a red LED; signed off by the user: "Approved, land and proceed")

- §9, §13 and §20, **a battery** (`docs/TDD_140_BATTERY.md`; the third of the user's three electrochemistry stages): a
  **diode** in a circuit, Shockley's junction behind its series resistance (an inner node between them), its V I the
  room's; a **red LED**, a Kingbright WP7113ID (its forward curve within 20 mV from 1 to 20 mA, an ideality of 3; 627 nm,
  45 nm wide; its light as a lamp's glow by its current), and a **resistor** in the lab; a lead from a rod's clip; a
  tutorial's `lead` condition. The experiment **`battery`**: Daniell cells in porous pots, one leaves the LED dark
  (0.9 µA), two in series light it (1.7 mA).

## 0.151.2 (2026-12-03, Stage 149; the settlings' corpus and a step's cost by process; signed off by the user: "Approved, land 149 and proceed")

- §3, **the settlings' corpus and a step's cost by process** (Stage 149, `docs/TDD_149_CORPUS.md`; the redesign's
  T-CORE-1, toward R-CORE-1, `docs/roadmap/REDESIGN.md`). No behaviour changes: every digest stands. `chem_tool pace
  --corpus` keeps the settlings a play makes, each cell as the step's fast equilibria met it and left it with all that
  makes the cell again alone; `tools/corpus.py` plays every experiment and session so and writes the sample checked
  in (`native/tests/data/corpus/settled.jsonl`), and ctest makes each line's cell again alone and holds its settling
  to the line, to the quantum (`Simulation::settle_cell`, `set_settle_observer`): what the equilibrium solver to come
  is held to. A pace sample tells where its steps' cost went, by the step's parts (`Simulation::costs`, `Lab::costs`,
  on a host's clock; `tools/pace_survey.py`'s new column). `step()` and `advance()` share one body.

## 0.151.1 (2026-12-03, Stage 148; the lab holds its tables: every species and reaction the lab layer looks up, it looks up in the lab's own; signed off by the user: "Approved, land 148 and proceed")

- `docs/TDD_148_TABLES.md` (GAME_SPEC §13, A lab's tables; the redesign's T-LAB-0, toward R-LAB-1): a lab is opened
  on a species table and a reaction list (`lab/tables.hpp`: `lab::Tables`; `Lab::open`, `Lab::load` and `Ui::open`
  take them, the built-in ones by default) and keeps its own copy of the reactions (`Lab::tables()`). The 52 places
  of `native/game` that named the core's built-in tables read the lab's: a view names its lab's table
  (`LabView::table`, `ItemView::table`), as do a floor's bubbles and the optical pass's room; `valid`,
  `goal_quantities`, `plan::makers` and `plan::work_back` are given theirs. A supply's lab, a controller's trial, a
  refused command's rollback and the screen's copies are on the lab's tables. `native/game/src/tables.cpp` alone
  names the built-in tables (ctest `game_tables`). No behaviour moves: both sessions reproduce their records digest
  for digest, and a lab on a copy of the tables plays the pressure session to the same digests.

## 0.151.0 (2026-12-03, Stage 151; electrolysis's lab and experiments: a bench supply, an ammeter, plating and iodide; signed off by the user: "Approved, land and proceed")

- §9, §13 and §20, **electrolysis in the lab** (`docs/TDD_151_ELECTROLYSIS_EXPERIMENTS.md`; Stage 139's lab half, the
  user's choice of 2026-12-03; curriculum experiment 49): a **bench supply** (a Korad KA3003: set to 10 mV and 1 mA,
  its output and read-back within its stated accuracy, its work the mains') and the **multimeter's mA input** (from now
  a Fluke 177: 60 mA and 400 mA ranges, ±(1.0 % + 3), a 2 Ω burden); leads from jack to jack; a rod weighed on a
  balance. The experiment **`electroplating`**: the cathode weighed, ten minutes at 0.2 A in acid copper sulfate, weighed
  again: 39.8 mg, Faraday's 39.82. The experiment **`iodide_electrolysis`**: two graphite rods in potassium iodide with
  phenolphthalein at 6 V, the cathode's side pink and the anode's yellow-brown within 20 s, hydrogen bubbling up;
  graphite drawn at its measured reflectance. A tutorial may wait on its step's time (`step_s`). The circuit with
  several couples on a rod and thin layers: J1 per contact, a Newton step's floor, every interface's heat, an ion's
  enthalpy carried from where it left, the electrons' enthalpy at 25 C, ions placed by transport number alone, a trace
  couple held to half its reactant alone.

## 0.150.2 (2026-12-03, Stage 132, part 2; speed across the board, the costly steps and the pace floors; signed off by the user: "Approved, land")

- §3, **speed across the board, its second part** (Stage 132, `docs/TDD_132_SPEED.md`; the user, 2026-12-02: "proceed
  to the next costly steps optimization"; 2026-12-03: "Gate entry and close"). The thermometer 2.7x to 8x (about 24x
  alone with a node's pressure found from its last slope, the user's choice): a tube's rate roots kept by every bit of
  their arguments, a stretch's friction once, Churchill's join by squaring, the brackets by the law's proportion and by
  the secant; a vessel's shape less what stands in it kept. A tube at rest in water lets a quantum by at its mouths now
  and then, under its closure's tolerance (`capillary: a tube of air lying under water` counts those apart).
- §8, **the joint solve's combinations**: which reaction is the others' combination is told on the slopes scaled by
  their diagonal (a trace's slope, its amount's inverse, made a plentiful species' reaction look like one: alum's
  aluminium hydroxide), and one left out comes back once those it combined leave (copper hydroxide's dissolving as its
  ammine, once free copper ion is a trace: two hundred rounds of the fast equilibria a step). Ammine's salt crystallising
  in ethanol 0.6x to about 6x. NRTL's pair weights kept; a mixed solvent's dielectric constant once a probe.
- **The pace floors**: each experiment's guided steps (the run's own, the same on every machine) held to their record,
  a tenth over at most, and its worst sample's CPU to half of it (`tools/check_pace.py`, `data/pace.json`, a ctest
  `pace_<id>` each). The survey: 22 of 68 under 10x, most held by the guide's least step; what is left is the redesign's
  (`docs/roadmap/REDESIGN.md`).
- Ammine's "about 20 mL poured" through a hand's tenth (Stage 138's 12 g on main). The sessions unchanged, digest for
  digest.

## 0.150.1 (2026-12-03, Stage 139; electrolysis's core: a supply, kinetics by measured paths, gases at an electrode, rods splitting a beaker; signed off by the user: "Approved, land and proceed")

- §6, §9 and §20, **electrolysis's core** (`docs/TDD_139_ELECTROLYSIS.md`; the user, 2026-12-02: the second of three
  electrochemistry stages; 2026-12-03: its core landed alone, the lab's supply and ammeter, the plumes and the
  experiments `electroplating` and `iodide_electrolysis` Stage 151's): a **bench supply** in a circuit, its constant
  voltage and constant current joined smoothly, its work the mains' (J4 holds the mains to it): held at 0.2 A between
  two copper rods in acid copper sulfate it moves copper from anode to cathode, Q/2F to 0.2 %. An interface's current
  **capped both ways** by what each uses; a gas a couple makes forms as a bubble of itself at the layer's pressure and
  rises off, and a couple runs only the way that makes its gas (no gas dissolved, §20). Half-reactions with a gas
  and without a solid: hydrogen and oxygen from their ions and from water, iodine's, on an inert electrode. A
  couple's **exchange current the sum of its paths**, each measured in its own solution (the user's choice for copper
  in acid, "An order in H⁺"): copper exchanges Parsons' 0.2 A/m² in neutral copper sulfate and Mattsson and Bockris's
  37 A/m² in acid, its anodic transfer coefficient 1.5; hydrogen comes out on copper at Nomura and Kita's (log i₀ = −5.9
  A/cm², 131 mV a decade) and on graphite at Despić's; **graphite** (JANAF's Cp and S°); copper plated at under 0.01
  A/cm² is Richards, Collins and Heimrod's coulometer's. **Two rods stood in one beaker split it** at its middle and
  hold its sides, each rod on its side by its order (zinc and copper in a split beaker of copper sulfate read 1.37 V);
  one lifted out lets them go. A tube's end in a split vessel passes its ions into its own side. Fixed: the circuit
  walked a side edge between two liquid cells twice (a doubled segment where it was first found from its higher cell).

## 0.150.0 (2026-12-03, Stage 150; components: what a set of reactions conserves, found in whole numbers; signed off by the user: "Approved, land and proceed")

- `docs/TDD_150_COMPONENTS.md` (GAME_SPEC §8, Components; the redesign's T-CORE-4, its first part; R-CORE-1):
  `chem/components.hpp`'s `components_of` gives, for a set of reactions, the independent ones, the sums of species'
  amounts that none of them changes (a cell's components) and the reactions' invariant factors, by whole-number
  elimination with an overflow refused. The table's fast reactions are held to what the coming solve of a cell's
  equilibrium rests on: 91 of them over 107 species, 72 independent, 35 components, every factor 1, so a solution in
  real numbers rounds to whole extents. Nothing in the step reads it yet: no behaviour changes, no record moves.

## 0.147.0 (2026-12-03, Stage 147; records in two kinds: a session's digests for what is the same to the bit, its readings for what an instrument could tell; signed off by the user: "Approved, land 146 and 147 and proceed")

- `docs/TDD_147_RECORDS.md` (GAME_SPEC §13, A record's readings; §18 D4; the redesign's T-DEV-1 and R-DEV-1; the
  user, 2026-12-02: "Split them"): beside a session's digests its record keeps what instruments read after each
  command (`bench/sessions/NAME.readings.jsonl`, `lab/record.hpp`): each vessel's temperature, pH, pressure and
  conductivity, each substance's mass by phase, each warning's and danger's time, each with its resolution.
  `chem_tool run` and `bench --check` end 0 digest for digest, 3 where a digest differs and every reading is within
  its resolution of the record's, 1 where one is beyond it, the readings that moved printed. A stage that changes no
  behaviour still holds every digest. One that moves a digest within the readings re-records without asking (`make
  sessions`), its table in its TDD; one that moves a reading beyond its resolution brings the table to the user
  first (`APPROVED=1`). A merge's re-record holds the merged build's readings to main's and the branch's the same
  way. New: `cg_lab_readings`; ctest `session_record`. Both sessions' digests are unchanged.

## Stage 146 (2026-12-03; GAME_SPEC stays 0.145.0: documents only, no behaviour of the game changes)

- `docs/roadmap/REDESIGN.md` (`docs/TDD_146_REDESIGN.md`; the user, 2026-12-02: "refactor and optimize this repo in a
  way which will make it more sustainable and scalable for its long term ambitious goals"; approved 2026-12-03): the
  redesign, planned. Its conception: the game's model is rate-controlled constrained equilibrium, built directly.
  One equation of state for a cell (a solve in its components' potentials, about ten unknowns for 91 reactions,
  rounded to whole extents and taken only where the cell's entropy rises; traces read from a `speciation` view);
  rates integrated with the fast equilibria answering inside the step; heat, the flow closure and the circuit as
  three solves on shared typed links, islands and one sparse factor; a lab of declared parts; one description of the
  scene. What every stage keeps: the three primitives, the same bits across architectures and thread counts, what
  each process moved, a lab with every knob on unchanged, a reading as (state, seed, key, index) make it, ids as an
  interface. The roadmap gains the tracks T-DEV, T-CORE, T-LAB and T-REN and the requirements R-CORE-1 to R-CORE-3,
  R-LAB-1 and R-DEV-1; each kernel-touching row names the redesign stage it stands on (the user's rule). Corrected in
  the set: the build has forbidden fused multiply-adds since Stage 0 (`native/cmake/fp.cmake`), so the README's
  question 11 is closed; a journal's `run` record holds the clock's ticks, not a count of steps.

## 0.145.0 (2026-12-03, Stage 145; exports: the notebook, its plot, the report and each spectrum as files; signed off by the user: "Approved, land and then stop for now")

- `docs/TDD_145_EXPORTS.md` (GAME_SPEC §13.9; the roadmap's T-EXP-1, R-EXP-1 and R-EXP-4): the notebook panel's
  "export" gives the bench's data as files another program reads. The notebook comes as `chem-notebook/1` JSON, as CSV
  with a row per entry and as CSV with a row per moment. Each reading names its instrument, its stated error `a`, its
  resolution `r` and its GUM type B uncertainty `u = √(a²/3 + r²/12)`. Also exported: the plot as SVG, the report as
  `chem-report/1` JSON, CSV and Markdown (a truth only once checked), and each spectral viewer's spectrum as CSV. CSV
  is RFC 4180, UTF-8 with a byte-order mark. What each instrument states (`lab::stated`) is held to every reading on
  the 75 shipped benches. New: `cg_lab_notebook`, `cg_ui_exports`, `cg_ui_take_exports`, `chem_tool run --export DIR`.
  The Godot host writes each set into `user://exports/<time>/`. The lab is untouched and no golden changes.

## 0.144.0 (2026-12-03, Stage 144; main's verification after Stage 138; signed off by the user: "Approved, land")

- Main's verification after Stage 138 (0b9f44c13): the copper cycle played free (`experiments.135`) waited out its
  step 6. Free, its beaker boils while the oxide forms (34.7 mL to 28.8 mL at 100.9 C), so after the 11 mL of acid it
  held 39.0 mL, under the step's "the acid in" at 40 mL in the beaker. "The acid in" now reads the acid's bottle
  (100.5 mL, under 92 mL once about 8 mL are out), and step 8's "the hydrochloric acid in" its bottle (103.1 mL,
  under 95 mL): what was poured, not what the heat left.

## 0.143.0 (2026-12-03, Stage 143; formats declared once: every authored file checked strictly, its JSON Schema printed; signed off by the user: "Approved, land and proceed")

- `docs/TDD_143_FORMATS.md` (GAME_SPEC §13.8; the roadmap's T-ED-1, R-ED-4): every format the game reads (a bench, a
  tutorial, the experiments' catalogue, a play, a session, a command) declared once in `lab/schema.hpp`'s tables. A
  file is checked whole before it is read: an unknown key is refused with the nearest declared one, and so are a
  wrong type, a value out of range or not of its words, a list of the wrong length and a missing key, each named where
  (`items[3].parts[0].kind`). `chem_tool schema` prints JSON Schema 2020-12 from the same tables (`make schema` into
  `data/schema/`). ctest holds every authored file to its format, the printed schemas to the tables, and every
  declared key to a loader that reads it. Saves still load. The oven's and four lamps' unread `label`s are removed.

## 0.138.1 (2026-12-03, Stage 110; cells and circuits: a galvanic cell; signed off by the user: "Approved, land and proceed")

- §4.3, §9 **Cells and circuits** (`docs/TDD_110_CELLS.md`; curriculum experiment 48; the user, 2026-12-02: "Let's
  do electrochemistry", in three stages, this the first): a **third primitive**, `conduct`, a circuit's legs at once
  (each electrode's half-reaction, the ions migrating between liquid cells, energy), every cell neutral over the
  whole, its ledger entry replayed by C5, C8 and T1. Half-reactions in `data/electrodes.json`, refused unbalanced by
  `chem_datagen`. **The circuit** (`Simulation::conduct`, after the reactions): Butler and Volmer at each rod in each
  layer (Parsons' exchange currents, log i0 = -4.7 A/cm2 in 1 M sulfates, Tanaka and Tamamushi 1964), the cathodic
  part capped by Wilke, Eisenberg and Tobias's free-convection limit; each electrode's potential its half-reaction's
  affinity over nF on the hydrogen scale; the liquid's resistance from §10's conductivity and the geometry, each
  segment's Henderson diffusion potential, the current carried across by each ion's transport number (its share of
  the limiting terms); Newton on the node potentials; whole quanta by carries and a spanning tree; each cell's heat
  (eta Q, the reversible heat, its share of drop x current), the room the balance. Invariants **J1 to J4** (whole,
  downhill, to its law, energy) with eleven corrupted-trace self-tests. Zinc sulfate's Pitzer pair (Pitzer and
  Mayorga 1974). A Daniell cell of 1 mol/kg sulfates reads 1.100 V (Buckbee, Surdzial and Metz's 1.0913 V, lower by
  their junction).
- §6 **Tubes carry what is dissolved**: across a tube's ends under a liquid and along its runs between liquid slugs,
  by the column's diffusion law and a circuit's current; **a gel** fills a tube that takes no part in the closure (F1:
  no crossing along one). A **salt bridge** of potassium nitrate in a gel, some 1 kOhm.
- §13 **Electrodes, leads, a multimeter and a salt bridge**: kinds `electrode` and `multimeter`; `stand` (a rod into a
  vessel), `lead`, `unlead`, `bridge`; the multimeter's `volts` (Fluke 115: 10 MOhm, 0.5 % + 2 counts) in the view,
  the report, the checks and the notebook; on the screen a rod dropped into a vessel, a jack then a rod's top for a
  lead, a beaker's menu's "salt bridge"; drawn as rods of their metals' look, sagging leads, the meter's case and
  display. The experiment **galvanic_cell**: nothing until the bridge is laid, then 1.10 V, the copper positive.
- Fixed on the way: every edge's gradient's age saved (a side's alone before); a multimeter's view reads no cell.

## 0.138.0 (2026-12-02, Stage 138; alum's water and the ammine's copper; signed off by the user: "Approved, land")

- §9 and §13, **Stage 130's analyses** (`docs/TDD_138_ALUM_AMMINE_ANALYSES.md`; curriculum experiment 51; the user's
  "Later stage" at Stage 130's sign-off): `alum` goes on to heat about 1 g of its alum in a porcelain crucible over the
  burner until burnt alum is left, weighed: the water given off and x in KAl(SO₄)₂·xH₂O; `ammine` goes on to make
  about 0.3 g of its salt up to 100 mL in 1 M ammonia and read it at 600 nm against four tetrammine standards in the
  same ammonia: the copper's concentration and the salt's copper by mass. Each report's truth from what the vessels
  hold; the yields' truths add the portion tipped out back.
- **Alum's water** (§9): KAl(SO₄)₂·12H₂O → KAl(SO₄)₂·3H₂O + 9 H₂O(g) → KAl(SO₄)₂ + 3 H₂O(g), NBS's 3-hydrate and
  burnt alum (Table 100), each step first order in its solid: Dai, Ling and Wang 2012's activation energies (95.9 and
  159.6 kJ/mol; the last step's prefactor as published), the first's prefactor calibrated to Sun et al. 2019's
  thermogravimetry (nine waters lost by 200 C at 10 C/min, the last three past 250 C), held by `measured: potassium alum
  heated at 10 C a minute loses nine waters by 200 C and the last three past 250 C, as Sun et al. measured` and
  `measured: burnt alum and alum's trihydrate have NBS's Gibbs energies of formation at 25 C`.
- §13.7, **a damp powder is tipped by mass**: the screen's typed amount is grams where what is in hand holds solids
  and its liquid is less than they are in volume (before, a drained cake's last trace of its wash made it mL, and a
  tip of "1 g" took the whole cake).

## Stage 141 (2026-12-02; GAME_SPEC stays 0.137.2: documents only, no behaviour of the game changes)

- `docs/roadmap/` (`docs/TDD_141_ROADMAP.md`; the user, 2026-12-02: "plan the creation of an in depth document,
  summarizing and deep diving into missing elements and requirements not yet met, as well as the future roadmap"):
  what the game still lacks for the first year, the second and third years and a professor; the user's requirements
  with stable ids (`REQUIREMENTS.md`, 53, with the user's answers of the same day: open source, per-reading noise under
  a determinism seed, instrument-only spectra, one sandbox build whose limits come only from files; the GPU knob, feature knobs, the editor, exports and replay, tools without
  lessons, the experiments, teaching); proposed stages by track and four milestones (`ROADMAP.md`); a design per
  area; eight research notes. Measured for it on the M3 Pro: the screen pass's budget (2 to 64 points a pixel)
  changes no frame; the beams' ray budget does (stirring 20.8 ms at 300,000 rays, 7.9 ms at 37,500; Le Chatelier's
  bench zoomed close 102 ms, 9.8 at 75,000); a CPU floor of 6.9 ms a settled frame. `docs/CURRICULUM.md`'s status
  and `docs/EXPERIMENTS_ROADMAP.md`'s stale headings point to it.

## 0.137.3 (Stage 136)

- `docs/TDD_136_PASS_COST.md` (the user's choice after Stage 133: the pass's cost and its first compile): the beams'
  passes compile in 50 and 93 s where they took 125 and 230 (the whole first compile about 2.5 minutes from about 6):
  the beam's half-way ray traced by its nodes' call; the ray's walk told whether its light is asked (`lit`: a beam's
  corners, the corners' pass and the search for where a way changes walk no reflections); a beam kept or traced read
  by one reading. The host times each pass's compile (`LAB_COMPILE_TIMES`; `LAB_COMPILE_COLD=n` a source the device's
  cache has not). Every picture as before. Open: a stirred frame 21.4 ms where no reflections take 12.4.

## 0.137.2 (2026-12-02, Stage 132, part 1; speed across the board, the survey and the guide; signed off by the user: "Approved, land and proceed to the next costly steps optimization")

- §3, **speed across the board, its first part** (Stage 132, `docs/TDD_132_SPEED.md`; the user, 2026-12-01: "make x10
  at least possible in all of them"): a scene can run at 10x where its steps run ten of the lab's seconds in 0.36 s of
  the CPU (a host's 3 ms of a 120 Hz frame). `chem_tool pace` follows an experiment through its tutorial with the
  pupil's own gestures (`lab::perform`, moved into the game layer) and samples copies of the lab; `tools/pace_survey.py`
  tables every experiment. First survey: 33 of 68 under 10x.
- The guide (the user's approval, 2026-12-02): a small cell's hidden heat is held to what 0.1 J makes of its
  temperature (a syringe's air, a crucible's last film held the clock at 1/240 s); Stage 125's shortening only where a
  reaction took something (the demo converges in 20,893 guided steps, 187,576 before). The demo session re-recorded
  with the approval (its crystals 10.057972 g, 10.057793 before). 24 of 68 under 10x.
- The closure's halvings budgeted: at most 32 in a step, and the step after a miss an eighth as long (one thermometer
  step was halved 2,047 times, 128 s). `solve_together` by each reaction's own terms, bit for bit.
- A save made after a vessel is stood in a full bath, before the next step, loads (it was refused). `chem_tool
  converge` reads "1/120" as a fraction (it read 1 s). The conductivity titration's line past its end point from 1.15
  times it.
- Continues on its branch: the costly steps (ammine's activity model, the thermometer's tube friction), the solids
  converted through a refilled solute, the titrations' end points; the gate entry of each scene's pace.

## 0.137.1 (2026-12-01, Stage 134; a taller bench; signed off by the user: "Approved, land and proceed")

- §13, **a taller bench** (Stage 134, `docs/TDD_134_TALLER_BENCH.md`; the user, 2026-12-01: "at least 100 cm in
  height, preferably more"; "Every bench"; "Specific benches are allowed to be smaller, but it's never the default";
  "The bench must always have the same width/height ratio which fits the screen"): every bench is 56 x 30 squares
  (191 x 102 cm), drawn at half the old scale; a bench's columns are its rows times 28/15 (Torricelli's 75 x 40), held
  by the ctest `bench_shape`. Every bench's items keep their places by its foot and stand in its middle; tutorials,
  plays and the host's scripts moved with them (`tools/taller_bench.py`). The session records are unchanged, digest
  for digest.
- Everything on the bench at its scale: caps, stopcocks, lamps, collars, a part's face, a plunger's handle (drawn and
  read: dragged to 50 mL it set 47.5), the bench's centimetres (where tubing is laid, a carried thermometer's stem).
- A signal part stays one square (the user's "One square, big clicks"): a press takes the nearest handle; a handle
  pressed and let go where it was is a click on the part; what is in hand has no handles.
- Beams kept by zone: 12.3 % saved on the half-scale bench (the user's floor of 10 %, 2026-12-02; Stage 133's "never
  more spent" stands). A grab's margin about an item is at the bench's scale (a part's stays 6 px).
  Stage 130's benches (alum, ammine) moved too; `tools/taller_bench.py` moves only what is not yet at the shape.
- Open: at half scale O4 finds 1 to 5 edge pixels in 20,000 that settle short of the truth (the pass is its frames'
  to a few thousandths), and an infrared flame pixel past the picture's range.

## 0.137.0 (Stage 137; main's verification after Stage 133)

- Main's verification after Stage 133 (26e5fe126, `immiscible_lab.4`, found by the tubing session): a body's colour tag
  is made again only once its rows of light have moved visibly since it was last made (a hundredth of each, and a
  ten-thousandth of what light there is), each body's tag and rows kept by its id from frame to frame
  (`OpticsScene::colour_*`). A liquid cooling by thousandths of a degree moved its rows' last digits at every step,
  and its vessel's pixels were read again at every step (Stage 133 hashed the rows exactly).

## 0.135.2 (Stage 133)

- §12.3 (Stage 133, `docs/TDD_133_INNER_REFLECTIONS.md`; the user's rules, 2026-12-01): **a later clear surface's
  reflection is a branch, walked once**: a ray splits only at the clear surfaces its own path crosses (a reflected ray
  is not reflected again); each branch is the body's tracer started from its surface, then walked. The truth sums
  every branch; the pass walks the strongest later one as `ray_met`'s third leg, and the corrections draw the rest
  (`O27`), each branch weighed by what the bodies before it passed, one number a ray. A clear vessel's colour is in its
  shape, and what its reflections may meet in another layer in what its pixels follow (the user's choice: a pixel's
  kept beams carry its reflections' light). The GPU's frame 3 to 6 ms more while things move; its first compile about
  three minutes (`make pass-cost` and `make screenshots` windowed to 600 s). Open: a mercury rim pixel settles 8.6 off
  (`reflection.5` allows one, none past 12).

## 0.135.1 (2026-12-01, Stage 130; alum, the copper-ammonia salt, salts in water-ethanol)

- `docs/TDD_130_ALUM_AMMINE.md` (curriculum experiment 51): **salts in water-ethanol**: molality per kilogram of the
  liquids (a water-only cell unchanged to the bit), each ion's Born term at the mixture's measured dielectric constant
  (Mohsen-Nia and Amiri), each liquid's share of it by Gibbs-Duhem; Marcus's radii, the measured salts' ions fitted.
  NaCl and KCl saturate water-ethanol at Galleguillos et al.'s solubilities to 90 % ethanol, copper sulfate at
  Urrejola et al.'s to 20 %.
- **Alum** (NBS; its Al³⁺–SO₄²⁻ pair calibrated on Seidell's curve, 0 to 90 C; Temmel et al.'s growth), **the
  tetraamminecopper(II) sulfate salt** (Brauer's solubility), **aluminium in base** (Porciúncula et al.'s rate and Ea).
- §9: a dry crystal stays one: the surface law dissolves a solid only into a liquid that is there.
- §13: a drained filter crucible on its suction flask is dried by the room's air its pump draws through the cake.
- The experiments `alum` and `ammine`: made, filtered, washed with ethanol, dried on the suction, weighed: the yield.
- The demo's and the pressure session's records re-recorded with the user's approval: three new rated reactions moved
  their digests alone.

## 0.135.0 (Stage 135; main's verification after Stage 109)

- Main's verification after Stage 109 (a0acac392): a viewer in a panel has its probe drawn there too, now the panels'
  own (Stage 61: what is in hand over them does not see them; a held flask's reflection met it over Supplies,
  `supplies.13`); a supply drawn by the pass is the panels' own as well. The user's choice: the carry's rays a frame
  may reach 725,000 (measured 543,500: a glass vessel's reflection shows what is in hand, so its pixels are read again
  while that moves; `cost.4`), and beams kept by zone save at least 15 % of those traced again (20 %: a change of what
  lies in a vessel in another layer reads every glass pixel again; `kept.2`).

## 0.129.3 (2026-12-01, Stage 102; signed off by the user: "Approved, land and proceed")

- §13, **columns of mercury** (Stage 102, `docs/TDD_102_COLUMNS.md`; the user's choices of 2026-12-01: a Torricelli
  barometer and U-tube manometers, open and closed; mercury drawn in a tube and within a liquid; no inertia): glass
  tubing laid holding a liquid (`tubing {fill, closed}`), its ends in a vessel that stands in another or in a bell
  jar; a U's reading `head_mm`. §13.7: the experiments **`torricelli`** ("Torricelli's tube": the column stands 760.7
  mm, falls under a pumped bell jar, climbs back with the air, the jar's closed gauge beside it) and **`manometer`**
  ("A manometer": an open U of mercury on a warmed flask, 133 Pa a millimetre).
- §13, **the scale follows the bench** (the user's choice): a bench of more rows is drawn smaller, its glass and its
  things alike (exactly as before on 15 rows). A bell jar's footprint is its 15 x 25 cm. **Stage 134 documented**
  (the user's request): every bench at least 100 cm tall, an experiment's own smaller only by its choice.
- The screen: a group put back on its own place is no move (a tutorial's "not now" no more).
- Tooling: a script's hand scrolls to an item the cabinet holds out of sight (`lab::scroll_to`, `cg_ui_reveal`,
  `ChemLab.reveal`; `make screenshots`' clicks find it).

## 0.129.2 (Stage 109)

- §12.3 (Stage 109, `docs/TDD_109_CLEAR_REFLECTION.md`; the user's split at Stage 78, and choice, 2026-12-01: the
  front reflection now; walked as mercury's, 2026-12-01): **a clear surface's first reflection is a ray of its own**:
  what the first clear surface a ray meets turns back (the face toward the eye) is walked from it as a ray mercury
  turns back is (`ray_met`'s second leg, the truth's `exact_ray` from a `MirrorStart`): what is held in front, the
  layers behind, the room's faces and wall show in glass and clear liquids, where it was the room's mean; the later
  surfaces' as before. A clear vessel's pixels follow every body of another layer. Both tracers keep that surface's
  share, place and way; a kept beam keeps the mirror's share and light at its nodes (`KEPT_VECS`, `CG_OPTICS_KEPT_VECS`
  26 to 30). The reflections behind the first: Open (branch
  `reflection-branches-2`: a truth summing every branch from where it split, corrections drawing theirs, `O27`).

## 0.129.1 (2026-12-01, Stage 101; signed off by the user: "Let's land this and proceed")

- §6, **the room's pressure** (Stage 101, `docs/TDD_101_PRESSURE_AROUND.md`): a world's own, fixed for its life; at
  one atmosphere every state as before, to the bit. A bench says where its laboratory is (`room.kpa`); §13.7: the
  experiment **`mountain`** ("Boiling up a mountain": water boils at 90 C at 70 kPa).
- §13, **a bell jar** (`bell_jar` glassware) on its plate, with a stopcock in its neck (its cap control: a conduit to
  the room's air) and a vacuum pump at its plate (`pump`: a displacement pump that draws its sweep at the jar's
  pressure, its work the compression from the pressure it leaves behind over its efficiency; invariant U1). What
  stands in it is open to its air, sealed with it; the jar is lifted only at the room's pressure. §13.7: the
  experiment **`bell_jar`** ("Boiling without a flame": warm water under the pumped jar boils at its steam's
  pressure and cools as it boils). New item conditions `capped`, `pumping`.
- T1: a gas exchange between two cells sealed together is left to E1.
- §3, the guide: the work done on a sealed rigid cell takes the flow work of the gas it took in or let out, so a jar
  pumped down is no hidden heat (20 s of the bell jar's boiling in 1672 steps, not 4077: it ran at real time at any
  speed). §3: **Stage 132 documented** (the user's request): every scene at 10x at least, by a survey of all of
  them and general and particular optimisations.
- Main's Stage 111 merged: its ambient pressures the room's (the buoyant exchange at the two cells' pressure).

## Stage 131 (2026-12-01; GAME_SPEC stays 0.129.0: no behaviour of the game changes; signed off by the user: "Approved, land and proceeed")

- `docs/TDD_131_VERIFY_VERDICT.md` (the user: "shorten the verification"): **main's verification says its verdict as
  soon as its gates end**, the map of what each entry reaches made after (923 s of a6a1663's 3,148 had come before a
  failure was said). Measured and not adopted: mapping at every third sample (591 s against 221 s for the 66 entries
  that sample, the same files for all, but the lines and branches the sanitizers' cover is chosen from fewer in 26),
  and the release half run in the coverage tree (2.3 to 17 times its cost). The verification is bound by the
  machine's work: nearly every land reruns nearly every entry.

## 0.129.0 (2026-12-01, Stage 129; the acid at its temperature, steam in NIST's form; signed off by the user: "Approved, land and proceed")

- `docs/TDD_129_ACID_AND_STEAM.md` (Stage 128's open gaps, the user's "fix the two model gaps"): **the acid's gap with
  Staples was the test's**: the tests' `settled` took a state to its equilibria insulated, and the bisulfate's own heat
  cooled 5 mol/kg of the acid 16 K. Settled at 25 °C, Pitzer, Roy and Silvester's model as published keeps to Staples'
  Table 42 within 1.1 % in γ to 3 mol/kg (3.2 % at 5), φ within 2 % to 5.
- The copper oxide's and malachite's surface laws, fitted at Stage 63 through the cold acid, fitted again (Majima's
  order 0.5049, Nicol's 0.6822), each within 1e-4 of its source at its conditions.
- §6: **a gas's diffusion in air takes NIST TN 2279's form**, `D298 (T/298.15)^n exp(−B (1/T − 1/298.15))`: steam's
  1.620 and 84.181 K (a power alone, 1.87, was 1.35 % off at 450 K and far more in a flame). The spirit burner's
  plume calibrated again to its 2196 K (0.000898 mol/s).
- Goldens re-recorded (the user's approval): the pressure session's results unchanged; the demo's beaker's water
  +2.1 mg (less evaporated), its air's nitrogen and oxygen in the sixth digit, its pentahydrate as before.

## 0.127.2 (2026-11-30, Stage 111; the user's choices: experiments 9 and 21, the nitride where the oxygen runs out, buoyant exchange at dry vessels; signed off by the user: "Approved, land and proceed")

- §6 (Stage 111, `docs/TDD_111_MAGNESIUM.md`): **buoyant exchange**: a vessel whose gas is lighter than the room's air
  (hotter, or richer in steam) exchanges it through its mouth by buoyancy as well as by diffusion (Epstein's law for a
  horizontal opening, `Edge::convection`; cut by a net outflow, Cooper's combined model), where it holds no liquid
  (a wet vessel's gas held saturated: the user's choice); only gases cross an exchange, every edge's from the
  fractions as the process began. The demo's and the pressure session's records re-recorded with the user's approval.
- §7: **a surface law driven by a gas** (its partial pressure; its diffusion to the grains). **Magnesium burned**: its
  oxidation (Ea 148 kJ/mol, calibrated to Wu et al.'s bulk magnesium at 500 C), its nitride where the oxygen runs out
  (a calibration), the nitride burning in air, its hydrolysis, the hydroxide's dehydroxylation (Trittschack et al.'s
  DTG peaks within 2 K). Magnesium oxide and nitride (NIST-JANAF, CODATA); aluminium and lead (CRC, CODATA; lead a new
  element), their measured optical constants.
- §13: **a porcelain crucible** and its lid (a stopper resting on a mouth up to its width, with a gap), a pipeclay
  triangle; a thermometer's `caught_up` condition.
- §13.7: the experiments `magnesium_oxide` (Mg : O 1.000) and `specific_heat` (aluminium 0.93 J/g K).

## 0.127.1 (2026-12-01, Stage 100; signed off by the user: "Approved, land and proceed")

- §6, Tubes, **a liquid's end pulls** (Stage 100, `docs/TDD_100_LIQUID_IN_GLASS.md`; the plan's "a capillary's
  pull"): where a liquid ends against a gas or a void in a tube, its side of the interface stands `4 σ cos θ / D`
  under the other's (Young and Laplace), `θ` its measured angle of contact with glass. Water climbs a glass tube to
  Jurin's height (59, 30 and 15 mm in bores of 0.5, 1 and 2 mm; its rise times the radius the measured capillary
  constant), mercury stands lower in a tube than around it (10 mm in a bore of 1 mm; a barometer's reads 2.0 mm low
  in one of 5 mm), a tube lifted from water keeps Jurin's height of it, and a gas leaves a tube into a liquid only
  over the liquid's pull. The work is the surface's, a reservoir of its own.
  A droplet riding in a tube's gas at a mouth in a liquid is held by the meniscus as the gas is (two syringes of
  water on a hose of air come to rest, the hose holding what its mouths drew in), and Newton's slopes are mended
  by the step it tried where that step lowers too little (a mouth at rest stands on a turn). A solve begins each
  node that is brim-full of liquid where it would rest against a neighbour that gives, and a void's energy is its
  span's to the quantum: a sealed bulb of mercury with a closed capillary over it is a thermometer in the core
  (its thread 1.60 mm a kelvin, where the mercury's volume over the bulb's puts it; no solve left short).
- §13: **a thermometer of mercury in glass** (`thermometer`): an item whose bulb is a sealed vessel of mercury
  and whose stem is the core's tube, its glass growing with its temperature (a thermometer's alone), its scale made
  at the ice point and the steam point, its reading (`reading_c`) where its own thread stands. `stand` puts it in a
  vessel: it lags, and reads a bath through its own mercury. §13.7: the experiment **`thermometer`** ("A mercury
  thermometer"): read in the room, in ice water and in hot water. Picked up, the whole of it is carried (the user's
  report at the stage's look: its stem had stayed behind). For it the core tells a liquid node's volume to a
  quantum of its liquid, gives all a brim-full vessel holds at any port, takes a tube's cells as one in the step's
  guide, and holds conduction to what leaves each sealed cell within the temperatures its network began with.
- §18: **Y1**, the surface's work is the pull over the volume moved; F1's drive of an interface takes the pull.
- §13, Glass tubing: **capillary tubing** (a bore from 0.5 mm; the tubing button offers 12, 2, 1 and 0.5 mm in
  turn), a tubing's readout and its own quantities (`column_mm`, `rise_mm`). §13.7: the experiment **`capillary`**
  ("Water in fine tubes"): three tubes in a beaker of dyed water, the rises read (14.8, 29.7, 59.3 mm), the beaker
  taken away, what each keeps. A tube's end in a vessel is at the height it is drawn at (it was the thickness of
  the vessel's base too deep, 2.6 mm in a 250 mL beaker; no golden record moved). §20: a fine tube's thread is not
  drawn while it moves (`docs/TDD_100_LIQUID_IN_GLASS.md`, Open).
- Found and mended: an end open to the room's air was reckoned at the bench's height (a liquid at an open end over
  the bench was drawn out by a head no tube held: there since Stage 95); the solver's slopes were taken across a
  crossing's turn it could not see (no solve left short in the random hands' test); a slug pushed out to its last
  quantum of water had no room for it at the step's end (a slug shorter than half its bore now rides in its
  neighbour as a step is applied).

## Stage 128 (2026-12-01; GAME_SPEC stays 0.127.0: no behaviour of the game changes; signed off by the user: "Approved, land and proceed")

- `docs/TDD_128_RELATIVE_APPROX.md` (stage-89-98's finding at Stage 99): **the tests' `Approx` is relative**. doctest's
  allowed `epsilon * (1 + |x|)`, nothing on a number far under 1; now `epsilon` times the larger value, a value its own
  Approx at no tolerance, and a failing check prints both doubles exactly (three marked lines of the vendored
  `doctest.h`, held by `test_approx.cpp`). An absolute margin is named: `testing_support::within`. The rules:
  `docs/WORKFLOW.md`, "Comparing numbers".
- The 31 checks it failed (28 entries), each sorted: a drain's copper read as `copper_sulfate_aq`, none since Stage 63
  (now its ions, and conserved); a vortex's share against the first-order cube root, not Stage 36's fixed point; water's
  volume at 25 °C, not the cell's temperature; a liquid let out at its isothermal, not adiabatic, give; zinc's hydrogen
  left out; a stirrer's heat against a loss the model does not have; constants rounded in the tests; zero, quanta and
  single precision named. The peers' two as their owners said (a droplet riding in a hung tube's air; the spirit lamp's
  light within 3 %).
- Three claims against measured sources corrected (the user's choice; no model or data changed): the acid's mean
  activity to Staples within 2 % to 1 mol/kg (10.5 % at 5), steam's diffusion within 1 % of NIST's fit to 420 K
  (1.35 % at 450), water's index Daimon and Masumura's 1.333349 (the handbook's 1.3330 3.5e-4 below).

## 0.127.0 (2026-11-30, Stage 127; signed off by the user: "Approved, merge and proceed")

- §12.3, **A vessel's liquids, each its own medium** (Stage 127, `docs/TDD_127_STRATA.md`; the user, at Stage 99's
  sign-off: "Please document the mercury thing and implement the mirror version on a later stage, but soon"): where
  a vessel's layers meet at a boundary of liquids that do not mix, each is a **stratum** with its own index (complex
  for a metal), and the boundary a level surface that bends light and turns it back by the two liquids' indices.
  **Mercury under water is a mirror**, seen through the glass at its own height and from the liquid over it (turned
  back by the reflectance from that liquid: 0.73 from water head on, 0.78 from air); oil over water bend each by its
  own index. Until now the liquid bent by one mean index and mercury under another liquid was a dark band.
- §18: **O32**, the closed forms at a boundary (Snell and Fresnel between two strata, a stratum's own lens by
  Bouguer's law, the mirror's reflectance from the liquid over it), in the truth's tracer and the pass's.
- §13 (the lab's view): a layer says whether it meets the liquid under it at a boundary (the column's own test); the
  quantity `liquids` counts by it.
- §20: what is still simplified in the picture of liquids that do not mix (layers that mix are one medium whatever
  their gradient; one chord's colour; a flat boundary; four strata a vessel).
- Found and mended: a vessel of two liquids (oil over water, since Stage 99) was never read to the end, its liquid
  grainy: its mean index moved by a float's last digit every dozen frames as the volumes drifted, and every pixel
  began again each time. Each liquid's share of a mean index is now taken to a thousandth.

## 0.125.1 (Stage 113)

- §19 (Stage 113, `docs/TDD_113_CHECKED_STEP.md`; the user's report during Stage 83's playtest: Le Chatelier's bench
  slower than real time, its speeds doing nothing): the frame's first step, which the screen checks, cost 3.4 ms of
  the host's 3 ms budget, so no frame ran a second. P1 (every cell at its fast equilibria) made each cell's mixtures
  for every fast equilibrium of the tables before asking whether it could go at all: now it asks that first, and
  makes them once a cell. Its verdicts are as they were. A checked step of the bench 0.7 ms, about ten steps a frame.

## 0.125.0 (Stage 125)

- §9 (Stage 125, `docs/TDD_125_NUCLEUS.md`; Stage 117's Open, the user's "proceed"): **a nucleus is a count**, its
  own mass far under a quantum: nuclei add particles, and only a solid's first ones bring its first quantum. Each had
  been a whole quantum of the solid, so a burst of them asked more than a solution held, and copper oxide growing from
  base went as the inverse of the step. Its growth now converges as the step shortens (black at two minutes: 0.70,
  0.73, 0.73 at 1/120, 1/240, 1/480 s); calibrated again there, 1.35e9 mol/m²/s per mol/kg (3e9 at 1/60 s before).
  The seeds bred by stirring alike (`chem_tool study seed`: 1.57 g of 1.94 at 20 min, as before).
- §3: where a rated reaction asked more than twice what its cell held, the guide shortens the step by what it took
  against what it asked (Stage 117 held it to 1/60 s, too coarse for the blackening's ramp): the copper cycle in
  guided steps within 1.6 resolutions of its run at 1/240 s.

## 0.124.0 (2026-11-30, Stage 124; the user's split of Stage 108: the spirit burner a stage of its own; signed off by the user: "Approved, land and proceed")

- §7, §13 (Stage 124, `docs/TDD_124_SPIRIT_BURNER.md`; `docs/CURRICULUM.md`, experiment 25): **the spirit burner**. A
  burner of ethanol whose flame burns in a zone of its own: its bottle feeds its wick at Spalding's rate (Kanury's B,
  the film calibrated to ethanol's measured droplet burning constant, 0.81 mm²/s) while it is lit (its zone above
  ethanol's autoignition, 363 C); the fuel boils at the wick's top into the zone, which draws the room's air by
  diffusion and burns it by the gas law. Its plume carries heat into the room's air (calibrated: alone and radiating
  nothing it stands at ethanol's adiabatic flame temperature, 2196 K), 0.22 of what it burns radiates (methanol's
  measured radiant fraction), and what stands over it takes Sibulkin's laminar stagnation-point heat. A match lights
  it, its cap puts it out; a balance weighs it. A lit one holds the step to 1/60 s.
- §13: a burner's `lit` condition; what stands on a balance is picked before the balance.
- §13.7: the experiment `combustion` (a spirit burner weighed, heating 100 g of water 20 K, weighed again: -239 kJ/mol,
  17 % of the table's 1367; the rest up past the flask in the hot gases, a fifth as its light).

## Stage 126 (2026-11-30; GAME_SPEC stays 0.117.2: no behaviour of the game changes; signed off by the user: "Approved, land and proceed")

- `docs/TDD_126_VERIFY_UPKEEP.md`: **main's verification keeps its own code and its maps current**: its daemon runs
  itself again when a land changed its code (it had gone on without Stage 123's cover); after a verification every
  entry whose map is old is mapped again, not only those that ran; a land's refused push is tried again. Measured:
  with the cover, 7449df1's verification took 1,486 s (6,465 s for c5a8b0d's a day before, 10,554 s uncached).

## 0.117.2 (2026-11-30, Stage 99; signed off by the user: "Approved, merge and proceed. Please document the mercury thing and implement the mirror version on a later stage, but soon")

- §10 (Stage 99, `docs/TDD_99_LIQUIDS.md`; the plan's "liquids of their own, and liquids that do not mix"): **mercury
  and dodecane are liquids of their own**, each with its measured density by temperature, viscosity and conduction,
  and a vapour (mercury's a quarter of a pascal at 25 C; it boils at 357 C). **Each liquid has its own
  compressibility and surface tension**: a sealed vessel's liquids give each by its own (mercury a twelfth of
  water's; brim-full and warmed it rises 45 bar a kelvin). Each number held to its source.
- §10, **Liquids that do not mix** (the user: "Approved, proceed"): whether two liquids mix is the activity model's,
  fitted to their measured solubilities in each other. A cell holding water and an oil stands as two liquids in
  equilibrium: each at its own vapour pressure (water and cyclohexane boil together at 69.4 C, as measured), each
  dissolved in the other to its measured trace. What is dissolved is dissolved in the liquids that dissolve it:
  salt water over mercury has the molality it has without the mercury.
- §6, **Layers of liquids that do not mix**: in a vessel they stand as layers by their densities (dodecane over
  water over mercury), part when poured together, stay apart through a stir, and each takes up the other to its
  saturation at a rate of its own. Ethanol laid on water is a layer until it has diffused or been stirred in. A
  column of one liquid is as it was.
- §13.7: the experiment **Liquids that do not mix** (`oil_and_water`); tutorials can ask how many liquids stand in a
  vessel (`liquids`).
- §12, §20: a vessel's liquid still bends light by one index (its liquids' mean); mercury lying under another liquid
  is left out of it and drawn as a level dark band, not yet a mirror under water (alone it is the mirror). The
  user, at the sign-off: the mirror under water in a later stage, soon: Stage 127, each layer its own index.
- §18: L1 holds a cell's liquids to their hull, worked out apart from the model.
- Found and mended: mercury's vapour in a barometer's void had no temperature (a gas under a pascal now stays with
  its liquid in a tube); the first fit of the pairs with mercury gave the model a third liquid that is not there.
- Found, not mended here: the test framework's approximate comparison checks next to nothing on numbers far under
  1; this stage's tests compare relatively, some twenty older ones do not (TDD 99, Open).

## 0.117.1 (2026-11-30, Stage 98; signed off by the user: "Approved, merge and proceed. Let's keep the 12 mm tubing")

- §6, Tubes (Stage 98, `docs/TDD_98_PATHS.md`; the plan's "wide bores"): **the lighter passing the heavier**. In
  a bore wide enough a liquid over a gas falls through it and the gas rises as a long bubble, at the measured
  speed (Viana et al.'s correlation; none under Bretherton's bore, 5.0 mm for water; Zukoski's part for a tube
  aslant; water's surface tension IAPWS's): each held to its source. In the bench's 4 mm tubing nothing changes.
- §13, Glass tubing: a tubing's bore a choice (`tubing {bore_mm}`), and the screen's wide one, 12 mm.
- §13, **Flexible tubing** (the user: "Real tube"): the tube between two syringes' nozzles is a real one, 30 cm
  that hang between them, hung again as a syringe moves, off by itself where it no longer reaches; what it holds
  runs out onto the bench when it is taken off. Two syringes of water on it have its air between them.
- Found and mended: a tube taken off left a void that held nothing, and the gas beside it paid for its room (the
  world's entropy fell: T2); a saved slug of water under pressure did not load.
- Not in this stage (the user: "Own stage later"): a condenser's coil.

## 0.117.0 (Stage 117)

## Stage 123 (2026-11-30; GAME_SPEC stays 0.116.2: no behaviour of the game changes; signed off by the user: "Approved, land and proceed")

- `docs/TDD_123_SANITIZER_COVER.md`: **the sanitizers run the cheapest entries that run every line**: in main's
  verification, of the entries to run under ASan and UBSan, the cheapest that between them run every line and branch of
  the game's code the rest run (`tools/impact.py`'s cover: each entry's lines, by their text, in the coverage map), 36 %
  of the sanitizers' cost after each of the last thirteen stages' changes; every entry once a week. The verification
  takes a ticket in the gates' queue. Short tests for what only the long plays ran (a tutorial's wire check and its
  results; a hot solid's glow and a balloon's condensed pool).

## 0.116.2 (2026-11-30, Stage 108; the user's choices: NRTL on measured pairs, burning as a reacting gas, the spirit burner a stage of its own)

- §8, §10 (Stage 108, `docs/TDD_108_LIQUIDS.md`; `docs/CURRICULUM.md`, step I): **other liquids**. Ethanol, acetone and
  cyclohexane, each a liquid (NIST's rows) and its vapour (calibrated to NIST's Antoine rows: every boiling point within
  0.04 K). **Each liquid's own** density, viscosity and rows for convection (`data/liquids.json`; water's moved there,
  unchanged to the bit). **Liquids that mix** by NRTL, each pair fitted to measured isobaric vapour-liquid equilibria:
  ethanol and water's azeotrope at 351.30 K and x 0.887 (Lai et al.: 351.32 K, 0.891); water and cyclohexane, which
  separate, mix ideally until layers of liquids hold them apart (Stage 99). Each liquid's measured refractive index.
- §7: **a rated law among gases** (Westbrook and Dryer's global form) and **ethanol's combustion** at their rate: it
  stands at a room's temperature, burns out in a step in a flame. (The spirit burner that burns it is the next stage.)
- §13: a stopper with a bore (Dumas's flask's capillary: its vessel's mouth open, its air hardly diffusing back); a
  stoppered vessel moved, weighed and stood in another with its stopper; one vessel standing alone in another wherever
  its profile fits (a conical flask in a 1000 mL beaker, ISO 3819's new size).
- §13.7: the experiments `mixtures` (ethanol and two mixtures with water boiled in a water bath: 78.1, 81.5 and 86.7 C,
  measured 78.3, 81.8, 86.6, Raoult's 78.3, 92.0, 97.4) and `dumas` (a volatile unknown's molar mass, acetone or
  cyclohexane, by a stoppered flask in a boiling bath).
- §18: L1, L2.

## Stage 122 (2026-11-30; GAME_SPEC stays 0.116.1: no behaviour of the game changes; signed off by the user: "Approved, land and proceed")

- `docs/TDD_122_VERIFY_CHANGED.md`: **main's verification runs what changed**: the result cache at the full level (an
  entry whose inputs passed a full verification is not run again), the map made again for the entries that ran; once a
  week every entry, the cache off, and the whole map; at the gates' priority on every core (it had done 9 of 2,384
  entries in two hours, uncached on a third of the cores at nice 15 under the day's load).

## Stage 121 (2026-11-30; GAME_SPEC stays 0.116.1: no behaviour of the game changes; signed off by the user: "Approved, land and proceed")

- §3 (Stage 117, `docs/TDD_117_GUIDED_STEPS.md`; the user's request, 2026-11-29: a fast clock bound by what happens,
  not by its speed): **the step's length chosen by what is happening**: each step the shortest of the guide's (what
  the last step changed: a cell's temperature 0.5 K where its matter changed, an amount 2 % (a vessel's layers as one,
  a drain's every-step liquid not counted), the heat a phase change hid, the larger of 0.03 K and 0.01 of what drives
  it; scaled to 0.8 of the limit, twice at most, a quarter at least, 1/240 s to a day; 1/60 s again after a command,
  a signal's change, or a reaction that asked more than twice what its cell held), the next event's (a timer's zero,
  a notice part's hold's end, a PWM edge, a logger's moment), a hand's (1/60 s while one pours) and the span's (a
  frame's at its speed, a wait's, a `wait_until`'s threshold). `Lab::run` (whole steps for the frames: D1); the guide
  is state (saved, digested). The demo's session in 28,425 steps (820,772 at 1/60 s), the pressure session in 1,893
  (115,426); an hour at rest in 88. Every converge scenario within an instrument's resolution of its run at 1/120 s,
  or the model's spread.
- §18 M4: a session in guided steps reads as at 1/120 s; the gate's guided `converge` cases; it fires on a guide a
  hundredfold.
- Times by the clock where they were by the steps: `chem_tool run`'s notices and commands (`cg_lab_ticks`), a control
  setting's moment in the readout. A tubing taken off with gas beside the liquid in a span: the gas left given the
  room's work on its grown void (T3). The copper cycle's hydrochloric acid check 45 mL (it had a millilitre's margin);
  the activity series' five tubes above 4 mL of a hand's 5 (a hand misses by a tenth).

## 0.116.0 (Stage 116)

- §3, §5 (Stage 116, `docs/TDD_116_ANY_STEP.md`; the user's contract, refined 2026-11-29: each scenario held to its own
  small-step limit, within the larger of an instrument's resolution and the model's spread there): **every process
  consistent at any step's length**, measured by `chem_tool converge` (a session at steps of each length, what
  instruments read of each vessel after each command, against the shortest's) and held by the gate's `converge` cases.
- §5: **heat conduction as a network** solved over the step (closed form to two cells, backward Euler over the step
  and its halves extrapolated to 64, each solve free of differences of large terms; edge by edge past that, or where
  a solution would pass its extremes or make less entropy than nothing); a strong edge's heat from its cells' balances.
  Was edge by edge: a flask between a flame and the room came out 250 K colder at steps of 10 s. The step +29 %.
- §18 T1 (the user's approval): a conduction's heat by the maximum principle (`LedgerEntry::conducted`); UX6's sweep
  within a quantum an edge over a cell's heat capacity.
- §3: **what is under a quantum of a flow carried** (`Simulation::carry_over`: a gas at a mouth, a solute across a
  layer); an expulsion's rounding up credited to the next step's share (a quantum of every gas a step had left a
  cuvette: pure water's conductivity 0.73 to 0.90 uS/cm across steps of 1/120 to 1/10 s, now within 0.006 of a
  resolution).
- §6: a column grows to 32 layers at most; a tube's top evaporates a bore's length a sixtieth of a second, the step's
  share of it; the closure's halves no shorter than an eighth of the step nor of a sixtieth of a second (the tubing
  session's notes). `make screenshots`: its drags hover before they press, as a hand does (a press over a vessel with
  one carried poured by hand, and since Stage 115 kept the clock at 1x).

## 0.115.1 (2026-11-30, Stage 96; signed off by the user: "Approved, merge and proceed")

- §12.3 (Stage 96, `docs/TDD_96_BENT.md`; the user: "Rendering bent cylinders as tubes"): **bent cylinders**. A
  patch in a frame of its own (a shape's pieces), a torus's ring swept about its own axis, a tube's shape made from
  its path or a stretch of it, what lies in it along it (slugs, flat interfaces across the bore), in the truth's
  tracer, the scene and the pass; a tube found by where it is as seen (its footprints the passes' rectangles and
  the grid's squares). §18: O30 (closed forms), O31 (a path's shape is closed); O9, O15 and O16 on tubes.
- §12.3, "Tubing layers" (the user's rules, 2026-11-29): the part of a tube in a vessel is of that vessel's complex;
  a tubing that crosses something has a layer of its own nearer the eye; **a bridge** between the two is a member
  of every layer it goes through and met by a ray once. The tubes' scene (the experiments' "Glass tubing", optics
  alone): a siphon in the three kinds of section, its bridges aslant, an arch, an S in depth.
- §12.3, §18 O15 (Stage 96): **a torus met by a ray along its axis** (a tube's turn lying in the screen's plane) is
  solved from where the ray is level with the tube's circle: in single precision one ray in twelve through such a
  turn had lost surfaces (a white arc along the turn on the GPU). O15 now lays its rays over a path's shape too.
- §12.3 (Stage 96): **each slug of a tube its own liquid's colour**: a band of the body along the path, as a
  layered vessel's layer up it; the tubes' scene's arch a drop of a chromate solution.
- §12.3 (Stage 96): **the host's passes over the rectangles in runs of one pipeline** (every rectangle's corners,
  then every rectangle's pixels; a pixel in two rectangles the first's by where it is): a barrier or a change of
  pipeline between two dispatches cost 1.2 ms each on the GPU measured, 2.4 ms a rectangle a frame. The tubes' scene
  (49 rectangles) 26 ms a frame while it settles for 148, the settled picture the same byte for byte; a bench's play
  as it was.

## Stage 118 (2026-11-29; GAME_SPEC stays 0.115.0: no behaviour of the game changes; signed off by the user: "Approved, merge and proceed")

- `docs/WORKFLOW.md` "Merging main" and "Landing" (Stage 118, `docs/TDD_118_LANDING.md`; the user's goal: a land in
  well under 5 minutes): **merging main without hand work**: CHANGELOG.md by git's union (a branch's entry headed
  `## Unreleased`, its version given at landing; ctest `changelog_form`), GAME_SPEC's Version line written only by
  landing, the data's JSON by value (`tools/merge_tables.py`: main's additions first, the formatting kept; on the last
  30 stages' merges as the hand resolution 51 times in 51), a session's record kept and marked for re-recording on the
  merged build (`tools/merge_golden.sh`), CLAUDE.md a map and `docs/ARCHITECTURE.md` a clause a line, no table's count
  in a test; ctest `merge_drivers`.
- **`make pre-land` and `make land`** (`tools/land.py`): main merged into a scratch copy and its fast tier run while
  the user tests; at the sign-off, main in seconds when nothing has moved. **Main's full verification**
  (`tools/verify_main.py`) ten minutes after merges stop, never restarted by one, a failure made plain, not reverted
  (ctest `verify_main_rule`).
- **The gates' queue**: only the full gates queue; a commit gate, `make quick` and `make check` run at once (the
  fast tier: no entry over 10 s at its quietest, each case's costs by its file and title); the gates niced below the
  user's; each entry's
  quietest recent run kept (`costs/<tree>.history.json`); every gate's run in a shared history
  (`tools/gate_report.py`); `make quick` at the gate's sampling, so their passes are each other's.

## 0.115.0 (2026-11-29, Stage 115; signed off by the user: "LGTM, approved, merge and proceed")

- §3, §13.1 (Stage 115, `docs/TDD_115_CLOCK.md`; the user's request, 2026-11-29: 600x truly, a ceiling of 1,000,000x or
  more; the first of three stages): **the clock**: the lab's time in ticks of 1/60 µs, each step adding its own length;
  a step of 1/60 s at 1x and faster, the speed's share of it slower (a tick at a millionth); what is timed (a wait, a
  timer, a notice part's hold, a controller's integral, PWM and its time at a limit, a logger, the detectors' quarter
  second, each moment written) timed by the clock, every lab process over its step's own length. Saves and digests as
  before where the clock is the steps': the goldens unchanged.
- §13.1 (the user's choice: "Up to 1,000,000x, and also slowdown up to 1,000,000x ... as an exponential slider"): **the
  speed's slider**, a millionth to a million times real time, to two figures, stops at each power of ten, 60x and
  600x (`speed:<n>`); the top bar's time by the clock, to the speed's digits, then hours, days, years. **A hand at work
  keeps the clock at 1x at most** (a pour by hand, a plunger's handle: the user's choice), the speed chosen kept.

## 0.114.0 (2026-11-29, Stage 114; signed off by the user: "114 approved, merge and proceed")

- §12.3 (Stage 114, `docs/TDD_114_PASS_COST.md`; Stage 83's ten-tube measurement, owed to the tubing session: Le
  Chatelier's bench 52.8 ms a frame settled against 28.8 before Stage 83): **a ray's walk by the user's rules**: from
  the eye in, each layer once, at most one **vessel complex** in each (the glassware of one layer standing in one
  another or overlapping, the user's choice, four bodies at most, traced at once); heading away, the layers behind;
  turned back, the layers in front alone; nothing meets another thing of its own layer (a mirror shows the layers in
  front of it, not its neighbours: the user's choice); then the room's faces. A body's pixels follow the other layers
  sharing its rows and its complex (a steaming bath had kept every pixel of its rows from settling). For tubing: each
  tubing complex on a layer of its own in front of the placed one, its first section joining its vessel's complex.
- §12.3: the tracing passes compiled twice, with a complex's tracer and without, the first run only over the
  rectangles whose rays may reach a complex of more than one body (`cg_optics.rectangle_groups`); the plain build's
  walk held ray by ray to the reference's (`optics_ray_plain`, `test_walks.cpp`). Le Chatelier's bench 9.9 ms a frame
  settled (before 83: 8.9, Stage 83: about 39); three tubes stood in its bath 46 to 47 ms (before 83: 27.2, Stage 83:
  52.8).

## 0.112.0 (2026-11-29, Stage 112, merged after Stage 95; signed off by the user: "Approved, merge and proceed")

- §6 (Stage 112, `docs/TDD_112_SIDES.md`; the user's request, 2026-11-28, and choices: split where an asymmetry arises,
  this mechanism first): **side by side**: a vessel's liquid as a left and a right column under its one top, each at its
  share of the cross-section, each with its own layers; split between steps (refused when sealed), joined once alike
  unless held; the top's surface film over both; along side edges between every two of their layers: one level, a
  **lock exchange** (Rotunno, Klemp, Bryan and Muraki 2011's constant state, 0.4746 √(g′H) at half the depth; then by height, below), a
  stirred vessel's turbulence, Fick's and Nernst and Planck's law and conduction across their overlap.
- §6 (the user's request, 2026-11-29, to see a gradient across and one down at once): **a porous divider** between a
  split vessel's sides, holding them apart, what is dissolved crossing its slab at D over its formation factor (3.4,
  Bolève et al. 2007's glass-bead packs), heat at its bed's conductivity; the lab's `divider` command and button, a
  bench's `divider`, a tutorial's `divided`; the experiment `divider` (green over blue beside water; lifted, the blue
  runs under the water).
- §6 (the user's test: lifted, the sides' layers stood at different heights): **the exchange by height**, each height's
  pressure difference driving its flow (no net flow), calibrated to Rotunno et al.'s flux at the lock, what runs across
  landing at the height its density belongs at; the sides one again once alike by height. (A change of a layer's share
  is a change of the world's topology: a stale column once boiled a joined vessel's top.)
- §6, §12 (the user's proposal: a gradient between two cells represented, not resolved by more cells; chosen: across
  first, a profile everywhere): **the gradient across as a profile**: each side edge keeps its gradient's age; what is
  dissolved crosses as two uniform media meeting do, Δc √(D/π)(√(age + dt) − √age), until the profile outgrows the
  two sides' middles; drawn by the error-function profile, the water by a divider tinted, fading from it. (Adaptive
  columns across, built and set aside: branch stage-112-columns-wip.)
- §18: L1 over each side; **L2**, a split vessel's sides.
- §12: each side's bands, picked in the vessel's frame in the pass and the truth; O1 over the right's table.
- §13: a vessel's view `split` and `layers_right`; the walls by side; saved, loaded and digested only when present;
  a bench's `sides`; the experiment `sides`.

## 0.95.0 (2026-11-29, Stage 95, merged after Stage 94; signed off by the user: "Both seem to work. Approved, merge and proceed")

- §6 (Stage 95, `docs/TDD_95_TUBES.md`; the user: "Tubing should be a vessel"): **a tube is a vessel**, in the
  core. A path in space (straight runs and arcs); its contents slugs along it, each a sealed cell with its own
  pressure in the closure; an interface between two moved by their pressures, each one's friction over its half
  and the weight of each half over its rise; ends at vessels' ports; a liquid parting where its own weight takes
  it under what it can stand (a barometer's void by no rule of its own). V4.
- §3: the core's own sine, cosine and arctangent (a path's arcs).
- A turn's loss: a curved pipe's friction over a straight one's (White 1929, laminar; Ito 1959, turbulent; held to
  White's table and to Keulegan and Beij's 1937 measurements).
- What it gives: Boyle's pressure for a bubble behind a slug; a manometer's `ρ g Δh`; a full tube as Stage 89's
  conduit; a siphon that runs, does not start empty, and breaks; a front crossing a tube in its law's time; water
  10.040 m over its dish under its own vapour, mercury 763.44 mm under a void.
- The closure under hands that jerk: Newton judged by the length of all its residuals; the plungers' moves taken on
  by degrees where the whole of them does not close; Newton again after the nodes' own sweeps; a slug closed to a
  share of its tube; a droplet riding in a gas leaves beside it. Random hands on two syringes joined by a tube: no
  solve left short.

## 0.94.0 (2026-11-29, Stage 94, merged after Stage 83; signed off by the user: "Both seem to work. Approved, merge and proceed")

- §6 (Stage 94, `docs/TDD_94_HEADS.md`; the first stage of the plan the user approved on 2026-11-28: tubing as a
  vessel, then physical measuring devices): **heights and heads**. A cell has a height over the bench's datum and a
  conduit's port a height over its vessel's floor (Stage 79's "foot" and "top" were the two ends of it); what stands
  at a port is what the column holds at that height (a heel stays under it); a port's pressure is its vessel's and
  the weight of the liquid over it; a crossing is driven by the two ports' pressures less the weight of what
  crosses over the rise between them, and is met with what it does to the levels it runs between, so it never passes
  level at any step's length. Vessels open to the room joined by a conduit run by their heads.
- **Gravity's work** on what falls or is lifted crosses from a reservoir of work the world makes with its first
  conduit (a world with none is as it was): without it a column filling a closed flask would lower the world's
  entropy.
- §18: **Z1**, what a cell takes from gravity is its crossings' weights. F1 asks the law with the drive and the give
  a crossing was met with.
- The lab: a square has a side (34.04 mm, what the screen's scale made it); every vessel's height from where it
  stands; a syringe stood in a vessel (`stand`) has its nozzle in the vessel's liquid: pulled, it draws it up.
- What it gives: two open vessels level to 0.4 μm; a 1 m column fills a closed flask to `P_atm + ρ g Δh`; a syringe
  over a beaker draws its water, its air under the room's by what it holds up; two joined syringes of water at
  different heights run down.
- No golden record moved (no session has a conduit).
- Found in the user's playtest: an uncapped syringe stood in a bath of `charles` was drawn, with the bath, as a
  condenser (gravity's reservoir taken for a coolant by the lab's view). Mended, and held by a test of that sequence on
  the screen.

## 0.93.0 (2026-11-29, Stage 83, merged after Stage 92; signed off by the user: "Approved, merge and proceed")

- §12.3 (Stage 83, `docs/TDD_83_NEXT_BODY.md`; the user's request at Stage 71, handed from chem-game-v2-8d's tubing plan
  by the user's approval): **a ray's next body**. A body has a depth of its own (`OpticsBody::depth`) and may stand in
  another (`OpticsBody::within`): it is then on that one's layer, at its depth, and the two (to four bodies) are **a
  group traced at once** in both tracers (`trace_group`, `trace::trace_group`): at each step the nearest surface of any
  of them, each in its own frame; where the ray is, is the innermost body it is in, so a test tube's glass bends and
  turns light away by the water around it, not by air, and each liquid takes its own chord. A ray that leaves a group
  heading away goes on to the nearest group of its layer (beside it, behind it at a greater depth), then to the layers
  behind; glassware is found by its box, a body made to no standard by its rows. A ray a clear surface turns back meets
  what is on its layer and behind it in its rows, as its pixels' history follows (a mirror's, everything). The lab: a
  vessel standing in another is traced in it (Stage 71 drew it on the layer nearer the eye: retired).
- §18: O29 (the closed form through a tube standing at a beaker's axis); O9, O15 and O16 held on a tube in a beaker of
  water, tubes crossing at depths and the freezing point's ice bath with both tubes in it (none of its pixels visibly
  off the truth's rays).
- §20: each body's light gathered as one, the outer one first (a tube's glints in a coloured bath a little dark).

## 0.92.0 (2026-11-28, Stage 92; signed off by the user: "Approved, merge and proceed")

- §7, §9, §12 (Stage 92, `docs/TDD_92_METALS.md`; `docs/CURRICULUM.md`, step F's third part: experiments 46, 11 and
  28): **the metals** copper, zinc, magnesium, iron and silver as solids and **hydrogen** (NBS's rows; Marrero and
  Mason's diffusion in air); **displacement**, ten pairs, transport-controlled as measured (Sareyed-Dim, Strickland and
  Lawson); **metals in acid**: magnesium transport-controlled (Roald), zinc and iron at measured corrosion rates
  (Abdallah et al., Diki et al.); **bubbles stir**: a cell's gas rising through its liquid adds g u to its dissipation;
  a solid a surface reaction makes comes as its own grains; **copper's hydroxo complexes** (MINTEQ v4) and black copper
  oxide growing from Cu(OH)₄²⁻ in hot base (calibrated, Cudennec and Lecerf's route); copper nitrate.
- §12: each metal's diffuse colour from its measured n + k by Fresnel, a deposit darker; metals' long-wave emissivity.
- §13.7: the experiments `activity_series`, `copper_cycle` (from copper nitrate) and `hydrogen_volume` (molar volume
  and R).

## 0.91.2 (2026-11-28, Stage 90, merged after Stages 91 and 89; signed off by the user: "It looks good, approved, merge and proceed")

- §12.2 (Stage 90, `docs/TDD_90_EXPOSURE.md`; the user's proposal and choices: the brightest block, darken and
  brighten, pupil-like): the display's exposure, metered on the GPU over 16 x 9 blocks and adapted a frame at a time
  (closing in 0.1 s, opening in 0.7 s), exactly 1 in the room at its full light; every pixel shown again as it moves;
  O4 at the exposure read back.
- §12.2: the room's lights (the top bar's "lights", 100 to 1 %): what emits light the brighter against them, the eye
  opening up to 8 times. A lamp's lines in eleven stretches, every line in one.
- §13.7: the experiment `flames` (the user's request): seven metals' flame tests by eye and through the spectral viewer,
  potassium in a dimmed room, a sodium and potassium mixture, two unknowns, a photon's energy; a flame's load checked
  element by element, a tutorial reading the room's lights, the probe dropped in a lit flame resting on its burner.
- §12.3: a bright flame fading no longer shows black pixels (Stage 82's): a pixel's history measures a change at the
  display's exposure and, beyond the display, by the light's amount.

## 0.91.1 (2026-11-28, Stage 89, merged after Stages 85, 91 and 93; signed off by the user: "Approved, merge and proceed")

- §6 (Stage 89, `docs/TDD_89_FLOW.md`; the second of the two stages the user asked for after Stage 79; the user's
  choice of flow law: the realistic one): **flow between vessels**. **A conduit** (`Edge::conduit`, replacing
  Stage 79's one Poiseuille number): round pieces in series, each a bore and a length, its law from its geometry
  alone (`chem/conduit.hpp`, `data/flow.json`): a mass rate's drop is Poiseuille's and, over it, each piece's
  entrance, attached (Shah's developing flow) or separated (a contraction's loss and what Churchill's friction adds
  once turbulent), joined as Churchill joins his regimes, and Borda and Carnot's expansion; one function of the rate
  for a liquid and a gas, a gas never above its choked rate. Held to the Princeton Superpipe's friction (within
  2.1 % of its fit) and to Lichtarowicz, Duggins and Markland's measured discharge of short tubes (within 0.03 in
  `Cd`, creeping to turbulent). Water through a syringe's nozzle at a thumb's push: 30 mL/s, where Poiseuille's law
  gave 2900. An edge with a conduit is no gas path: a vessel open to the room only through one is sealed from it.
- **The closure** (`src/closure.cpp`): every sealed vessel with a plunger or a conduit, with those it is joined to,
  at the pressure at which it is exactly full as the step ends: each conduit's crossing by its law at those
  pressures (what stands at the giver's port, carrying its enthalpy at the giver's end state; a port run dry gives
  what stands next), each plunger's move by its forces there, the room each vessel's contents then need. Solved
  together (one vessel: regula falsi; several: Newton, an exact nested solve for what it leaves), applied by the
  primitives there were, then the fast equilibria and each plunger's own vessel again. A sealed vessel's plunger
  moves as the step settles (an open one's first, as before), its move a resize in the step's ledger.
- Stage 79's sub-steps, its clearance off the liquid, its hydraulic link and its joins are gone, and with them
  "pushing is harder than pulling", the pair of pure water that stood, and water thirty times too fast.
- §18: **F1**, each crossing down the pressures it was solved at, within its conduit's law and the step, carrying
  its amounts' enthalpy at the giver's state. T1's exemption for "gas in a space a piston moved" is gone: a crossing
  is marked and F1's; an unmarked gas transfer between sealed cells is asked the replay's pressures as before.
- The lab: a syringe's `tube` and its joint on a vessel give their pieces (the glassware's 2 mm nozzle, the 4 mm
  tubing); saved, loaded (a save from before reads them again from the glassware) and digested. The `syringes`
  tutorial: the water pair's handle held until its plunger gets there.
- What it gives: two syringes of nothing but water move as one, pushed and pulled with the same force; a hand's
  whole push squeezes 2 μL out of 50 mL of sealed water; a hydraulic press holds four times the thumb's force; air
  let into an emptier vessel is choked, cools what gives and warms what takes, and the entropy rises by the two
  gases' mixing; three times cheaper than the sub-steps on the lab's syringe tests.
- No golden record moved (no session joins vessels by a conduit).

## Stage 93 (2026-11-28; GAME_SPEC stays 0.91.0: no behaviour of the game changes; signed off by the user: "Approved, merge and proceed")

- The supplies' pictures (`docs/TDD_93_PICTURES_STORE.md`): kept by their keys in a store every worktree shares
  (`~/Library/Caches/chem-game-v2/pictures`), so no picture is captured twice anywhere; each missing one captured alone,
  side by side (`chem_tool capture --keys`, `--only`; `tools/pictures.py`, replacing `tools/merge_pictures.py`); `make
  pictures` builds only `chem_tool`; a renderer unused for 30 days removed (ctest `pictures_store`).

## 0.91.0 (2026-11-28, Stage 91; signed off by the user: "Approved, merge and proceed")

- §9 (Stage 91, `docs/TDD_91_REDOX.md`; `docs/CURRICULUM.md`, step F's second part: experiments 38 and 47): **redox in
  solution**, electron transfers as reactions balanced in atoms and charge; fast: triiodide (Palmer et al.'s K 698),
  iodine with thiosulfate, permanganate with iron(II) in acid (log K 62.8); slow, the solution law (§7): **persulfate
  oxidising iodide** (Jette and King's k at their ionic strength, Ahmed et al.'s 51.39 kJ/mol), the iodine clock.
- Manganese, MnO₄⁻, Mn²⁺, I₂(aq), I₃⁻, S₂O₃²⁻, S₄O₆²⁻, S₂O₈²⁻ (NBS's rows, OBIGT's heat capacities and volumes) and the
  salts Na₂S₂O₃, K₂S₂O₈, KMnO₄, MnSO₄; §12: permanganate's purple (McBeath et al. 2020's measured spectrum), triiodide's
  and iodine's yellow-brown (Pursell and Pursell 2016's). Starch is not modelled (no measured constant).
- §13.7: the experiments `iodine_clock` (four clock times by two spectrophotometers: the orders in iodide and
  persulfate, k and Ea) and `redox_titration` (iron(II) by permanganate, its own pink the end point; iodine by
  thiosulfate, its yellow gone).

## 0.88.1 (2026-11-28, Stage 85, merged after Stages 87 and 88; signed off by the user: "Approved, merge and proceed")

- §13.7 (Stage 85, `docs/TDD_85_ANALYSIS.md`; `docs/CURRICULUM.md`, step E's experiments): `gravimetric` (10), `qualitative`
  (12), `lechatelier` (42), `kc` (43, Benesi and Hildebrand's), `ksp` (44), `hardness` (52) and `spectra` (54);
  experiment 51 moved after steps F and I (the user's scope).
- §13.2: a report's answer may be choices (the ions present, a shift's direction), checked against the lab; an unknown
  drawn by the seed from a list (`one_of`); the conditions `probe_on` and a burner's `flame_umol`.
- §12.6: discharge lamps (H, He, Hg, Ne: NIST's lines and relative intensities), a tube of glowing gas, its power; the
  spectral viewer lists the lines it sees.
- §13: a sintered glass filter crucible (its frit under a pump's suction, a wet cake); a drying oven; bulb pipettes of
  5 and 10 mL (ISO 648); a drained pipette draws again; a flame test holds every metal, those with lines coloured.
- §9: iron(III)'s Pitzer pairs and FeSCN2+'s with nitrate, fitted to Below, Connick and Coppel's 146 at 0.40 and 123 at
  1.00 (log K 3.509 to 2.891). §8: no fast equilibrium carries a solution past the activity model's range (a filter
  funnel's first drop of limewater, dried in an empty beaker's air, had lowered the world's entropy); the fast
  equilibria's rounds 256 to 1024 (a hardness titration's flask).

## 0.88.0 (2026-11-28, Stage 88; signed off by the user: "Approved, merge and proceed")

- §6 (Stage 88, `docs/TDD_88_PRESSURE.md`; the first of the two stages the user asked for after Stage 79, "the proper
  mechanisms ... in a correct and consistent manner"): **liquids that give**: a sealed cell's liquids are
  compressible (water's by Kell 1975, 4.59e-10 /Pa at 20 °C), their Gibbs energy `G0(T) + V_s p + V_l (p − κ p²/2)`,
  the cell's volume, energy, entropy and every chemical potential from it. Every sealed state has one pressure: gas
  over liquid, liquid alone (brim-full water warmed rises 4.5 bar a kelvin at 20 °C), or nought with a void that
  boiling fills (a cavity at the vapour pressure). Open cells unchanged to the bit. V2 at a sealed cell's own
  pressure; V3's roomless cell one filled with what does not give.
- §6: **a vessel's one pressure**: a sealed vessel's layers stand at its pressure, each taking the volume it needs
  (`pressed`, `over`; `Simulation::size_vessels`), the work of each one's change of volume booked between it and
  the top as work (`World::work`, W2); a cell's resizing an entry of the step's ledger, replayed by T1. Water in a
  layer boils where its vessel's pressure says (it boiled at 100 °C whatever the pressure): a sealed flask in a bath
  at 150 °C comes to 6 bar with its layers' water liquid at 149 °C. A layer feels its vessel as it grows (its
  **cushion**: its share of the vessel's free volume, a pressure law stiffer than any gas's own compression), so its
  boiling takes no more room than its vessel has; what moves between a vessel's cells takes its volume with it; P2
  (a sealed vessel at one pressure). A capped syringe of layered solutions, which failed T2 at its first step on
  main, holds every invariant under hands jerked at random.
- The column's diffusion trims what it moves to what is neutral before reckoning its energy (it carried the energy
  of ions it did not move); a column that spills closes up (L1).
- The `pressure` session re-recorded with the user's approval (2026-11-28): every printed result main's, line for
  line; its six digests while the flask is open unchanged, the twelve after it is stoppered moved. Recorded again on
  Stage 82's tables after main was merged in: the same six of main's unchanged, the same twelve moved, the printed
  results the same but for lithium's and strontium's totals (nought).

## 0.87.0 (2026-11-28, Stage 87; signed off by the user)

- §7 (Stage 87, `docs/TDD_87_SOLUTION_KINETICS.md`; `docs/CURRICULUM.md`, step F's first part: experiments 37, 39 and
  40): **the solution law**, a reaction among dissolved species at `k(T) · Π m_j^{n_j}` in their molalities, times
  Brønsted and Bjerrum's activity factor (each species' activity coefficient over the activated complex's, the primary
  salt effect: the limiting law in dilute solution) and the affinity factor; **catalysts**, any ordered species in
  none of its terms (the rate changes, the equilibrium is the reaction's own); a step exact in its first reactant.
- §9, §12: **crystal violet** fading in base (Begum et al.'s 0.234 /M/s at 25 C, Thompson and Ting's temperatures,
  Ritchie's pK_R+ 9.39; its violet PhotochemCAD's, scaled to Begum's 93,587 at 592 nm); **hydrogen peroxide**
  decomposed by **iodide**, a catalyst (Liebhafsky's 1.15e-2 /M/s, 54 kJ/mol); iodine, I⁻, KI, H₂O₂(aq).
- §13.7: the experiments `crystal_violet` (a first-order decay by two spectrophotometers, the order in hydroxide at one
  ionic strength, k₂) and `peroxide` (oxygen in gas syringes: the order in iodide, none without it).

## 0.82.0 (2026-11-28, Stage 82; signed off by the user: "Approved, merge and proceed")

- §9 (Stage 82, `docs/TDD_82_FLAMES.md`; `docs/CURRICULUM.md`, step E's third part): lithium's and strontium's ions
  (NBS, OBIGT, the CRC), their chlorides' and nitrates' Pitzer pairs (Pitzer and Mayorga).
- §12.5: **a flame's light**: NIST's atomic lines by Boltzmann's populations at the flame's temperature and the
  monohydroxides' bands (Meyerriecks and Kosanke) at a calibrated share; each line's light on the two nanometres beside
  it, its light and centre kept; added to the flame cone's glow, read by the pass, the truth and the spectral viewer.
- §13: `flame_test`: a loop's drop of a solution in a lit burner's flame, fading in 3 s; on the screen, a vessel of a
  solution carried onto a lit burner. The free lab's 0.1 M sodium, potassium, lithium and strontium chlorides and
  copper(II) sulfate.
- §12: light brighter than the display is scaled down by its brightest channel, keeping its hue (the user's choice:
  until then it was drawn white); a flame's narrow lines cut the pass's bands, so a pixel reads each every frame.
- §20: the drop is the flame's display state, not matter.

## 0.81.1 (2026-11-28, Stage 79, merged after Stages 78, 80, 81, 84 and 86; signed off by the user: "Approved, merge and proceed")

- §6 (Stage 79, `docs/TDD_79_SYRINGE.md`; `docs/CURRICULUM.md`, step G's first part: experiments 27 and 28): **pistons**:
  a rigid cell's (or a column's) volume moved each step by the forces on its plunger, overdamped (its gas's pressure
  after the move against the room's, its friction and drag, a hand of at most 79.8 N toward a volume, a thumb's, Astin
  1999); **tightly joined vessels**, each its own, the exchange between them within the step (sub-steps: each piston
  alone by its sealed model, each connection down the true pressure, at a vessel's foot or top), a tube by
  Hagen–Poiseuille (an ordinary 4 mm tube, air's viscosity measured), a hydraulic link (two vessels joined by liquid
  at their feet) solved together, so a push on one is the other's pull; the hand's work along an edge from the mains
  the only work (T2 by the pressure after the move); W1; a step's start read at its volume then.
- §13: **the gas syringe**, its plunger's handle a physical control dragged on the bench (asked for by the user), its
  lock, its nozzle capped, on a vessel's mouth or tubed to another's; a bench's `setup`.
- §13.7: the experiments `syringes` (the user's four setups), `boyle`, `charles` (the user's cool and hot baths),
  `molar_volume`.

## 0.81.0 (2026-11-27, Stage 81; signed off by the user: "Approved, merge and proceed")

- §9 (Stage 81, `docs/TDD_81_COMPLEXES.md`; `docs/CURRICULUM.md`, step E's second part): **complexes**, each a fast
  equilibrium at its measured constant: copper's ammines (NBS's free energies), silver's (MINTEQ v4, NBS), zinc's and
  aluminium's hydroxo complexes (MINTEQ v4), iron(III)'s thiocyanates (calibrated to Below, Connick and Coppel's and
  Lister and Rivington's quotients), cobalt's tetrachloro (calibrated to Bjerrum, Halonin and Skibsted's α₄), chromate,
  hydrogen chromate and dichromate (NBS); **EDTA** and its complexes (MINTEQ v4) and **Eriochrome Black T** (Lindstrom
  1959, calibrated at 0.1 ionic strength). Each series step by step and each solid straight into its complex (a free
  ion under one quantum); the fast equilibria's rounds 64 to 256; a table's dissolved particles 64 to 128; chromium.
- §12: their colours, measured where open (Haupt's chromate, Bjerrum's tetrammine and CoCl₄²⁻, Ozutsumi's and Betts
  and Dainton's FeSCN²⁺, Lindstrom's indicator) and calibrated where not (dichromate's visible band, the user's
  choice; hydrogen chromate, the lower ammines, Fe(SCN)₂⁺, the indicator's red form).
- §13: the free lab's reagents (potassium thiocyanate, chromate and dichromate; 6 M ammonia, concentrated hydrochloric
  acid, 2 M sodium hydroxide; 0.0100 M EDTA, a pH 10 buffer and Eriochrome Black T).
- Flame emission is a stage of its own (the user's split).

## Stage 86 (2026-11-27; GAME_SPEC stays 0.81.0: no behaviour of the game changes; signed off by the user)

- The supplies' pictures (`docs/TDD_86_RENDERER_KEY.md`): each picture's key holds the renderer's, a hash made at
  build time of the 49 files a picture is rendered by (`RENDERER_KEY`: the per-pixel source, the optics' sources,
  colour, contents, glassware, the core's optics and math, `data/optics/` and the tables made of it), and each file says
  which renderer made it: another renderer's is taken as none, so a change to the renderer captures every picture again
  and leaves none of the old behind (ctest `renderer_key_moves`).

## Stage 84 (2026-11-27; GAME_SPEC stays 0.80.0: no behaviour of the game changes; signed off by the user)

- The gates (`docs/TDD_84_GODOT_GATE.md`): the Godot step builds and runs only what needs the engine (the extension,
  the import, the GUT suite: `make native PICTURES=0`), and the suite captures no supply's picture
  (`ChemLab.capture_pictures` off): a new worktree's step about 20 s, from about 200 s. `make native` captures the
  pictures bench by bench side by side, merged by key (`tools/merge_pictures.py`).

## 0.80.0 (2026-11-27, Stage 80, merged after 0.78.0; signed off by the user: "Approved, merge and proceed")

- §6, the wall in rings; §8, the fast equilibria (Stage 80, `docs/TDD_80_WALLS_AND_SEARCH.md`): a vessel's walls read
  their temperatures, levels, water's activity and pressure on a grid (0.01 K, a micrometre, 1e-6, 0.01 Pa), each
  ring's outside and contact worked out again only once that moved, a function of the state alone; an equilibrium's
  search seeded by the line through no extent and one quantum. The demo 1.227 to 1.104 million instructions a step
  (−10 %); the oxide gone 0.1 s later, the flask cool 0.2 s sooner, 0.12 mg more crystals; the sessions re-recorded
  with the user's approval.

## 0.78.0 (2026-11-27, Stage 78; signed off by the user: "Approved, merge and proceed")

- §12.3 (Stage 78, `docs/TDD_78_REFLECTION.md`; the user's request for reflection simulated as refraction is):
  **each material's own index, complex where it is a metal**: datagen's measured n + ik tables (`nk_table`, read in
  the dielectric function against the photon's energy), `chem::optics::extinction_index`; **liquid mercury** as
  Inagaki, Arakawa and Williams 1981 measured it (checked against Smith and Stromberg 1966 at 546.1 nm; normal
  reflectance 0.773 to 0.783); a vessel's liquid takes its liquids' index by volume (a row of k a set:
  `ROWS_PER_SET` 10); **Fresnel with a complex index** (`chem::optics::fresnel_reflectance`; the shader's own
  `metal_reflectance`): a metal turns back R of what comes to it and takes in the rest, in both tracers, without a
  branch, so its mirror image is in the kept beam.
- §12.3: **the room's faces ruled as the wall is** (the user's choice: a mirror shows them), their edge cells with
  them: a ray that comes to a face is put at its own place on it (the header's ninth vector: the ruling), read exactly
  by the pass and by the truth; their mean the faces' mean of before.
- §18: O6 restated for a complex index; **O28** (a mirror shows the room's ruled faces where the truth's rays find
  them); O27 reserved for clear surfaces' branches, split off to their own stage (the user's choice), built so far on
  branch `reflection-branches-wip`.
- §12.3 (the user's report: things held and beside the mercury unseen in it): **a ray turned back toward the eye or
  sideways meets the room's things in three dimensions**, a vessel by its surfaces, a flat thing as a box as deep as
  it is wide (the user's choice), in both tracers; a mirror's pixels follow every other body.
- §13: the experiment mercury (300 g of liquid mercury beside water and copper sulfate); a play of it, a beaker held
  beside it. §13.7 (the user's report: the experiments hard to navigate): **the experiments' list scrolled and
  searched** (one column, the wheel and a bar, a search field matching titles, summaries and ids; plays reach a row
  out of sight by `lab::scroll_to`).

## Stage 75 (2026-11-27; GAME_SPEC stays 0.77.0 (merged after Stages 71, 76 and 77): no behaviour of the game changes; signed off by the user: "Approved, merge and proceed")

- The step (`docs/TDD_75_STEP_SCALES.md`): 1.136 to 0.894 million instructions a step on the demo (−21 %), every
  digest as it was. A cell's revision and matter revision (`World::revision`, `matter_revision`): the thermal state,
  a cell's rest and a vessel's walls kept by them, a cell's sums over its matter and its mixtures kept while only
  energy moves (conduction), each hit held to the full state where assertions abort. The joint solve's mixtures once
  an iteration; a probe's setup and the activity model's range from the kept mixtures; the column's diffusion over
  what its layers hold.
- The gates: `make gates` prints the step's cost in instructions against main's where the branch left it, warning
  past 10 % (`gate_cache.py stepcost`, `step_costs.json` in the shared cache).

## 0.77.0 (2026-11-27, Stage 77; signed off by the user: "Approved, merge and proceed")

- §12.2 (Stage 77, `docs/TDD_77_GHOST.md`): **the ghost** the user found: a pile lowered slowly in a stirred bath (a
  fraction of a pixel a frame at the room's whole view) left its old shape behind, brighter, settled and never
  corrected. A pixel read by its own rays whose rays moved (its beam traced again) kept, by the drift rule, the
  corrections its old rays had found; it now starts again. Reproduced by `data/plays/ghost.json` on the GPU (a play's
  picture held to the truth by the host, `LAB_SHOT_PARITY`) and on the CPU (`test_ghost.cpp`). Nested rays moved to a
  stage of their own after Stage 78, by the user's choice.

## 0.76.0 (2026-11-27, Stage 76; signed off by the user: "Approved, merge and proceed")

- §9, §10 (Stage 76, `docs/TDD_76_METALS.md`; `docs/CURRICULUM.md`, step E's first part: C1's metals, C3's
  precipitates): **calcium, magnesium, barium, silver, iron, zinc, aluminium and cobalt**, nitrate, 23 salts, the
  hydrolysis of iron(III) and aluminium (NIST 46.3), and **13 precipitates** at MINTEQ v4's solubility products, each
  solid's S° set to it on NBS's enthalpy; Pitzer and Mayorga's and Harvie, Møller and Weare's pairs; gated on MINTEQ,
  wateq4f's analytic solubilities from 10 to 80 °C and NIST SRM 2193b's saturated calcium hydroxide from 5 to 50 °C.
  `chem_tool study precipitates`.
- §12: cobalt(II)'s and FeOH²⁺'s absorption from measured spectra; the precipitates' colours.
- §13: the free lab's new reagents (ten metal salts' solutions, limewater, chalk); the supplies' search counts a salt
  only as a share of what a vessel holds.
- §20: the precipitates' declared simplifications.

## 0.73.1 (2026-11-27, Stage 65, merged after Stages 72, 73 and 74; signed off by the user: "Approved, merge and proceed")

- §10 (Stage 65, `docs/TDD_65_TITRATIONS.md`; `docs/CURRICULUM.md`, step D's third part: experiments 14 to 20, C12):
  **a solution's conductivity**, each ion's Nernst–Einstein conductivity from its diffusion lowered by Debye, Hückel
  and Onsager's atmosphere over one ion size (Robinson and Stokes; 4.2 Å, calibrated), water's dielectric constant by
  temperature (Malmberg and Maryott); within 0.5 % of Shedlovsky's KCl and NaCl and Hamer and DeWane's HCl to
  0.1 mol/L, of Jones and Bradshaw's KCl standards at 0, 18 and 25 °C, and within 2 % of MacInnes and Shedlovsky's
  acetic acid. **Each ion's mobility with temperature** by Walden's rule with its own exponent (0.87; H⁺ 0.61), the
  column's diffusion with it. Invariant Q1. `chem_tool study conductivity`.
- §13: a conductivity meter (0.5 % of its reading, auto-ranging), a vessel's quantity `us_cm`; a room's
  carbon dioxide, 420 ppm by default (a bench's `co2_ppm`, 0 for none); a report's expression takes log10, ln and sqrt, and a quantity with no value yet is
  not one the bench lacks; the experiments' list in four columns.
- §13.7: the experiments `standardise`, `vinegar`, `carbonate_curve`, `buffer`, `salts_ph`, `antacid` and
  `conductivity` (curriculum 14 to 20).
- §7, §9: a surface reaction's transport carries the scarcer of its dissolved species (a salt dissolving into an acid
  that takes its ion away stopped after its first minute).
- §12.3: a vessel's liquid surface row (FORM z) in its content tag and its changed zone (a kept corner's route went
  stale where the surface moved under a level that stood: O13).
- §20: conductivity's and a room's air's declared simplifications.

## Stage 74 (2026-11-27; GAME_SPEC stays 0.73.0: no behaviour of the game changes; signed off by the user: "Approved, merge and proceed")

- The gates (`docs/TDD_74_COST_BY_WORK.md`): signals.12 holds three monitors' cost by the instructions the process
  retired, under a tenth of a frame's (5.9 %), not by 3 ms of the thread's CPU time, which a crowded machine's slower
  cores pushed past its bound in three gates of five. WORKFLOW: a cost is held by the work, not the clock.

## 0.73.0 (2026-11-27, Stage 73; signed off by the user: "Approved, merge and proceed")

- §6, the wall in rings (Stage 73, `docs/TDD_73_SMOOTH_FLOOR.md`): an unstable horizontal plate's convection (a
  floor heated from below, a base colder than the air under it) takes Lienhard's thick boundary layers' correction
  (8.37b) at every Nusselt number, not only under 10, where it left a step down of 7 % (`walls::unstable_plate`,
  one form for the floor and the disc). The floor's surface under its glass is one everywhere. The demo: the oxide
  gone and the flask cool 0.1 s sooner, 0.2 mg more distillate; the sessions re-recorded with the user's approval.

## 0.72.0 (2026-11-27, Stage 72; signed off by the user: "Approved, merge and proceed")

- §6, the wall in rings (Stage 72, `docs/TDD_72_STEP_CHEAPER.md`): a floor's inside surface under half its glass found
  by ITP to the bisection's bracket of 1e-9 K, not by the bisection (9 evaluations a step where it took 26); where
  the floor's convection steps down two such surfaces may stand. Every printed result of both sessions as it was;
  their digests re-recorded with the user's approval. A cell's temperature read from the simulation's kept thermal
  state by the columns and the lab (the same value).

## 0.71.0 (2026-11-27, Stage 71, merged after 0.72.0 and 0.73.1; signed off by the user: "Approved, merge and proceed")

- §8, §9 (Stage 71, `docs/TDD_71_ICE.md`; the curriculum's step I, C8): **ice**, H2O(s), from IAPWS R10-06 (melting at
  273.152519 K, 6006.8 J/mol). `water_freezing` a surface law limited by the heat its change carries (a new general
  step: a surface reaction that carries no dissolved species, Nu k / d (T − T_eq) / |ΔH|, Sano's form with Pr);
  **supercooling** by a nucleation barrier, e^(−B / ln² S) (`nucleation_barrier`), fitted to Wilson and Haymet's
  tubes; a solid with a grain grows as a mush; freezing-point depression through the water's activity, held to the
  International Critical Tables. §6: a lighter solid floats up a column; a column spills what no longer fits; **a
  vessel in a vessel** (`stand`): the other's volume integral less what stands in it (`World::reshape_column`), ring
  by layer contacts, as asked for by the user; a test tube (ISO 4142); a bench vessel at its own temperature. §12:
  ice's media (its long wave from Warren and Brandt's n + ik). §13.7: the experiments `freezing_point` and
  `heating_curve`. The generator's refusals each checked by their message (six had passed for the wrong reason).
  The goldens re-recorded with the user's approval (their measurements identical).

## 0.69.1 (2026-11-27, Stage 64, merged after Stages 67, 68, 69, 66 and 70; signed off by the user: "Approved, merge and proceed")

- §9, §10 (Stage 64, `docs/TDD_64_WEAK_ACIDS.md`; `docs/CURRICULUM.md`, step D's second part: C1's cap and first
  pack, C2): **weak acids, bases, indicators and the salts experiments 14 to 20 weigh**. New elements Cl, K, P, Br (32
  at most; 64 particles). Chloride, potassium, ammonium and ammonia, acetate and acetic acid, carbonate, hydrogen
  carbonate and dissolved CO₂, the phosphates, phthalate; NBS's ΔfH and S°, OBIGT's heat capacities and volumes;
  each weak acid a fast equilibrium at its measured constant (PHREEQC's, MINTEQ's, Hamer and Acree's), gated with
  IUPAC's pH standards. CO₂ and NH₃ between gas and solution by Henry's law, with bubbles past saturation. The
  indicators phenolphthalein, bromothymol blue and methyl red at their measured constants and spectra. NaCl, KCl,
  NH₄Cl, NaHCO₃, Na₂CO₃ and its decahydrate, sodium acetate and KHP at their measured solubilities (each crystal's S°
  the one NBS's own ΔfG implies; phthalate's anchor calibrated to KHP's). Pitzer and Mayorga's and Harvie, Møller and
  Weare's pairs. H⁺'s heat capacity on the ions' footing (water's ionisation −223.8 J/K mol).
- §4.6: a dissolved species' masters (`basis`), by which a retired unit is read back.
- §8: the joint solve takes a dissolved trace and a bubble's gases; a cell found at rest is left at rest while it is
  unchanged.
- §13: a bench opens at its fast equilibria at the temperatures it states (`build_settled`); the free lab's reagents
  (hydrochloric acid, sodium hydroxide, vinegar, ammonia, the three indicators, six salts).
- §20: the declared simplifications of the weak acids, the indicators and the salts.

## Stage 70 (2026-11-27; GAME_SPEC stays 0.69.0: no behaviour of the game changes; signed off by the user: "Approved, merge and proceed")

- The gates (`docs/TDD_70_GATES_AGAIN.md`): `make gates` 262 s uncached on the physics of Stages 63 and 67 (335 to 596
  s before it): the column's tests check each step once (not twice), D2's windows as the demo's fixture lists them (a
  long wait in two halves), ctest's measured costs shared by every worktree (a new worktree's first gate as short as
  the others'), a probe's dead evaluation gone. The goldens unchanged.

## 0.69.0 (2026-11-26, Stage 69; signed off by the user: "Approved, merge and proceed")

- §13, Save and load; §18, D2 (Stage 69, `docs/TDD_69_SAVES.md`): a lab saved in a step a command moved matter in (a
  tip, a pour) continues exactly as the saved one would have: its world refuses until the step closes what a step in
  progress refuses (`World::resume_step`), as the saved one did; the demo's save after its command 1 did not. A
  loaded lab reads as the saved one did: a save holds the last step's flows (not state), and a vessel finds its
  contacts as it loads, so its boiling's bubbles show at once. D2 holds at every command of the demo. The goldens
  unchanged.

## 0.66.0 (2026-11-26, Stage 66, merged after 0.67.0, Stage 68 and 0.69.0; signed off by the user: "Approved, merge and proceed")

- §9 (Stage 66, `docs/TDD_66_SEEDS.md`; the curriculum's C2, C16): **secondary nucleation**: where a surface law grows
  its solid and the cell is stirred, the crystals breed, `secondary · ε · M · (S − 1)^secondary_order` fragments a
  second (ε the stirring's W per kg of the liquid, M the crystals' kg), each one quantum; a still solution's seed only
  grows. The copper sulfates 2e10 and 1.7, calibrated (no measured rate is open): linear in ε and M, the order Lyall's,
  a stirred seed setting out a solution's excess 5 % over saturation half in a quarter of an hour. `chem_tool study
  seed`; the generator refuses a rate without its order; the debug panel says what the stirring breeds. §13.7: the
  experiment `seed` (curriculum 35). §20: equal spheres share a seed's mass with its fragments; the secondary rate
  calibrated. No golden moved.

## Stage 68 (2026-11-26; GAME_SPEC stays 0.67.0: no behaviour of the game changes; signed off by the user: "Approved, merge and proceed to fix the open bugs")

- The gates (`docs/TDD_68_GATES_FAST.md`, `docs/WORKFLOW.md`): `make gates` 2,579 s to 1,307 s, then (68.9, the user's
  compromises approved) 253 s uncached: the glassware's shapes made at build time, plays waited on a second at a
  time, D2 checked in windows from the demo's saves, the sanitizers on the short entries and the truth's
  comparisons every third sample in the gates, `make gates-full` for all of it. Before that: every golden
  and digest as it was. The invariants checked at a third of the cost and a step's copies of the state allocated
  once; a vessel's shape made once a process and its level found with fewer points of its pieces; a screen's view
  taken once a change; the demo played once for the O2 scan's twelve parts (a ctest fixture: its scenes); the
  sanitizer build's labs unchecked (`LAB_CHECK=0`, the release build checking every step); the Godot suite 1,396 s to
  11 s; the result cache at two levels (a merge gate takes what passed at one) and one for every worktree; one ccache
  for every worktree. The pressure session's golden record held by the gates (`pressure_session`). Found, open: a
  save just after the demo's command 1 does not continue as the record does (D2); a loaded lab's first view has no
  boiling's bubbles.

## 0.67.0 (2026-11-26, Stage 67)

- §6 (Stage 67, `docs/TDD_67_EXPANSION.md`; the roadmap's area 8c): **liquids that expand**: a liquid's and a
  dissolved species' molar volume at T is the table's times water's ρ(25 °C)/ρ(T), Kell's density (1975,
  `data/solutions.json`'s `density`, held to Lienhard's rows); solids keep the table's. Every volume of a liquid is
  read at its cell's temperature: a vessel's fill, level and picture, its overflow, what fits, drains, pours, marks,
  a column's layers, concentrations. **A sealed cell** from one Gibbs energy of its solids and liquids,
  G0(T) + V_c(T)(P − P_atm): its energy gains −T V_c'(T)(P − P_atm), its entropy −V_c'(T)(P − P_atm), each condensed
  species' potential v_i(T)(P − P_atm); its temperature is its energy's root. §18: V2, V3 and L1 at each cell's own
  temperature. §20: the condensed phases' Gibbs energy. The goldens re-recorded with the user's approval.

## 0.63.0 (2026-11-26, Stage 63; signed off by the user: "Approved, merge and proceed")

- §9, §10 (Stage 63, `docs/TDD_63_IONS.md`; `docs/CURRICULUM.md`, step D's first part, C2): **dissolved matter as its
  ions**, each a species: H⁺, OH⁻, Cu²⁺, SO₄²⁻, HSO₄⁻, Na⁺, Ni²⁺, CuOH⁺. The formula units retired (kept, taken as their
  ions by a bench, a save and the builder; read by the lab as what their ions make, by each element and the balance
  of protons); the reactions in ions, each with its written equation in formula units for the calculator and the
  planner. The bisulfate (PHREEQC's pitzer.dat) and copper's hydrolysis (minteq.v4.dat) as fast equilibria; sulfuric
  acid by Pitzer, Roy and Silvester; copper's interaction with the bisulfate calibrated to the acid's common-ion
  effect. Water holds its own ions; sodium sulfate reads a little over pH 7, copper sulfate 4.8.
- §8: the fast equilibria solved together after each round (a quasi-Newton step on their extents); past an ionic
  strength of 20 mol/kg the equilibria among dissolved species stand.
- §6, §7: a transfer moves ions only as neutral matter; a column's diffusion at no current (Nernst and Planck), a
  grain's transport an electrolyte's (Nernst and Hartley); the oxide's and malachite's surface rates refitted in the
  free hydrogen ions at their sources' conditions; a column's contrast summed over its species, its split the
  steepest step that can still be halved.
- §18: N1, electroneutrality. §12: a formula unit absorbs as its ions. §13: ions written as chemists write them; a
  dissolved trace that reads nothing is not listed. The demo waits for its oxide to be gone.
- §20: the bisulfate's and the hydrolysis's rows answered; the dimer left out (pH 4.8 against 4), Kw's heat capacity
  the formula units', the activity model's range. The goldens re-recorded (the user's approval).

## 0.62.0 (2026-11-26, Stage 62; signed off by the user: "Approved, merge and proceed")

- §13.7 (Stage 62, `docs/TDD_62_QUOTA.md`; `docs/CURRICULUM.md`, experiment 50): the experiment `quota` (copper
  sulfate crystals from malachite to a quota of 3.00 g, planned with the planner, made, and handed in against the
  plan's goal). (0.61.0 is another agent's Stage 61.) The goldens unchanged.

## 0.61.0 (2026-11-26, Stage 61, merged after 0.62.0; signed off by the user: "I agree, it looks good! Approved, merge and proceed")

- §4.3 (Stage 61, `docs/TDD_61_SUPPLIES.md`; the roadmap's area 8d): **the world open at its boundary**, between
  steps only: a cell added and supplied from outside, a cell retired (all it holds leaves), a cell frozen (it takes
  part in no process, its state standing). §18: **C9**, the world's totals its start's plus what was supplied less
  what was retired.
- §13: **Supplies** (the cabinet): what a bench gives without a square is a template, no part of the room's world,
  that never runs out; `take` (or any command naming one none of whose copies is out) grafts a copy into the world;
  a refused command leaves the lab as it was. **Storage** (the outbox): as many slots as it needs, goals on any,
  still simulated, used straight from it; what went to the cabinet goes there. **The trash** freezes, restores as
  it went in, and emptied sends its items out of the world.
- §13.1: Supplies and Storage scrolled, each with a **search** (`lab/search.hpp`: what an item is, holds, is made
  of, is for, and its state); each supply's box a **picture captured ahead** (`chem_tool capture`, `make pictures`;
  the Godot host gives them back and keeps those it captures apart).
- The pressure session's golden re-recorded with the user's approval (its physics unchanged).

## 0.60.0 (2026-11-26, Stage 60; signed off by the user: "Approved, merge and proceed")

- §13.1 (Stage 60, `docs/TDD_60_PLANNER.md`; `docs/CURRICULUM.md`, step C's last part, S3): **the planner**, the
  notebook's fourth tab: a target and its route back, each step's reaction and expected yield, what each step needs,
  carried or bought; set as a goal in the outbox.
- §13.2: `calculated` "plan".
- §13.7: the experiment `yield` (limiting reagent and percent yield of copper hydroxide).
- `docs/CURRICULUM.md`: experiment 35 (seeding) moved to a chemistry step with secondary nucleation (C16); 50 its own
  stage. The goldens unchanged.

## 0.59.0 (2026-11-25, Stage 59; signed off by the user: "Approved, merge and proceed")

- §13 (Stage 59, `docs/TDD_59_FILTERING.md`; `docs/CURRICULUM.md`, step C's second half, T6): **a filter funnel** with a
  Whatman grade 1 paper: it stands on a mouth and drains through its paper by Darcy's law from the paper's Herzberg
  time, keeping every grain; a drained residue is scraped out by the pour menu.
- §13.7: the experiment `separate` (copper oxide off copper sulfate, filtered and weighed).
- §20: the paper's simplifications. The goldens unchanged.

## 0.58.0 (2026-11-25, Stage 58; signed off by the user: "Approved, merge and proceed")

- §13.1 (Stage 58, `docs/TDD_58_CALCULATOR.md`; `docs/CURRICULUM.md`, step C's first half): the notebook's panel in
  three tabs; **the calculator** (molar mass and composition, moles, a solution's mass, a dilution, a reaction's
  stoichiometry, limiting reagent and yield; its working shown, its result written in the notebook); **the reference**
  (the elements, the species, the reactions, the model's own solubility). The formula grammar moved into the core.
- §13.2: the check `calculated`. A play may type.
- §13.7: the experiment `prepare` (a solution planned with the calculator, weighed, made up, worked out from the
  balance). The goldens unchanged.

## 0.57.0 (2026-11-25, Stage 57; signed off by the user: "Approved, merge and proceed")

- §7 (Stage 57, `docs/TDD_57_DISSOLVING.md`; `docs/CURRICULUM.md`, step B2): **transport to a grain** by Sano,
  Yamaguchi and Adachi's measured Sherwood number from the stirring's own dissipation (2 at rest), the old factor of
  three for stirring retired; **a crystal dissolves at transport's pace** (its surface step a thousand times its
  growth's), as real crystals do: stirred, minutes, not an hour.
- §13.7: the experiment `solubility` (copper sulfate's curve by the temperature its last crystal dissolves at; ln s
  against 1/T, the heat of solution).
- §20: the grain's transport. The goldens re-recorded with the user's approval: the demo's results by a hair (the
  oxide gone at 1010.1 s, not 1007.1; the crystals 9.197167 g; the distillate 37.764 g).

## 0.56.0 (2026-11-25, Stage 56; signed off by the user: "Approved, merge and proceed")

- §13 (Stage 56, `docs/TDD_56_RATES.md`; `docs/CURRICULUM.md`, step B's last part): the spectrophotometer's **heated
  cell holder** (20 to 80 C; a heater from the mains into the cuvette's lowest layer; saved, digested while set); the
  quantity `holder`. **A suspension dims the beam**: grains held up by stirring, twice their cross-section;
  the quantity `suspended`.
- §13.1: the holder's switch and steps, the cuvette's warmth in the readout; a notebook field clicked into is replaced
  by what is typed.
- §13.2: the condition `noted_count`.
- §13.7: the experiment `rates` (the order in the acid and the activation energy, timed by absorbance).
- `docs/CURRICULUM.md`: experiment 37 moved to step F (no instrument reads the solids' decompositions as they run);
  4 and 45 to a new step B2, after crystals dissolve by mass transfer (C15: the pentahydrate dissolves as slowly as it
  grows, an hour to saturate). §20: the holder's simplifications. The goldens unchanged.

## 0.55.0 (2026-11-25, Stage 55; signed off by the user: "Approved, merge and proceed")

- §13 (Stage 55, `docs/TDD_55_SPECTRO.md`; `docs/CURRICULUM.md`, step B's second half): **a spectrophotometer**, a
  single-beam instrument: a cuvette in its well, its wavelength tuned (380 to 780 nm), a blank, the absorbance read from
  the pass's own spectra through its slit's band and with its stray light, at the beam's height in the cuvette. **A
  cuvette**, 10 mm across inside. **A number written** in the notebook (`note`); the plot pairs a y with the x of its
  moment, or else the last before it.
- §13.1: the instrument and its controls on the screen; the notebook's write row (and Stage 54's faults seen in this
  stage's pictures: its button over the clock, its plot's "fit" past the panel's edge); **predictions** in place of the
  readout before a run; **progress** through the experiments, "done" and "next" in the list.
- §13.2: a report's item marked `predict`; conditions `predicted`, `noted` (`noted_value`) and `recorded_count`.
- §13.7: the experiment `beer` (Beer and Lambert's line and an unknown).
- §14: `cg_ui_progress`, `cg_ui_set_progress`; the Godot host keeps progress in `user://progress.json`.
- §20: the spectrophotometer's simplifications. The goldens unchanged.

## 0.54.0 (2026-11-25, Stage 54; signed off by the user: "Approved, merge and proceed")

- §13 (Stage 54, `docs/TDD_54_NOTEBOOK.md`; `docs/CURRICULUM.md`, step B's first half): **the notebook**, kept by the
  lab: `record` a reading, `log` one every so many seconds, `unlog`, `erase`; by instruments an instrument's reading,
  never the truth; saved, not digested. A table, a plot with each axis as it is, ln or 1/x, and a least-squares line.
  - **A pressure gauge** by instruments (0.1 kPa, ±0.5 kPa).
  - **Unknowns**: a bench's amount as a range, drawn once from its seed.
- §13.1: the notebook's panel; "+" beside each reading; the report on the card; the experiments list in up to three
  columns.
- §13.2: the tutorial's `report` (expressions over the lab's quantities, checked within a tolerance, beside the
  textbook's ideal); conditions `logging` and `recorded`.
- §13.7: the experiments `titration_curve` (an unknown acid's curve and end point) and `vapour` (water's vapour
  pressure, Clausius and Clapeyron's line).
- §20: a logger's and the fit's simplifications. The goldens unchanged.

## 0.53.0 (2026-11-25, Stage 53, merged after 0.59.0; signed off by the user: "Approved, merge and proceed")

- §6 (Stage 53, `docs/TDD_53_WALLS.md`; the roadmap's area 8b): **the glass in rings**. A glassware vessel's wall
  is its floor and rings of about 1 cm up to its brim, each a cell of its glass:
  - each conducts to the next through the glass (`conductivity` on wall species: DURAN's 1.2 W/(m K));
  - each loses to the room by its own outside at its own temperature: natural convection on its side, a floor's base
    as a disc facing down (Lienhard eqs. 8.35, 8.37, 8.39), radiation by glass's emittance (Lienhard Table 10.1);
    heat crosses half its glass to either side; the glassware's chosen `loss` is gone;
  - each touches the column's liquid layers and the gas over them by natural convection on a vertical wall
    (Churchill and Chu, as Lienhard gives them; air from Lienhard's Table A.6), set each step;
  - the floor touches the lowest liquid by Stage 45's heated floor; a burner heats the floor;
  - a floor boils with hysteresis: from its cavities' onset down to its boiling point (`bubbles::floor_nucleates`),
    so one a flame holds between the two boils steadily (the bubbles' haze had flickered between two pictures).
- §6: **a powder bed** on a floor takes its heat through the bed (Zehner and Schlünder, Kandula's form; the grains'
  conductivities by mineral analogues, calibrated).
- The lab: a vessel's view lists its rings' temperatures (`wall_c`); its glass is summed from the rings. The debug
  panel shows its floor's heat. Every glassware vessel's heating and cooling shift; both goldens re-recorded with the
  user's approval.
- §12.4: the pass and the thermal camera see each ring at its own temperature and each layer at its own, running
  continuously between their middles (a set's ninth row, `TEMPS_ROW`; `heat_of` in the per-pixel source).
- §20: the rings' simplifications.

## 0.52.0 (2026-11-25, Stage 52; signed off by the user: "Approved, proceed")

- §13 (Stage 52, `docs/TDD_52_VOLUMETRIC.md`; `docs/CURRICULUM.md`, step A's second half): **volumetric glassware**,
  each to its ISO standard's rows: a 50 mL burette, a 25 mL bulb pipette, 100 and 250 mL volumetric flasks, 10, 25 and
  100 mL measuring cylinders; and a foam-cup calorimeter (expanded polystyrene, a wall species).
  - **An outlet at its foot**: a burette or a pipette stands on a vessel's mouth and drains into it through its tip
    under its own head, as far open as its stopcock (`cap`); the tip's bore gives its standard's delivery time.
  - **`fill`, to the mark**: a pipette draws, a volumetric flask is made up; each mark at its piece's own true
    volume, within its class from the seed.
  - **Readings**: a burette's and a cylinder's scale to its class and a tenth of a division; a thermometer's lag.
  - `mark_off_ml`, `scale_ml`, `tap`: quantities for steps, results, monitors.
- §13.1: tall glassware drawn to fit; a stopcock, a mark; a pipette and a burette carried onto a vessel; "to the
  mark"; the tap's slider.
- §13.7: the experiments `standard`, `titration` and `calorimeter`.
- §20: the volumetric glass's, the thermometer's and the foam cup's simplifications. A mouth's diffusion path
  integrated finely (Stage 50's), and a species more: the goldens re-recorded with the user's approval.

## 0.51.0 (2026-11-25, Stage 51; signed off by the user: "Approved, merge and proceed")

- §6 (Stage 51, `docs/TDD_51_COLUMN.md`), more of the vertical dimension:
  - **a pour's stream mixes where it lands**: every pour lands as a layer of its own. Its kinetic energy is work on
    the column, Linden's 0.2 of it raising the potential energy; its entrainment comes first (Ricou and Spalding's
    0.32 Q0 x / d0, as far as Turner's fountain plunges, lifted into the top and paid for exactly) and the rest mixes
    from the top down. A gentle pour runs down the wall and lands at no speed. Stage 47's 2 mL/s rule is gone;
  - **a column's shape is its glassware's**: its layers' heights and its interfaces' areas, so a conical flask
    narrows.
- The roadmap: area 8b, the glass in layers (a fixed grid of rings, decided); area 8c, liquids that expand with
  temperature (their own stage).
- `docs/DATA_SOURCES.md`: a jet's entrainment (Ricou and Spalding 1961) and a fountain's height (Turner 1966), gated.
  §20: the stream's simplifications.
- Tests: energy checks compare ratios, doctest's `Approx` being absolute below 1.
- §6: the overflow brings its spill cell to its fast equilibria when it receives anything (P1; a gap since Stage 8).

## 0.50.0 (2026-11-25, Stage 50; signed off by the user: "Looks good! Approved, merge and proceed")

- §13 (Stage 50, `docs/TDD_50_MEASURED.md`; `docs/CURRICULUM.md`, step A): **the measured lab**.
  - **A balance** (`balance`, top-loading 0.01 g or analytical 0.1 mg): no cell, no edge; under a vessel as a
    burner is (`weigh`, `weigh` with `onto`, `unweigh`), left where its vessel stood when the vessel is lifted
    off; it reads its load's conventional mass (OIML D 28: less the air it displaces, so hot air reads light and
    carbon dioxide heavy), its tare (`tare`) and its linearity, to its readability; `OL` past its capacity.
  - **Readings by instruments**: a bench's `readings` and `seed`. Each vessel's thermometer, pH meter and marks
    read the truth with an offset drawn once from the seed, to their resolution; the readout shows them and a
    vessel's `label`, not what it holds.
  - **The hand**: `pour` and `tip` with `about` move the amount aimed at within 10 %; a `tip` with no species
    moves the solids in proportion.
  - `lab/instruments.hpp`; `data/instruments.json`; the marks in `data/glassware.json`; `reads_g`.
- §6 (the user's choice, 2026-11-25, when the weighing experiments showed a dish keeping its own gas): **gas
  exchanged at an open mouth**. An edge's `exchange` (area over length, `World::set_exchange`); a process after the
  drains moves each gas down its mole fraction at its diffusion in air (`air_diffusion` in `data/species.json`: NIST TN
  2279 and Incropera), the exact two-cell relaxation, with its enthalpy; the lab gives each open vessel's mouth
  Stefan's tube from what it holds to its brim. Open vessels evaporate at Stefan's rate; a dish's own carbon dioxide
  and steam leave it. E1 (§18), T1 setting exchanges aside; the sweeps exchange gas. A controller's trial counts a
  response under a millionth of its unit as none. Every session's record re-recorded (the demo's open beaker
  evaporates 0.375 g in its two hours).
- §13.1: the balance's body and seven-segment display, its gestures and "tare"; the readout by instruments; a
  typed amount in the pour menu (mL, or g of a solid), one "tip the solid" by instruments.
- §13.7: the experiments `hydrate` (the water in blue crystals) and `carbonate` (what heat takes from a
  carbonate).
- §16: the balance and the readings built. §18: I1. §20: the instruments' and the hand's simplifications.

## 0.49.0 (2026-11-25, Stage 49; signed off by the user: "Approved, merge and proceed")

- §6 (Stage 49, `docs/TDD_49_STIRRED.md`), Stage 47's open items:
  - **stirred, a layered column mixes as far as the turning pays**: of what the turning dissipates
    (`CellMeta::stirring`, set by the lab from its turning energy each step), Linden's mixing efficiency 0.2 raises
    the column's potential energy, from the bottom up; two layers exchange what it pays for and merge when it pays
    for all. The layers bench mixes in about a second as the turning builds; a short stir leaves it part mixed;
  - **an outlet at a layered vessel's bottom, and the cap of one upside down, draw its lowest layer**: their drains
    follow it at each step's boundary, as a burner's edge does.
- `docs/DATA_SOURCES.md`: the mixing efficiency (Linden 1979, Osborn 1980), gated by its measured test. §20: the
  stirred column's simplifications.

## 0.48.0 (2026-11-24, Stage 48; signed off by the user: "Works perfectly! Approved, merge and proceed")

- §13 (Stage 48, `docs/TDD_48_CAMERA.md`): **a thermal camera**, an 8–14 µm instrument in the cabinet.
  - Its frame is the size of its screen: over the screen (see-through), or fixed on the room.
  - Its screen is the renderer's sensor display of the frame, with its scale, centre spot, emissivity, range and
    the hottest and coldest marked, all the screen's own light.
  - Its settings: palette, emissivity, reflected temperature, marks, range auto or locked, gain. The commands
    `frame` and `thermal`, saved and not digested.
  - `lab/thermal.hpp`: the palettes (`data/thermal.json`), the span and auto gain with hysteresis, the search for
    the hottest and coldest a step at a time (O26).
- §13.1: the frame taken up by its handle, live while carried, let go on the room or home over its screen, Escape
  putting it back; the readout's controls and readings. **The cabinet scrolls** (the wheel over it, its bar), every
  item in a box of one size, instruments off in it.
- §18: O26. §20: the camera's simplifications.

## 0.47.0 (2026-11-24, Stage 47; merged after 0.48.0; signed off by the user: "Approved, merge and proceed")

- §6 (Stage 47, `docs/TDD_47_COLUMN.md`): **the vertical dimension**. A vessel of a standard shape is a column:
  - its own cell, with layer cells under it, grown four at a time as a gradient needs them; a vessel starts as one
    cell;
  - gas rises, solids sink, a lighter layer under a heavier overturns, alike ones merge;
  - stable ones exchange what is dissolved (Fick) and heat (k A / dz);
  - a steep step is resolved into thinner homogeneous layers, to half a millimetre.
- §6, §13: in the lab:
  - a layered vessel reads as a whole and layer by layer;
  - a gentle pour lays its liquid as a layer, a fast one stirs it in;
  - a burner heats a column's lowest layer;
  - a bench may start layered; save and load keep it.
- §12.1, §12.2: a layered vessel is a band of each layer's own liquid, read at the pixel's height
  (`BANDS_ROW`).
- §4.2, §18: an empty cell has no temperature and holds no energy (T3); L1 holds a column together.
- §9, §10: nickel sulfate in solution, green (NBS, Pitzer and Mayorga, Krumgalz, Shigematsu). Pitzer's third-virial
  term counted C twice: fixed (the demo's pairs have none).
- §13.7:
  - the experiment `layers`, two liquids layered (green over blue);
  - the prism and the grating in the list (a catalogue entry may name a scene);
  - the list in two columns past eight.
- From the user's first test:
  - the layers bench has a beaker of the blue, a bottle of the green and an empty beaker;
  - the pour menu's "pour gently" pours as a trickle;
  - a scene's revisions are unique across scenes, so the prism shows its dark room, not the lab's wall that was
    left on the GPU.
- From the user's second test:
  - a tipped vessel's layers lie level in the room, and it pours its top layer first;
  - a pour reads the whole layered vessel;
  - a held pour at speed no longer breaks C5.
- Water's properties by temperature are the core's (`solutions.json`'s `solvent`), boiling's bubbles' too.

## 0.46.0 (2026-11-24, Stage 46; signed off by the user: "Perfect, approved, merge and proceed")

- §12.4 (Stage 46, `docs/TDD_46_LWIR.md`): **the long-wave range**, 8–14 µm, what a thermal camera sees, in the same
  renderer as the visible.
  - Every row a segment at 20 nm. Water's n + ik measured (Hale and Querry), glass's as fused silica's (Kitamura
    et al.), Fluke's grey emissivities; the latex and the flames calibrated.
  - The room's long-wave light a black body at its temperature. Every body emits by its own (Kirchhoff, in the
    flat shading and the traced rays alike). Glass takes in what it neither passes nor turns away: opaque in the
    band, a vessel shows its outer glass.
  - A hot solid's glow is its temperature's; the glow row is retired.
  - One scene is the whole room at any view: the grid on the room's own squares, no body left out off the
    screen. A body can be hidden from a sensor's rays.
  - The sensor mapping: a sensor's display shows the long-wave light at the matching point of its frame, as its
    camera reads it, one step from the band's signal to a temperature, a palette's colour, its primaries
    driven to it, through what is in front.
  - The debug panel's "infrared": the whole picture as an 8–14 µm camera sees it.
- §18: O21 (the thermal radiance theorem), O22 (a ray's shares whole), O23 (the light's table its integral), O24 (the
  visible picture as it was), O25 (a sensor's pixel its truth). §20: the long-wave range's simplifications.

## 0.45.0 (2026-11-24, Stage 45; signed off by the user: "everything is approved, merge and proceed")

- §11 (Stage 45, `docs/TDD_45_BUBBLES.md`): **boiling's bubbles** (`lab/bubbles.hpp`, `data/boiling.json`).
  - A vessel heated from below is one bulk and a film at its floor: the floor's heat shared between natural
    convection (Raithby and Hollands) and nucleate boiling (Rohsenow).
  - Bubbles start where the glass's cavities hold a nucleus at the floor's pressure, the liquid's weight on it.
  - They leave at Fritz's size, rise at Baz-Rodríguez's speed, and condense in a cooler bulk (Chen and
    Mayinger), gone a fraction of a millimetre up in cold water, at the surface at the boil.
  - Derived each step from the burner's flow, not state: the world, its digest and the goldens are unchanged.
  - Seen as a white haze from the floor up to where they end, their extinction times 1 − g (0.85, Flatau et
    al.); a reaction's gas as bubbles to the surface.
- §12, §12.2: bubbles are a scatter medium (`data/optics/media.json`'s scatterers: albedo, efficiency, asymmetry),
  its albedo a seventh row of a vessel's spectra (`BUBBLE_ROW`); a body's vec4 6 holds a vessel's bubbles; the
  per-pixel source reads them wherever a haze is.
- §13.3: `bubbles_cm`, how high a vessel's bubbles reach. §13.7: the experiment `boiling`. §18: B1. §20.

## 0.44.0 (2026-11-24, Stage 44; signed off by the user: "Stage 44 is approved, merge and proceed")

- §9 (Stage 44, `docs/TDD_44_PRECIPITATION.md`): **precipitation and gas**.
  - Copper hydroxide, Cu(OH)₂(s) (SKB TR-00-13's row: log \*Ks 8.55 against the evaluated 8.64 to 8.67), comes
    out of copper sulfate with sodium hydroxide by a fast equilibrium, as grains of 0.3 µm, pale blue. An acid
    dissolves it again, another fast equilibrium; a copper sulfate solution alone holds a trace of it and reads
    about pH 5.
  - It turns to black copper oxide at Fukuda's measured first-order rate (127 kJ/mol): two years at 25 °C,
    half an hour under boiling water, seconds dry above 150 °C.
  - Malachite dissolves in sulfuric acid at Nicol's measured surface rate (order 0.65, 53.6 kJ/mol), its
    carbonate leaving as carbon dioxide. The demo's 0.57 mg of malachite left after its first stage now
    dissolves in its acid: the goldens re-recorded with the user's approval.
  - The pH is read only within the activity model's range (6 mol/kg left over of an acid or a base).
  - `chem_tool study precipitation`: the titration, every mixture at the closed form; the half-lives at theirs.
- §8: each fast equilibrium is probed again only once its cell has changed since (up to sixteen rounds); §9's
  particles: a precipitate comes as grains of its own size (`grain_um`).
- `docs/EXPERIMENTS_ROADMAP.md`: area 3 planned in full (bubbles from a heated floor's film, collapsing in a
  cooler bulk, quasi-steady, a scattering gradient), and two new areas, 8 the vertical dimension and 9 two
  liquids (the user's questions, 2026-11-24).
- §13.7: the experiments `precipitate` (a precipitate, black with heat, blue again in acid) and `fizz` (a gas
  from a solid into a balloon). §20: the hydrolysis's trace solid, the oxide's rate in a base, the pH's range.

## 0.43.0 (2026-11-24, Stage 43; signed off by the user: "Approved, merge and proceed")

- §9 (Stage 43, `docs/TDD_43_ACIDITY.md`): **acids, bases and pH**. Sodium hydroxide and sodium sulfate in
  solution (NBS 1982), the neutralisation a fast equilibrium (−55.84 kJ a water, so the solution warms), and
  the pH derived from what is left over of the acid or the base and water's own ionisation. Kw is held to
  IAPWS R11-24 from 0 to 100 °C; the new Pitzer pairs to Hamer and Wu and to Goldberg.
  `chem_tool study neutralisation`.
- §13.1, §13.3: the pH on the readout and the debug panel; `ph` for monitors, conditions and goals; a part's
  condition `signals`.
- §13.7: two experiments, diluting an acid and an acid meets a base.
- §20: the acid's pH and its neutralisation's heat without bisulfate; the sodium salts only in solution.

## 0.42.0 (2026-11-24, Stage 42, merged after Stage 43; signed off by the user: "It works perfectly! [...] Approved, proceed")

- §13, §12 (Stage 42, `docs/TDD_42_VIEWER.md`): **the spectral viewer**, an instrument of the cabinet that
  holds no matter (the world and its digest are the same with it or without). Its probe always reads: it is
  taken up from its holder and reads wherever it is carried, at every frame; let go, `probe` fixes it on an
  item or a part at that place of it in its own frame (it goes with it, turned or upside down), on the room,
  on its own screen (a frame late), or home. It reads the light that reaches the eye from a disc of 4 px, ray
  by ray through points uniform over it, coarse first, and settles to the disc's own integral (O19).
- §12.1: **an image's weights for an emitting texture.** The viewer's screen is an LED panel, each pixel
  three subpixels of smooth primaries (620, 530 and 450 nm), read exactly over any sample (O17). Its plot
  has a column a nanometre and a rainbow of each wavelength as the game shows a spike of it (through the
  pass within 3 on the eye metric).
- §13.1, §12.3: **a view of the room**, 1x to 16x about the pointer (the wheel, a pinch; two fingers or the
  middle button move it; Home, Ctrl/Cmd+0 or the top bar's "whole"), the top bar, the readout and the panels
  as they were. The room is laid out anew at it (O18: the same room larger). While the view moves nothing is
  traced, and its pixels are carried from the settled ones; at rest each pixel starts from them once (O20:
  a tenth closer, 96% keep their history).
- §14: `cg_ui_zoom`, `cg_ui_pan`, `cg_ui_view`, `CG_KEY_VIEW`, `cg_ui_play_shot`; `cg_optics` gains its
  images, its views and the room. Plays may set a bench out, turn the wheel and take pictures.

## 0.41.0 (2026-11-24, Stage 41; signed off by the user: "Works perfectly, approved, merge and proceed")

- §13.2 (Stage 41, `docs/TDD_41_EXPERIMENTS.md`): **a tutorial is strict or free**, by a switch on its card
  (strict as the screen opens, the player's at any time). Free, it only points: every gesture and the clock
  are the player's, while steps pass and runs fail as when strict. A tutorial's results may show any
  quantity's start, least, most and value now.
- §13.7 (new): **the experiments**, a catalogue (`data/experiments.json`) listed by the top bar's
  "experiments": boiling under a vacuum (pressure), hot and cold dissolving (heat given out and taken in),
  what speeds a reaction (stirring against warmth, with a thermostat the player makes); the demo; the lab
  with no steps. `chem_tool study solution_heat`. The roadmap of what comes next:
  `docs/EXPERIMENTS_ROADMAP.md`.
- §14: `cg_ui_set_strict`, `cg_tutorial.strict`, `cg_ui_experiments`, `cg_ui_choose`, `cg_ui_experiment`.

## 0.40.0 (2026-11-24, Stage 40; signed off by the user: "Approved, proceed")

- §18 (Stage 40, `docs/TDD_40_GATES.md`): O2 is checked at each nanometre from 380 to 780, the spectra's own
  points (it was each half nanometre, the halves the tables' interpolation).
- The gates (no behaviour of the game): a ctest entry for each lab test case, the heaviest split into parts
  or given threads by marks, the sanitizers beside the rest from the start; `make gates` 614 s to 320 and less.

## 0.39.0 (2026-11-24, Stage 39; signed off by the user: "Approved, merge and proceed")

- §13.3 (Stage 39, `docs/TDD_39_TRIAL.md`): **a controller's trial runs beside the lab**, two of its seconds
  at each of the lab's steps (it ran whole inside one step: 50 ms for the monitored scene's, seconds for an
  hour's). A controller set or rigged is untuned ("trying") until it ends; one tuned again keeps its gains
  until the new. A running trial is saved with its copies and is in the digest.
- §13.1: the budget's second piece is sized from what the first step cost (eight dear steps at once were a
  frame of 18 ms).
- §19: the measurements.

## 0.38.0 (2026-11-24, Stages 37 and 38; signed off by the user: "Approved, merge and proceed")

- §13 (Stage 38, `docs/TDD_38_LEFT.md`): **the trash's leftovers.** A part put in the trash keeps its wires
  and rigs to what was outside it, and they come back with it once both ends are on the lab again (a
  controller rigged again tunes itself); `empty_trash` and the trash box's "empty" button: everything in it
  leaves for good, an item to the cabinet, a part scrapped. The trash box's count ("trash (2)") and the
  emptying's notice say the number in it (both said 0: a count given as an integer to a format that takes
  doubles; found by the user).
- §18, §19, §20 (Stages 37, 38): O4's open pixels said in its row (none to eight a picture, once settled:
  `make screenshots` lets each picture settle 240 frames, Stage 37); O14 said to be unused; the frame's
  budget restated for a 120 Hz display; *PLANNED* taken off what is built (crystal populations, solute
  activity, decanting).
- Stage 37 (`docs/TDD_37_RIGHT.md`) measured and recorded, without changing the renderer: more points before
  a parted pixel stops (clears the CPU's off pixels, not the GPU's); the prism's slit cut where the middle
  ray's route changes (right, and twice O13's rays at a rim with one beam a record).

## 0.37.0 (2026-11-23, Stage 36; signed off by the user: "Approved, merge and proceed")

- §13.1, §19 (Stage 36, `docs/TDD_36_SPEED.md`): **a frame's cost the same at any speed.** A host gives
  the lab's steps a budget of the CPU's time in a frame (`cg_ui_set_budget`; the Godot host 3 ms): a frame
  runs whole steps of 1/60 s until it has spent it and carries the rest, a frame's worth at most; a heavy
  moment keeps a lower speed, shown beside the clock. The steps are the steps however they fall (D1); the
  session records are unchanged. Cheaper steps, the same values: a part's reading without the shape
  searches; a sediment's lie kept apart and found from a table per turn. Cheaper, not the same to the bit
  (the picture and a hand pour; not in a record): a hand pour's lie anchored on its volumes, the vortex's
  share by the secant. At 600×: a stirred vessel poured by hand 140 ms a frame to 4.7; three monitors and a
  controller 11 to 3.4; a controller's trial 1.2 s to 54 ms. Two things for the GPU's frames at the
  lab's steps were built, did nothing there, and were taken out: the spread of a step's pixels over two
  frames, and sending only the changed pages of the scene. `chem_tool study speed`; the cost play runs on at 600×.

## 0.36.0 (2026-11-23, Stage 35; signed off by the user: "Stage 35 is approved")

- §12.3, §11, §18, §19, §20 (Stage 35, `docs/TDD_35_ONE.md`): **one renderer.** A pixel's own rays,
  traced in the pass (Stages 29 and 33), are the only reading. Removed: the refraction maps and
  their knots, the tables of a held vessel's rays (stacks), the store of maps made before the game
  ran (`chem_tool maps`, `cg_optics_store`, `cg_ui_prepare`), the second pass's readings, the
  readings tried on the way (`LAB_BEAM` and its modes) and the measuring switches no gate needs;
  4,450 lines. `cg_optics` names the rectangles the tracing passes run over (`rectangles`). The
  picture did not change: the reference's numbers through the play are the same value for value,
  the GPU's frame and its pixels off the truth as before.
  Mended in the reading, found when it became the default: a thin line keeps its light through two
  layers (`O8`: a footprint's rows weighed by their width); a correction's place in its pixel is not
  tied to its wavelength. Open: a prism's slit where a ray is turned back inside the prism (3 pixels
  of a row wrong at rest, 5 after a turn; two tests marked, not loosened).
  §12.3 is rewritten for the one renderer: the tracer in the pass, a beam, a pixel as its beam's
  reading and the mean of its rays' corrections, beams kept and corners shared, the rays' budget.
- §18 (Stage 35): **O16, the pass in single precision is the pass.** The whole per-pixel source
  compiled in single precision on the CPU with the GPU's tolerances (`OpticsFrames` with `single`;
  `src/optics_pixel_host.inc` is what both arithmetics wrap the source in), held to itself in double
  over the play's bench. What it found of the GPU's few pixels off the truth (O4): they are not
  single precision's. The source's own frames stop with about one pixel in ten thousand visibly
  off, in double as in single (4 to 6 of 45,000 against the GPU's 0 to 9): the stopping rule's tail,
  and a noise estimate that forgets a rare large correction. Open, with what would mend it.

## 0.35.0 (2026-11-23, Stage 34; signed off by the user: "Approved, great work")

- §13, §13.1 (Stage 34, `docs/TDD_34_GESTURES.md`): **the screen's gestures.** A part is taken from
  the drawer with a press and put down with another; a condenser's outlet is led to a vessel by a
  line dragged from its end (`undrain` takes it off); **a trash**: `trash` and `restore`, 64 kept, an
  item's matter staying in the world and a part's settings with it; on the screen its box at the
  cabinet's foot, Backspace, and the undo key (`CG_KEY_UNDO`).

## 0.34.0 (2026-11-23, Stages 29 to 33; signed off by the user after playing: "Looks perfect", "Approved")

- §12.3, §18 (Stage 33, in progress, `docs/TDD_33_FAST.md`): **the pass made fast.** On the GPU
  (M3 Pro, the play of `make pass-cost`), a frame's median: a vessel carried 62 to 8.5 ms, poured by
  hand 97 to 8.4, stirred 58 to 8.4, settled and at rest at the display's rate (8.3); single frames
  still run to 14 to 16 ms at the simulation's steps where a stream runs and a reaction begins.
  What is settling waits while a thing moves (a beam traced counts against the rays' budget), a
  straight beam is read as its corners' quad, a plain pixel keeps its points through a change of
  colour, and pixels whose rays part have the budget first. The torus in
  closed form (its search was five sixths of the pass); a ray tries only the surfaces at its
  heights, may be turned back four times in a shape and meet sixteen surfaces, and then goes
  straight on as if the rest of the body were not there (the truth too); a correction is one ray, for one band in four where a beam's
  rays go one way; the corners of neighbouring pixels are traced once, in a pass of their own; what
  lies in a vessel is drawn to a sixty-fourth of a pixel; a pixel's beams are kept while what it
  looks through is where it was, and through a change of what lies in a vessel on rows its rays do
  not pass; a pixel whose rays have just moved shows its beam's reading alone that frame, and takes
  its corrections once it rests (0.64% of pixel-frames visibly off while things move; for the
  user's eye, `LAB_BEAM_AT_ONCE=1` the other way); a pixel beyond a turned vessel's outline is not
  its pixel; the pixels read by rays have a budget of their own; the fixed estimate reads a
  footprint as one quad, and a wall that is one under a footprint as that. O12 (a kept beam is the
  beam), O13 (a frame's rays are bounded), O15 (the pass's rays in single precision are its rays in
  double). A play: gestures as data (`lab/play.hpp`, `data/plays/cost.json`), timed by
  `make pass-cost`. The two session records re-recorded with the user's approval (2026-11-23:
  Stages 30 to 32's change of behaviour, evidence in `docs/TDD_32_VORTEX.md`).
- §12.2, §12.3, §18 (Stage 29, `docs/TDD_29_TRACER.md`): **a pixel's own rays, traced in the pass**:
  a pixel is its beam's exact reading and the average over time of its rays' corrections (off
  unless `LAB_BEAM=5`; `make run` sets it); a diffraction grating in the prism demo; O9 (the pass's
  rays are the truth's), O10 (four nodes speak for each stretch of the spectrum), O11 (a pixel's
  parts make it whole), O7 over bands. Its cost on the GPU is left as it is, by the user's decision.
- §11, §12.3, §18 (Stage 30, `docs/TDD_30_CONTENTS.md`): **what lies in a vessel, at any turn**
  (`lab/contents.hpp`): the liquid's surface level in the room, sediment a flat section under a
  pile, both tracers following a ray through liquid, air and sediment by where it is; a body turned
  by any angle about a pivot; the wall's table reaches a row beyond the screen; H1, H2.
- §6, §12.3, §13, §13.1, §20 (Stage 31, `docs/TDD_31_POUR.md`): **a pour by hand**: the vessel
  turns about its lip over the other's mouth and pours what stands over the lip, Torricelli's speed
  over the wet part of its mouth (a weir to an orifice, one law); a drain carries a share of the
  solids with its liquid and solids run by themselves; decanting, a dry powder; a stream that thins
  as it falls. A script's `pour {from, to, ml | all}` is unchanged.
- §6, §11, §18, §20 (Stage 32, `docs/TDD_32_VORTEX.md`): **a stirred liquid's vortex**, a cone whose
  size is its turning's energy, `E = (M g / A) V`, at most `M g D / 3`; **the stirrer's work is in
  the ledger** (an edge's power, from a source of work: a reservoir whose energy carries no
  entropy); the turning holds up the share of the solids its dissipation can (their weight in the
  liquid times Stokes' speed), and they settle at that speed. **The two sessions' records change**
  (the world has a cell more; the demo's stirred flask is 0.1 s quicker and its crystals 0.35 mg
  more): shown in TDD 32, recorded again only with the user's approval.

## 0.29.0 (2026-11-22, Stage 28)

- §6, §8: **sealed cells**: a rigid cell with no gas path to an elastic one is sealed (V3 keeps the
  mark), its energy `U + P_atm V` (its enthalpy at an atmosphere: open cells, and every record, are
  unchanged), its pressure `n R T / V_free`, its equilibria and reactions at that pressure. Water
  boils where the steam tables say at that pressure (within 2.5% of NIST from 10 kPa to 2 atm);
  cells sealed together share one pressure (T1: gas from the higher to the lower); opened, a sealed
  cell is at an atmosphere within the step. A cell is sealed only at the room's pressure (a starved
  one is refused). No drain runs in or out of a sealed cell.
- §13: **a rubber stopper** seals a neck and pops at its hold over the bore (30 N: +37 kPa in the
  flask); **a bottle's screw cap** seals it, a control; **glass bursts** past its rating (+300 kPa a
  bottle, +200 a flask; calibrated), its contents into the room and the tray, the vessel broken.
  Nothing pours into or out of what is sealed. A session of it recorded (`data/sessions/pressure.json`).
- §13.3: **a writer** writes on its input turning on, off, or either; **a notice part** hears only
  notices containing its text, and signals for its seconds; **a controller** tunes again once what
  it controls has changed by a tenth (no bump), warns when it cannot hold its target, and tries a
  cap; a vessel's **pressure** and a material's **volume** are quantities.
- §13.4: notices of pressure nearing what gives way, a stopper popping, glass bursting, a sealed
  vessel boiling below 100 °C, a pour running, stopping and running dry; the tray's spill counts
  what condenses in it as no spill.
- §13.6: the debug panel gives a vessel's pressure and its pour as a pour, and what a signal part is
  doing (a controller's trial, gains, error, integral, level).
- §13.1: the stopper carried onto a neck; a bottle's cap button; the readout's pressure; the
  notice part's and the writer's editors; the cabinet's shelves fit the bench.

## 0.28.0 (2026-11-22, Stage 27)

- §6, §13: **pouring is a control**: a vessel in a pouring position over another pours down a drain
  with a rate. Held (`hold`, `pour {rate}`): its tilt's share of the vessel's rate, its solids too at
  the full tilt; a script's `pour {ml | all}` waits it out and decants. Placed (`invert`, `cap`):
  upside down over another, held by a stand, its cap an orifice under its head of liquid
  (Torricelli, Cd 0.61, held to the law), a control rigged by parts and followed by controllers.
  Goldens re-recorded with the user's approval (the pours take their time; the results unchanged).
- §6: a drain may have a rate, and carry solids; a solution poured past a brim spills exactly its
  excess (the overflow took a share of the liquid's volume alone, and left the vessel under-full).
- §13.1: **an item is carried**: a click picks it up, a click puts it down; over a vessel the left
  button pours while held, the right button opens the full menu (upside down, with a cap); the right
  button on an item chooses it; dragging is for wires, sensing, sliders and rectangles.
- §12.3: a vessel set upside down is drawn so, held to the 3D truth; a pour's stream; supports that
  come with the glassware (a gauze over a tripod; a retort stand and a clamp).
- §13: a balloon or a condenser seals a neck, not a beaker's mouth (adjacency, by the mouth).
- Open: a held pour drawn tilted (the renderer reading a part-turned body).

## 0.27.0 (2026-11-22, Stage 26)

- §13.3: **sensing, drawn and guided**: a monitor senses one item, by a dashed line from its sensing
  port, at its foot, onto a vessel, a balloon or a burner (`sense`, `unsense`); its settings open only
  then, in steps of what the item has now: the kind (a material, the vessel, other), the material, the
  measure, then the comparison. A material's amount (mol), a vessel's total mass and its solids are
  quantities now. The tutorial teaches it (36 steps).
- §13.3: **controllers**: a part that holds what it senses at a target, by a level from 0 to 1 its rigs
  follow (a burner's valve to it, a vessel's stirring by PWM); the player sets the target and a speed
  (gentle, normal, fast); it tunes itself by trying what it controls on two copies of the lab, fits the
  response, and takes SIMC's PI gains (Skogestad 2003, held to its published margins), with no wind-up.
  §18: G3 (its level), G4 (its PWM). Water in the flask held at 60 C within a degree at every speed.
- §12.3: a square of the screen lists fifteen bodies, not seven: two signal parts side by side were
  half hidden; a dashed line is one body.
- §12.3: **everything behind a held vessel is seen through it**: the GPU read six of a stack's
  bodies, so behind a held vessel only the last painted part showed (the user: "only one is ever
  visible"); now twelve, on the CPU and the GPU alike, the largest kept first where more stand behind.
- §12.3: **a stirred suspension is in its vessel's shape**: its haze was the vessel's rectangle taken
  as a cylinder, so in a conical flask the stirred copper oxide was a grey rectangle past the cone's
  sides; it is now along each ray's own path through the liquid, as the liquid's colour is.
- **A solution holds no solid**: the solids a vessel shows were what is condensed less what is liquid,
  which counted a solute's volume as a heap (a triangle in the acid's bottle); the view now gives its
  solids' own volume (`ItemView::solid_ml`), which the pass and the "solids" quantity read.
- A goal's value typed in the editor no longer reads past a valve's per cents (a crash, once the
  editor's draft grew).
- Open: a material's volume, a vessel's pressure; a controller tuned again as what it controls changes.

## 0.26.0 (2026-11-21, Stage 25)

- §12.3: **a shaped vessel's rows read between two knots**, each along the row's own outline, the light
  through each mixed by the share of the way: lines seen through a cone curve smoothly (the bands of
  four rows that jogged are gone). Knots refined in the rims' measure, at most 96, cropped to their
  outlines, made before the game runs; maps hold each ray's drop.
- **No maps made in play**: a glassware vessel's tables made ahead are found wherever it stands (its
  axis a whole pixel, exactly), and are made for the shelf's and the outbox's sizes too: placing a
  vessel cost up to 742 ms, now about 5. Maps lie where they were first put; the GPU is sent only what
  was added (`cg_optics.maps_changed_from`): lifting a vessel again sends nothing.
- **No box around vessels**: the room and the bodies are one picture. The optical pass shows the wall
  wherever no body is, so a window of any size scales them as one (the room was drawn sharp at the
  window's pixels, the pass stretched); and the wall is on the pixels the host paints (each shape on
  the pixels whose centres it covers, an outline centred on its edges).
- Open, documented: a held vessel over a shaped one shows steps in what is behind (the stacks' bands).
- Open, documented (docs/TDD_25_UPDOWN.md): coloured specks along vessels' floors and corners (maps of
  one piece in wavelength), and bending up and down in the renderer.

## 0.25.0 (2026-11-21, Stage 24)

- §12.3, §13, §20: **vessels in their whole shape**: glassware made to its standard (the low-form
  beaker, ISO 3819; the conical flask, ISO 1773; the screw-neck bottle, ISO 4796-1), its profile of
  lines and arcs read by the lab's capacity (each cell holds its shape's capacity to the brim: goldens
  re-recorded with approval), the liquid's level, the drawn proportions and the tracer (arcs as tori).
  The condenser stays as it was, until a condenser is made to its standard.
- §12.3: **the truth in three dimensions**, every body through the general tracer.
- §12.3: **a map for each band of a shaped vessel's rows**, read along each row's own outline near the
  rims (smooth outlines), made before the game runs (`chem_tool maps`, in `make native`). Rays through
  curved rows are taken as level in the renderer: bending up and down is Stage 25's.

- **Every number in `data/` has a known origin** (`data/sources.json`, ctest `data_sources` with
  its self-test): measured, with the tests that hold it to its source and its row in
  `docs/DATA_SOURCES.md`; calibrated, with why; or the game's design. A value with no entry, a
  named test or row that does not exist, or an entry that matches nothing fails the gate.
- **The audit's new checks**: the species table read back against its cited rows; molar masses
  against CIAAW's atomic weights (now documented); molar volumes against the cited densities; the
  apparent molar volumes against their densities; the hydrates' dissociation pressures against
  NBS and Cotti et al.; malachite's activation energy in Seguin's range; three more of the CRC's
  activity coefficients; water's absorption at 755–780 nm (Kou et al.); every glass vessel of
  every bench at ISO 3819's wall. The bench's calibrated equipment is documented.

## 0.24.0 (2026-11-21, Stage 23)

- §12: **measured colours**: copper sulfate solution's absorption from NBS Circular 484 (1949),
  malachite's reflectance from the USGS spectral library (GDS801).
- §7: **a surface reaction is two steps in series**: the reaction at the surface (with an order
  for its driver) and transport through the liquid, `(Sh D / d)(C − C_eq) / ν`, `C_eq` found from
  the affinity itself. Stirring raises transport alone, no longer every surface rate.
  - Ions' diffusion coefficients (Li and Gregory 1974), scaled as T / η by water's viscosity
    (IAPWS 2008); Nernst–Hartley for the salt and the acid.
- §7, §9, §20: **every rate measured**: malachite (Koga 2021), the oxide in acid (Majima 1980,
  second-hand, flagged low), the pentahydrate's growth (Tanimoto 1963) and nucleation (fitted to
  Sheng 2012's induction times, a lower bound), the dehydrations (Cheng 2019, Yu 2007).
  - The oxide is controlled at its surface: stirring hardly speeds it; warmth does (69 kJ/mol).
  - Crystals start rarely and grow by diffusion: the demo's crop is about 1,150 crystals of 1.9 mm
    after two hours near room temperature (a million of 0.2 mm in fifteen minutes before).
- **Fetched data is held to its source**: every measured or fitted value has a gate test at its
  source's own conditions (the kinetics, the transport, the first crystal inside Sheng's induction
  times; NBS's absorbancies and USGS's reflectances read back through the model's spectra).

## 0.23.0 (2026-11-21, Stage 22)

Signed off by the user on 2026-11-21 ("Approved, proceed").

- §12.3: **everything that takes space is physical.** A burner and its flame, a condenser's outlet,
  a signal part on the bench (its face, its lamp, its port; a timer's strip of time left), wires
  and rigs are bodies of the optical pass: bent, tinted and seen through what is held, as a vessel
  is. Three shapes: the slab and the bar (opaque, lit by the room) and the cone of glowing gas (a
  flame emits along its path and absorbs nothing), of calibrated surfaces and emitters
  (`data/optics/media.json`), shared by set.
  - No text on the bench but for what is chosen; a part is known by its kind's colour, its state
    by its lamp.
  - The scene holds 256 bodies (16 before); the screen in squares of 40 px lists the bodies a pixel
    looks at.
  - At an opaque thing's edge the wall is read where it is uncovered; behind what bends nothing the
    wall itself is seen, not a flat backdrop.
- §13.1: **an item's controls are not on the bench**: a burner's valve and a vessel's stirring are in
  the readout's column for the item chosen; a rig ends on the item itself.
- §18: O2 counts what bodies emit; the truth reads the drawn wall exactly over its samples.
- A GPU bug fixed: a pixel covered again by content it had shown before stayed blank.
- The gates: a ctest entry a test file, the reference's heavy loops on threads, sparse samples and
  -O2 under the sanitizers. The closing gate 37 min -> under 3 min.

## 0.22.0 (2026-11-20, Stage 21)

Signed off by the user on 2026-11-20 ("Looks good! Approved, proceed").

- §12.3: layers of refraction. What the player carries is a layer of its own, seen in front of
  what stands, and what stands is seen through it.
  - **One world, in pixels.** The wall stands 284 px behind the bench's plane for every body (it
    was 20 cm at each body's own scale); what is held stands 120 px nearer the eye. Up to six
    layers.
  - **The chain.** A round vessel's map answers a ray from anywhere, by its distance from the
    axis: a ray is followed layer by layer through the bodies' maps, with no tracing. Against
    both bodies traced together it lands within 1e-8 of a pixel.
  - **The stacks.** A held vessel's rays are followed on the CPU into a table (in bands of rows,
    at the spectrum's four nodes), which the pass reads as it reads a map. Each body is read
    where the rays cross it: its liquid along their own chords, its haze, its heap, its surfaces.
  - **Two passes on the GPU.** The pass over the screen holds one vessel's reading alone; a
    second, over the rectangles of what is held or is a prism, holds the rest.
  - **Glow is a light in the pass**: each body's glow at 1 nm, bent and absorbed by what is in
    front of it. Nothing is added to a pixel outside its history.
- §12.3: **no outline is drawn.** A vessel is its glass and what it holds; a line drawn over the
  pass is not bent by what is held before it. The line at a liquid's surface likewise.
- §12.3: **a vessel's floor** is glass all through (`floor_mm`, calibrated: 2.6 mm at 250 mL), a
  third core of its map; what the vessel holds rests on it.
- §18: `O5`, `O6`, `O7` and `O8` through layers. The O8 check's own truth finds images thinner
  than its scan.
- §19: a restarting pass 1.64 ms with nothing held (1.77 before the stage) and 9.6 ms with a
  vessel held; a settled pass nothing; following a carried vessel's rays 1.4 ms a frame on the
  CPU. Following rays in the pass cost 344 ms a frame: per-ray arrays are slow on the GPU.
- §20: a ray is not followed into a neighbour on its own layer; a body that is not round is read
  in a stack as seen straight on; a thin line seen only in a stack's rims keeps its light to 3%;
  what the screen still draws over the pass (the burner, signal parts, wires) is not bent.
- *PLANNED:* everything that takes space is a body of the optical pass, and an item's controls
  leave the grid for a panel of actions (Stage 22; §12.3, §13.1); a vessel's whole shape (lip,
  spout, flasks); a liquid's surface as a shape (meniscus, a stirred vortex, sloshing; §11).

## 0.21.0 (2026-11-20, Stage 20)

Signed off by the user on 2026-11-20 ("Approved, proceed").

- §12.3: a pixel is the light of all its rays, so a thin line on the wall seen through glass is
  never lost between two pixels.
  - **A general tracer, on the CPU.** A body is a list of surface patches (a quadric or a plane,
    the medium on each side); rays are 3D. The cylinder and the prism are data; spheres and
    cones later are more data.
  - **A refraction map for each body**, traced once: where a ray across the body lands at each
    wavelength, what its surfaces pass, its chord. Four samples a pixel, on the screen's own
    quarter pixels; cubic pieces in wavelength (a vessel's whole spectrum is one piece).
  - **The wall as a table** with exact integrals: no limit on drawn shapes, overlaps exact.
  - **The pixel pass traces nothing.** It reads maps and integrates the wall exactly over each
    part of the pixel's footprint and over a band's sweep of wavelengths. The search for cuts at
    wall edges and the random place in the pixel are gone.
  - **One light, two readings:** a compact one for maps of one piece (every vessel), the general
    one for the rest (a prism); a test holds them to the same light.
- §12.3: **real glass.** Each vessel's wall has a thickness of its own (`wall_mm`: ISO 3819's
  least wall for a beaker of its capacity), apart from its mass, which is its heat's. Before, the
  mass spread over the side and floor made walls two to three times too thick.
- §18:
  - `O7`: bending makes no brightness (the radiance theorem).
  - `O8`: a thin line keeps its light, wherever it lands.
  - `O5` restated: where every index is 1, a pixel is the average of its straight rays.
  - The truth is independent of the renderer: sub-pixel rays through its own tracer, the wall
    read from the shapes themselves.
- §19: a restarting pass costs 1.77 ms, against 1.07 ms before (accepted by the user); `make
  screenshots` takes 34 s, against 69 s. The cost is read between 8 and 24 extra passes.
- §20: what a map interpolates, four parts a pixel at most, a route's change read at each side's
  own ray, one thickness of glass all round.
- §12.3: layers of refraction (what the player holds, shown in front of what stands on the bench,
  with refraction and every spectral effect; baths; up to six) are *PLANNED* for Stage 21.
- `make pass-cost`: the optical pass's cost alone.

## 0.20.0 (2026-11-19, Stage 19)

Signed off by the user on 2026-11-19 ("Approved, proceed").

- §4.6, §10: concentrated solutions.
  - **Activities from ions.** A dissolved species names its ions (`data/species.json`); its
    activity is `Σ ν_j ln(m_j γ_j)`, the solvent's `ln x − φ n/n_liquid`.
  - **One excess function.** `γ_j` and `φ` are the exact derivatives of Pitzer's excess Gibbs
    energy, with its parameters at 25 °C (`data/solutions.json`): CuSO₄ from Pitzer and Mayorga
    (1974), the acid fitted as fully dissociated to Staples (1981).
  - **No heat of dilution.** The excess is all entropy, so the temperature and conservation are
    untouched.
  - **Volumes.** A dissolved species takes its apparent molar volume.
- §9: the four forms of the salt.
  - Each crystallises from the solution by the surface law with nucleation.
  - The hydrates lose water in three first-order steps (calibrated at their thermogravimetric
    peaks). The one-step calcination is gone.
  - The pentahydrate gives way to the trihydrate under its solution at 93.2 °C (measured 95.9).
- §7: the surface law's driver is its molality.
- CuSO₄(aq) is refitted (`Hf`, `S°`, `Cp`) to the CRC's solubility, within 2.6 % from 0 to 100 °C.
  CuSO₄'s published C^φ is left out: extrapolated, it turned the water's activity back up beyond
  65 mol/kg, which a debug build caught as P1 in a flask boiled nearly dry.
  The trihydrate and the monohydrate are verified (NBS 1982) and have calibrated colours.
- §18:
  - K1 gains the electrolyte oracles.
  - P1's rounding bound counts a minor gas: the steam over a cold condenser drawing dry air
    failed it, latent since Stage 5.
- §17: the demo closes the valve at 12 g of water, not 10. At 10 g the boiling liquor is past the
  trihydrate's saturation.

## 0.19.0 (2026-11-18, Stage 18)

Signed off by the user on 2026-11-18 ("Approved, proceed").

- §13.6 added: the debug panel.
  - **The core** keeps the last step's flows by process (`Simulation::flows`): each edge's energy
    and mass by reaction, heat, drain, settling and overflow, and each cell's extent of every
    reaction. They are the ledger's sums, whether the step was checked or not, at no measurable
    cost (4.40 us a step against 4.42).
  - **The lab** (`Lab::debug`) tells an item from the inside: its temperature and heat capacity;
    each species' amount, mole fraction in its mixture, molality and activity; its flows in the
    last step; each reaction that names what it holds, with why it happens (`explain` in
    `data/reactions.json`), its rate and affinity, and what limits it.
  - **What limits a reaction:** at equilibrium; used up; no rate law; held at its equilibrium; running
    backwards; too cold, with the temperature it is fast from, or its half-life; its surface,
    driver and stirring; the supersaturation and the crystals starting or growing.
  - **The screen:** "debug" by the clock opens the panel for the item selected, with "step" (one
    step), "export" (the save, written by the Godot host to `user://saves/`) and scrolling.
- §14: `cg_ui_take_export`.

## 0.18.0 (2026-11-18, Stage 17)

Signed off by the user on 2026-11-18 ("Approved, proceed").

- §13.5 added: goals on the outbox.
  - **Slots:** the outbox is six slots, one item to a slot; `submit {item, slot}`, or a drop onto
    a slot. With no slot, the first free one without a goal, so the sessions are unchanged.
  - **Goals:** a name and terms on what is handed in to a slot, met live. The bench's are the
    game's and locked: the interactive bench has three (CO₂ in the balloon, pure water in the
    beaker, 99.9 % pure crystals). The player makes, changes and takes off their own with `goal`
    and `ungoal`, or in the screen's goal editor.
  - **Read by everything else:** met and no longer met are notices (an event, a warning); a
    monitor reads a goal's `met`; a notice part hears one goal by its id; conditions read `goal`,
    `goals_met` and an item's `slot`.
  - **Saving:** saved and loaded, not digested; the sessions' records unchanged.
- §13.2: the tutorial hands each item in onto its goal's slot, and its goal is the game goals met.
  Its hand-in failures stay: what is handed in cannot be taken back.
- §13.3: a notice part or a writer may name a goal.
- A slot shows its goal's state at a glance: met (a green band, border and "met"), falling short
  (amber, "not met"), or open.

## 0.17.0 (2026-11-18, Stage 16)

Signed off by the user on 2026-11-18 ("LGTM, approved, proceed").

- §13.4 added: notices in levels (detail, event, warning, danger).
  - **What the lab notices:** reactions starting and stopping, at the level its data gives
    (`data/reactions.json`: `notice`); what appears and is used up, not what a hand moved;
    boiling and boiling dry; a balloon 80 % full; spills into the tray.
  - **At once:** bursts, failed invariants, timers at zero, rigs acting, alarms ringing.
  - **Saving:** saved and loaded, not digested; the sessions' records unchanged.
  - **The notice part** hears them, at a level, about an item.
  - **The writer** writes the player's own notice, at a level, when its input turns on: with
    notice parts, the notices are a bus. The screen now treats notice parts as parts (it drew
    them as equipment), and a wire dropped on one goes into its input.
  - **On the screen:** the newest beside the clock; a panel with a switch per level, details
    silenced at first.
- §4/§7 (the core): the simulation tallies how far each reaction with a rate law ran in each cell
  (`Simulation::tally`), for the notices; not state.

## 0.16.0 (2026-11-17, Stage 15)

Signed off by the user on 2026-11-17 ("Approved, proceed").

- §13: drains are removable.
  - A drain comes off when either of its vessels is placed elsewhere, moved apart from the other,
    stowed or handed in. Moved together, the two stay joined.
  - A condenser with a beaker under its outlet moves freely, and a beaker handed in is no longer
    fed by the outlet.
  - The screen's softened refusal of moving such a condenser is gone; the tutorial's step says
    the outlet stops dripping.
- The demo session's record, re-recorded with the user's approval: from the beaker's hand-in
  (command 23), one step to a boundary (2545.0 s → 2545.1 s) and the drain closed. Every measured
  result is unchanged (the beaker's 40.868202 g of water included).

## 0.15.0 (2026-11-17, Stage 14)

Signed off by the user on 2026-11-17 ("Approved, proceed").

- §13.3: circuits.
  - **Making one:** a selection's signal parts, circuits included, collapse into one compact part
    on the free square nearest them (`circuit`), keeping their layout inside.
  - **Signals:** what a circuit holds signals as it would out of it, with the same digest, step
    for step.
  - **Working inside:** parts made (`part ... in`) and placed in it; moved and scrapped with it.
  - **Giving back:** `uncircuit` returns its parts to the bench where they fit.
  - **Nesting:** to any depth.
  - **On the screen:** "create circuit" in the drawer; a circuit's square with its lamp; an open
    circuit's panel to work in, with "up" and "close"; "open" and "give back" in the readout.
- The Godot suite's frame test allows the step the engine's own earlier frames may leave owing (a
  carried fraction just under one adds up to 61): a flake of the commit gate, seen once.

## 0.14.0 (2026-11-17, Stage 13)

Signed off by the user on 2026-11-17 ("Very good, approved, proceed").

- §13.3 added: signals.
  - **Parts:** timers, monitors and alarms on the bench, out of an unlimited drawer.
  - **Wiring:** parts are wired to each other (inputs in parallel are OR, a chain is AND, no input
    is free) and rigged to the lab's controls: a vessel's stirring, a burner's valve, a timer's
    reset.
  - **Evaluation:** every step, all at once, loops included; every link takes a step.
  - **Rigs:** they set a control on their source's turning on and off, or on any change. The last
    event wins, the player's hand included.
  - **Alarms:** an alarm stops the clock in the step it rang, and shows what set it off.
  - **In the lab:** signals are saved, loaded and digested. Commands: `part`, `scrap`, `set`,
    `wire`, `unwire`, `rig`, `unrig`, `reset`, `ack`, `wait_until {rings}`. §18: G1, G2.
- §13: the bench is a grid of squares (`chem-bench/2`, 28 × 15). Items stand on footprints by kind
  and volume, and `chem-bench/1` still reads. `move` moves several things together, all or none.
  The demo session's record is unchanged.
- §13.1: the selection: a click, Shift/Ctrl/Cmd, a rectangle, Escape; a selection carried
  together. The drawer stands beside the outbox; the part editor; a vessel's stir button at its
  foot. Pointer modifiers through `cg_ui_pointer`; `cg_ui_signals`.
- §13.2:
  - conditions are the shared module's;
  - purity (a species' share) and a balloon's fill are quantities;
  - checks may compare any quantity, and read parts, wires, rigs and the part editor;
  - the tutorial teaches a monitor rigged to the burner and wired to an alarm (35 steps).
- §13.2: under a tutorial, every editor gesture and key is the step's own, and "set" is refused
  unless the step's checks would then hold: a monitor or a rig cannot be set wrong. In the
  editor the pointer outlines the first gesture not yet done: a value box until it holds the
  step's value, and only then "set".
- The screen's timers of the first draft of this stage are gone, never released.

## 0.13.0 (2026-11-17, Stage 12)

Signed off by the user on 2026-11-17 ("Works perfectly! Approved, proceed").

- §17: the demo checked end to end with the final renderer, headless, through the screen and on the
  GPU; its measured results unchanged.
- §13.2 added: the tutorial: the demo in 28 steps, each with what to do, why, and checks read from
  the lab; failures that end a run until a reset; the goal, §17's "done when"; the card above the
  readout and a pointer at the next gesture. §14: `cg_ui_tutor`, `cg_ui_tutorial`.
- §13.2: a running tutorial takes only its step's gestures, and holds the clock while it asks
  for one; its steps without gestures wait on the lab.
- §13.1: a drop lands only on what stands on the bench: never on what is in the cabinet or
  handed in (a beaker dropped into the outbox over the balloon was refused, "takes nothing").
- §6: a rigid cell's excess gas is reckoned by the same arithmetic as T1's (gas + condensed −
  volume). Reckoned as gas − (volume − condensed), an idle vessel full to the last bit could
  expel a quantum T1 judged it had no excess for: an invariant failure after five hours of lab
  time, found by the tutorial played at a person's pace. The sessions' records are unchanged.
- §13.1: a condenser dragged off its flask while a beaker stands under its outlet stays beside the
  flask, without a refusal shown for the move along the bench.

## 0.12.0 (2026-11-17, Stage 11)

Signed off by the user on 2026-11-17 ("Looks very good, approved, proceed").


- §12.3: refraction and Fresnel built: a vessel is a glass cylinder of its wall's mass; water's
  and glass's indices as spectra at 1 nm (Daimon and Masumura; Schott's BOROFLOAT 33); the ray's
  turn, where it meets the wall 20 cm behind, and its chord through the liquid, exact for
  concentric cylinders, at each point's wavelength; Fresnel at each surface, what is turned away
  showing the room in front; the bench's drawing (the draw list's first part) carried as flat
  greys a bent ray lands on.
- §18: O5 (indices of 1 change nothing) and O6 (Fresnel loses no light) added; O1 and O2 restated
  for spectra and for the room in front.
- §19: the pass's cost remeasured (0.1 ms settled, 0.95 ms with every history starting); Stage
  10's 1.9 and 11 ms withdrawn (a busy machine).
- §20: what does not bend, and the calibrated room, declared.
- §12.2 item 6: a pixel's bands cut where its light is known to jump in wavelength (a bent view
  crossing a drawn edge, a change of route through the glass, a narrow absorption line); the
  content key holds coverage and the geometry of the glass a view crosses. The false positives
  and negatives measured with and without the cuts (`chem_tool study frames`), and on the scene
  test replayed with a refracting ball.
- §12.3: the prism demo: flint glass (N-SF11) traced through flat faces, a slit of white light,
  a dark room.

## 0.11.0 (2026-11-17, Stage 10)

The revision, signed off by the user on 2026-11-17 ("LGTM, approved, proceed"):

- §12: the full design restated around spectral textures: every distribution carried in the same
  wavelength bands, which may follow the scene; refraction re-evaluates the scene behind in the
  same pass, with the index a texture; fluorescence a matrix between bands; the probe at 1 nm on
  the CPU; pure water's absorption and scattering.
- §12.1 added: spectral textures (channels mixed by constant, gradient, image or live weights) and
  effects (absorb, reflect, emit, light, scatter, fluoresce, refract) assigned apart from the
  format; layered objects; the printed picture (CMYK) as the worked example.
- §12.2 (was §12.1): spectral samples are bands; their cuts fixed or adapted to the scene; the
  measurement moved to what the screen shows, judged by the eye metric fitted to the user's blind
  marks, over random spectra of eleven families; the rival representations measured and why each
  was taken or not; the band decision planned.
- §12.3 (was §12.2): the demo's optical pass, unchanged.
- §12, §12.2: the representation decided by the user's blind tests (rounds 4 to 6): each light's
  energy in equal bands weighted by the display's curves, one point per band moved every frame,
  each pixel's history started again when its content changes; the eagerness map planned as the
  way a frame's budget of points is shared out. §12.1: a channel has a line list beside its 1 nm
  continuum. §12: colours no display has are mapped keeping lightness and hue (OKLCh), onto the
  display's own gamut; refraction disperses by each point's own index; fluorescence re-emits as a
  light of its own.
- §12.2: the eagerness map replaced after its false positives and negatives were measured on a
  replay of the scene test: a pixel's history is kept by an exact content key and a fixed estimate
  (8 bands at their middles), holding what the moving points add to it; points by need (the
  pixel's own noise on the eye metric, an expected error of 2, 64 for a fresh pixel, none once
  done after 4 frames and 128 points, never fewer than 16 in a frame); the budget a ceiling.
  Round 8's blind scene test: as good as or better than 16 points everywhere at a twelfth of the
  work. The measured table added.
- Built (§12, §12.2, §12.3, §14): each light's energy table; absorbers' narrow lines; pure water as
  measured (`data/optics/water.csv`); the eye metric, OKLCh gamut mapping onto sRGB; the scene as
  spectra at 1 nm; one per-pixel source as the Godot host's compute shader and the C++ reference,
  each pixel's state on the GPU. `cg_optics` gains the spectra, lines and light table; the Godot
  host's pass is a compute shader shown by a `TextureRect`, with a budget property.
- §18: O3 restated over 1,500 random spectra of twelve families on the eye metric; O4 restated as
  the GPU's settled picture against the truth on the eye metric. §19: the pass's cost measured.
  §20: water's scattering as loss only; gamut mapping onto sRGB; the room's the only light, a
  glow added outside the history.

### Stage 10's first build (2026-11-16), superseded by the revision where they differ

- §12: the pipeline restated around one table; §12.1 with the measurement and its decision: 24
  bands, each an equal share of what the eye sees, worst ΔE₀₀ 0.80 and mean 0.19 over the demo's
  110 colours; §12.2 added: the demo's optical pass (the lit wall, bodies of revolution with real
  path lengths, liquids, heaps, suspensions, glow, the balloon's rubber, coverage, the table, the
  shared shader source and its reference build).
- §13.1: drawing is in three layers; the bench is a lit wall; a liquid's surface is a drawn line.
- §14: the optical pass through the C API; the host's shader pass.
- §18: O1, O2, O3 and O4 implemented and restated as built; UX4 tested.
- §19: the optical pass measured at 0.21 ms.
- §20: the optics' declared simplifications.

## 0.10.0 (2026-11-16, Stage 9)

- §13.1 added: the screen, engine-free: its layout, its gestures and the commands they become,
  the clock, the invariants shown, the readout, flat drawing.
- §13: a burner goes under a vessel straight from the cabinet.
- §14: the screen through the C API; the Godot host.
- §18: UX7 (the demo is playable with the pointer alone).

## 0.9.0 (2026-11-16, Stage 8)

- §6: overflow into a world's spill cell; with one, a drain is not limited by what fits below.
- §13: places (cabinet, bench grid, on, under, outbox) and the `place` and `stow` commands;
  equipment is used on the bench; `submit` lifts a vessel off its burner; a balloon's capacity
  and bursting; events; save and load; a pour leaves a step in progress.
- §18: D2 implemented; V2 with the spill cell.
- §19: the step cost after caching, and with Stage 8's additions.
- **The demo's golden record changed** (`bench/sessions/demo.jsonl`): the bench gained its tray
  (one more cell, 300 g of glass), and handing in the flask now takes one step to lift it off
  the burner. Every measured result of the three items handed in is identical to Stage 7's.

## 0.8.0 (2026-11-16, Stage 7)

- §13 rewritten around what is built: the bench as data, the twelve commands, refusals, reports,
  the digest, sessions and their records. The full design's remaining parts are listed.
- §14: the lab through the C API; `chem_tool run` and `bench`.
- §17 rewritten with the measured run: every number there is what the demo session produces.
- §18: D1, D4, R1 and L1 implemented; UX2, UX3 and UX5 tested. L1 states its one exception (a
  command that changes connections first reaches a step boundary).
- §19: the demo's measured step cost.
- §4.2 (code): an edge may be added during a step; a solid's particles move with it.

## 0.7.0 (2026-11-16, Stage 6)

- §4.6: activities of solvent and dissolved species. The solvent's is `−n_dissolved/n_liquid`,
  not the mole fraction of the earlier draft, which is inconsistent with the solutes' and let
  entropy fall. A solute needs a solvent (X2).
- §7: the surface law, its exact step, the driver, stirring.
- §9: particles, nucleation, the derived crystal size; the demo subset rewritten: one-step
  dehydration (the lower hydrates' data is not verified), neutral solutes, no solute volume.
- §18: X1 restated for particles; X2 added; the solubility oracle.
- §20: seven simplifications declared, among them one that is wrong in sign: left-over acid
  raises the salt's solubility in this model and lowers it in reality.
- Data: the pentahydrate and the sulfate ion verified; CuSO₄(aq) fitted to the handbook's
  solubility; four rate constants calibrated and labelled so.

## 0.6.0 (2026-11-16, Stage 5)

- §4.5: the step's order restated: rate reactions, heat, drains, then settling (fast equilibria
  and volumes together, last).
- §6: drains; settling takes a cell's equilibria again after it draws gas; a starved cell is now
  also one whose fast reaction outruns eight fillings a step; a cell is never left over-full.
- §8: the equilibrium law and its search; what follows from it.
- §18: P1 and V2 implemented. P1's tolerance restated: it was "a few quanta of the reaction",
  which does not bound the rounding of gas moved after the equilibrium is taken.
- §20: four simplifications declared (ideal steam: water boils at 100.44 °C; no nucleation
  barrier; instantaneous drains; no overflow yet).

## 0.5.0 (2026-11-15, Stage 4)

- §4.1: wall species; molar volumes derived from densities.
- §6 demo subset written out: elastic and rigid cells, the tree, expelling and drawing, the
  enthalpy carried, the sealing rule and its refusal, starved cells.
- §18: V1 and V3 implemented; T1 extended to gas; V2 moved to Stage 5 (it is about liquids).
- §20: four simplifications declared (no partial vacuum, no gas diffusion, air as N₂ and O₂,
  walls at their contents' temperature).
- Data: densities of water, CuO, malachite and CuSO₄ verified; latex added as the balloon's wall.

## 0.4.0 (2026-11-15, Stage 3)

- §4.5 rewritten: processes are applied in sequence, each from the state the last one left, each
  capped at its own equilibrium. The earlier design (every rate from one frozen state, competing
  processes scaled together) is dropped, with the reason. Heat conduction is no longer an
  exception; it is the rule.
- §4.6: activities defined (gases now, solutes in Stage 6); the affinity factor made symmetric
  and bounded, so a reverse rate cannot diverge.
- §7: the first-order law and its exact step; a reaction needs thermodynamic data for every
  species it names.
- §18: T1 extended to reactions; D3 at chemical equilibrium; M1, M2, M3 and the malachite K1
  oracle implemented.
- §20: three simplifications declared (calibrated kinetics, the reverse rate's form, sequential
  application).
- Data: malachite verified (Richardson and Brown 1974; Kiseleva et al. 1992).

## 0.3.0 (2026-11-15, Stage 2)

- §3: the core's own `exp` and `log` implemented and pinned; the per-step range limit stated.
- §4.2: reservoirs are energy accounts at a fixed temperature, holding no matter; a world has
  temperatures when built with one, and then every cell must have a temperature.
- §4.5: heat conduction is relaxed pairwise in edge order, the declared exception to
  frozen-state evaluation.
- §5: the exact two-body relaxation and its quantisation rule (no overshoot, static at rest).
- §18: T1, T2, T3, S1, D3 and the first K1 oracle implemented; T2's tolerance restated as the
  rounding bound of its own sum (was a guess); UX6 tested.
- Data: thermodynamic values for water, steam, CO₂, N₂, O₂, CuO, CuSO₄ and glass verified against
  the NIST Chemistry WebBook and ISO 3585; the other species have none yet and cannot be in a
  cell with a temperature.

## 0.2.0 (2026-11-15, Stage 1)

- §4.1–§4.3 implemented: species with atoms and molar mass derived from the formula, cells that
  store integer amounts and energy, edges with phase filters, the two primitives, refusals, the
  ledger.
- §4.2: matter and energy enter a world only as initial conditions; totals that do not fit the
  integer range are refused at build; the topology changes at a step boundary only.
- §4.3: a `Reaction` cannot be constructed unbalanced; unbalanced data fails the build.
- §18: C1–C7 implemented; C8 (a transform's change is balanced) and L0 (a refused call changes
  nothing) added; S1 moved to Stage 2 (Stage 1 has no floating-point state).

## 0.1.0 (2026-11-15, Stage 0)

- First specification: principles, numeric conventions, the conservation kernel, every system in
  full with its demo subset, the 3-stage demo, the invariant catalogue, declared simplifications.
- Implemented: the build identity and the error and log plumbing (§14).
