# (the tube carried next to nothing over: the flask stayed at the room's pressure; not settled whether my tube lay wrong)
from a0 import *
Bi='sodium_bicarbonate'; q=3.1915
# gas led by a glass tube into another cup's liquid
def tube(t,c,extra,n=.05,g=4):
    ax=(18+3)*q-.2; bx=(31+3)*q
    it=[V('b','conical_flask',250,[18,23],{'water':50,HCl:(n,)}),jar('j',10,Bi,g,20),dict(id='st',kind='stopper',wall='latex',wall_g=8,hold_n=30,loss=.1),V('d','beaker',250,[31,23],{'water':100,**c})]
    s=[dict(do='tubing',id='u',bore_mm=5,path=[[ax,15],[ax,40],[bx,40],[bx,9]]),stir('b'),stir('d'),tip('j','b',Bi),dict(do='attach',item='st',to='b')]
    run('a led into '+t,it,s+sum([W(w)+R('d','ph','liquid_ml',*extra)+R('b','kpa') for w in(60,240,600,1200)],[]))
tube('limewater',{'calcium_hydroxide_aq':(.0015,)},(Ch+'.g',)); tube('lye',{NaOH:(.02,)},('bicarbonate_ion.mol','carbonate_ion.mol'))
# everything back
it=[V('m','beaker',50,[4,23],{Sa:sol(3),Ch:sol(1),Rust:sol(.5)}),bk('b',10,{'water':50}),bk('v',16,{'water':50,Vin:(.04,)}),bk('q',22,{'water':20,Soda:(.03,)}),fun('f',28),fl('g',30),fun('f2',34),fl('g2',36),fun('f3',42),fl('g3',44),BUR]
s=[stir('b'),stir('v')]+[tip('m','b',x) for x in(Sa,Ch,Rust)]+W(300)+filt('b','f','g',Ch,Rust)
s+=[dict(do='detach',item='f'),tip('f','v',Ch),tip('f','v',Rust)]+W(600)+R('v',Ch+'.g',Rust+'.g','ph')+filt('v','f2','g2',Rust)+R('f2',Rust+'.g')
s+=[dict(do='detach',item='f2'),stir('g2'),pour('q','g2')]+W(300)+R('g2',Ch+'.g','ph')+filt('g2','f3','g3',Ch)+R('f3',Ch+'.g')
s+=[dict(do='heat',burner='burner',vessel='g')]+val(.12)+[dict(do='wait_until',item='g',species='water',below_g=.5,timeout=3000)]+val(0)+R('g',Sa+'.g')
run('b everything back',it,s)
end()
