# the same, puzzles 31 to 44, E and G
from a0 import *
Fn='iron_iii_nitrate_aq'; Cn='copper_nitrate_aq'; Zn='zinc_nitrate_aq'; Al='aluminium_chloride_aq'; SN='sodium_nitrate'; KC='potassium_chloride'
ice=lambda b:[dict(do='wait',seconds=1)]
run('31 left in the cold',[bk('b',18,{'water':50,HCl:(.021,)}),jar('j',10,Ch,1)],[stir('b'),tip('j','b',Ch)]+W(300)+W(3600)+R('b',Ch+'.g','celsius'),celsius=5)
for t,a in(('both, not filtered hot',(SN,KC)),('the first alone',(SN,)),('the second alone',(KC,))):
    g={SN:17,KC:14.9}
    it=[bk('b',18,{'water':30}),V('m','beaker',50,[10,23],{k:sol(g[k]) for k in a}),jar('k',5,Sp,.1,2000),fun('f',30),fl('g',32),BUR]
    run('36 '+t,it,[stir('b')]+[tip('m','b',k) for k in a]+heat('b',85)+W(60)+[dict(do='wait_until',item='b',below_c=40,timeout=5000),tip('k','b',Sp)]+W(5400)+R('b',Sp+'.g',Sa+'.g',SN+'.g',KC+'.g','celsius'))
run('37 filtered, left cold',[bk('b',18,{'water':50,Cn:(.005,)}),fun('f',30),fl('g',32)],[dict(do='attach',item='f',to='g'),pour('b','f')]+W(3600)+R('g','copper_ion.mol','solid_ml','celsius'),celsius=5)
run('37 with acid',[bk('b',18,{'water':50,Cn:(.005,)}),bk('a',26,{'water':30,HNO3:(.03,)})],[stir('b'),pour('a','b')]+W(300)+R('b','copper_ion.mol','solid_ml'))
for ml in(18,20): run(f'40 lye with care, {ml} mL of 50',[bk('b',18,{'water':50,Zn:(.004,),Fn:(.003,)}),bk('q',26,{'water':50,NaOH:(.05,)})],[stir('b'),pour('q','b',ml)]+W(300)+R('b',Rust+'.g',ZnH+'.g','ph'))
run('43 all of the lye',[bk('b',18,{'water':50,Cn:(.003,),Fn:(.003,)}),bk('q',26,{'water':50,NaOH:(.03,)})],[stir('b'),pour('q','b')]+W(900)+R('b',Rust+'.g',CuH+'.g','ph'))
it=[bk('b',18,{'water':60,H2SO4:(.01,)}),jar('j',10,CuO,.7),bk('q',26,{'water':20,NaOH:(.012,)}),BUR]
s=[stir('b'),tip('j','b',CuO)]
for _ in range(4): s+=heat('b',92,.15)+W(100)
run('44 lye for the last acid',it,s+R('b','copper_ion.mol',CuO+'.g','ph')+[pour('q','b')]+W(120)+R('b','copper_ion.mol',CuH+'.g','brochantite.g','ph'))
run('E strong acid first',[bk('b',18,{'water':50,HCl:(.05,)}),V('m','beaker',50,[10,23],{Ch:sol(1),Rust:sol(.5)}),bk('q',26,{'water':30,Soda:(.04,)})],[stir('b'),tip('m','b',Ch),tip('m','b',Rust)]+W(600)+R('b',Ch+'.g',Rust+'.g')+[pour('q','b')]+W(300)+R('b',Ch+'.g',Rust+'.g','ph'))
run('G lye with care',[bk('b',18,{'water':50,Fn:(.003,),Cn:(.003,),Al:(.003,)}),bk('q',26,{'water':50,NaOH:(.0235,)})],[stir('b'),pour('q','b')]+W(300)+R('b',Rust+'.g',CuH+'.g',AlH+'.g','ph'))
end()
