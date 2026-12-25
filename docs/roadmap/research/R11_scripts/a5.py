from a0 import *
BTB='sodium_bromothymol_blue_aq'
# a dye: its colour as light through 50 mL, over the pH
for t,c in(('acid',{HCl:(.005,)}),('water',{}),('lye',{NaOH:(.005,)}),('soda',{Soda:(.01,)}),('salt',{'sodium_chloride_aq':(.05,)}),('vinegar',{Vin:(.01,)}),('ammonium',{'ammonium_chloride_aq':(.05,)}),('vinegar salt',{Ac:(.05,)})):
    run('a dye in '+t,[bk('b',26,{'water':50,BTB:(2e-6,),**c})],W(5)+R('b','ph','bromothymol_blue_ion.mol','bromothymol_blue_dianion.mol'))
# green: 1 M lye by 1 mL into 20 mmol of acid; the same lye watered a hundred times for the end
def pours(t,steps,extra): 
    s=[stir('b')]
    for v,ml,n,rep in steps:
        for i in range(n): s+=[pour(v,'b',ml)]+W(5)+(R('b','ph') if rep else [])
    run('b '+t,[bk('b',18,{'water':50,HCl:(.02,)})]+extra,s)
strong=bk('q',26,{'water':50,NaOH:(.05,)}); thin=bk('r',34,{'water':100,NaOH:(.001,)})
pours('strong lye to the end',[('q',19,1,1),('q',1,3,1)],[strong]); pours('watered lye at the end',[('q',19.5,1,1),('r',10,8,1)],[strong,thin])
# into a soft acid the turn is slow
run('b vinegar and lye',[bk('b',18,{'water':50,Vin:(.02,)}),strong],[stir('b')]+sum([[pour('q','b',2)]+W(3)+R('b','ph') for _ in range(11)],[]))
# saltpetre out of two salts that are not it
SN='sodium_nitrate'; KC='potassium_chloride'
for w in(20,25,30):
    it=[bk('b',18,{'water':w}),V('m','beaker',50,[10,23],{SN:sol(17),KC:sol(14.9)}),V('k','beaker',50,[5,23],{Sp:sol(.1,2000)}),fun('f',30),fl('g',32),BUR]
    s=[stir('b'),tip('m','b',SN),tip('m','b',KC)]+heat('b',98)+W(120)+R('b',Sa+'.g',KC+'.g',SN+'.g',Sp+'.g','celsius')+filt('b','f','g',Sa)+[dict(do='wait_until',item='g',below_c=45,timeout=5000),tip('k','g',Sp)]+W(7200)+R('g',Sp+'.g',Sa+'.g',KC+'.g',SN+'.g','celsius')
    run(f'd the wrong salts, {w} mL',it,s)
end()
