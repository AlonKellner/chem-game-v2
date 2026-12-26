from a0 import *
# 13 again: hot, full, and with a real rest
for t,back in(('left to cool, then filtered',0),('filtered hot, the rest put back, cooled, filtered',1)):
    it=[bk('b',18,{'water':30}),jar('j',10,Sp,25),fun('f',30),fl('g',32),fun('f2',40),fl('g2',42),BUR]
    s=[stir('b'),tip('j','b',Sp)]+heat('b',44)+W(20)+R('b',Sp+'.g','celsius')
    if back: s+=[dict(do='attach',item='f',to='g'),pour('b','f'),tip('b','f',Sp)]+W(30)+R('f',Sp+'.g')+[dict(do='detach',item='f'),tip('f','g',Sp),stir('g')]
    v='g' if back else 'b'
    run('13 '+t,it,s+W(3600)+R(v,Sp+'.g','celsius')+filt(v,'f2','g2',Sp)+R('f2',Sp+'.g'))
# C again: the first saltpetre cold, then boiled down and filtered hot: the salt
it=[bk('b',18,{'water':40}),V('m','beaker',50,[10,23],{Sp:sol(22),Sa:sol(10)}),jar('k',5,Sp,.1,2000),fun('f',30),fl('g',32),fun('f2',40),fl('g2',42),BUR]
s=[stir('b'),tip('m','b',Sp),tip('m','b',Sa)]+heat('b',65)+W(60)+R('b',Sp+'.g',Sa+'.g')+[dict(do='wait_until',item='b',below_c=38,timeout=5000),tip('k','b',Sp)]+W(5400)+filt('b','f','g',Sp)+R('f',Sp+'.g',Sa+'.g')
s+=[dict(do='detach',item='f'),stir('g'),dict(do='heat',burner='burner',vessel='g')]+val(.12)+[dict(do='wait_until',item='g',species='water',below_g=11,timeout=3000)]+val(0)+[dict(do='unheat',burner='burner')]+R('g',Sp+'.g',Sa+'.g','celsius')+[dict(do='attach',item='f2',to='g2'),pour('g','f2'),tip('g','f2',Sa)]+W(60)+R('f2',Sp+'.g',Sa+'.g')
run('C both solid, each alone',it,s)
# balloon: steam falls back
bot=lambda i,x,c=None:V(i,'conical_flask',250,[x,22],c)
run('balloon by steam',[bot('b',26,{'water':50}),BAL,BUR],[dict(do='attach',item='balloon',to='b'),dict(do='heat',burner='burner',vessel='b')]+val(.3)+[upto('b',99.5)]+W(8)+R('balloon','fill')+val(0)+W(3000)+R('balloon','fill')+R('b','liquid_ml'))
run('7 salt and iodine in water',[bk('b',18,{'water':50}),V('m','beaker',50,[10,23],{Sa:sol(3),'iodine':sol(.2)})],[stir('b'),tip('m','b',Sa),tip('m','b','iodine')]+W(600)+R('b',Sa+'.g','iodine.g'))
end()
