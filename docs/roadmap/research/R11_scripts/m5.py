# 5 mmol of a hydroxide in 50 mL: 2 M ammonia, plain and with 2 M ammonium chloride
from h import *
import h
from c import tip,P
for s,m in dict(aluminium_hydroxide=78.0,zinc_hydroxide=99.4,copper_hydroxide=97.6,iron_iii_hydroxide=106.9,magnesium_hydroxide=58.3).items():
    for tag,c in dict(plain={},ammonium={'ammonium_chloride_aq':(.1,)}).items():
        it=[V('b','beaker',250,[26,22],{'water':50,'ammonia_aq':(.1,),**c}),V('j','beaker',50,[18,23],{s:{'g':.005*m,**P}})]
        run(f'{s}_{tag}',it,[dict(do='stir',vessel='b',on=True),tip('j','b',s)]+sum([W(600)+R('b',s+'.g','ph') for _ in range(2)],[]))
h._end()
