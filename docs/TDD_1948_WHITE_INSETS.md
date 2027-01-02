# TDD 1948: the boxes inset in the tables' panel, white

Stage 1875 made the tables' panel a white card and left the boxes inset in its pages dark: the structure's picture, the calculators, the
reactions seen with a substance, the substances met. They are white now, with a thin edge (`look_b::SECTION`).

- `look_b_from` turns `INSET_FILL` to `look_b::CARD` and `INSET_EDGE` to `look_b::SECTION`. What stands on them was already turned by what it
  stands on, so the bonds, the arrows and the words are look B's ink there.
- A structure's letters are in their elements' colours (Stage 1423). Those were chosen for a dark box: on white they have a contrast of 1.5 to 2.7.
  `look_b::ATOM_INKS` holds each element's two colours, one for a dark ground (as before: the name cards) and one for white, at least 5 to 1.
- A choice that is chosen (what is added in the calculator: nothing, acid, base) was told by an outline and a cyan word. On a white page it is
  the open tab's blue with a white word. Only the tables' panel paints so (`white_page`): the notebook's own pages are as they were, to the bit.

Tests: `test_white_insets_1948.cpp`, a hand at a person's pace: the structure's box, its edge and its letters' colours; a page read down from
its head to its foot, every word against its ground (4.5 to 1, and no dark ground), and the choice pressed. In `test_structure_cards.cpp` the
case of a page's picture looks for dark bonds, as its box is white; what it asks of their number and length is as it was, and the cards' cases too.
