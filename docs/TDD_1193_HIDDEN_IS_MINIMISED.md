# TDD 1193: hidden is minimised

The user tried Stage 1124 on main (2026-12-24): "I minimise but nothing pops up." Their form, the inbox's
recommendation: while the setting is "ask", a minimise pauses, and once the game is shown again a card says it was
paused and asks "Should the game pause when minimised?" with Yes, No and "Don't ask again". That form is 1124's; what
was missing was the host seeing what a person does on macOS.

## Reproduced (the Godot host in a window, time-limited, silent; `-- --minimise-probe`)

The host says every half second the window's mode, whether it can be drawn (`window_can_draw`), its focus, and what it
made of them (minimised, asleep, the question standing, frames drawn).

- **Minimised by its button** (the yellow button's and Cmd+M's minimise, by `window_set_mode`): mode 1, the host takes
  it as minimised, the screen sleeps, its frames stand; shown again, the question stands and is drawn
  (`~/Library/Caches/chem-game-v2/evidence/minimise1193/shown_again.png`). 1124 worked here.
- **Hidden (Cmd+H)**, by System Events: the window's mode stays 0. Only `window_can_draw` and the focus fall. The host
  saw nothing: the game ran on (1,499 frames drawn while hidden) and nothing was asked. **This is the fault.**
- **Another app in front** (Finder): the window keeps its mode; where Finder's windows leave it in sight it is drawn and
  only unfocused; where a Finder window covers it whole, macOS stops drawing it, as hidden.

## The change

The host passes the window's raw facts each frame, and the screen decides (the inbox: "raw facts go from the host to
the screen"): `cg_ui_window(ui, minimised, drawn)` (`Ui::window`), from `ChemLab::rest`'s `window_get_mode()` and
`window_can_draw()`. A window out of sight either way is minimised: `minimised || !drawn`, said to `Ui::minimised`
once as it changes. So hidden, on another
desktop or covered whole, the game pauses (the setting "ask" or "pause") and asks once it is in sight again; in sight
behind another app it runs on. The screen's side (`Ui::minimised`, the card, the setting) is 1124's, unchanged, and its
person-paced test stands (`test_sleep.cpp`: minimised, back, the card, the box and "No", minimised again: the clock
runs, no card).

## The tests

`test_sleep.cpp`, at a person's pace, the window's facts given frame by frame as the host gives them (no window):

- hidden (its mode windowed, not drawn): asleep, its clock standing; in sight again the card, drawn; the box and "No":
  kept; hidden again, its clock runs and nothing is asked; minimised and hidden at once, the same, once;
- "Yes" with the box: hidden, it pauses, asked no more; in sight behind another app (drawn), it runs.

The one-off in windows (`make minimise-probe`, `tools/minimise_probe.py`; macOS, two windows in front, about a minute):
never a gate's or the train's (the user, 2026-12-24: "I don't want routine tests which pop up windows into focus"); run
for this stage's finding, with the user's leave, and not again without it.

1. Minimised by its button: asleep while minimised, its frames standing; asked once shown again.
2. Watched while System Events hides it, shows it, puts Finder in front and the game back: asleep while hidden, asked
   once shown; with Finder in front, taken as minimised exactly where macOS stops drawing it, and running on where drawn.

`--self-test`: the judges fire on corrupted traces (a hidden window that ran on, a question never asked, a window
taken as minimised while drawn).

## Left

A window covered whole by another app pauses as a hidden one does (macOS says nothing else of it): the player's "No"
with the box ticked keeps it running in all three.
