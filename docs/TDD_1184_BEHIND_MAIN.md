# TDD 1184: a branch behind main is not failed for what main has cited since

`tools/references.py` holds a branch's list of uncited entries (`data/references_todo.json`) to main's: the list only shrinks.
It read main as it is now, not as it was when the branch was made. So once a stage on main cites an entry, each branch that has
not merged main since still lists it, and fails: "1 not on main's list". On 2026-12-24 that failed four gates for nothing (1168,
891, 890, 830: main had cited `flame.json/spirit/...`), and put 890 out of the queue.

A runner's checkout has no history, so it cannot ask what main the branch was made on. Instead:

- an entry on the branch's list whose data main has since cited is a **warning** ("cited on main since; merge main in") where the
  tree may be behind main;
- on a train (`land/...`), on main, and where git says main is in the tree, it **fails** as before. So a branch that takes a
  citation out is still stopped, at its train's gate rather than its own;
- an entry main has not cited fails everywhere, as before.

Compared by the fields an entry names and not by its key: 1096 took two fields out of the lamp's entry as it cited it, so its
key on main is another (found by trying stage-830: by the key alone it still failed).

Checked: the self-test plays each case; the check on stage-830 as it failed (b99f1ec7c).
