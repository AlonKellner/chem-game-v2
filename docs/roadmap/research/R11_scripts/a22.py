from a0 import *
# (Stage 677) the user's comments of 2026-12-21: what the reworked puzzles stand on
hand=lambda a,b,t=8:[dict(do='hold',item=a,over=b),{'do':'pour','from':a,'rate':1}]+W(t)+[{'do':'pour','from':a,'rate':0},dict(do='unpour',item=a)]+W(2)
Oil='cyclohexane'; Fe='iron'; Cu='copper'; Ba='barium_sulfate'; CuS='copper_sulfate_pentahydrate'
bot=lambda i,x,c=None:V(i,'conical_flask',250,[x,22],c); att=lambda a,b:dict(do='attach',item=a,to=b)
tube=lambda i,x,c:V(i,'test_tube',18,[x,23],c,wall=25)
# A: oil on water, poured off by hand
run('A oil over water, poured',[bk('b',18,{'water':50}),bk('o',26,{Oil:23}),bk('e',34)],[pour('o','b')]+W(60)+hand('b','e',3)+R('e',Oil+'.g','water.g')+R('b',Oil+'.g','water.g'))
run('A oil stirred into water',[bk('b',18,{'water':50,Oil:23})],[stir('b')]+W(120)+[stir('b',False)]+R('b','suspended')+W(300)+R('b','suspended'))
# B: salt and chalk as one pile, water, stirred; poured off at once, after 30 s, after 5 min
for w in(0,30,300):
    it=[bk('b',18,{'water':40}),V('m','beaker',50,[10,23],{Sa:sol(3),Ch:sol(1)}),bk('o',26)]
    run(f'B pile, poured after {w} s',it,[tip('m','b',Sa),tip('m','b',Ch),stir('b')]+W(300)+[stir('b',False)]+W(w)+hand('b','o',6)+R('o',Ch+'.g','liquid_ml')+R('b',Ch+'.g','liquid_ml'))
# D: a test tube of water in an ice bath, and in ice with salt
for t,salt in(('ice',0),('ice and salt',1)):
    it=[V('bath','beaker',250,[26,22],{'ice':{'g':110,'particles':2000},'water':15},celsius=0),tube('t',33,{'water':10}),jar('s',20,Sa,40)]
    run('D freeze in '+t,it,([tip('s','bath',Sa),stir('bath')]+W(60)+[stir('bath',False)] if salt else [])+[dict(do='stand',item='t',**{'in':'bath'})]+W(1800)+R('t','ice.g','celsius')+R('bath','celsius'))
# E: boil a cup empty
run('E boil empty',[bk('b',18,{'water':30}),BUR],[dict(do='heat',burner='burner',vessel='b')]+val(.3)+[dict(do='wait_until',item='b',species='water',below_g=.1,timeout=4000)]+val(0)+R('b','liquid_ml','celsius'))
# F: a balloon on an empty flask, heated, then cooled
run('F air in a balloon',[bot('b',18),BAL,BUR],[att('balloon','b'),dict(do='heat',burner='burner',vessel='b')]+val(.2)+[upto('b',90)]+val(0)+R('balloon','fill','gas_ml')+R('b','celsius')+W(2400)+R('balloon','fill','gas_ml')+R('b','celsius'))
# G: iron and copper in acid
for m in(Fe,Cu):
    run('G '+m+' in acid',[bk('b',18,{'water':50,HCl:(.02,)}),jar('j',10,m,.3,3000)],[stir('b'),tip('j','b',m)]+W(1800)+R('b',m+'.g','ph'))
# G2: blue crystals and baryte as one pile: water, paper, iron powder
for g in(.5,.56,.62):
    it=[bk('b',18,{'water':50}),V('m','beaker',50,[10,23],{CuS:sol(2.5),Ba:sol(2)}),fun('f',30),fl('g',32),jar('i',40,Fe,g,3000)]
    run(f'G2 blue pile, iron {g} g',it,[tip('m','b',CuS),tip('m','b',Ba),stir('b')]+W(300)+R('b',CuS+'.g',Ba+'.g')+filt('b','f','g',Ba)+R('f',Ba+'.g')+[stir('g'),tip('i','g',Fe)]+W(3600)+R('g',Cu+'.g',Fe+'.g','copper_ion.mol'))
# H: 16 again, a pile of salt and chalk, acid the only big liquid, a little strong base
for t,first in(('acid on the pile',0),('base into acid first',1)):
    it=[bk('b',18,{'water':30,HCl:(.03,)}),V('q','beaker',50,[26,23],{'water':5,NaOH:(.03,)}),V('m','beaker',50,[10,23],{Sa:sol(3),Ch:sol(1)}),bk('p',34)]
    s=([pour('q','b')]+W(10)+R('b','celsius','ph')+W(300) if first else [])+[tip('m','p',Sa),tip('m','p',Ch),pour('b','p'),stir('p')]+W(300)+R('p',Ch+'.g',Sa+'.g','ph')
    run('H '+t,it,s)
# I: 18 again, acid used up by too much chalk; the liquid tried with a crumb
it=[bk('b',18,{'water':20,HCl:(.02,)}),jar('j',10,Ch,3),fun('f',30),fl('g',32),jar('c',40,Ch,.1)]
run('I acid used up',it,[stir('b'),tip('j','b',Ch)]+W(900)+R('b',Ch+'.g','ph')+filt('b','f','g',Ch)+[stir('g'),tip('c','g',Ch)]+W(300)+R('g',Ch+'.g','ph'))
it=[bk('b',18,{'water':20,HCl:(.02,)}),bk('w',26,{'water':100}),jar('c',40,Ch,.5)]
run('I acid thinned',it,[pour('w','b'),stir('b'),tip('c','b',Ch)]+W(1800)+R('b',Ch+'.g','ph'))
# J: 19 again, two equal piles in a small and a big cup of water; one acid, split by halves or by the water
for t,a in(('halves',10),('by the water',3.3)):
    it=[bk('p',18,{'water':30,Ch:sol(1)}),bk('q',26,{'water':150,Ch:sol(1)}),bk('a',34,{'water':20,HCl:(.04,)})]
    run('J '+t,it,[stir('p'),stir('q'),pour('a','p',a),pour('a','q')]+W(1800)+R('p',Ch+'.g')+R('q',Ch+'.g'))
# K: 21 again, a test tube: 2 mL of the sample, 2 mL of acid, a crumb
for t,c in(('base',{'water':2,NaOH:(.002,)}),('water',{'water':2})):
    run('K tube with '+t,[tube('t',18,c),tube('a',20,{'water':2,HCl:(.002,)}),jar('c',26,Ch,.05)],[pour('a','t'),tip('c','t',Ch)]+W(300)+R('t',Ch+'.g','ph'))
# M: saltpetre dissolving cools the water
run('M saltpetre cools',[bk('b',18,{'water':30}),jar('j',10,Sp,10)],[stir('b'),tip('j','b',Sp)]+W(120)+R('b','celsius',Sp+'.g')+W(1200)+R('b','celsius'))
end()
