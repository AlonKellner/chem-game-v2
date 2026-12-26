from a0 import *
BTB='sodium_bromothymol_blue_aq'
# 27: a glass of acid (0.8 M, 40 mL) dyed and counted by 1 mL of 1 M lye; then a fresh one without the dye, boiled dry
it=lambda c:[bk('b',18,{'water':40,HCl:(.032,),**c}),bk('q',26,{'water':50,NaOH:(.05,)}),BUR]
run('27 the count',it({BTB:(2e-6,)}),[stir('b'),pour('q','b',29)]+sum([[pour('q','b',1)]+W(3)+R('b','ph') for _ in range(5)],[]))
for ml in(31,32,33):
    run(f'27 again without the dye, {ml} mL',it({}),[stir('b'),pour('q','b',ml),dict(do='heat',burner='burner',vessel='b')]+val(.12)+[dict(do='wait_until',item='b',species='water',below_g=.3,timeout=2500)]+val(0)+W(600)+R('b',Sa+'.g',Sa+'.purity','liquid_ml','lightness'))
# D: four clear cups, one bead, three pieces of chalk of 0.1 g
z='polystyrene'; n={'acid':{HCl:(.02,)},'lye':{NaOH:(.02,)},'salt':{Sa+'_aq':(.2,)},'water':{}}
it=[V(k,'beaker',250,[4+8*i,22],{'water':50,**c}) for i,(k,c) in enumerate(n.items())]+[V('c'+k,'beaker',50,[36+4*i,23],{Ch:sol(.1)}) for i,k in enumerate(('acid','lye','water'))]+[jar('p',50,z,.03,1)]
s=[tip('p','salt',z)]+W(60)+R('salt',z+'.rests_ml','liquid_ml')+sum([[stir(k),tip('c'+k,k,Ch)] for k in('acid','lye','water')],[])+W(120)+sum([R(k,Ch+'.g') for k in('acid','lye','water')],[])
s+=[pour('acid','lye',25),pour('acid','water')]+W(120)+R('lye',Ch+'.g')+R('water',Ch+'.g')
run('D four clear cups',it,s,extra=dict(grid=[64,30]))
end()
