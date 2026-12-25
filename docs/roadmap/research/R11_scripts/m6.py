from h import *
import h
from c import tip,pour,P
A='hydrochloric_acid_aq'; L='sodium_hydroxide_aq'
b=lambda w,c={},**k:V('b','beaker',250,[26,22],{'water':w,**{a:(v,) for a,v in c.items()}},**k); st=[dict(do='stir',vessel='b',on=True)]; off=[dict(do='stir',vessel='b',on=False)]
j=lambda s,g,id='j',x=18:V(id,'beaker',50,[x,23],{s:{'g':g,**P}})
F=[dict(do='heat',burner='burner',vessel='b')]; val=lambda v:[dict(do='valve',burner='burner',to=v)]
# water holds only so much; more water, or heat (saltpetre), or heat (table salt)
run('full_salt',[b(20),j('sodium_chloride',10),V('w','beaker',50,[30,23],{'water':20})],st+[tip('j','b','sodium_chloride')]+W(900)+R('b','sodium_chloride.g')+[pour('w','b')]+W(900)+R('b','sodium_chloride.g'))
for s in('potassium_nitrate','sodium_chloride'):
    run('heat_cool_'+s,[b(30),j(s,20 if s[0]=='p' else 14),BUR],st+[tip('j','b',s)]+W(600)+R('b',s+'.g','celsius')+F+val(.3)+[dict(do='wait_until',item='b',above_c=80,timeout=900)]+val(0)+W(5)+R('b',s+'.g','celsius')+W(7200)+R('b',s+'.g','celsius'))
# acid and lye make table salt, and warmth
run('acid_lye_salt',[b(25,{A:.025}),V('l','beaker',50,[30,23],{'water':25,L:(.025,)}),BUR],st+[pour('l','b')]+W(20)+R('b','ph','celsius')+off+F+val(.15)+[dict(do='wait_until',item='b',species='water',below_g=.01,timeout=3000)]+val(0)+R('b','sodium_chloride.g','sodium_hydroxide_aq.g'))
# a little acid is used up: chalk left over
for a in(.01,.03): run(f'chalk_{a}',[b(50,{A:a}),j('calcium_carbonate',1.0)],st+[tip('j','b','calcium_carbonate')]+W(600)+R('b','calcium_carbonate.g','ph'))
# ammonia (with its salt) carries copper past rust
run('ammonia_copper_rust',[b(50,{'ammonia_aq':.1,'ammonium_chloride_aq':.05}),j('copper_hydroxide',.29),j('iron_iii_hydroxide',.32,'k',14)],st+[tip('j','b','copper_hydroxide'),tip('k','b','iron_iii_hydroxide')]+W(600)+R('b','copper_hydroxide.g','iron_iii_hydroxide.g'))
# the test's first step with just a little too much lye: does copper still leak?
for x in(.024,.03,.04): run(f'three_metals_{x}',[b(80,{'iron_iii_nitrate_aq':.003,'copper_nitrate_aq':.003,'zinc_nitrate_aq':.003,L:x})],st+W(600)+R('b','iron_iii_hydroxide.g','copper_hydroxide.g','zinc_hydroxide.g','ph'))
h._end()
