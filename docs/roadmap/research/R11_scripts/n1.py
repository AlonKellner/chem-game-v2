from h import *
import h
from c import tip,pour,P
st=[dict(do='stir',vessel='b',on=True)]
def b(liq): return V('b','beaker',250,[26,22],{k:(v if not isinstance(v,tuple) else v) for k,v in liq.items()})
def j(s,g,n=1000000,id='j',x=18): return V(id,'beaker',50,[x,23],{s:{'g':g,'particles':n}})
water={'water':50}; acid={'water':50,'hydrochloric_acid_aq':(.05,)}; strong={'water':50,'hydrochloric_acid_aq':(.6,)}
oil={'cyclohexane':40}; spirit={'ethanol':40}
# the swap pair: which solid goes in which liquid (2 g; iodine 0.2 g)
for ln,l in dict(water=water,acid=acid,strong_acid=strong,oil=oil,spirit=spirit).items():
    for s,g in(('sodium_chloride',2),('calcium_carbonate',2),('iodine',.2),('potassium_nitrate',2)):
        run(f'pair {s} in {ln}',[b(l),j(s,g)],st+[tip('j','b',s)]+W(600)+R('b',s+'.g'))
# lump or powder, still or stirred
for n,t in((3,'lumps'),(3000000,'powder')):
    for q in(0,1): run(f'speed {t} {"stirred" if q else "still"}',[b(water),j('sodium_chloride',3,n)],(st if q else [])+[tip('j','b','sodium_chloride')]+W(20)+R('b','sodium_chloride.g')+W(100)+R('b','sodium_chloride.g'))
# full of salt, still room for saltpetre; and brine washes saltpetre off salt without taking salt
run('full of salt, then saltpetre',[b(water),j('sodium_chloride',25),j('potassium_nitrate',5,1000000,'k',14)],st+[tip('j','b','sodium_chloride')]+W(1200)+R('b','sodium_chloride.g')+[tip('k','b','potassium_nitrate')]+W(600)+R('b','potassium_nitrate.g','sodium_chloride.g'))
h._end()
