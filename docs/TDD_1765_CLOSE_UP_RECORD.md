# TDD 1765: the close-up carry record (poured's near marks)

Stage 1737 measured `data/plays/poured.json`'s close-up marks (tilt near, held near, upright near: the same bottle at
twice the scale) and printed them for its TDD, not recording them: eleven of their frames broke O50 on main, and none is
known wrong without the user's word (q1984 B). A look at them was owed by 2027-01-15. This stage records them, on 1739's
let-go with 1759's slip, so that nothing new slips into a close-up again.

## What changes

- `bench/carry/poured_near.json`: the close-up marks' record, a record of its own (poured's far marks keep
  `bench/carry/poured.json` and its "all" as they stand): every row as `tools/carry_record.py` holds any record's.
- ctest `carry_record_poured_near`: `chem_tool study carry --play data/plays/poured.json --marks 'tilt near,held near,upright
  near' --step 6`, checked against it. O50 (at most 20 % of a frame's changed pixels torn) holds in every close-up frame
  but the known ones: 734 (15.97 %) and 855 (19.78 %) included.
- `make carry-check` / `carry-record`: `MARKS=` the marks measured, `RECORD=` the record they are held to.
- `KNOWN_WRONG`: `tilt_near_732` (22.22 %) and `tilt_near_733` (21.43 %), the user's 22:49:37Z word (below); `upright_near_854` (`carry_upright_near_854_o50`), the share clause alone, at most 47.37 %: the user's
  2026-12-30 21:24:40Z "the close-up frame 854 as they are" (its cause: `docs/TDD_1759_SLIPPED.md`, "Frame 854").

## The close-up frames over 15 % (the merge, CPU, step 6)

| frame | changed | torn | share | main |
|---|---|---|---|---|
| tilt near 732 | 54 | 12 | 22.22 % | 20.41 % |
| tilt near 733 | 98 | 21 | 21.43 % | 20.95 % |
| tilt near 734 | 144 | 23 | 15.97 % | |
| upright near 854 | 57 | 27 | 47.37 % (known) | |
| upright near 855 | 91 | 18 | 19.78 % | |

Main's nine upright near frames over O50 (866 to 877, up to 25.77 %) are gone with the let-go and the slip.

## 732 and 733 known

Tilt near 732 and 733 break O50 by a little more than on main (22.22 against 20.41, 21.43 against 20.95). The Judge put
them before the user; the user's word, 2026-12-30 22:49:37Z: "Yes to A: the close-up frames 732 at 22.2 % and 733 at
21.4 % as they are". So the close-up record has three known rows, each at its own share and no more (`tilt_near_732`,
`tilt_near_733`, `upright_near_854`), and every other close-up frame is held to 20 %.

## The record (a runner, 2026-12-30, run 52854737102; CPU, step 6)

| mark | judged | share | worst | ghost most | hole most | over share | O50 frames |
|---|---|---|---|---|---|---|---|
| tilt near | 40 | 7.36 | 22.22 | 0 | 7 | 2.57 | 732 (22.22), 733 (21.43) |
| held near | 79 | 6.72 | 13.11 | 6 | 11 | 19.09 | none |
| upright near | 60 | 6.31 | 47.37 | 12 | 20 | 16.14 | 854 (47.37) |
| all | 179 | 6.73 | 47.37 | 12 | 20 | 13.54 | the three |

The three known frames are at exactly the shares the user took, and no other close-up frame breaks O50. Shown failing
first: the same run checked with no record ("no record"), and with main's `KNOWN_WRONG` (tilt near: O50 does not hold in
2 frames; upright near: in 1).
