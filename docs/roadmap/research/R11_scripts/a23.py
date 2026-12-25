from a0 import *
# (Stage 677) a22's pours again, shorter: oil off water, salt water off settled chalk; iron left longer
hand=lambda a,b,t=8:[dict(do='hold',item=a,over=b),{'do':'pour','from':a,'rate':1}]+W(t)+[{'do':'pour','from':a,'rate':0},dict(do='unpour',item=a)]+W(2)
Oil='cyclohexane'; Fe='iron'; Cu='copper'; Ba='barium_sulfate'; CuS='copper_sulfate_pentahydrate'
for ml in(20,28,35):
    run(f'A oil over water, {ml} mL poured off',[bk('b',18,{'water':50}),bk('o',26,{Oil:23}),bk('e',34)],[pour('o','b')]+W(60)+[pour('b','e',ml)]+R('e',Oil+'.g','water.g'))
for t in(1,2,3):
    for w in(0,300):
        it=[bk('b',18,{'water':40}),V('m','beaker',50,[10,23],{Sa:sol(3),Ch:sol(1)}),bk('o',26)]
        run(f'B pile, poured after {w} s for {t} s',it,[tip('m','b',Sa),tip('m','b',Ch),stir('b')]+W(300)+[stir('b',False)]+W(w)+hand('b','o',t)+R('o',Ch+'.g','liquid_ml')+R('b',Ch+'.g','liquid_ml'))
for w in(3600,10800):
    it=[bk('g',18,{'water':50,'copper_sulfate_aq':(.01,)}),jar('i',40,Fe,.5,3000)]
    run(f'G2 iron 0.5 g, {w} s',it,[stir('g'),tip('i','g',Fe)]+W(w)+R('g',Cu+'.g',Fe+'.g','copper_ion.mol'))
end()
