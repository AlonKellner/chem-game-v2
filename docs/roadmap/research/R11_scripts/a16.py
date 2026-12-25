from a0 import *
Cn='copper_nitrate_aq'; Fn='iron_iii_nitrate_aq'; Al='aluminium_chloride_aq'
# three in one water, each solid and alone: too much lye; the white given back by a little acid at a time;
# the rust and the blue taken up by acid, parted by ammonia; the ammonia chased off by lye and fire
it=[bk('b',4,{'water':50,Fn:(.003,),Cn:(.003,),Al:(.003,)}),bk('q',10,{'water':50,NaOH:(.035,)}),bk('w',52,{'water':50,HCl:(.05,)}),bk('a',16,{'water':30,HCl:(.02,)}),bk('n',22,{'water':30,Am:(.08,)}),bk('l',34,{'water':30,NaOH:(.03,)}),fun('f',28),fl('g',30),fun('f2',38),fl('g2',40),BUR]
s=[stir('b'),pour('q','b')]+W(900)+R('b',Rust+'.g',CuH+'.g',AlH+'.g')+filt('b','f','g',Rust,CuH)+[dict(do='detach',item='f'),stir('g')]
s+=sum([[pour('w','g',m)]+W(120)+R('g',AlH+'.g','ph') for m in(9,1,1,1,1)],[])
s+=[stir('a'),tip('f','a',Rust),tip('f','a',CuH)]+W(600)+R('a',Rust+'.g',CuH+'.g')+[pour('n','a')]+W(600)+R('a',Rust+'.g',CuH+'.g','ph')+filt('a','f2','g2',Rust)+R('f2',Rust+'.g',CuH+'.g')
s+=[dict(do='detach',item='f2'),stir('g2'),pour('l','g2')]+W(60)+R('g2',CuH+'.g',CuO+'.g')+[dict(do='heat',burner='burner',vessel='g2')]+val(.12)+sum([W(200)+R('g2',CuH+'.g',CuO+'.g','ammonia_aq.mol','liquid_ml') for _ in range(3)],[])+val(0)
run('three in one water',it,s,extra=dict(grid=[64,30]))
end()
