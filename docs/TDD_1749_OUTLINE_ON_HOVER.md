# Stage 1749 — a vessel is outlined while hovered, held, a pour target or stirred; its card only while hovered

The user, 2026-12-29: outline on hover, held and focus; the info card only while the pointer is over the vessel (GAME_SPEC §13.1 "In focus").

## Behaviour

- One shared hovered state (`Ui::Impl::hovered_item()`): the vessel `hud_hover` holds (after `HOVER_SWITCH_S`), or the keyboard's focus when keys are shown. The outline and the card both read it.
- `focus_targets()`: 1.0 for a chosen, held, pour source or target, or stirred vessel; `HOVER_LEVEL` (0.55) for the hovered. At most two strengths. `focus_follow()` eases each level (SM1: nothing changes in one frame), so a hand crossing from one vessel to the next crossfades, never two at rest.
- `hud_items()`: only the hovered vessel's card. A chosen vessel has none while the pointer is away. Its action arc and knobs stay.
- What a card says is untouched (Screen's S3 does that).

## Tests

New `test_hover_outline.cpp` (5 cases): hover brings an outline of about 0.55 alpha and its card over 0.15 s by frames, away takes both; a shift-chosen vessel keeps a full outline without a card, the pointer back brings it; held: outlined, no card; crossfade vessel to vessel; keys' focus counts as hover.

Old tests ported. Each changed only how the card is brought up, with every check kept:

| test | what it checked | now |
|---|---|---|
| booknotes.18/19/21 (Stage 779 readings, burner knobs, layers card) | the card's readings, knobs, layers text | the pointer rests on the vessel (15 frames) instead of away; the layers case ends with the pointer on the glass, so the card names its layer: `layer n of 2` replaces `in 2 layers` (the same two-layer card) |
| reference_body.14 | burner knob reachable | pointer rests on the burner |
| tables_front.12/13/17 | the sweep, SM1 on a busy bench, the card's side as the panel opens, hidden under the panel | pointer on the vessel (or keys on it: counts as hovered) while the panel is opened by keys |

Nothing was reachable only through a chosen vessel's card except a chosen burner's knobs, now reached by hovering it.

passes on base: booknotes: a burner chosen is turned by its card's knobs: pressed, the pointer carried round the knob's centre, gas and air follow it (Stage 779): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)

passes on base: booknotes: the pointer down a card's bar tells each layer's own, top then bottom, and the card at its level off them (Stage 779): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)

passes on base: hover outline: a pointer sweeping the crowded shelf outlines the vessel it is on, never more than two at a frame, and no outline jumps in a frame (Stage 1749): a guard: the hover outline is new but main never draws more than the chosen one, so the sweep holds the new law against crowding and passes by construction

passes on base: reference body: the tab covers the room: a burner card's knob and the tree's items under it are not the room's (Stage 1649): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)

passes on base: tables front: a chosen vessel hidden under the open panel shows no card out from behind it, and one beside it has its card clear of the panel (Stage 1714): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)

passes on base: tables front: a chosen vessel's card that changes its side as the panel opens and shuts slides there, no frame's jump (SM1) (Stage 1714): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)


passes on base: booknotes: the focus card's readings are its own vessel's, told at its level; the pointer on its liquid tells what is in it, never the air over it (Stage 779): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)

passes on base: tables front: on a busy bench whose step outlasts a frame, its steps on a thread and unwaited, a card that changes its side slides there all the same, no frame's jump (SM1) (Stage 1714): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)
