from a0 import *
CO2='carbon_dioxide'
bot=lambda i,x,c=None:V(i,'conical_flask',250,[x,22],c)
att=lambda a,b:dict(do='attach',item=a,to=b); det=lambda a:dict(do='detach',item=a)
# chalk gone in acid, and the ways to have it back
pre=lambda n=.02:[stir('b'),tip('j','b',Ch)]+W(600)
it=lambda c:[bk('b',18,{'water':50,HCl:(.021,)}),jar('j',10,Ch,1),bk('q',26,c),fun('f',34),fl('g',36)]
run('a chalk back by soda',it({'water':20,Soda:(.012,)}),pre()+R('b',Ch+'.g')+[pour('q','b')]+W(600)+R('b',Ch+'.g','ph')+filt('b','f','g',Ch)+R('f',Ch+'.g'))
run('a chalk by lye',it({'water':20,NaOH:(.025,)}),pre()+[pour('q','b')]+W(600)+R('b',Ch+'.g','calcium_hydroxide.g','ph'))
run('a chalk cooked down',[bk('b',26,{'water':50,HCl:(.02,)}),jar('j',10,Ch,1),BUR],pre()+[dict(do='heat',burner='burner',vessel='b')]+val(.12)+W(600)+R('b',Ch+'.g','liquid_ml','celsius')+val(0))
# a balloon: steam falls back, the chalk's gas stays; and lye or water in a flask drink it
run('b balloon by steam',[bot('b',26,{'water':50}),BAL,BUR],[att('balloon','b'),dict(do='heat',burner='burner',vessel='b')]+val(.2)+W(500)+R('balloon','gas_ml')+R('b','celsius')+val(0)+W(3600)+R('balloon','gas_ml')+R('b','celsius'))
def drink(t,c,extra=()):
    it=[bot('b',18,{'water':50,HCl:(.03,)}),jar('j',10,Ch,2),BAL,bot('d',34,{'water':50,**c})]
    s=[stir('b'),stir('d'),tip('j','b',Ch),att('balloon','b')]+W(300)+R('balloon','gas_ml')+[det('balloon'),att('balloon','d')]+W(900)+R('balloon','gas_ml')+R('d','ph',*extra)
    run('c balloon onto '+t,it,s)
drink('water',{}); drink('lye',{NaOH:(.03,)}); drink('limewater',{'calcium_hydroxide_aq':(.001,)},(Ch+'.g',)); drink('brine of calcium',{'calcium_chloride_aq':(.01,)},(Ch+'.g',))
drink('calcium and lye',{'calcium_chloride_aq':(.01,),NaOH:(.02,)},(Ch+'.g',)); drink('acid',{HCl:(.03,)})
# soda and acid: which into which
for t,s in(('acid into soda, slowly',[{'do':'hold','item':'a','over':'s'},{'do':'pour','from':'a','rate':.1}]+W(600)+[dict(do='unpour',item='a')]),('soda into acid, slowly',[{'do':'hold','item':'s','over':'a'},{'do':'pour','from':'s','rate':.1}]+W(600)+[dict(do='unpour',item='s')])):
    e='s' if t[0]=='a' else 'a'
    run('d '+t,[bk('a',18,{'water':50,HCl:(.02,)}),bk('s',26,{'water':50,Soda:(.02,)})],[stir('a'),stir('s')]+s+W(300)+R(e,'ph','bicarbonate_ion.mol','carbonate_ion.mol','carbon_dioxide_aq.mol','liquid_ml'))
# salts that are not neutral
for k,g in((Sa,2),('ammonium_chloride',2),('sodium_carbonate',2),('sodium_bicarbonate',2),('sodium_acetate',2),(Sp,2)):
    run('e water with '+k,[bk('b',26,{'water':50}),jar('j',18,k,g)],[stir('b'),tip('j','b',k)]+W(600)+R('b','ph',k+'.g'))
end()
