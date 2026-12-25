# the failing ideas and steps the walkthroughs told and nothing had run yet: puzzles 6 to 32
from a0 import *
BTB='sodium_bromothymol_blue_aq'; Y='bromothymol_blue_ion.mol'; B='bromothymol_blue_dianion.mol'; Cs='copper_sulfate_aq'
f1=lambda x=30:[fun('f',x),fl('g',x+2)]
run('6 dry powder on the paper',[V('m','beaker',50,[10,23],{Sa:sol(3),Ch:sol(1)}),*f1()],[dict(do='attach',item='f',to='g'),tip('m','f',Sa),tip('m','f',Ch)]+W(60)+R('f',Sa+'.g',Ch+'.g'))
for t,full in(('washed with water',0),('in full water',1)):
    it=[bk('b',18,{'water':50}),V('m','beaker',50,[10,23],{Sa:sol(6),Sp:sol(1)}),jar('x',4,Sa,30),fun('f',30),fl('g',32),fun('f2',40),fl('g2',42)]
    s=[stir('b')]+([tip('x','b',Sa)]+W(1200)+filt('b','f','g',Sa)+[dict(do='detach',item='f'),stir('g')] if full else []); v='g' if full else 'b'
    s+=[tip('m',v,Sa),tip('m',v,Sp)]+W(900)+R(v,Sa+'.g',Sp+'.g')+(filt(v,'f2','g2',Sa)+R('f2',Sa+'.g',Sp+'.g') if full else [])
    run('10 dirty salt '+t,it,s)
run('15 filtered, and cooled',[bk('b',18,{'water':40,Sa+'_aq':(.05,)},wall=100),bk('i',10,{'water':150,'ice':sol(50,1000)},ml=1000,wall=300),*f1()],[dict(do='attach',item='f',to='g'),pour('b','f')]+W(60)+R('g',Sa+'_aq.g')+R('f','liquid_ml'))
run('17 a nail',[bk('b',18,{'water':50,Cs:(.005,)}),V('n','beaker',50,[10,23],{'iron':sol(5,1)}),*f1()],[stir('b'),tip('n','b','iron')]+W(3600)+R('b','copper.g','iron.g','copper_ion.mol'))
run('17 blue water filtered',[bk('b',18,{'water':50,Cs:(.005,)}),*f1()],[dict(do='attach',item='f',to='g'),pour('b','f')]+W(60)+R('g','copper_ion.mol'))
run('23 chalk in the two together',[bk('b',18,{'water':40,HCl:(.04,)}),bk('q',26,{'water':40,NaOH:(.04,)}),jar('j',10,Ch,.2,5)],[stir('b'),pour('q','b'),tip('j','b',Ch)]+W(300)+R('b',Ch+'.g','ph'))
run('24 the colour follows',[bk('a',18,{'water':50,HCl:(.01,),BTB:(2e-6,)}),bk('l',26,{'water':50,NaOH:(.015,),BTB:(2e-6,)}),bk('a2',34,{'water':50,HCl:(.01,)})],[stir('a'),stir('l')]+R('l',Y,B)+[pour('l','a')]+W(5)+R('a','ph',Y,B)+[pour('a2','a')]+W(5)+R('a','ph',Y,B))
run('28 whole',[bk('b',18,{'water':50,Vin:(.05,)}),V('m','beaker',50,[10,23],{Rust:sol(.5),Ch:sol(1)}),*f1()],[stir('b'),tip('m','b',Rust),tip('m','b',Ch)]+W(600)+filt('b','f','g',Rust)+R('f',Rust+'.g',Ch+'.g'))
for t,a in(('sharp',{HCl:(.01,)}),('store',{Vin:(.06,)})): run('29 a pinch of rust in the '+t+' one',[bk('b',18,{'water':50,**a}),jar('j',10,Rust,.05)],[stir('b'),tip('j','b',Rust)]+W(600)+R('b',Rust+'.g'))
run('32 the water boiled dry',[bk('b',18,{'water':50,H2SO4:(.005,)}),bk('q',26,{'water':50,BaOH:(.005,)}),fun('f',34),fl('g',36),BUR],[stir('b'),pour('q','b')]+W(120)+filt('b','f','g','barium_sulfate')+[dict(do='detach',item='f'),dict(do='heat',burner='burner',vessel='g')]+val(.15)+[dict(do='wait_until',item='g',species='water',below_g=.3,timeout=2500)]+val(0)+R('g','solid_ml','liquid_ml'))
end()
