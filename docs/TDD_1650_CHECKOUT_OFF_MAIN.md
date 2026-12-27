# Stage 1650: the main checkout off main is said

The conductor pushes a train that passed to `main`, then moves the main checkout to it. Where that checkout is not on `main`, it stops
after the push ("main pushed, the checkout not moved") and says so in its log alone: the stage is on `main`, still queued, and the train
stacked on it is not settled. On 2026-12-27 the checkout was detached at 11:28 (by what was not found) and Stage 1633's train met it at
12:48; it was seen by chance.

`make errors` now has `checkout_off_main`: read each round from git, Watch's, and one of the kinds the Inbox is told of at once. It fires
as soon as the checkout is off `main`, before a train meets it. It moves nothing: the checkout is the user's.

Test: `tools/errors.py`'s self-test (no branch and another branch fire; `main` does not).
