from h import *
import h
from c import tip,pour,P
def bk(id,x,c=None,ml=250): return V(id,'beaker',ml,[x,22],c)
def sol(g,n=1000000): return {'g':g,'particles':n}
fun=lambda i,x:V(i,'filter_funnel',100,[2*x-8,8],wall=40); fl=lambda i,x:V(i,'conical_flask',250,[2*x-10,22])
stir=lambda v,o=True:dict(do='stir',vessel=v,on=o)
F=[dict(do='heat',burner='burner',vessel='b')]; val=lambda v:[dict(do='valve',burner='burner',to=v)]
filt=lambda b,f,s,ml:[stir(b),dict(do='wait',seconds=5),pour(b,f),tip(b,f,s)]

W1=dict(do='attach',item='f1',to='g1')
# save the salt: weak acid takes chalk, saltpetre and salt; filled with spare salt first, only the first two
for full in(0,1):
    it=[bk('b',4,{'water':50,'hydrochloric_acid_aq':(.05,)}),V('m','beaker',50,[12,23],{'sodium_chloride':sol(6),'calcium_carbonate':sol(1),'potassium_nitrate':sol(1)}),V('x','beaker',50,[17,23],{'sodium_chloride':sol(30)}),fun('f1',18),fl('g1',20),fun('f2',24),fl('g2',26)]
    s=[W1,dict(do='attach',item='f2',to='g2'),stir('b')]
    if full: s+=[tip('x','b','sodium_chloride')]+W(1200)+[pour('b','f1'),tip('b','f1','sodium_chloride')]+W(600)+[dict(do='detach',item='f1'),pour('g1','b')]
    s+=[tip('m','b',k) for k in('sodium_chloride','calcium_carbonate','potassium_nitrate')]+W(900)+R('b','sodium_chloride.g','calcium_carbonate.g','potassium_nitrate.g')
    run(f'save_salt_full{full}',it,s)
# saltpetre out of a mixture with salt, by heat and cold alone
it=[bk('b',26,{'water':30}),V('m','beaker',50,[18,23],{'potassium_nitrate':sol(18),'sodium_chloride':sol(4)}),V('k','beaker',50,[12,23],{'potassium_nitrate':sol(.1,2000)}),BUR]
run('hot_cold_part',it,[stir('b'),tip('m','b','potassium_nitrate'),tip('m','b','sodium_chloride')]+W(300)+F+val(.2)+[dict(do='wait_until',item='b',above_c=60,timeout=2000)]+val(0)+R('b','potassium_nitrate.g','sodium_chloride.g')+[dict(do='wait_until',item='b',below_c=38,timeout=5000),tip('k','b','potassium_nitrate')]+W(7200)+R('b','potassium_nitrate.g','sodium_chloride.g','celsius'))
# each solid its own limit: 8 g in 30 mL
for k in('sodium_chloride','sodium_bicarbonate','potassium_nitrate'):
    run('limit_'+k,[bk('b',26,{'water':30}),V('j','beaker',50,[18,23],{k:sol(8)})],[stir('b'),tip('j','b',k)]+W(900)+R('b',k+'.g'))
h._end()
