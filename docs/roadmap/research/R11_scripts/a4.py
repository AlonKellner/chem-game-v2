from a0 import *
CO2='carbon_dioxide'
bot=lambda i,x,c=None:V(i,'conical_flask',250,[x,22],c)
att=lambda a,b:dict(do='attach',item=a,to=b); det=lambda a:dict(do='detach',item=a)
B=('fill',CO2+'.g')
run('b balloon by steam',[bot('b',26,{'water':50}),BAL,BUR],[att('balloon','b'),dict(do='heat',burner='burner',vessel='b')]+val(.4)+W(600)+R('balloon','fill')+R('b','celsius','liquid_ml')+val(0)+W(3600)+R('balloon','fill')+R('b','celsius'))
def lump(b,n,g,k): return [bot(b,18,{'water':50,HCl:(n,)}),jar('j',10,Ch,g,k),BAL]
catch=lambda w=900:[stir('b'),tip('j','b',Ch),att('balloon','b')]+W(w)
for k in(5,50,1000000):
    run(f'c fizz caught, 2 g in {k} grains',lump('b',.05,2,k),catch(60)+R('balloon',*B)+W(840)+R('balloon',*B)+R('b',Ch+'.g'))
def drink(t,c,extra=()):
    it=lump('b',.08,3.5,20)+[bot('d',34,{'water':50,**c})]
    s=[stir('d')]+catch()+R('balloon',*B)+[det('balloon'),att('balloon','d')]+W(1200)+R('balloon',*B)+R('d','ph',*extra)
    run('c balloon onto '+t,it,s)
drink('water',{}); drink('lye',{NaOH:(.05,)}); drink('salt water',{Sa+'_aq':(.05,)}); drink('limewater',{'calcium_hydroxide_aq':(.001,)},(Ch+'.g',))
drink('calcium water',{'calcium_chloride_aq':(.01,)},(Ch+'.g',)); drink('calcium and lye',{'calcium_chloride_aq':(.01,),NaOH:(.02,)},(Ch+'.g',))
# soda and acid, by small pours: which into which; the gas lost
for t,a,b in(('acid into soda','a','s'),('soda into acid','s','a')):
  for n in(5,10):
    run(f'd {t}, {5*n} mL of 50 by 5',[bk('a',18,{'water':50,HCl:(.02,)}),bk('s',26,{'water':50,Soda:(.02,)})],[stir('a'),stir('s')]+(sum([[pour(a,b,4.99)]+W(30) for _ in range(n)],[]))+W(300)+R(b,'ph','bicarbonate_ion.mol','carbonate_ion.mol','carbon_dioxide_aq.mol','liquid_ml'))
# baking soda out of washing soda by the balloon's gas
run('d2 strong soda under the gas',lump('b',.08,3.5,20)+[bot('d',34,{'water':30,Soda:(.02,)})],[stir('d')]+catch()+[det('balloon'),att('balloon','d')]+W(3600)+R('balloon',*B)+R('d','ph','bicarbonate_ion.mol','carbonate_ion.mol','sodium_bicarbonate.g'))
# too much gas clears the milk again; heat brings it back
E2={'calcium_hydroxide_aq':(.0006,)}
it=lump('b',.08,3.5,20)+[bot('d',34,{'water':100,**E2}),BUR]
run('f milk and clear',it,[stir('d')]+catch()+[det('balloon'),att('balloon','d')]+sum([W(120)+R('d',Ch+'.g','ph','lightness') for _ in range(5)],[])+W(3000)+R('d',Ch+'.g','ph')+[det('balloon')]+heat('d',95)+W(600)+R('d',Ch+'.g','ph'))
# the lye that flies: ammonium chloride with lye, warm; by balloon over to an acid with a dye
AmCl='ammonium_chloride'
it=[bot('b',18,{'water':50,NaOH:(.05,)}),jar('j',10,AmCl,2),BAL,BUR]
run('g ammonia into a balloon',it,[stir('b'),tip('j','b',AmCl),att('balloon','b')]+heat('b',90)+R('balloon','fill','ammonia.g')+R('b','ph','ammonia_aq.mol'))
run('g ammonia boiled away',it[:2]+[BUR],[stir('b'),tip('j','b',AmCl),dict(do='heat',burner='burner',vessel='b')]+val(.12)+sum([W(120)+R('b','ammonia_aq.mol','ammonium_ion.mol','liquid_ml') for _ in range(5)],[])+val(0))
end()
