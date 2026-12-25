from a0 import *
R_=lambda v,*q:R(v,*q)
# pure water out of acid: baryta and sulfuric acid
for t,n in(('equal',.005),('under',.004),('over',.006)):
    run('b baryta '+t,[bk('b',18,{'water':50,H2SO4:(.005,)}),bk('q',26,{'water':50,BaOH:(n,)}),fun('f',32),fl('g',34)],[stir('b'),pour('q','b')]+W(300)+R('b','barium_sulfate.g','ph')+filt('b','f','g','barium_sulfate')+R('g','ph','liquid_ml','conductivity'))
# rust or chalk: vinegar, strong acid
for t,a in(('vinegar',{Vin:(.05,)}),('strong',{HCl:(.05,)}),('watered strong',{HCl:(.005,)})):
    run('c rust and chalk in '+t,[bk('b',26,{'water':50,**a}),V('m','beaker',50,[18,23],{Rust:sol(.5),Ch:sol(1)})],[stir('b'),tip('m','b',Rust),tip('m','b',Ch)]+W(900)+R('b',Rust+'.g',Ch+'.g','ph'))
# sharp now, or much in store: 2 g chalk (40 mmol)
for t,a in(('sharp',{HCl:(.01,)}),('store',{Vin:(.06,)})):
    run('d chalk in '+t,[bk('b',26,{'water':50,**a}),jar('j',18,Ch,2)],[stir('b')]+W(5)+R('b','ph')+[tip('j','b',Ch)]+W(1800)+R('b',Ch+'.g','ph'))
# aluminium's white: kept from a strong acid by lye? by vinegar's salt?
for t,c in(('water',{}),('lye equal',{NaOH:(.02,)}),('lye over',{NaOH:(.03,)}),('lye under',{NaOH:(.015,)}),('acetate',{Ac:(.04,)})):
    run('e alumina saved by '+t,[bk('b',26,{'water':50,HCl:(.02,)}),bk('q',34,{'water':30,**c}),jar('j',18,AlH,.5)],[stir('b'),pour('q','b')]+W(30)+R('b','ph')+[tip('j','b',AlH)]+W(900)+R('b',AlH+'.g','ph'))
# lye on zinc water: all, some; then acid back
run('f zinc, all the lye',[bk('b',26,{'water':50,'zinc_nitrate_aq':(.005,)}),bk('q',34,{'water':50,NaOH:(.04,)}),bk('a',42,{'water':30,HCl:(.02,)})],[stir('b'),pour('q','b',13)]+W(60)+R('b',ZnH+'.g','ph')+[pour('q','b')]+W(300)+R('b',ZnH+'.g','ph')+[pour('a','b')]+W(300)+R('b',ZnH+'.g','ph'))
# rust out of the blue: lye all, lye little, chalk
Fe='iron_iii_nitrate_aq'; Cu='copper_nitrate_aq'
for t,n in((.006,.006),(.009,.009),(.012,.012),(.02,.02)):
    run(f'g rust from blue, lye {n}',[bk('b',26,{'water':50,Fe:(.003,),Cu:(.005,)}),bk('q',34,{'water':30,NaOH:(n,)})],[stir('b'),pour('q','b')]+W(900)+R('b',Rust+'.g',CuH+'.g','ph'))
for t,s,g in(('chalk',Ch,2),('blue solid',CuH,2)):
    run('g rust from blue, '+t,[bk('b',26,{'water':50,Fe:(.003,),Cu:(.005,)}),jar('j',18,s,g)],[stir('b'),tip('j','b',s)]+W(1800)+R('b',Rust+'.g',CuH+'.g',Ch+'.g','ph'))
end()
