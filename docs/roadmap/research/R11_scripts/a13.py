from a0 import *
BTB='sodium_bromothymol_blue_aq'; Y='bromothymol_blue_ion.mol'; B='bromothymol_blue_dianion.mol'; Bi='sodium_bicarbonate'
# green: chalk stops by itself; lye jumps over it
it=[bk('b',18,{'water':50,HCl:(.02,),BTB:(2e-6,)}),jar('j',10,Ch,3),fun('f',30),fl('g',32)]
run('a green by chalk',it,[stir('b'),tip('j','b',Ch)]+W(600)+R('b','ph',Y,B)+filt('b','f','g',Ch)+R('g','ph',Y,B)+W(1800)+R('g','ph',Y,B))
it=[bk('b',18,{'water':50,HCl:(.02,),BTB:(2e-6,)}),bk('q',26,{'water':50,NaOH:(.022,)})]
run('a green by lye',it,[stir('b'),pour('q','b',44.5)]+W(3)+sum([[pour('q','b',.5)]+W(3)+R('b','ph',Y,B) for _ in range(6)],[]))
# hot without a fire: the rest in strong acid; water, or lye
for t,c in(('water',{}),('lye',{NaOH:(.1,)})):
    run('b saltpetre in acid, and '+t,[bk('b',18,{'water':25,HCl:(.1,)}),jar('j',10,Sp,24),bk('q',26,{'water':25,**c})],[stir('b'),tip('j','b',Sp)]+W(600)+R('b',Sp+'.g','celsius')+[pour('q','b')]+W(120)+R('b',Sp+'.g','celsius')+W(120)+R('b',Sp+'.g','celsius'))
# mixed without a bubble: acid into soda, soda into acid; the gas carbon left of 20 mmol
for t,a,b in(('acid into soda','a','s'),('soda into acid','s','a')):
    run('c '+t,[bk('a',18,{'water':50,HCl:(.015,)}),bk('s',26,{'water':50,Soda:(.02,)})],[stir('a'),stir('s')]+sum([[pour(a,b,4.99)]+W(20) for _ in range(9)],[])+[pour(a,b)]+W(60)+R(b,'ph','bicarbonate_ion.mol','carbonate_ion.mol','carbon_dioxide_aq.mol'))
# the kettle: calcium and baking soda, clear; boiled
run('d kettle',[bk('b',18,{'water':100,'calcium_chloride_aq':(.002,),'sodium_bicarbonate_aq':(.004,)}),BUR],W(60)+R('b',Ch+'.g','ph')+[dict(do='heat',burner='burner',vessel='b')]+val(.2)+[upto('b',95)]+R('b',Ch+'.g','ph')+val(.1)+W(300)+R('b',Ch+'.g','ph','liquid_ml'))
# vinegar's salt eats strong acid's bite: rust, and what table salt does; and smell: vinegar made
run('e rust saved',[bk('b',18,{'water':50}),jar('s',10,'sodium_acetate',4),jar('j',5,Rust,.5),bk('q',26,{'water':30,HCl:(.02,)})],[stir('q'),tip('s','q','sodium_acetate')]+W(300)+R('q','ph',Vin+'.mol')+[tip('j','q',Rust)]+W(900)+R('q',Rust+'.g','ph'))
# baryta and acid: what is left in the water, against lye and against chalk
for t,x in(('baryta',{BaOH:(.005,)}),('lye',{NaOH:(.01,)})):
    run('f water left by '+t,[bk('b',18,{'water':50,H2SO4:(.005,)}),bk('q',26,{'water':50,**x}),fun('f',30),fl('g',32),BUR],[stir('b'),pour('q','b')]+W(120)+([dict(do='attach',item='f',to='g'),pour('b','f'),tip('b','f','barium_sulfate')] if x.get(BaOH) else [dict(do='attach',item='f',to='g'),pour('b','f')])+W(60)+R('g','us_cm','ph'))
# baking soda boiled: its gas leaves, the lye in it stays
run('g baking soda boiled',[bk('b',18,{'water':100,'sodium_bicarbonate_aq':(.02,)}),BUR],W(5)+R('b','ph')+[dict(do='heat',burner='burner',vessel='b')]+val(.2)+[upto('b',99)]+W(400)+R('b','ph','bicarbonate_ion.mol','carbonate_ion.mol','liquid_ml'))
end()
