# Stage 1973: a line that names a skip, and one that puts it in

The list of what a stage changes of main's tests (Stage 1786, `tools/changed_tests.py`) took every line put in that holds the word `SKIP` or
`known_wrong` for "a skip or a known wrong put in", which the user alone may allow. On 2027-01-02 Stage 1963, which the user had ordered, waited
for their word over two lines that only name one (request 2555):

- `tools/errors.py:1026`: an entry, `"focus_taken": "fronts"`, put into a map one of whose other entries is `"known_wrong": "known_wrongs"`;
- `tools/session_hooks.py:15`: a sentence of the file's docstring that says "nor in the Judge's (SKIP)", reworded.

**Now** two kinds of line are no longer listed for that word, and no others:

| Not listed | Only where | Still listed |
|---|---|---|
| a line within a Python docstring | the file parses as the stage has it, and the whole line stands in a string that no statement uses | a string a statement uses; a statement behind the docstring's end; a file that does not parse |
| a map's line with entries put in | the entries are plain (`"name": "name"`) and hold no such word; the line as it stood is there whole without them; the word stands in a plain entry alone | an entry that names one put in; its other half changed; another entry taken out; a list or a map CALLED by that word, grown; a map under that key, grown |

Nothing else of the list changes: a test's own line changed or taken out, a line that judges, a way out, a record are listed as before, and are looked
at before this rule.

It loosens a guard, by these two kinds alone, so it lands by the user's word. Stage 1963 does not wait for it, nor is it used to let 1963 past.

## Tests

`changed_tests.py` (ctest `changed_tests_self_test`): four changes not listed, ten listed. With the rule as it was the first fails.
On the real stages: 1963's two places are not listed; 1933 and 1858 are asked of the same places as before, 1970 of none.
