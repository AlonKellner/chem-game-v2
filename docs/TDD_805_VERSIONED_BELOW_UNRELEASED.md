# TDD 805: a stage versioned goes below the other Unreleased entries

Tooling only: no behaviour of the lab and no record moves.

## Why (2026-12-22 20:11)

Train dbd337cf9 carries 675 and 693 unnamed (Stage 799's case), with their Unreleased entries at its changelog's top.
Every stage versioned on top of it (the stacked train's 717 at 20:00, 761 at 20:11) had its new version put above those
entries, and the lint refused it ("an Unreleased entry below a released one"). Once dbd337cf9 lands, the same would refuse
every land, and 675's and 693's own version merges too, each leaving the other's Unreleased entry below its version.

| Phase | What | Test |
|---|---|---|
| 1 | `land.below_unreleased`, called by `versioned_texts`: the stage's new version entry goes below every Unreleased entry left, above every older version. | `land self-test` (`self_test_805`); 761 on dbd337cf9's changelog: refused before, none after |
