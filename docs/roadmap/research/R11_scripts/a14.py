from a0 import *
Mg='magnesium'; Cu='copper'; Fe='iron'
for t,c in(('water',{}),('lye',{NaOH:(.1,)})):
    run('a 18 g of saltpetre in acid, and '+t,[bk('b',18,{'water':25,HCl:(.1,)}),jar('j',10,Sp,18),bk('q',26,{'water':25,**c})],[stir('b'),tip('j','b',Sp)]+W(600)+R('b',Sp+'.g')+[pour('q','b')]+W(240)+R('b',Sp+'.g','celsius'))
for n in(.0005,.001):
    run(f'b kettle {n}',[bk('b',18,{'water':100,'calcium_chloride_aq':(n,),'sodium_bicarbonate_aq':(2*n,)}),BUR],W(300)+R('b',Ch+'.g','ph')+[dict(do='heat',burner='burner',vessel='b')]+val(.2)+[upto('b',95)]+val(.1)+W(600)+R('b',Ch+'.g','ph','liquid_ml'))
# red out of black: which metal, and the leftover of it taken off
for m,g in((Fe,.8),(Fe,.3),(Mg,.4)):
    it=[bk('b',18,{'water':60,H2SO4:(.01,)}),jar('j',10,CuO,.6),fun('f',30),fl('g',32),V('i','beaker',50,[40,23],{m:sol(g,3000)}),bk('a',46,{'water':40,HCl:(.05,)}),BUR]
    s=[stir('b'),tip('j','b',CuO)]
    for _ in range(4): s+=heat('b',92,.15)+W(100)
    s+=filt('b','f','g',CuO)+[stir('g'),tip('i','g',m)]+W(3600)+R('g',Cu+'.g',m+'.g')+[pour('a','g')]+W(1800)+R('g',Cu+'.g',m+'.g')
    run(f'c red out of black by {g} g of {m}',it,s)
# vinegar and strong acid each on black, blue, white, rust: what a soft acid leaves
for sp,g in((CuO,.4),(CuH,.5),(ZnH,.5),(AlH,.4),('magnesium_hydroxide',.3)):
    run('d vinegar on '+sp,[bk('b',18,{'water':50,Vin:(.05,)}),jar('j',10,sp,g)],[stir('b'),tip('j','b',sp)]+W(900)+R('b',sp+'.g','ph'))
end()
