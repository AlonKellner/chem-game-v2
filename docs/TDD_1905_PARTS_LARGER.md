# TDD 1905: Parts as large as instruments, and one look

The user, 2026-12-31: "The implementation of parts is quite outdated by now, they look old, they are tiny when compared to the
current sizes of stuff, and they behave differently from other intruments. For example when picked up from the supplies, they
look different from their image, and then they change appearance again when placed. I want parts to occupy a 2x2 square on the
grid, and I want them to be more similar to other instruments and supplies, they should not have unique handling."

## What was wrong

- A part stood on one square of 3.4 cm, beside a beaker of two by three.
- It was drawn four ways: a coloured tile in the supplies and on the bench, a dark square with one letter in the hand
  (`ui_paint.cpp`, `making`), and a panel's box inside an open circuit.

## What it does now

- **Two squares by two** (`PART_SQUARES`, `lab/signals.hpp`), on the bench and inside a circuit; a closed circuit too.
- **One look** (`part_look.hpp`), read by the supplies, the hand, the bench and an open circuit. Look C of the three put to
  the user (q2329): built provisionally on the inbox's word, until the user picks. A is the case without signs, B the case in
  its kind's colour: each a change in that one file and its one caller.
- **A display** on a timer (time left), a monitor (the value it reads), a controller (the value it holds) and a closed circuit (how many parts it has): five places. Dashes
  where there is nothing to show, or where a secret bench hides that value.
- **Old saves** (`Lab::Impl::lay_out_parts`, as a save is loaded). A part that fits stays; one that does not goes to the nearest
  free place, and one notice names them. A circuit's inside is doubled where it is smaller than any made now, or where two
  parts in it meet. There is no new save format: a save whose parts fit is left alone, so loading twice moves nothing.
- A part's place is in no digest (Stage 14), so no session's or lesson's record moves.

## What is not done

- Picking up, putting down and stowing: a part still has its own branch in `Ui::Impl::drop` (`ui_press.cpp`), since it has no
  Item in the lab. What the player sees is the same press and the same drop; one code path is a later step.
- A part cannot be put in Storage, which holds items of the lab only: it goes back to the supplies, as before. So where an old
  save's bench has no free place for a part, it is kept in the trash, where a part keeps its settings, wires and rigs
  (Stage 34, 38); the notice says so, and put back on the bench it is joined again. (The question to the inbox said "Storage".)

## Tests

`test_parts_1905.cpp`: the footprint and its refusals; an old save opened, apart, wires kept, told once, and stable when saved
again; an old circuit doubled, on the bench and out of the trash, and one made now left alone.

Main's tests changed, all for the footprint alone: parts set side by side are set two squares apart (`test_signals`,
`test_notices`, `test_trash`, `test_goals`, `test_sensing`, `test_debug`, `test_a11y_spectra`, `test_tables`, `test_controller`,
`test_centrifuge`, `test_clock`, `test_view`, `test_wall_pixels`); a circuit's inside reads 12 by 8 where it read 6 by 4; the
bench of four squares by one on which a circuit does not fit is eight by two.

## The drawing is the sketch (the user, 2027-01-02)
Of the first built look C: "They look kind of bad, much worse and blocky than the initial suggestion, why?"; "The built parts icons are particularly
bad. Originally they looked smooth, here they look like polygons drawn in mspaint". Why:
- a print draws every stroke as wide as its widest unless told otherwise (`OpticsPrint.own`), so a dot made the lines beside it as fat as itself;
- curves were cut into 12 to 16 straight strokes, and lines had been made bold to pass O20.

Now the sketch's own geometry (`inbox/pictures/p1905/parts.png`, row C): its strokes' widths (`PEN`, 2 of 128), round joins, each arc in as many strokes as leave it
within 0.1 pixel of the true curve at the closest view (16x; less at every other), its case light with a thin dark edge, its plugs brass (out) and grey (in), its
colours fitted to the sketch's sRGB under the lab's light. An open circuit draws the same.

