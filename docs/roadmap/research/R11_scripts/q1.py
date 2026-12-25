from h import *
import h
from c import tip,pour,P
sol=lambda g,n=1000000:{'g':g,'particles':n}
bk=lambda id,x,c=None,ml=250,**k:V(id,'beaker',ml,[x,22],c,**k); jar=lambda id,x,s,g,n=1000000:V(id,'beaker',50,[x,23],{s:sol(g,n)})
fun=lambda i,x:V(i,'filter_funnel',100,[x,8],wall=40); fl=lambda i,x:V(i,'conical_flask',250,[x,22])
stir=lambda v,o=True:dict(do='stir',vessel=v,on=o); val=lambda v:[dict(do='valve',burner='burner',to=v)]
heat=lambda v,c,p=.2:[dict(do='heat',burner='burner',vessel=v)]+val(p)+[dict(do='wait_until',item=v,above_c=c,timeout=2000)]+val(0)+[dict(do='unheat',burner='burner')]
A='hydrochloric_acid_aq'; L='sodium_hydroxide_aq'; N='potassium_nitrate'; C='sodium_chloride'; K='calcium_carbonate'
# a: water tried first does not spoil the chalk puzzle
run('a chalk: water, then acid',[bk('b',26,{'water':50}),bk('q',34,{'water':50,A:(.04,)}),jar('j',18,K,1)],[stir('b'),tip('j','b',K)]+W(300)+R('b',K+'.g')+[pour('q','b')]+W(300)+R('b',K+'.g'))
# b: can the liquid simply be poured off? settled, stirred; and beads that float
for t,w,sp,g,n in(('settled',600,K,1,1000000),('at once',0,K,1,1000000),('floating beads',60,'polypropylene',.76,25)):
    it=[bk('b',26,{'water':50}),bk('o',34),jar('j',18,sp,g,n)]
    run('b pour off, '+t,it,[tip('j','b',sp),stir('b')]+W(60)+([stir('b',False)]+W(w) if w else [])+[pour('b','o')]+W(5)+R('b',sp+'.g','liquid_ml')+R('o',sp+'.g','liquid_ml'))
# c: two cups, two solids: one solid a cup fails, half of each in each works
for t,a in(('one solid a cup',((12,0),(0,8))),('half and half',((6,4),(6,4)))):
    it=[bk('b0',20,{'water':20}),bk('b1',28,{'water':20}),jar('s',4,C,12.01),jar('n',9,N,8.01)]
    s=[stir('b0'),stir('b1')]
    for i,(x,y) in enumerate(a): s+=([tip('s',f'b{i}',C,x)] if x else [])+([tip('n',f'b{i}',N,y)] if y else [])
    run('c '+t,it,s+W(1800)+R('b0',C+'.g',N+'.g')+R('b1',C+'.g',N+'.g'))
# d: one cup of water to spare, one burner: which gets which
def d(t,ws,wn,hs,hn):
    it=[bk('s',18,{'water':20,C:sol(9)}),bk('n',26,{'water':20,N:sol(14)}),bk('w',34,{'water':10}),BUR]
    run('d '+t,it,[stir('s'),stir('n')]+([pour('w','s')] if ws else [pour('w','n')])+W(900)+(heat('s',80) if hs else heat('n',60))+R('s',C+'.g','celsius')+R('n',N+'.g','celsius'))
d('water to salt, heat to saltpetre',1,0,0,1); d('heat to salt, water to saltpetre',0,1,1,0)
# e: chalk and saltpetre: filtered hot, or once cold
for t,cool in(('hot',0),('cold',1)):
    it=[bk('b',20,{'water':30,N:sol(15),K:sol(1)}),fun('f',28),fl('g',30),BUR]
    s=[stir('b')]+heat('b',65)+([dict(do='wait_until',item='b',below_c=30,timeout=6000)]+[] if cool else [])
    run('e filtered '+t,it,s+[dict(do='attach',item='f',to='g'),stir('b'),pour('b','f'),tip('b','f',K)]+W(120)+R('f',K+'.g',N+'.g')+R('g',N+'.g','celsius'))
# f: keep the chalk alive in the acid's cup
for t,add in(('watered down',{'water':100}),('lye',{'water':50,L:(.031,)})):
    it=[bk('b',26,{'water':50,A:(.03,)}),bk('q',34,add),jar('j',18,K,1)]
    run('f '+t,it,[stir('b'),pour('q','b')]+W(60)+[tip('j','b',K)]+W(900)+R('b',K+'.g','ph'))
# g: bead raised only by what dissolves
for t,sp in(('chalk',K),('salt',C)):
    it=[bk('b',26,{'water':100}),jar('j',18,sp,10),jar('z',10,'polystyrene',.88,25)]
    run('g '+t,it,[tip('z','b','polystyrene'),tip('j','b',sp),stir('b')]+W(300)+[stir('b',False)]+W(300)+R('b','polystyrene.rests_ml','liquid_ml'))
# h: a grain of salt is no seed for saltpetre
for t,sp in(('salt grain',C),('saltpetre grain',N)):
    it=[bk('b',26,{'water':30,N:sol(20)}),jar('k',18,sp,.2,2000),BUR]
    run('h '+t,it,[stir('b')]+heat('b',80)+[dict(do='wait_until',item='b',below_c=30,timeout=7200),tip('k','b',sp)]+W(1800)+R('b',N+'.g','celsius'))
# i: iodine under water, oil poured on: floats, until stirred
it=[bk('b',26,{'water':40,'iodine':sol(.2)}),bk('q',34,{'cyclohexane':30})]
run('i oil over water',it,[pour('q','b')]+W(300)+R('b','iodine.g','liquids')+[stir('b')]+W(600)+R('b','iodine.g','liquids'))
h._end()
