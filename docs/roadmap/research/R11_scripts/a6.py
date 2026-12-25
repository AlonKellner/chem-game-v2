from a0 import *
CO2='carbon_dioxide'; Bi='sodium_bicarbonate'; MR='methyl_red_aq'; BTB='sodium_bromothymol_blue_aq'
bot=lambda i,x,c=None:V(i,'conical_flask',250,[x,22],c)
att=lambda a,b:dict(do='attach',item=a,to=b); det=lambda a:dict(do='detach',item=a)
B=('fill',CO2+'.g')
# how fast: lumps and powder
for sp,g in((Ch,2),(Bi,3),('magnesium_hydroxide',1)):
    for k in(5,1000000):
        for a,n in(('strong',{HCl:(.05,)}),('vinegar',{Vin:(.05,)})):
            run(f'a {sp} {k} grains in {a}',[bk('b',26,{'water':50,**n}),jar('j',18,sp,g,k)],[stir('b'),tip('j','b',sp)]+sum([W(w)+R('b',sp+'.g') for w in(1,10,50,240)],[]))
# baking soda's fizz caught, powder and lumps, stirred or still; then carried over
def src(k,g=4,n=.05): return [bot('b',18,{'water':50,HCl:(n,)}),jar('j',10,Bi,g,k),BAL]
catch=lambda w=900,st=1:([stir('b')] if st else [])+[tip('j','b',Bi),att('balloon','b')]+W(w)
for k in(5,50,1000000): run(f'b fizz caught, {k} grains',src(k),catch(60)+R('balloon',*B)+W(1800)+R('balloon',*B)+R('b',Bi+'.g'))
def drink(t,c,extra=(),k=20):
    run('c balloon onto '+t,src(k)+[bot('d',34,{'water':50,**c})],[stir('d')]+catch()+R('balloon',*B)+[det('balloon'),att('balloon','d')]+W(1800)+R('balloon',*B)+R('d','ph',*extra))
drink('water',{}); drink('lye',{NaOH:(.05,)}); drink('limewater',{'calcium_hydroxide_aq':(.001,)},(Ch+'.g',)); drink('calcium water',{'calcium_chloride_aq':(.01,)},(Ch+'.g',))
drink('calcium and lye',{'calcium_chloride_aq':(.01,),NaOH:(.02,)},(Ch+'.g',)); drink('soda',{Soda:(.01,)},('bicarbonate_ion.mol','carbonate_ion.mol'))
# two dyes
for t,c in(('acid',{HCl:(.001,)}),('water',{}),('lye',{NaOH:(.001,)})):
    run('d methyl red in '+t,[bk('b',26,{'water':50,MR:(1e-6,),**c})],W(5)+R('b','ph',MR+'.mol','methyl_red_ion.mol'))
end()
