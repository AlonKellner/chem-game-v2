# TDD 1902: a cracked vessel leaks where it stands

Found by Sep (2027-01-02). A cracked beaker moved across the bench went on leaking at every place it had stood.
A 250 C beaker, cracked by 60 g of cold water, five seconds after its moves:

| moves | lost on main |
|---|---|
| 0 | 1.85 mL |
| 1 | 3.84 mL |
| 2 | 5.83 mL |
| 4 | 9.80 mL |

## The cause
`set_cracks` (Stage 714) looks for the vessel's drain to the puddle under it and makes one where there is none. After a move there is none, so it
made a second; the first stayed open at its last rate. Mass is conserved all the while, so no invariant fired.

## The mend
Before it leaks anywhere, a cracked vessel's drains to any other puddle, tray or sink are closed (`leak_only_onto`). What it pours is left alone: a pour
goes through the cell its stream hangs in, or to what it is poured into. Nothing is saved that was not.

`set_drain`'s answer is read now. It is refused while a command's own move is unsettled, and a new drain with no rate lets everything through in one
step. So in such a step the cracks are left as they are, and the next step sets them.

## Tests
`test_shock.cpp`: moved once and three times, it loses what one never moved loses, within a tenth; the other puddles gain under 0.05 mL. Every older case stands unedited.
