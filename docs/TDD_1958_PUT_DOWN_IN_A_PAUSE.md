# TDD 1958: a vessel put down in a pause

GAME_SPEC §13.18. Owed on Stage 1946; the Judge saw it by reading, 2027-01-02.

**What was wrong.** Stage 1946 has a vessel wait over its place until what it let go of has landed. What a liquid's pour left in the
air is the lab's (`ItemView::aloft`) and stands still while the clock is paused. Poured by the hand, paused in the pour, let go and put down, the
vessel stayed over its place, in the hand's layer and the hand busy with it, until play was pressed.

**Now.** While the lab stands still (paused, failed, or held by a guided step) what hangs in the air does not hold the vessel up. What is
tipped out does: it falls on by the screen's clock in a pause too (`eased_s`).

Whether the lab stands is read once a frame, before its steps begin (`stands_still`, set in `Ui::frame`). The first version asked the lab
as it painted, and so waited for the frame's steps (Stage 164); `capi_c_smoke` refused it.

**Where it cannot happen.** A pour asked for in its panel: its last lands some 3 s before the vessel sets off.

**Not changed.** The lab: no digest, no reading.

Test: `test_set_down_paused.cpp`, those moves by the hand at a person's pace; it fails on Stage 1946 alone: the beaker 15 px over its place in the
pause, and the hand busy. Now it stands where it stands after play.
