# TDD 1869: the reaction-sign gesture rests on the vessel first

Spec: GAME_SPEC §13.24; Stage 1838 (signs stand only while their vessel is pointed at). Red on main: `lab_tests.gestures_1.1` ("sign:salt:0 is not on the screen").

- `data/gestures/reaction_sign.txt` now rests on `item:salt`, then travels to the sign in one second, as a player does; `since` raised to 1869 (`data/gestures.json`).
- Other scripts checked: `slot_card.txt` and `parts_card.txt` already rest on the vessel (or its title) before the card; no script in `data/plays` uses `sign:`, `tag:` or `card:`.
- Whether the sign stands the whole way from the vessel to it is the same script's proof: it must click the sign after travelling.
- Fail-first: the script on main fails as told above.
