from a0 import *
Fn='iron_iii_nitrate_aq'; Al='aluminium_chloride_aq'
# rust and white out of one water, where the brown hides the white: all the lye, or all the ammonia
for t,x in(('lye',{NaOH:(.04,)}),('ammonia',{Am:(.04,)})):
    run('a rust and white, all the '+t,[bk('b',18,{'water':50,Fn:(.002,),Al:(.004,)}),bk('q',26,{'water':50,**x})],[stir('b'),pour('q','b')]+W(600)+R('b',Rust+'.g',AlH+'.g','ph'))
# soda and acid thrown together at once, either way
for t,a,b in(('acid into soda','a','s'),('soda into acid','s','a')):
    run('b at once, '+t,[bk('a',18,{'water':50,HCl:(.015,)}),bk('s',26,{'water':50,Soda:(.02,)})],[stir('a'),stir('s'),pour(a,b)]+W(120)+R(b,'bicarbonate_ion.mol','carbonate_ion.mol','carbon_dioxide_aq.mol','ph'))
# which cup is the lye: chalk dropped in each; a little acid first
for t,c in(('lye',{NaOH:(.02,)}),('water',{})):
    run('c '+t+': acid first, then chalk',[bk('b',18,{'water':50,**c}),bk('q',26,{'water':20,HCl:(.012,)}),jar('j',10,Ch,.4)],[stir('b'),pour('q','b'),tip('j','b',Ch)]+W(200)+R('b',Ch+'.g'))
# the salts of the first copper water: blue out by lye; filter and fire do not
run('d blue boiled',[bk('b',18,{'water':50,'copper_sulfate_aq':(.01,)}),BUR],[dict(do='heat',burner='burner',vessel='b')]+val(.12)+[dict(do='wait_until',item='b',species='water',below_g=4,timeout=2500)]+val(0)+W(3600)+R('b','copper_sulfate_pentahydrate.g','copper_sulfate.g','copper_sulfate_monohydrate.g',CuO+'.g'))
end()
