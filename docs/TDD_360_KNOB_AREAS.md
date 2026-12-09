# Stage 360: the knobs' areas

GAME_SPEC §13.19 (An area of the bench; On the screen); the roadmap's T-KNOB-4 (its last part), R-KNOB-4.

Knobs are set over an area of the bench, so one corner of it can be idealised: a beaker that loses no heat beside one
that does, on one bench. Where no area is set the lab is as it was: every digest, golden record and session.

## The user's choices (2026-12-09)

- **The brush is part of the knob rows that already exist**: the settings for a player, the inspector in author mode.
  An area is saved in the bench, and a published level's rules hold it as they hold its knobs.
- **An area holds a preset, or any set of process knobs.** A model knob in an area (a shadow lab for part of the
  bench) is left for later, with model knobs (T-KNOB-2).
- **How an area looks on the bench**, in the user's words: "faint outline, label and tinted when hovered over the
  outline, tinted while editing".

## 1. The lab

- **`Lab::Impl::areas`**: a rectangle of squares each (`col`, `row`, `w`, `h`), with its own `knobs::Settings`. It is
  saved and digested as `areas` (`.since(360)`) where any exist, and read from a bench's `"areas"`.
- **The resolution** (`knob_on`): the item's own value, then the last area that holds the square under the item's
  footprint's centre and sets the knob, then the bench's, then on.
  - An item with no square of its own takes its host's: `on` (a bag on a mouth), `stands_in` (a vessel in a bath),
    `under` (a burner under a vessel).
  - The fast path stays: with no knobs and no areas, nothing is looked up.
- **A move.** The masks were resolved again only where the world's topology, its edges or a knob changed. A beaker
  carried across an area's edge changes none of these. `knobs_were` now also holds `areas_stood()`, a hash of each
  item's area, so the masks follow at the next step. Knobs read each step (the mouth's exchange, the glass's burst, a
  pour's jet) follow at once, through `knob_on`.
- **The commands** (journalled):
  - `area {at, size, knobs?}` adds an area, listed after the others.
  - `unarea {area}` takes one away.
  - `knob` and `preset` take `area`.
  - Refusals: `area_off_grid`, `area_knobs`, `no_such_area`.
- **What is kept.** An item's or an area's "on" is kept where the bench's knob, or any area's, is off. Over nothing
  off it is none. So an area's "on" is a real patch on an ideal bench, and a later area's or an item's own "on" over
  an area's "off" is its own. A bench knob set on again takes the items' and the areas' "on" with it, unless an area
  holds that knob off. This replaces Stage 269's rule ("an on where the bench's is on too is none"), which an area's
  "off" would have broken. A lab with no areas keeps exactly what it kept before.

## 2. The screen (`src/ui_areas.cpp`)

- **The scope** (`knob_scope`): the settings' and the inspector's knobs are "knobs of" the bench, or of one area.
  - A button steps through them ("area 1 of 2"). "+ an area" makes one, and "remove" takes the scope's area away.
  - An area's row shows its own value, or the bench's, marked "(bench)". A press sets it the other way.
  - The settings send commands (the screen's bench takes the areas, as it takes knobs). The inspector edits the file's
    `areas`.
- **The brush.** It lets go of the settings, and every press and let-go is the brush's until the area is made.
  - A drag over the bench's squares makes an area snapped to them, with both corners in it.
  - A corner pressed and let go in place is in hand, and the next press ends the area. That is D30's twin, so the keys
    make one too: Enter on a square, the arrows, Enter.
  - Esc lets the brush go.
  - It is held in a published level, as the knobs are.
- **Drawn** flat, as an overlay under the items:
  - Each area is a faint outline.
  - Where its outline is hovered (within 6 px), it gets a tint and its label: the preset its knobs off are, else how
    many are off and on, with the first named.
  - It is tinted while its knobs are shown, and as the brush draws it.
- **The heading.** The settings' "this lab's knobs" became "knobs of" beside the scope button. A pair's ideal lab reads
  "the ideal bench".

## 3. Tests

- `test_knob_areas.cpp` (the lab):
  - an area's knobs over the bench's, its beaker held, the one outside cooling;
  - the bench's areas and the command's are one lab;
  - a move across the edge;
  - the order, overlaps, an area's on over the bench's off, a preset in an area;
  - the refusals;
  - save and load mid-run;
  - none left is a lab with none.
- `test_knob_area_screen.cpp` (the screen):
  - the brush at a person's pace from the settings, the area's knob, the hover's label, the journal replayed, a reset,
    "remove";
  - the twin by the pointer and by the keys, and Esc;
  - held in a published challenge;
  - the inspector's area in the file.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | GAME_SPEC §13.19, the roadmap's rows | done |
| 2 | The lab: areas, the resolution, commands, save, schema | done |
| 3 | The screen: scope, brush, drawing | done |
| 4 | Tests, the gate, records unchanged | |
| 5 | The user's look | |

## Open

- A model knob in an area: a shadow lab for part of the bench (T-KNOB-2's model knobs first).
- An area cannot be moved or resized. It is taken away and drawn again.
