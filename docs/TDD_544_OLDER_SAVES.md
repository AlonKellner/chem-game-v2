# TDD 544: an older save opens

GAME_SPEC §13 (Save and load), §18 D2. Found in Stage 508: its one new reaction refused every save made before it. The user,
2026-12-16: "proceed with the older saves stage".

## 1. What refused them

A `chem-save/2` save names its species and its reactions by id (Stage 177). Its lists by species were laid in the lab's
tables by those ids; its lists by reaction were not, so a save whose reactions were not the lab's, in the same order, was
refused. The table has gained reactions in many stages, and each shut out every save before it.

## 2. What a save holds by reaction

| List | What | Where the reaction is new | Where it is gone |
|---|---|---|---|
| `remainders.reaction`, `.nucleation` | what each rated reaction has run under a whole quantum, a cell | 0 | left out: under 1e-12 mol |
| `notices.tally` | what each has run since the notices were last told | 0 | left out |
| `flows.extent` | the last step's extents, which a vessel's boiling and a rate are read from until the next | 0 | left out |
| `laws` | a law a person set, by the reaction's id | none set | left out and told |

No matter, charge or energy is in any of them, so every total is the save's whichever way the tables differ.

## 3. The rules

1. **By id, in any order.** `to_reactions` (`lab_save.cpp`) lays each list's rows in the lab's order.
2. **Told, not refused.** `Lab::load`'s `told` says which reactions were added and which are gone; the screen shows it once as
   the save or the resume point opens, and `chem_tool state SAVE` prints it.
3. **A held species the tables have not is still refused**, by name. Its elements and its charge are not in the save: kept, it
   could not be weighed; left out, the cell would not be neutral. A newer game's tables have every species an older one's had,
   so this is met only by a newer save in an older game.

## 4. Found beside them

- **A circuit's carried charge** is kept under a key whose low part is a half-reaction or a segment, and was laid as if it
  were a species: after a stage that added a species such a save was refused ("carried flows do not match"). It is left as it
  is (`Simulation::carries_species`).
- **A `chem-save/1` save** names no reactions. Its lists by them were read as the lab's own whatever their length, so each
  row past the first was another cell's. They are read where they are as long as the lab's, and begin at nought where not. The digests of
  two checked-in `/1` saves change with it, of the lists' lengths and of one remainder each, under a quantum (1e-12 mol):
  2.6e-8 of one of a reaction's nucleation in the demo's, 0.16 of one of a reaction in the other.

## 5. Tests

- `test_resume.cpp`: an older save and an older resume point open on the screen, which says so; saved again, it does not.
- `test_state.cpp`:
  - the demo near its end saved with reactions taken out of the middle of its lists opens to the same digest and, after 20
    steps more, still has it; what was added is told;
  - its reactions in the opposite order load to the same lab, and nothing is told;
  - a reaction and its law that the tables have not are left out and told, every total kept; a law that is none is refused.

## 6. The saves there are

The 24 saves and resume points exported from the game since 2026-11-27, opened by `chem_tool state` with Stage 508's build and
with this one's:

| | Stage 508 | Now |
|---|---|---|
| Opened | 12 | 22 |
| Refused for their reactions | 10 | 0 |
| Refused for their format | 2 | 2 |

Each that opens saves again and loads to the same digest. The two were exported from a stage's build before it landed, with a
key its landed format has not (Stage 79's piston of 12 numbers, Stage 316's `grains_was`); no landed game wrote either.

**Where a person meets it:** the game keeps where it stands and opens there when it is started again (§13.9). Each stage that
added a reaction lost that place: it was set aside as `resume.json.bad`. One set aside on 2026-12-15 (Le Chatelier's
experiment, its tutorial under way) opens now with its tutorial, says what was added, and runs on.

## Phases

| Phase | What | Status |
|---|---|---|
| 544.1 | The lists matched by id, the tests | Done |
| 544.2 | The screen and `chem_tool state` tell it | Done |
| 544.3 | The gate; the user's sign-off | Done: "Signed off, land and proceed" (2026-12-16) |

## Open

- **A replay from an older game** still says its save loads to another digest: the digest reads every list as it stands on
  the tables. Whether its lab is the same is for the replay's readings to say.
