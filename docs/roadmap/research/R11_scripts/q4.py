from h import *
import h
from c import tip,pour,P
sol=lambda g,n=1000000:{'g':g,'particles':n}
bk=lambda id,x,c=None,ml=250,**k:V(id,'beaker',ml,[x,22],c,**k); jar=lambda id,x,s,g,n=1000000:V(id,'beaker',50,[x,23],{s:sol(g,n)})
fun=lambda i,x:V(i,'filter_funnel',100,[x,8],wall=40); fl=lambda i,x:V(i,'conical_flask',250,[x,22])
stir=lambda v,o=True:dict(do='stir',vessel=v,on=o); val=lambda v:[dict(do='valve',burner='burner',to=v)]
heat=lambda v,c,p=.2:[dict(do='heat',burner='burner',vessel=v)]+val(p)+[dict(do='wait_until',item=v,above_c=c,timeout=2000)]+val(0)+[dict(do='unheat',burner='burner')]
A='hydrochloric_acid_aq'; L='sodium_hydroxide_aq'; N='potassium_nitrate'; C='sodium_chloride'; K='calcium_carbonate'

for t,pr in(('all',dict(all=True)),('ml',dict(ml=45)),('rate',dict(rate=.5))):
    it=[bk('b',26,{'water':50}),bk('o',34),jar('j',18,'copper_oxide',.5,2000000)]
    s=[tip('j','b','copper_oxide'),stir('b')]+W(60)
    if t=='rate': s+=[dict(do='hold',item='b',over='o'),{'do':'pour','from':'b','rate':.5}]+W(20)+[{'do':'pour','from':'b','rate':0},dict(do='unpour',item='b')]
    else: s+=[{'do':'pour','from':'b','to':'o',**pr}]+W(1)
    run('oxide poured by '+t,it,s+R('b','copper_oxide.g','liquid_ml','suspended')+W(30)+R('o','copper_oxide.g','liquid_ml'))
h._end()
