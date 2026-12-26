from a0 import *
# weight and temperature are shown freely (the user): unknown cups filled unevenly, so that weight alone points the wrong way
z='polystyrene'
w=lambda v:R(v,'liquid_ml')
# 3: the salty cup is the lighter one
for t,c in(('salt, 60 mL',{'water':60,Sa+'_aq':(6/58.44,)}),('water, 100 mL',{'water':100})):
    run('3 '+t,[bk('b',18,c),jar('j',10,z,.03,1)],w('b')+[tip('j','b',z)]+W(200)+R('b',z+'.rests_ml'))
# 18: the spent cup holds more, so both weigh much the same
for sw in(0,1):
    it=[bk('s',18,{'water':20,Sa:sol(9)}),bk('k',26,{'water':27,HCl:(.0135,),Ch:sol(1.15)}),bk('w',34,{'water':10}),bk('q',42,{'water':10,HCl:(.014,)})]
    run('18 '+('wrong' if sw else 'right'),it,[stir('s'),stir('k')]+W(900)+w('s')+w('k')+R('s',Sa+'.g')+R('k',Ch+'.g')+[pour('q' if sw else 'w','s'),pour('w' if sw else 'q','k')]+W(900)+R('s',Sa+'.g')+R('k',Ch+'.g'))
for t,c in(('salt',{'water':20,Sa:sol(9)}),('spent',{'water':27,HCl:(.0135,),Ch:sol(1.15)})):
    run('18 bead in '+t,[bk('b',18,c,50),jar('j',10,z,.18,5)],[stir('b')]+W(900)+[stir('b',False),tip('j','b',z)]+W(200)+R('b',z+'.rests_ml','liquid_ml'))
# 21: the lye is the lighter cup
it=[bk('l',18,{'water':40,NaOH:(.02,)}),bk('w',26,{'water':60}),bk('q',34,{'water':40,HCl:(.02,)}),jar('j',42,Ch,.3),jar('i',48,Ch,.3)]
run('21 acid halved',it,w('l')+w('w')+[stir('l'),stir('w'),tip('j','l',Ch),tip('i','w',Ch)]+W(200)+R('l',Ch+'.g')+R('w',Ch+'.g')+[pour('q','l',20),pour('q','w')]+W(300)+R('l',Ch+'.g')+R('w',Ch+'.g'))
# D: four cups, four levels
n={'acid':(50,{HCl:(.02,)}),'lye':(40,{NaOH:(.02,)}),'salt':(45,{Sa+'_aq':(.18,)}),'water':(60,{})}
it=[V(k,'beaker',250,[4+8*i,22],{'water':m,**c}) for i,(k,(m,c)) in enumerate(n.items())]+[V('c'+k,'beaker',50,[36+4*i,23],{Ch:sol(.1)}) for i,k in enumerate(('acid','lye','water'))]+[jar('p',50,z,.03,1)]
s=sum([w(k) for k in n],[])+[tip('p','salt',z)]+W(60)+R('salt',z+'.rests_ml')+sum([[stir(k),tip('c'+k,k,Ch)] for k in('acid','lye','water')],[])+W(120)+sum([R(k,Ch+'.g') for k in('acid','lye','water')],[])
s+=[pour('acid','lye',25),pour('acid','water')]+W(120)+R('lye',Ch+'.g')+R('water',Ch+'.g')
run('D four levels',it,s,extra=dict(grid=[64,30]))
end()