**The digits** (the user: "Are there any 6-segment or 7-segment displays in the game? I do want them somewhere. Perhaps the wired parts?"): `instruments::segments`,
seven segments with pointed ends, slanted, the unlit ones faint behind the lit: lit 13 to 1 on the glass, unlit 1.4 to 1. The parts alone; the balance and the
other instruments draw as they did (`plot_display` is main's).

## What a zoom reads again (view: O20, its limits unchanged)
A tenth closer, at least 90 % of the bodies' pixels must keep their history and at most 30 % of a fresh start's points be read.

| Drawing | kept | read |
|---|---|---|
| the first, bold (taken back) | 90.0 % | 28.1 % |
| the sketch's thin lines | 83.7 % | 33.4 % |
| with the new digits | 82.4 % | 42.4 % |
| **the same, with the rule below** | **97.8 %** | **11.7 %** |

The cost was not the lines'. A view's rest carries each pixel's estimate as the mean of the anchor's pixels about it; at an edge that mean is not the edge, so the drift
rule took a change of content and dropped the history of every pixel on an edge. A thin line is all edge. Yet on a matt surface that nothing bends the estimate is the
picture: nothing was there to find again. So (`step_pixel`, GAME_SPEC §12.3) a pixel carried from a view's anchor that no beam reads, settled, and whose batches had
found nothing an eye sees beyond its estimate, keeps its points, as Stage 33 has it for a held beam. It is the renderer's rule for every body, not the parts'.
The picture is held by O20's other checks: after three frames and settled, 0 of 32,737 pixels are visibly off a fresh start's.

## A part's stored picture
Its key had a number raised by hand; a changed look showed the old picture in the supplies. `part_look::look()`, the look told in numbers, is in the key now.

## Lines of main's tests, and why
Places alone, for a part is two squares by two: signals, trash, notices, sensing, goals, controller, clock, centrifuge, debug, tables, a11y_spectra, view.
- `test_wall_pixels` (Stage 26): three rows of two, they were two of three; read at each part's dark strip, for its case is light.
- `test_cabinet_tabs` (Stage 246): the box's part was asked over twice the bench's 14 px face; it is asked the same 28 px, and larger than on the bench (it is 60 px, the bench's 34).
- `test_tables_round3` (Stage 1712): a part in the hand is its own bodies, no lines of the screen: three or more about the pointer, none once let go.
- `tests/capi/smoke.c` (found by the gate, run 53262332020): its screen was a `chem-bench/1` grid of four cells in one row, with no room for a part two squares high. Now six by two, the alarm at column 4. Such a file is read by tests alone; GAME_SPEC §13 says a part is two by two on it too.
- `test_ui.cpp` (found by the gate, run 53269539030), four cases:
  - a part's bodies: each of the two parts has two slabs more, its strip and its case's edge, the monitor its display, the alarm its plug and the plug's rim, the monitor's plug its rim, and each part a print, its sign: 20 slabs are 28, 1 print is 3.
  - each kind its own colour: it was the face's, it is the strip's; the cases are alike. Found at 34 px, not 14.
  - a timer's time left was a strip of light that shrank; it is figures on its display. The case holds that they stand still with the clock, change as it
    runs, and that five of ten seconds left show what five whole seconds show. It no longer measures a length: there is none.
  - the alarm let go at column 21 stands at 20 and 21, its middle at the pointer.

These are main's own cases, which pass there as here: what they check is untouched, and the parts in them stand where a part of two squares by two has room.

passes on base: D31's quantities: a monitor on a liquid's lightness rings as a colour comes; the notebook records its absorbance at a wavelength (Stage 288): main's own case; its parts stand further apart, for each is two squares by two
passes on base: cabinet: each part's box holds the part as the bench shows a fresh one, drawn by the pass in the bench's proportions at the box's size; the glass tubing's a stretch of tubing (Stage 246): main's own case; the box's part is asked at the same 28 px, and larger than on the bench
passes on base: centrifuge: rigged, a signal starts it at a share of its most speed and stops it; the rig word spin (Stage 468): main's own case; its parts stand further apart, for each is two squares by two
passes on base: clock: slowed a thousandfold, a timer runs down by the clock, a wait is its seconds of the clock, a logger writes on the clock's whole seconds and a notice part holds its seconds (Stage 115): main's own case; its parts stand further apart, for each is two squares by two
passes on base: controller: set, rigged and tuned; its rigs follow; untuned with the reason; it acts only while let, and saved and loaded it continues exactly (Stage 26): main's own case; its parts stand further apart, for each is two squares by two
passes on base: debug: a vessel's pressure, a pour as a pour (its kind, rate, cap and head), and what a signal part is doing (Stage 28): main's own case; its parts stand further apart, for each is two squares by two
passes on base: goals: a monitor reads a goal's met, a notice part hears one goal; saved and loaded the same, and not in the digest (Stage 17): main's own case; its parts stand further apart, for each is two squares by two
passes on base: notices: what the signals did, and a notice part that hears warnings rings an alarm (Stage 16): main's own case; its parts stand further apart, for each is two squares by two
passes on base: notices: a writer writes its own notice once each time its input turns on, and notice parts hear it like the lab's own (Stage 16): main's own case; its parts stand further apart, for each is two squares by two
passes on base: notices: a writer writes when its input turns on, or off, or on either change (Stage 28): main's own case; its parts stand further apart, for each is two squares by two
passes on base: notices: a notice part hears only notices whose words contain its text, whatever their case, and signals for its seconds after one, another restarting them (Stage 28): main's own case; its parts stand further apart, for each is two squares by two
passes on base: notices: one told again of one item at one level in the same words, its figures aside, folds into one line, the latest, with how often; others stay their own, and a notice part hears each (Stage 1029): main's own case; its parts stand further apart, for each is two squares by two
passes on base: sensing: a monitor senses one item; sensing another forgets its quantity; set reads what it senses (Stage 26): main's own case; its parts stand further apart, for each is two squares by two
passes on base: signals: rigs set a control on events, and the last event wins (Stage 13): main's own case; its parts stand further apart, for each is two squares by two
passes on base: signals: parts are made from the drawer, wired, set and scrapped, and refused with the reason (Stage 13): main's own case; its parts stand further apart, for each is two squares by two
passes on base: signals: a monitor rigged to the valve closes the burner at 10 g of water, and an alarm stops the clock there (Stage 13): main's own case; its parts stand further apart, for each is two squares by two
passes on base: signals: a lab with signals saves and loads, and goes on digest for digest; a wait can wait for a ring (Stage 13): main's own case; its parts stand further apart, for each is two squares by two
passes on base: signals: three monitors cost little at 600x (Stage 13): main's own case; its parts stand further apart, for each is two squares by two
passes on base: tables: nothing a lab on tables of its own does falls back to the built-in table, through steps, signals, a trial, supplies, a save, the readings and the screen; a view made by hand does (Stage 148): main's own case; its parts stand further apart, for each is two squares by two
passes on base: trash: a part keeps its settings, signals nothing while it is there, and comes back with its wires and rigs (Stage 34, 38): main's own case; its parts stand further apart, for each is two squares by two
passes on base: trash: a circuit goes in and comes back with the parts in it, the wires among them and those to what was outside (Stage 34, 38): main's own case; its parts stand further apart, for each is two squares by two
passes on base: trash: emptied, everything in it leaves for good: an item out of the world with all it holds, a part scrapped with what joined it (Stage 38, 61): main's own case; its parts stand further apart, for each is two squares by two
passes on base: trash: a lab with things in the trash saves and loads, and goes on digest for digest (Stage 34): main's own case; its parts stand further apart, for each is two squares by two
passes on base: wall pixels: signal parts side by side are each seen whole, a sensing line over them one body (Stage 26): main's own case; its parts stand in three rows of two, and it reads each at its dark strip

## Two things the close stills showed

- **The digits broke into red, green and blue stripes at the closest view.** The pass draws every lit image as a screen of three colours side by side, which a seven-segment display is not: each of
  its segments is one lamp. Such an image says so now (`OpticsBody::image_lamp`, its lamp's colour): each third of its pixels gives that colour's own light, as much in all as before, and the
  image says only how brightly each place is lit. Nothing in the shader changed, so its budget stands; the spectral viewer's, the camera's and every other instrument's image is as it was.
  Held at 16x: across the lit segments, pixel by pixel, red over green and blue over green move by less than 0.05.
- **A part rested on told "0.00 C" and "0.0 mL of 0 mL".** Its card tells what it is set to and how it stands, by the same lines as its details (`part_lines`); what a secret bench keeps is not told.
