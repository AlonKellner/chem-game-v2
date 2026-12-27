# Stage 1618: test_marks reads a copy of the item

Tests only; found by main's memory run (52025771402, on 6bab3f784): `lab_tests.marks.8` read freed memory (test_marks.cpp:324).

`Lab::view()` returns the view by value. The file's helper `item(lab, id)` gave back a pointer to an item inside it, and the view was
gone by the time the pointer was read. So every check in the file that goes through `item` read freed memory: it held only as long as
nothing had written there. The helper now gives a copy (`std::optional<lab::ItemView>`); its callers are unchanged.

Searched for the same elsewhere: eleven other test files have such a helper, and each takes the view as an argument; no caller keeps
the pointer from a view made in the call (two in test_supplies.cpp copy the item).

Verified by `make check LSF=test_marks.cpp`, and the marks' entries under the address sanitizer on GitHub's runners.
