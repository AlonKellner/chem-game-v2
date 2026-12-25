from a0 import *
# red copper out of the black powder: hot acid, filter, iron
it=[bk('b',18,{'water':60,H2SO4:(.01,)}),jar('j',10,CuO,.6),fun('f',30),fl('g',32),V('i','beaker',50,[40,23],{'iron':sol(1,3000)}),BUR]
s=[stir('b'),tip('j','b',CuO)]+heat('b',92,.15)+W(120)+heat('b',92,.15)+W(120)+heat('b',92,.15)+R('b',CuO+'.g')+filt('b','f','g',CuO)+[stir('g'),tip('i','g','iron')]+W(1800)+R('g','copper.g','iron.g','copper_ion.mol','ph')
run('b red out of black',it,s)
# alumina out of a mix with rust and zinc? the white that lye takes and gives: rust and alumina
Al='aluminium_nitrate_aq'
for t,x in(('lye',{NaOH:(.03,)}),('ammonia',{Am:(.03,)})):
    run('c white water with '+t,[bk('b',18,{'water':50,'aluminium_chloride_aq':(.004,)}),bk('q',26,{'water':50,**x})],[stir('b')]+sum([[pour('q','b',m)]+W(200)+R('b',AlH+'.g','ph') for m in(15,5,5,20)],[]))
# four clear cups: acid, lye, salt water, water; chalk and a bead alone
z='polystyrene'
for t,c in(('acid',{HCl:(.02,)}),('lye',{NaOH:(.02,)}),('salt water',{Sa+'_aq':(.2,)}),('water',{})):
    run('d bead and chalk in '+t,[bk('b',18,{'water':50,**c}),jar('j',10,Ch,.5),jar('p',4,z,.1,3)],[tip('p','b',z)]+W(200)+R('b',z+'.rests_ml','liquid_ml')+[stir('b'),tip('j','b',Ch)]+W(200)+R('b',Ch+'.g'))
# the order test: the acid, then the lye, as a chalk's shield
run('d2 suspect in acid, then chalk',[bk('b',18,{'water':50,HCl:(.02,)}),bk('q',26,{'water':50,NaOH:(.021,)}),jar('j',10,Ch,.5)],[stir('b'),pour('q','b'),tip('j','b',Ch)]+W(200)+R('b',Ch+'.g'))
# milk from limewater with baking soda, and lye with it
run('e baking soda and limewater',[bk('b',18,{'water':100,'calcium_hydroxide_aq':(.0015,)}),jar('j',10,'sodium_bicarbonate',.13)],[stir('b'),tip('j','b','sodium_bicarbonate')]+W(300)+R('b',Ch+'.g','ph'))
end()
