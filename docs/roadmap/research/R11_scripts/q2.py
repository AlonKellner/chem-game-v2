from h import *
import h
from c import tip,pour,P
sol=lambda g,n=1000000:{'g':g,'particles':n}
bk=lambda id,x,c=None,ml=250,**k:V(id,'beaker',ml,[x,22],c,**k); jar=lambda id,x,s,g,n=1000000:V(id,'beaker',50,[x,23],{s:sol(g,n)})
fun=lambda i,x:V(i,'filter_funnel',100,[x,8],wall=40); fl=lambda i,x:V(i,'conical_flask',250,[x,22])
stir=lambda v,o=True:dict(do='stir',vessel=v,on=o); val=lambda v:[dict(do='valve',burner='burner',to=v)]
heat=lambda v,c,p=.2:[dict(do='heat',burner='burner',vessel=v)]+val(p)+[dict(do='wait_until',item=v,above_c=c,timeout=2000)]+val(0)+[dict(do='unheat',burner='burner')]
A='hydrochloric_acid_aq'; L='sodium_hydroxide_aq'; N='potassium_nitrate'; C='sodium_chloride'; K='calcium_carbonate'

for n in(1e6,1e8,1e10,1e12):
    for t,w in(('stirred',0),('left 5 min',300)):
        it=[bk('b',26,{'water':50}),bk('o',34),jar('j',18,K,1,int(n))]
        run(f'fine {n:.0e} {t}',it,[tip('j','b',K),stir('b')]+W(60)+R('b','suspended')+([stir('b',False)]+W(w) if w else [])+[pour('b','o')]+W(5)+R('o',K+'.g'))
# a solid made in the water (acid served, then lye): does it pour along?
it=[bk('b',26,{'water':50,'iron_iii_nitrate_aq':(.003,)}),bk('q',34,{'water':30,L:(.009,)}),bk('o',42)]
for t,w in(('at once',0),('left 10 min',600)): run('rust made in water, '+t,it,[stir('b'),pour('q','b')]+W(60)+([stir('b',False)]+W(w) if w else [])+[pour('b','o')]+W(5)+R('b','iron_iii_hydroxide.g')+R('o','iron_iii_hydroxide.g'))
# chalk and too much saltpetre: cold, the filter holds both; warm, only the chalk
for t,hot in(('cold',0),('warm',1)):
    it=[bk('b',20,{'water':30}),V('m','beaker',50,[12,23],{N:sol(15),K:sol(1)}),fun('f',28),fl('g',30),BUR]
    run('chalk and saltpetre, '+t,it,[stir('b'),tip('m','b',N),tip('m','b',K)]+W(600)+(heat('b',60) if hot else [])+[dict(do='attach',item='f',to='g'),pour('b','f'),tip('b','f',K)]+([] if hot else [tip('b','f',N)])+W(60)+R('f',K+'.g',N+'.g'))
h._end()
