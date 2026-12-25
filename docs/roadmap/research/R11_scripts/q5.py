from h import *
import h
from c import tip,pour,P
sol=lambda g,n=1000000:{'g':g,'particles':n}
bk=lambda id,x,c=None,ml=250,**k:V(id,'beaker',ml,[x,22],c,**k); jar=lambda id,x,s,g,n=1000000:V(id,'beaker',50,[x,23],{s:sol(g,n)})
fun=lambda i,x:V(i,'filter_funnel',100,[x,8],wall=40); fl=lambda i,x:V(i,'conical_flask',250,[x,22])
stir=lambda v,o=True:dict(do='stir',vessel=v,on=o); val=lambda v:[dict(do='valve',burner='burner',to=v)]
heat=lambda v,c,p=.2:[dict(do='heat',burner='burner',vessel=v)]+val(p)+[dict(do='wait_until',item=v,above_c=c,timeout=2000)]+val(0)+[dict(do='unheat',burner='burner')]
A='hydrochloric_acid_aq'; L='sodium_hydroxide_aq'; N='potassium_nitrate'; C='sodium_chloride'; K='calcium_carbonate'

hand=lambda a,b,t=8:[dict(do='hold',item=a,over=b),{'do':'pour','from':a,'rate':1}]+W(t)+[{'do':'pour','from':a,'rate':0},dict(do='unpour',item=a)]+W(2)
for name,n in(('coarse chalk',2e5),('fine chalk',1e8)):
    for w in(0,60,600):
        it=[bk('b',26,{'water':50}),bk('o',34),jar('j',18,K,1,int(n))]
        run(f'{name}, left {w} s, poured by hand',it,[tip('j','b',K),stir('b')]+W(60)+([stir('b',False)]+W(w) if w else [])+R('b','suspended')+hand('b','o',2)+R('o',K+'.g','liquid_ml')+R('b',K+'.g','liquid_ml'))
for w in(60,900):
    it=[bk('b',26,{'water':50,'iron_iii_nitrate_aq':(.003,)}),bk('q',34,{'water':30,L:(.009,)}),bk('o',42)]
    run(f'rust made in the water, left {w} s',it,[stir('b'),pour('q','b')]+W(60)+[stir('b',False)]+W(w)+R('b','suspended')+hand('b','o',2)+R('o','iron_iii_hydroxide.g','liquid_ml')+R('b','iron_iii_hydroxide.g','liquid_ml'))
it=[bk('b',26,{'water':50}),bk('o',34),jar('j',18,'polypropylene',.76,25)]
run('floating beads',it,[tip('j','b','polypropylene')]+W(20)+hand('b','o',2)+R('o','polypropylene.g','liquid_ml')+R('b','polypropylene.g','liquid_ml'))
h._end()
