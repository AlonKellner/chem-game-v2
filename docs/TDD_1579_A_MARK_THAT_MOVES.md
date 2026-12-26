# Stage 1579: a carry record in which nothing moved is refused; two reads mended

Tooling, a test and one line of the lab. No behaviour, no limit moves. Found by Watch on 2026-12-26.

## A record that held nothing

`bench/carry/carried.json`'s mark `across` was zero in every figure from 2026-12-22 (Stage 679's new screen: the play's hand no longer reached the
flask) to 2026-12-26, when Stage 779 made it move again. For four days the check passed whatever the drawing did, and then failed for a picture
no worse than the one before 12-22. `tools/carry_record.py` now says a mark in which every one of its seven figures is zero, measured or recorded,
and fails; it writes no such record, approved or not. Of the six records kept, only this row was empty.

The row itself is the user's word (2026-12-26, request 1644, B): `across`, and the `jump_share` of `all` that follows from it (4.59), are put back as they
stood before 12-22 (092074372f's parent). Main's figures of today hold against them: share 2.53 (2.69 kept), its worst 16.67 (15.03, 17.28 allowed), holes 9 (8,
11 allowed), jumps 4.2 (4.51); `all`'s jumps 4.35 (4.59). No other row moves, nor any limit. The GPU's record stays: it was never empty.

O50 is apart from the record: frame 308 of `across` breaks it (9 of 92 pixels, 8 % allowed), and that is mended in the drawing by Stage 1578. Until it lands,
`carry_record` fails on main for that one line.

## Two reads

- `test_reference_pages.cpp` (Stage 1486) took a pointer into the list `elements()` returns, and read it after the list was freed: AddressSanitizer
  on main at 7621f87e3 (run 51947755070), `reference_pages.10`; the same line stood in a second case. The list is kept while it is read.
- `Lab::Impl::past_tested` (Stage 880) took a reference to a cell's amounts before asking whether the item has a cell: an item without one
  gives cell -1 (UndefinedBehaviorSanitizer; nothing was read through it). The question is asked first.

## Tests

`carry_record.py --self-test`: a mark of zeros is not written, approved or not; it fails as measured and as recorded. The two reads are held by
the sanitizers' runs on main.
