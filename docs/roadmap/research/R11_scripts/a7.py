from a0 import *
Am='ammonia_aq'; AmCl='ammonium_chloride'; Mg='magnesium'; Al='aluminium'; Cu='copper'
# blue brought out of the water, and given back
Cn='copper_nitrate_aq'
run('a blue out and in',[bk('b',18,{'water':50,Cn:(.005,)}),bk('q',26,{'water':30,NaOH:(.012,)}),bk('a',34,{'water':30,HNO3:(.012,)}),fun('f',42),fl('g',44)],[stir('b'),pour('q','b')]+W(300)+R('b',CuH+'.g','copper_ion.mol')+filt('b','f','g',CuH)+R('g','copper_ion.mol')+[dict(do='detach',item='f'),tip('f','a',CuH),stir('a')]+W(300)+R('a',CuH+'.g','copper_ion.mol','ph'))
# zinc and rust apart by too much lye, zinc given back by acid
it=[bk('b',18,{'water':50,'zinc_nitrate_aq':(.004,),'iron_iii_nitrate_aq':(.003,)}),bk('q',26,{'water':50,NaOH:(.05,)}),bk('a',34,{'water':50,HNO3:(.06,)}),fun('f',42),fl('g',44)]
run('c rust and zinc by too much lye',it,[stir('b'),pour('q','b')]+W(600)+R('b',Rust+'.g',ZnH+'.g')+filt('b','f','g',Rust)+R('f',Rust+'.g',ZnH+'.g')+[stir('g')]+sum([[pour('a','g',ml)]+W(120)+R('g',ZnH+'.g','ph') for ml in(20,8,4,4,4,8)],[]))
# ammonia: rust and blue apart
for t,x in(('ammonia',{Am:(.1,)}),('ammonia and its salt',{Am:(.1,),AmCl+'_aq':(.1,)}),('lye',{NaOH:(.05,)})):
    run('d rust and blue in '+t,[bk('b',18,{'water':50,Cn:(.003,),'iron_iii_nitrate_aq':(.003,)}),bk('q',26,{'water':50,**x})],[stir('b'),pour('q','b')]+W(900)+R('b',Rust+'.g',CuH+'.g','ph'))
# metals: magnesium off copper by acid; aluminium off magnesium by lye
m=lambda **k:V('m','beaker',50,[10,23],{s:sol(g,3000) for s,g in k.items()})
run('e acid on magnesium and copper',[bk('b',18,{'water':50,HCl:(.06,)}),m(magnesium=.5,copper=.5)],[stir('b'),tip('m','b',Mg),tip('m','b',Cu)]+W(900)+R('b',Mg+'.g',Cu+'.g'))
for t,a,hot in(('acid',{HCl:(.06,)},0),('lye',{NaOH:(.1,)},0),('hot lye',{NaOH:(.1,)},1)):
    run('f aluminium and magnesium in '+t,[bk('b',18,{'water':50,**a}),m(magnesium=.3,aluminium=.3),BUR],[stir('b'),tip('m','b',Mg),tip('m','b',Al)]+(heat('b',80) if hot else [])+W(900)+R('b',Mg+'.g',Al+'.g')+W(2700)+R('b',Mg+'.g',Al+'.g'))
# salt with ammonium salt in it: boiled dry as it is; and with lye
for t,n in(('as it is',0),('with lye',.0187)):
    run('g ammonium salt out of salt, '+t,[bk('b',18,{'water':40,**({NaOH:(n,)} if n else {})}),V('m','beaker',50,[10,23],{Sa:sol(3),AmCl:sol(1)}),BUR],[stir('b'),tip('m','b',Sa),tip('m','b',AmCl),dict(do='heat',burner='burner',vessel='b')]+val(.12)+[dict(do='wait_until',item='b',species='water',below_g=1,timeout=2500)]+val(0)+W(1200)+R('b',Sa+'.g',AmCl+'.g','ammonium_ion.mol'))
# alumina: kept from acid by chalk in excess
run('h alumina saved by chalk',[bk('b',26,{'water':80,HCl:(.02,)}),jar('c',34,Ch,2),jar('j',18,AlH,.5)],[stir('b'),tip('c','b',Ch)]+W(300)+[tip('j','b',AlH)]+W(900)+R('b',AlH+'.g',Ch+'.g','ph'))
for n in(.06,.1): run(f'h alumina saved by vinegar salt {n}',[bk('b',26,{'water':80,HCl:(.02,),Ac:(n,)}),jar('j',18,AlH,.5)],[stir('b'),tip('j','b',AlH)]+W(900)+R('b',AlH+'.g','ph'))
# rust kept from a strong acid by vinegar's salt
for t,c in(('nothing',{}),('salt',{'sodium_chloride_aq':(.05,)}),('vinegar salt',{Ac:(.05,)})):
    run('i rust saved by '+t,[bk('b',26,{'water':50,**c}),jar('j',18,Rust,.5),bk('q',34,{'water':30,HCl:(.02,)})],[stir('b'),tip('j','b',Rust),pour('q','b')]+W(900)+R('b',Rust+'.g','ph'))
end()
