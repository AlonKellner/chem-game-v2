from h import *
import h
from c import tip,pour,P
L='sodium_hydroxide_aq'; st=[dict(do='stir',vessel='b',on=True)]
F=[dict(do='heat',burner='burner',vessel='b')]; val=lambda v:[dict(do='valve',burner='burner',to=v)]
for seed in(0,.2):
    it=[V('b','beaker',250,[26,22],{'water':30}),V('j','beaker',50,[18,23],{'potassium_nitrate':{'g':20,**P}}),V('k','beaker',50,[14,23],{'potassium_nitrate':{'g':.2,'particles':2000}}),BUR]
    s=st+[tip('j','b','potassium_nitrate')]+F+val(.3)+[dict(do='wait_until',item='b',above_c=80,timeout=900)]+val(0)+[dict(do='wait_until',item='b',below_c=35,timeout=7200)]+R('b','potassium_nitrate.g','celsius')
    if seed: s+=[tip('k','b','potassium_nitrate')]
    run(f'seed_{seed}',it,s+sum([W(1200)+R('b','potassium_nitrate.g','celsius') for _ in range(3)],[]))
for x in(.021,.026,.03,.035,.04,.045,.05,.06):
    it=[V('b','beaker',250,[26,22],{'water':50,'iron_iii_nitrate_aq':(.003,),'copper_nitrate_aq':(.003,),'zinc_nitrate_aq':(.003,)}),V('l','beaker',50,[30,23],{'water':30,L:(x,)})]
    run(f'lye_{x}',it,st+[pour('l','b')]+W(900)+R('b','iron_iii_hydroxide.g','copper_hydroxide.g','zinc_hydroxide.g','ph'))
h._end()
