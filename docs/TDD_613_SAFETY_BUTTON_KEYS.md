# Stage 613: the safety burner's button from the keyboard and the screen reader (T-BURN-10b)

R-BURN-4. GAME_SPEC §13 "The safety burner", §13.18 (the keyboard and the screen reader). Stage 608's open item (the
user, 2026-12-20, inbox request 13); its form the inbox's, on the user's behalf (question 14, option A).

Stage 608's button is held while the pointer is down on it. A key's press is a click at the focus (§13.18): its down
and its up at once, so from the keyboard the button was let go as soon as it was pressed, and its thermocouple never
held. Ui::key has no key's release, and a hold no one need keep up is what WCAG 2.5.7 asks of a press that must be
kept.

| Phase | What | State |
|---|---|---|
| 613.1 | The choice: a latch from the keyboard (inbox question 14, option A) | done |
| 613.2 | The screen: a press on the button held lets it go; the keyboard's press holds it until the next | done |
| 613.3 | The screen reader: its value says what holds its valve, and warns while its gas goes unburnt; the readout's row too | done |
| 613.4 | Docs, the look, the sign-off | records none moved; signed off by the inbox, on the user's behalf (inbox request 15) |

## 1. The choice

Asked of the inbox (question 14): A, a latch from the keyboard (Enter or a space holds it, pressed again lets go; the
pointer still holds while it is down); B, a key's own release through the host (a key held, a C API event and a
Godot change); C, both. The inbox's answer, on the user's behalf: A. It needs no change to the host (native first, the
host thin) and serves whoever cannot keep a key down. One condition: the latch must not hide the danger the device
is for. While it is held with no flame, the readout shows its gas going unburnt, and the screen reader says so: a
warning, not a refusal, nor a release of its own (`feedback`: warn, don't refuse).

## 2. The screen

- `ui_press.cpp`: a press on the button while it is held lets it go (`button` held false), from the pointer or the
  keyboard; else it is held (`button` held true) and `pressing_button` marks it.
- `ui.cpp`, the pointer's release: the pointer's own lets it go, as Stage 608's; the keyboard's (`kb_pressing`, the
  release a key's press makes at once) leaves it held: latched.
- So with the pointer nothing changes: held while it is down, a click on a held one lets it go.

## 3. The screen reader

The button's element (`button:<burner>`, its label the drawn "hold its button" / "button held", On while held) gains
a value:

| State | Its value |
|---|---|
| shut | its gas's valve shut: press to hold |
| held, lit | its gas flows to its flame; press to let go |
| held, its thermocouple holding | its thermocouple holds its valve too: press to let go |
| held, unlit (blown out) | unlit: its gas goes unburnt into the room; light it, or press to let go |
| let go, its thermocouple holding | its thermocouple holds its valve |

A focused element's value is said once it has held 1 s (Stage 273): pressed with no flame, the screen reader says
"button held, unlit: its gas goes unburnt into the room; light it, or press to let go". The readout gains the row
"held, unlit: its gas goes unburnt into the room" (a warning's colour) over the row of what holds its valve.

## 4. Tests

`test_safety.cpp`, "from the keyboard a press on its button holds it until the next" (Stage 613): the focus on the
button, Enter holds it (held after 3 s, unlit: its value and what is said warn of the unburnt gas, On); lit, its value
its flame's; Enter again lets it go before its thermocouple holds (its gas shut); held again and lit, its thermocouple
holds within 30 s, and let go from the keyboard its flame burns on. The pointer's (Stage 608's) unchanged.

## 5. Records

None moved: no bench has a safety burner, and the pointer's behaviour is as it was.
