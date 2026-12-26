# Stage 1594: iodate takes up a hydrogen ion

## 1. What was missing
Iodate stayed an ion in any acid. Iodic acid is strong, but not wholly: Ka is 0.156, so in 1 mol/kg of a strong acid most of a little iodate is HIO3.
A salt of iodate then dissolved too little in acid.

## 2. What is added
One dissolved species, `iodic_acid_aq`, last in the table, and one fast balance, `iodic_acid_dissociation`. No code. The notebook's acid chart,
made from the balances, gains its row (pKa 0.806). The numbers and their sources:
docs/DATA_SOURCES.md, "Iodic acid (Stage 1594)". None was set by a silver iodate measurement.

## 3. Tests (`test_salts_on_demand.cpp`)
- The constant and its heat are the NBS tables'. This holds the rows, not nature.
- Eight solutions' densities, each within the measurement's own uncertainty; their heat capacity within 0.5 %. The molecule's volume and heat capacity
  are fitted to these, so this too holds the rows. The 0.5 % was chosen after the fit's scatter was seen (a third of a percent).
- How much is whole at 0.01 and 1 mol/kg, and with a strong acid beside.
- Silver iodate in water, 10 to 45 C, still within 5 % of the IUPAC series (Stage 827's test, unchanged).

## 4. What is left out
The strong solution, where molecules hold on to each other, and the solid; the heat capacity's rise with strength (`iodic_acid_dilute`).
Freezing points between 0.1 and 0.44 mol/kg are known to be off by 7 to 20 % and are not held.

## 5. Records
No bench, lesson or puzzle holds iodate, so no reading should move.
