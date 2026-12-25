from h import *
import h
from c import tip,pour,P
A='hydrochloric_acid_aq'; L='sodium_hydroxide_aq'; N='ammonia_aq'
F=[dict(do='heat',burner='burner',vessel='b')]; val=lambda v:[dict(do='valve',burner='burner',to=v)]
b=lambda c:V('b','beaker',250,[26,22],{'water':80,**{k:(v,) for k,v in c.items()}}); st=[dict(do='stir',vessel='b',on=True)]
j=lambda s,g:V('j','beaker',50,[18,23],{s:{'g':g,**P}})
# fire helps acid move the black
run('fire_acid_black',[b({A:.02}),j('copper_oxide',.4),BUR],st+[tip('j','b','copper_oxide')]+F+val(.3)+[dict(do='wait_until',item='b',above_c=85,timeout=900)]+val(.08)+W(300)+R('b','copper_oxide.g','celsius','liquid_ml')+W(300)+R('b','copper_oxide.g','celsius'))
# fire turns the blue solid black: cold acid no longer moves it
run('fire_on_blue',[b({}),j('copper_hydroxide',.49),BUR],st+[tip('j','b','copper_hydroxide')]+F+val(.3)+[dict(do='wait_until',item='b',above_c=85,timeout=900)]+val(.08)+W(600)+R('b','copper_hydroxide.g','copper_oxide.g','celsius'))
# three metals: too much lye keeps zinc moving; ammonia moves copper off iron (the two solids, as the filter would hold them)
mix={'iron_iii_nitrate_aq':.003,'copper_nitrate_aq':.003,'zinc_nitrate_aq':.003,L:.05}
run('boss1_lye',[b(mix)],st+W(600)+R('b','iron_iii_hydroxide.g','copper_hydroxide.g','zinc_hydroxide.g','ph'))
run('boss2_ammonia',[b({N:.2}),V('j','beaker',50,[18,23],{'iron_iii_hydroxide':{'g':.32,**P},'copper_hydroxide':{'g':.29,**P}})],st+[tip('j','b','iron_iii_hydroxide'),tip('j','b','copper_hydroxide')]+W(1200)+R('b','iron_iii_hydroxide.g','copper_hydroxide.g','ph'))
h._end()
