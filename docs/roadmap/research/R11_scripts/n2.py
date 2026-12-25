from h import *
import h
from c import tip,pour,P
def bk(id,x,c=None,ml=250): return V(id,'beaker',ml,[x,22],c)
def sol(g,n=1000000): return {'g':g,'particles':n}
fun=lambda i,x:V(i,'filter_funnel',100,[x,16],wall=40); fl=lambda i,x:V(i,'conical_flask',250,[x,22])
stir=lambda v,o=True:dict(do='stir',vessel=v,on=o)
F=[dict(do='heat',burner='burner',vessel='b')]; val=lambda v:[dict(do='valve',burner='burner',to=v)]
filt=lambda b,f,s,ml:[stir(b),dict(do='wait',seconds=5),pour(b,f,ml),tip(b,f,s)]
AC={'water':40,'hydrochloric_acid_aq':(.48,)}
# the user's puzzle, end to end
it=[bk('a',4,{**AC,'sodium_chloride':sol(3)}),bk('w',10,{'water':40,'calcium_carbonate':sol(1)}),fun('f1',16),fl('g1',18),fun('f2',24),fl('g2',26)]
s=[dict(do='attach',item='f1',to='g1'),dict(do='attach',item='f2',to='g2')]+filt('a','f1','sodium_chloride',45)+filt('w','f2','calcium_carbonate',40)+W(600)
s+=R('f1','sodium_chloride.g','liquid_ml')+R('g1','sodium_chloride.g','liquid_ml')+R('f2','calcium_carbonate.g','liquid_ml')+R('g2','calcium_carbonate.g','liquid_ml')
s+=[dict(do='detach',item='f1'),dict(do='detach',item='f2'),tip('f1','g2','sodium_chloride'),tip('f2','g1','calcium_carbonate'),stir('g1'),stir('g2')]+W(600)+R('g1','calcium_carbonate.g','sodium_chloride.g')+R('g2','sodium_chloride.g','calcium_carbonate.g')
run('swap',it,s)
# what a filter keeps: the solid is wet with what it was in; rinsed, it is not
for rinse in(0,1):
    it=[bk('m',4,{'water':40,'copper_sulfate_aq':(.02,),'calcium_sulfate':None} if 0 else {'water':40,'copper_sulfate_aq':(.02,),'copper_oxide':sol(1)}),fun('f1',16),fl('g1',18),bk('r',24,{'water':30})]
    s=[dict(do='attach',item='f1',to='g1')]+filt('m','f1','copper_oxide',41)+W(600)+R('f1','copper_oxide.g','copper_sulfate_aq.g','liquid_ml')
    if rinse: s+=[pour('r','f1',30)]+W(600)+R('f1','copper_oxide.g','copper_sulfate_aq.g','liquid_ml')
    s+=R('g1','copper_oxide.g','copper_sulfate_aq.g'); run(f'rinse_{rinse}',it,s)
# slaked lime: less of it in hot water
it=[bk('b',26,{'water':100}),V('j','beaker',50,[18,23],{'calcium_hydroxide':sol(.17)}),BUR]
run('lime',it,[stir('b'),tip('j','b','calcium_hydroxide')]+W(1200)+R('b','calcium_hydroxide.g','celsius')+F+val(.3)+[dict(do='wait_until',item='b',above_c=90,timeout=1500)]+val(.06)+W(900)+R('b','calcium_hydroxide.g','celsius'))
# just hot enough: 20 g of saltpetre in 30 mL, what is left at each temperature
it=[bk('b',26,{'water':30}),V('j','beaker',50,[18,23],{'potassium_nitrate':sol(20)}),BUR]
s=[stir('b'),tip('j','b','potassium_nitrate')]+W(600)+F+val(.05)
for c in(20,30,35,40,45,50): s+=[dict(do='wait_until',item='b',above_c=c,timeout=3000)]+R('b','potassium_nitrate.g','celsius')
run('hot_enough',it,s)
h._end()
