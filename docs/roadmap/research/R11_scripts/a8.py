from a0 import *
MR='methyl_red_aq'; BTB='sodium_bromothymol_blue_aq'
# halves: 0.1 mol of an acid and of a lye in 40 mL, some water boiled off, cooled, a grain of saltpetre
for a in(HCl,HNO3):
    for l in(NaOH,KOH):
        it=[bk('b',26,{'water':20,a:(.1,)}),bk('q',34,{'water':20,l:(.1,)}),jar('k',10,Sp,.1,2000),BUR]
        s=[stir('b'),pour('q','b'),dict(do='heat',burner='burner',vessel='b')]+val(.12)+[dict(do='wait_until',item='b',species='water',below_g=16,timeout=2500)]+val(0)+[dict(do='unheat',burner='burner'),dict(do='wait_until',item='b',below_c=30,timeout=5000),tip('k','b',Sp)]+W(3600)
        run(f'a {a[:7]} {l[:7]}',it,s+R('b',Sa+'.g','potassium_chloride.g',Sp+'.g','sodium_nitrate.g','liquid_ml','celsius'))
# black into hot acid, covered by its water: too much of it on purpose
for t,g in(('just enough',.8),('too much',2)):
    it=[bk('b',18,{'water':60,H2SO4:(.01,)}),jar('j',10,CuO,g),fun('f',30),fl('g',32),BUR]
    s=[stir('b'),tip('j','b',CuO)]+heat('b',92,.15)
    for _ in range(3): s+=[dict(do='wait',seconds=120)]+heat('b',92,.15)
    run('b black in hot acid, '+t,it,s+R('b',CuO+'.g','ph','liquid_ml')+filt('b','f','g',CuO)+R('g','ph','copper_ion.mol'))
# the salt's own dye: is it in the salt boiled dry?
run('c salt with a dye in it',[bk('b',18,{'water':40,HCl:(.04,),NaOH:(.04,),BTB:(2e-6,)}),BUR],[dict(do='heat',burner='burner',vessel='b')]+val(.12)+[dict(do='wait_until',item='b',species='water',below_g=.5,timeout=2500)]+val(0)+W(900)+R('b',Sa+'.g','lightness'))
end()
