# TDD 1475: every known wrong in one registry, with the user's word and an owner

QA, the findings ledger's Q-3 (the Inbox, 2026-12-25: "Build `make known-wrongs` and the lint: every WARN or may_fail
names an inbox request or a ledger id ... each known-wrong is also an open ledger row with an owner"). Tooling, test
comments and one report's wording; no limit moves, no test is loosened, no record moves. Stacked on Stage 1449, which
holds three of them again first.

## What a known wrong is

A test case that prints a limit and does not hold it, or holds a looser one than written. Four forms, all found by
`tools/known_wrongs.py`:

| Form | Kind |
|---|---|
| a doctest `WARN`, `WARN_MESSAGE`, ... | warn |
| a test case marked `doctest::may_fail` | may_fail |
| "known wrong" said in its comments or messages (a point skipped, a figure printed, a reversed check) | said |
| a `known_wrong` list of looser limits | list |

Measured on stage-1449's tree: 26 test cases, 15 ids; with Stage 1275 merged, 25 (flame's sodium drawn yellow is a CHECK again). With Stage 1364 merged (2026-12-26), 26 under 16 ids: `sal_ammoniac_pressure_high` (Chem; the user's q1549, A, relayed by the Inbox 2026-12-25 ~23:40 UTC: "The rest of the questions: Recommendations approved"). With Stage 1491 merged (2026-12-26), 23: the exposure case, flame_brightness's salt-at-its-middle case and potassium's lilac are CHECKs again (their rows dropped at the merge). With Stage 779 merged (2026-12-26), 27 under 18 ids: `picture_waits_turn` (work, two cases), `wet_powders` (Screen; the user's q509 "B: LGTM", relayed by the Inbox 2026-12-23) and `carried_flask_beams` (kept; Screen, until its Stage 1537; the user's q1598, A, relayed by the Inbox 2026-12-26 09:10 UTC: "Recommendations approved"). Before this stage nothing listed them: the Inbox's list of 13
WARNs and may_fails missed 13 more test cases that say their known wrong in prose.

## The registry and the lint

`native/tests/known_wrongs.json`: a row for each test case that holds one, with its id (a GAME_SPEC §20 id where the
simplification is declared), owner, why, until (what ends it; none: kept) and `decided`, the user's word.

ctest `known_wrongs` (`known_wrongs.py --check`) fails when:
- a test case holds a known wrong and has no row (a new WARN needs the user's word and an owner first);
- a row has no known wrong left in its test case (held again: drop the row);
- the row's kinds are not the test's;
- the test case does not name its id (a reader of the test finds the row);
- `decided` is not the user's word ("the user, YYYY-MM-DD ..."): marking a test known wrong is the user's alone;
- a field is empty, or two rows name one test case.

Its self-test (`known_wrongs_self_test`) fires each of these on a made-up source.

## The ledger

`tools/errors.py` kind `known_wrong`: a row per id of main's registry, with its owner, its tests and what ends it. It is
a wait (it counts with the waits, not the failures) while the user's word stands; it closes when the id's rows are gone.

## The user's word

The user, 2026-12-25 (via the Inbox): recommendations approved, for the 13 of Stage 1449's list:

| Id | Tests | Owner | Until |
|---|---|---|---|
| flame_salt_brightness | flame_brightness (its thermal line); flame's sodium drawn held since Stage 1275 (whitening C), exposure and flame_brightness's middle since Stage 1491, their rows dropped at the merges | Torch | the display's highlight roll-off (request 1193 C) |
| potassium_flame_feed_depth | flame (violet beside red), flame_colours (pairs), flame_names | Torch | kept: "potassium reads purplish: the feed's depth unfitted, by choice (request 1217)" |
| flame_zone_step_split | converge | Torch | T-BURN-14 |
| front_two_cells | front | Chem | kept, in its §20 row's words |
| drop_streak_time_average | drop_body | Screen | a streak drawn as its time average |
| prism_band_temporal_accumulation | footprint, refraction (may_fail, Stage 35) | Screen | Screen sizes the temporal accumulation; one stage for both |

signals (Stage 191, "three monitors cost little") is no known wrong: held where work is counted in instructions; on a
runner's virtual Mac it cannot be measured, and is now reported there by a MESSAGE, not a WARN (the user, the same).

The user, 2026-12-25 (via the Inbox, ~23:40 UTC): recommendations approved, for the 11 more (A-K), all kept:

| Id | Tests | Owner | Words |
|---|---|---|---|
| flame_band_ratios | flame_colours (bands, drawn copper) | Torch | "CaOH and CuOH bands read past 0.02 by their band ratios (Stage 1195); held at 0.023 and 0.021" |
| potassium_lilac_faint | none since Stage 1491 (held; its row dropped at the merge) | Torch | "potassium's lilac too faint beside the burner's blue (Stage 1195)" with q1217, where the user chose "K visible lilac" |
| potassium_chlorate_decomposition_rate | potassium_chlorate | Chem | its §20 row's |
| potassium_chlorate_alone_rate | potassium_chlorate (two) | Chem | its §20 row's (its source contradicts itself) |
| lead_and_tartrate_species | salts_on_demand (two) | Chem | its §20 row's; follow-up: Chem sizes the HCl past 1 N (up to 12 times high) |
| cream_of_tartar_nucleation | tartar | Chem | its §20 row's |
| gentle_pour_copper_on_top | column_lab (three) | Flow | its §20 row's |
| stirred_front_merge | column_lab | Flow | its §20 row's |
| sediment_flat_residue | vortex | Screen | its §20 row's |

A row's `follow_up` is shown by `make known-wrongs` and in its ledger row.

## Comments changed

Ids named where the test did not say them; "awaiting the user" said no more where the user has answered; Stage 1449's
"held again" notes reworded so they are not taken for a known wrong; flame_colours' copper list's comment no longer
names calcium (off the list since Stage 1449).
