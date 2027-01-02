# TDD 1924: a ruling already given on the same lines is carried

Tooling only. Each change of a line of main's tests is put to the Judge (Stage 1786), once a branch. A branch that carries another's commits had the same lines asked again: on 2027-01-02,
from 05:20Z, 1864's two counts were ruled five times and 1863's lines of `sm1_walk.hpp` twice.

At the ask, a place the Judge has ruled on already where it stands on another branch takes that ruling (`review_rulings.ruled_before`), and the ask says so: "as ruled in 2395 (stage-1863)".
It is the same place where its key is: the file, the test case it stands in, which of several alike there, the old lines and the new, letter for letter.

Asked as before:

- a place with any difference in one of these;
- one whose last ruling, on any branch, is a refusal: a refusal is never carried, nor passed over by an earlier ruling;
- a record, which a program makes;
- one ruled to lose nothing since its check stands elsewhere in the file, where that check does not stand in this branch's file;
- one **allowed by the user's own words**: those were said of the stage they name, and the Judge alone cannot give them to another.

The list that the user reads on Saturday names such a place once, where it was first ruled on.

## Measured

Of 437 places ruled on until 2027-01-02, 21 would have been carried, in ten requests; three of those requests (2376, 2381, 2409) had nothing else in them.

Test: `review_gate.py --self-test`, `carried`: the same lines on another branch are not asked; one changed figure, a line more, a record, a refusal since, a check gone are.
