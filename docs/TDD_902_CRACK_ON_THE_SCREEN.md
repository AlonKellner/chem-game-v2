# TDD 902: a crack drawn growing on the screen's clock (Stage 902)

A fix forward of Stage 714 (glass that cracks, GAME_SPEC §6 "Glass that cracks"; SM1). Found by Sound's Stage 894 test:
at the screen's own speed (frames of a sixtieth of a second), cold water poured into a beaker at 250 °C gave
`ItemView::crack_grown == 1` on the first frame after the pour, so the picture (`print::crack`) drew the whole crack at
once, not grown over 0.3 s. `crack_grown` is the lab's time since it cracked, and the lab runs ahead of the screen: a
pour's command runs its own time.

| Phase | What | Status |
|---|---|---|
| 902.1 | The screen grows a crack over its own 0.3 s from the frame it first shows it; one there at its first look whole | Done |
| 902.2 | Tests: a crack poured into at the screen's speed grows over 0.3 s (0.6 px on its first frame, 22.9 px by the 18th); a lab loaded cracked shows it whole at once | Done |

## The change

`Ui::Impl::crack_seen` holds, for each vessel's crack, the screen's clock when it first showed it; the crack is drawn at
`(clock − seen) / 0.3 s` of its length (the lab's `crack_grown` only says that there is one to draw). A crack present at
the screen's first look (`cracks_looked`: a lab opened or loaded with it cracked) is taken as long since made and drawn
whole. The lab's `crack_grown` is unchanged (a reading of the lab; its tests hold).

## Records

The screen only: no lab behaviour, no digest, no record moves. No shipped experiment cracks a vessel, so no smooth walk's
row moves.
