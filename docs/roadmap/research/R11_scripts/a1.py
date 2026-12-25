from a0 import *
# full, or spent: two white rests; 10 mL of water, 10 mL of acid
def fs(t,a,b,hot=0):
    it=[bk('s',18,{'water':20,Sa:sol(9)}),bk('k',26,{'water':20,HCl:(.01,),Ch:sol(1)}),bk('w',34,{'water':10}),bk('q',42,{'water':10,HCl:(.014,)}),jar('z',10,'polystyrene',.4,12),BUR]
    s=[stir('s'),stir('k')]+W(900)+R('s',Sa+'.g')+R('k',Ch+'.g','ph')+([pour(a,'s')] if a else [])+([pour(b,'k')] if b else [])+W(900)+(heat('k',80)+W(300) if hot else [])+R('s',Sa+'.g')+R('k',Ch+'.g','ph')
    run('a full or spent: '+t,it,s)
fs('water to salt, acid to chalk','w','q'); fs('acid to salt, water to chalk','q','w'); fs('chalk heated',None,None,1)
for v,c in(('s',{'water':20,Sa:sol(9)}),('k',{'water':20,HCl:(.01,),Ch:sol(1)})):
    run('a bead in '+v,[bk('b',18,c,50),jar('z',10,'polystyrene',.18,5)],[stir('b')]+W(900)+[stir('b',False),tip('z','b','polystyrene')]+W(200)+R('b','polystyrene.rests_ml','liquid_ml'))
# big cup, small cup
for t,ml,n in(('big',200,.02),('small',20,.05)):
    run(f'b {t} cup',[bk('b',26,{'water':ml,HCl:(n,)}),jar('j',18,Ch,2)],[stir('b'),tip('j','b',Ch)]+W(900)+R('b',Ch+'.g','ph'))
# d: boiled dry
for t,c in(('acid',{HCl:(.04,)}),('lye',{NaOH:(.04,)}),('equal',{HCl:(.04,),NaOH:(.04,)}),('acid over',{HCl:(.05,),NaOH:(.04,)}),('lye over',{HCl:(.04,),NaOH:(.05,)})):
    it=[bk('b',26,{'water':30,**c}),BUR]
    run('d boiled dry, '+t,it,[stir('b'),dict(do='heat',burner='burner',vessel='b')]+val(.15)+W(900)+R('b','liquid_ml','celsius',Sa+'.g','contents_g')+val(0))
# e: hot without a fire
for n in(.05,.1,.2):
    it=[bk('b',26,{'water':25,HCl:(n,)}),bk('q',34,{'water':25,NaOH:(n,)})]
    run(f'e heat of {n} mol each in 50 mL',it,[stir('b'),pour('q','b')]+W(10)+R('b','celsius','ph')+W(300)+R('b','celsius'))
# g: more chalk than the acid needs
it=[bk('b',18,{'water':50,HCl:(.02,)}),jar('j',10,Ch,3),fun('f',30),fl('g',32)]
run('g harmless by chalk',it,[stir('b'),tip('j','b',Ch)]+W(900)+filt('b','f','g',Ch)+R('f',Ch+'.g')+R('g','ph',Ch+'.g'))
end()
