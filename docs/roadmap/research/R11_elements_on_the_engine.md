# R11: elements and their interactions, tried on the engine

**Stage:** 677 (2026-12-21), after the user turned the first outline down: a puzzle game is a chain of elements and
mechanics, learned one at a time and then combined. R10's ten puzzles are superseded by this. Scripts through
`chem_tool bench` (built from Stage 672's branch); nothing here was played on the screen.

**The question:** do the engine's substances behave as pieces with crisp rules, and do two rules together make a third?

## One element at a time

5 mmol of each solid in 50 mL, stirred 10 min at 20 °C. Water; 0.6 M acid (nitric for silver chloride); 1.2 M lye; 2 M
ammonia. The share still solid, and the pH.

```
solid left             water          acid           lye            ammonia       
sodium_chloride        0% pH5.6       0% pH0.3       0% pH14.1      0% pH11.9     
copper_oxide           100% pH6.1     96% pH0.3      100% pH14.1    100% pH11.9   
malachite              100% pH6.7     0% pH0.9       100% pH14.1    100% pH11.9   
copper_hydroxide       100% pH6.8     0% pH0.5       0% pH14.1      90% pH12.4    
iron_iii_hydroxide     100% pH5.6     0% pH0.8       100% pH14.1    100% pH11.9   
zinc_hydroxide         100% pH7.9     0% pH0.5       0% pH13.9      100% pH11.9   
aluminium_hydroxide    100% pH5.9     0% pH0.8       0% pH14.1      17% pH10.9    
calcium_carbonate      100% pH8.9     0% pH0.5       97% pH14.1     100% pH11.9   
magnesium_hydroxide    100% pH10.4    0% pH0.5       100% pH14.1    100% pH11.9   
silver_chloride        100% pH5.6     100% pH0.5     89% pH14.1     0% pH11.9     
barium_sulfate         100% pH5.6     100% pH0.3     100% pH14.1    100% pH11.9
```

## Elements after one another

Read as: at the start, then after each addition. 5 mmol of each metal's salt.

```
[there_and_back] 
      300s  b: Cu(OH)2(s) (g)=0; b: CuO(s) (g)=0.394; b: pH=0.5217
      602s  b: Cu(OH)2(s) (g)=0.007007; b: CuO(s) (g)=0.394; b: pH=6.85
      904s  b: Cu(OH)2(s) (g)=0; b: CuO(s) (g)=0.3901; b: pH=0.9961
[acid_eats_base] 
      300s  b: Cu(OH)2(s) (g)=0; b: pH=0.6858
      602s  b: Cu(OH)2(s) (g)=0; b: pH=1.318
      904s  b: Cu(OH)2(s) (g)=0.4878; b: pH=12.08
[base_twice_zinc] 
      300s  b: Zn(OH)2(s) (g)=0; b: pH=5.327
      602s  b: Zn(OH)2(s) (g)=0.496; b: pH=8.107
      904s  b: Zn(OH)2(s) (g)=0; b: pH=13.26
     1206s  b: Zn(OH)2(s) (g)=0.4952; b: pH=8.139
[ammonia_zinc] 
      300s  b: Zn(OH)2(s) (g)=0; b: pH=5.327
      602s  b: Zn(OH)2(s) (g)=0.4868; b: pH=7.589
      904s  b: Zn(OH)2(s) (g)=0.4969; b: pH=10.5
     1206s  b: Zn(OH)2(s) (g)=0; b: pH=1.102
[base_twice_iron_iii] 
      300s  b: Fe(OH)3(s) (g)=0.01254; b: pH=2.07
      602s  b: Fe(OH)3(s) (g)=0.5343; b: pH=5.497
      904s  b: Fe(OH)3(s) (g)=0.5343; b: pH=13.42
     1206s  b: Fe(OH)3(s) (g)=0.5343; b: pH=5.36
[ammonia_iron_iii] 
      300s  b: Fe(OH)3(s) (g)=0.01254; b: pH=2.07
      602s  b: Fe(OH)3(s) (g)=0.5339; b: pH=3.144
      904s  b: Fe(OH)3(s) (g)=0.5343; b: pH=10.33
     1206s  b: Fe(OH)3(s) (g)=0; b: pH=1.125
[base_twice_copper] 
      300s  b: Cu(OH)2(s) (g)=0; b: pH=4.621
      602s  b: Cu(OH)2(s) (g)=0.4875; b: pH=6.834
      904s  b: Cu(OH)2(s) (g)=0.4839; b: pH=13.43
     1206s  b: Cu(OH)2(s) (g)=0.4848; b: pH=6.806
[ammonia_copper] 
      300s  b: Cu(OH)2(s) (g)=0; b: pH=4.621
      602s  b: Cu(OH)2(s) (g)=0.4813; b: pH=6.383
      904s  b: Cu(OH)2(s) (g)=0.06804; b: pH=11.24
     1206s  b: Cu(OH)2(s) (g)=0; b: pH=1.101
[base_twice_aluminium] 
      300s  b: Al(OH)3(s) (g)=0; b: pH=3.498
      602s  b: Al(OH)3(s) (g)=0.39; b: pH=6.002
      904s  b: Al(OH)3(s) (g)=0; b: pH=13.36
     1206s  b: Al(OH)3(s) (g)=0.3898; b: pH=5.956
[ammonia_aluminium] 
      300s  b: Al(OH)3(s) (g)=0; b: pH=3.498
      602s  b: Al(OH)3(s) (g)=0.3867; b: pH=5.257
      904s  b: Al(OH)3(s) (g)=0.1434; b: pH=10.24
     1206s  b: Al(OH)3(s) (g)=0; b: pH=1.113
[locked_pair] 
      300s  b: AgCl(s) (g)=0.6999; b: pH=5.611
      602s  b: AgCl(s) (g)=0; b: pH=11.74
      904s  b: AgCl(s) (g)=0.6994; b: pH=1.143
[swap] 
      900s  b: Cu(s) (g)=0.3176; b: Zn(s) (g)=0.2732; b: pH=5.303
[swap_in_acid] 
      900s  b: Cu(s) (g)=0.3176; b: Zn(s) (g)=0.2669; b: pH=0.5992
```

## With fire, and three metals at once

```
[fire_acid_black]  0.40 g black oxide in 0.25 M acid brought to the boil: 0 g left at 428 s (cold, a stronger acid leaves 96 % in 10 min)
[fire_on_blue]     0.49 g blue hydroxide in boiling water: 0.41 g blue and 0.06 g black after 729 s (slow)
[boss1_lye]        iron, copper and zinc, 3 mmol each, in too much lye: iron 0.321 g (all) and copper 0.238 g (81 %) solid, zinc 0
[boss2_ammonia]    those two solids in 2.5 M ammonia, 20 min: iron all solid, copper 0.178 of 0.29 g still solid (slow at pH 12.6)
```

## Metals: the ladder

5 mmol of each metal (3000 grains) in 50 mL holding twice what it could swap for (0.2 M; silver 0.4 M), or in 1 M acid
or lye; stirred 15 min at 20 °C. The share of the metal used, and the other metal that came out.

```
metal       + zinc               + iron               + copper             + silver             + acid               + lye               
magnesium   90% used, 294 mg     91% used, 253 mg     92% used, 292 mg     100% used, 1078 mg   100% used            0% used             
zinc        0% used              79% used, 222 mg     81% used, 258 mg     98% used, 1059 mg    1% used              0% used             
iron        -0% used, 0 mg       -0% used             75% used, 237 mg     95% used, 1022 mg    0% used              -0% used            
copper      0% used, 0 mg        0% used, 0 mg        0% used              94% used, 1011 mg    0% used              0% used             
silver      0% used, 0 mg        0% used, 0 mg        0% used, 0 mg        0% used              0% used              0% used             
aluminium   0% used, 0 mg        0% used, 0 mg        0% used, 0 mg        0% used, 0 mg        0% used              13% used
```

- **A clean ladder:** magnesium, zinc, iron, copper, silver. Each brings out every metal below it and none above it.
- **Acid does not follow the ladder at this pace:** magnesium goes, zinc loses 1 % and iron nothing one can see. A player
  who has seen zinc fizz will expect more; whether pure zinc and iron are this slow is to be checked against a source.
- **Aluminium stands outside it:** it brings out nothing, though it stands above zinc. Its oxide skin does this in
  reality too. Only lye touches it.

## Ammonia with ammonium chloride

5 mmol of each hydroxide (0.39, 0.50, 0.49, 0.53 and 0.29 g) in 2 M ammonia, plain and with 2 M ammonium chloride.

```
[aluminium_hydroxide_plain] 
      600s  b: Al(OH)3(s) (g)=0.06563; b: pH=10.88
     1200s  b: Al(OH)3(s) (g)=0.06748; b: pH=10.88
[aluminium_hydroxide_ammonium] 
      600s  b: Al(OH)3(s) (g)=0.3568; b: pH=9.646
     1200s  b: Al(OH)3(s) (g)=0.3571; b: pH=9.646
[zinc_hydroxide_plain] 
      600s  b: Zn(OH)2(s) (g)=0.4966; b: pH=11.92
     1200s  b: Zn(OH)2(s) (g)=0.4966; b: pH=11.92
[zinc_hydroxide_ammonium] 
      600s  b: Zn(OH)2(s) (g)=0.4969; b: pH=9.649
     1200s  b: Zn(OH)2(s) (g)=0.4969; b: pH=9.648
[copper_hydroxide_plain] 
      600s  b: Cu(OH)2(s) (g)=0.4399; b: pH=12.43
     1200s  b: Cu(OH)2(s) (g)=0.4398; b: pH=12.43
[copper_hydroxide_ammonium] 
      600s  b: Cu(OH)2(s) (g)=0; b: pH=9.635
     1200s  b: Cu(OH)2(s) (g)=0; b: pH=9.639
[iron_iii_hydroxide_plain] 
      600s  b: Fe(OH)3(s) (g)=0.5345; b: pH=11.93
     1200s  b: Fe(OH)3(s) (g)=0.5345; b: pH=11.92
[iron_iii_hydroxide_ammonium] 
      600s  b: Fe(OH)3(s) (g)=0.5345; b: pH=9.649
     1200s  b: Fe(OH)3(s) (g)=0.5345; b: pH=9.648
[magnesium_hydroxide_plain] 
      600s  b: Mg(OH)2(s) (g)=0.2915; b: pH=11.93
     1200s  b: Mg(OH)2(s) (g)=0.2915; b: pH=11.92
[magnesium_hydroxide_ammonium] 
      600s  b: Mg(OH)2(s) (g)=0.2046; b: pH=9.679
     1200s  b: Mg(OH)2(s) (g)=0.2034; b: pH=9.68
```

**The salt changes what ammonia does.** Copper: 90 % stays in ammonia alone, all of it goes with the salt. Aluminium the
other way: 17 % stays alone, 92 % with it. Rust stays in both. A third of the magnesium goes with the salt, none without.

## The first chain's steps

`full_salt`: 10 g of table salt in 20 mL, then 20 mL more. `heat_cool`: 30 mL heated past 80 °C, then two hours cooling.
`acid_lye_salt`: 25 mmol of each, then boiled dry. `chalk`: 1 g in 10 and 30 mmol of acid. `three_metals_0.04` failed to
open (the bench built it with its solids already out) and was tried again by pouring, below.

```
[full_salt] 
      900s  b: NaCl(s) (g)=2.864
     1801s  b: NaCl(s) (g)=0
[heat_cool_potassium_nitrate] 
      600s  b: KNO3(s) (g)=13.28; b: temperature (C)=12.14
      690s  b: KNO3(s) (g)=0; b: temperature (C)=82.59
     7890s  b: KNO3(s) (g)=0.1527; b: temperature (C)=21.12
[heat_cool_sodium_chloride] 
      600s  b: NaCl(s) (g)=3.298; b: temperature (C)=18.58
      663s  b: NaCl(s) (g)=2.835; b: temperature (C)=83.19
     7863s  b: NaCl(s) (g)=3.866; b: temperature (C)=21.73
[acid_lye_salt] 
       21s  b: pH=5.553; b: temperature (C)=26.2
      889s  b: NaCl(s) (g)=1.456; b: NaOH(aq) (g)=0
[chalk_0.01] 
      600s  b: CaCO3(s) (g)=0.4943; b: pH=6.274
[chalk_0.03] 
      600s  b: CaCO3(s) (g)=0; b: pH=0.8647
[ammonia_copper_rust] 
      600s  b: Cu(OH)2(s) (g)=0; b: Fe(OH)3(s) (g)=0.32
[three_metals_0.024] 
      600s  b: Fe(OH)3(s) (g)=0.3206; b: Cu(OH)2(s) (g)=0.2927; b: Zn(OH)2(s) (g)=0.2814; b: pH=12.54
[three_metals_0.03] 
      600s  b: Fe(OH)3(s) (g)=0.3206; b: Cu(OH)2(s) (g)=0.2925; b: Zn(OH)2(s) (g)=0.1851; b: pH=12.94
[three_metals_0.04] FAILED chem_tool: the bench cannot be built: a particle count is for a solid, at least one where the solid is, none where it is not
```

A seed (0.2 g at 35 °C), and more and more lye poured on 3 mmol each of iron, copper and zinc:

```
[seed_0] 
     1567s  b: KNO3(s) (g)=0; b: temperature (C)=35
     2767s  b: KNO3(s) (g)=7.3e-06; b: temperature (C)=26.4
     3967s  b: KNO3(s) (g)=0.001591; b: temperature (C)=23.22
     5167s  b: KNO3(s) (g)=0.01494; b: temperature (C)=21.88
[seed_0.2] 
     1567s  b: KNO3(s) (g)=0; b: temperature (C)=35
     2767s  b: KNO3(s) (g)=3.625; b: temperature (C)=29.12
     3967s  b: KNO3(s) (g)=7.561; b: temperature (C)=26.64
     5167s  b: KNO3(s) (g)=9.396; b: temperature (C)=24.19
[lye_0.021] 
      901s  b: Fe(OH)3(s) (g)=0.3206; b: Cu(OH)2(s) (g)=0.2927; b: Zn(OH)2(s) (g)=0.2974; b: pH=8.138
[lye_0.026] 
      901s  b: Fe(OH)3(s) (g)=0.3206; b: Cu(OH)2(s) (g)=0.2926; b: Zn(OH)2(s) (g)=0.2663; b: pH=12.71
[lye_0.03] 
      901s  b: Fe(OH)3(s) (g)=0.3206; b: Cu(OH)2(s) (g)=0.2923; b: Zn(OH)2(s) (g)=0.2104; b: pH=12.92
[lye_0.035] 
      901s  b: Fe(OH)3(s) (g)=0.3206; b: Cu(OH)2(s) (g)=0.2895; b: Zn(OH)2(s) (g)=0.1186; b: pH=13.06
[lye_0.04] 
      901s  b: Fe(OH)3(s) (g)=0.3206; b: Cu(OH)2(s) (g)=0.2787; b: Zn(OH)2(s) (g)=0.01247; b: pH=13.14
[lye_0.045] 
      901s  b: Fe(OH)3(s) (g)=0.3206; b: Cu(OH)2(s) (g)=0.2237; b: Zn(OH)2(s) (g)=0; b: pH=13.27
[lye_0.05] 
      901s  b: Fe(OH)3(s) (g)=0.3206; b: Cu(OH)2(s) (g)=0.03404; b: Zn(OH)2(s) (g)=0; b: pH=13.38
[lye_0.06] 
      901s  b: Fe(OH)3(s) (g)=0.3206; b: Cu(OH)2(s) (g)=0; b: Zn(OH)2(s) (g)=0; b: pH=13.53
```

## Where the engine and real chemistry part

- **Zinc hydroxide in ammonia stays solid here.** In reality it dissolves, as zinc's ammonia complex. The tables lack
  it, and nickel's, cobalt's and cadmium's (Pack, 2026-12-21; a stage for them is planned). Until then no puzzle sets
  ammonia against zinc.
- **Aluminium is not wrong, my first test was.** In plain 2 M ammonia (pH 10.9) 17 % stays solid. The textbook's test
  holds the pH near 9 with ammonium chloride (Pack); run so, 92 % stays (below).
- Copper hydroxide in strong lye leaks (19 % in the three metals' run). To be checked against a measured solubility.
