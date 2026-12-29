# Stage 1700: a bare approval counts for what it answered

Tooling, a mend of Stage 1696 (docs/TDD_1696_RULED_ONCE.md) asked by the Judge on 2026-12-28.

On request 1868 (Stage 1689) the user's answer was "Recommendation approved", kept in `user_words.md` as 2026-12-28T11:02Z [q1868].
`make inbox-rule` allowed the places, and cited 2026-12-27T23:11Z [q1838]: the first entry with the same words, on another matter.
The ruling was right; its proof was not, and the same words would have allowed any place of any stage.

## The rule now

1. An entry whose topic names the request (`q1868`, `request 1868`) is taken first, then one that names the stage (`Stage 1689`,
   `Torch 1689`, `stage-1689`), the latest of each. A verdict of the user's on the request or the stage comes after such an entry.
2. Words that name nothing themselves (`bare`: made of a fixed list of words such as "recommendation", "approved", "yes", "option", "limit",
   and single letters or digits) count from those alone; elsewhere they are refused, and the refusal says why. A word not in the list,
   or a number with a point, names something: such a quote may stand in any entry, as before.
3. What is quoted is judged, not the entry: "approved" cut out of "Burst shapes: Recommendation approved" is bare.
4. A `note` in `verdicts.jsonl` is no proof any more: it is not a verdict. Its words count once the Front has them in `user_words.md`.
5. `make inbox-user` on a request with places left keeps the user's answer as a note, and says that the ruling is the Judge's.

Not covered: a bare approval on another matter of the same stage still counts for its places. The words and where they stand are printed
at the ruling, and the Judge reads them.

## Tests

`review_gate_self_test` (`bare_words`): the same words under another request, under a stage whose number is the request's, in a longer number,
in a date, cut out of an entry that names its matter, in a note, in a verdict on another stage: refused. Under `[qN]`: allowed, that entry's
time cited, before the stage's and before an older one. With `bare` made to answer no, the self-test fails.

## After the land

Places 3, 4 and 5 of Stage 1689 are cited again by the landed code (2026-12-28T11:02Z [q1868]); places 1 and 2 stand as they are.
