# Stage 1630: a failure of main is told from a list read now

Tooling only. The Inbox, 2026-12-27, on requests 1767 and 1768: "An alarm that stays open after its mend is noise that costs me a wake."

- 08:54: main's failures read into `land/main_known.json`: six `lab_tests.marks` entries, from run 52033196290. The run that would pass
  them (52069345540, with Stage 1618) was still going, and the alarm waited for it.
- 09:00:56: that run ended, the six passed.
- 09:07: the alarm asked GitHub whether a newer run was still going: no. It took the failures from the list of 08:54, which is kept for
  an hour, and rang.

The run was read rightly once read: a fresh list held none of the six.

**Now** (`alarms.gather`): an alarm of main's failure that has not been told yet makes the list be read again first, and is told only if
that list still has it. One told already costs no new read, so GitHub is asked once an alarm. Where GitHub does not answer, the list
kept counts, as before.

Test: `alarms.py --self-test`, a list half an hour old whose entry has passed since; it fails with the new read taken out.
