from a0 import *
# (Stage 677) the reworked 5, 37 and 38; barium sulfate stands in for sand, which the engine lacks
Ba='barium_sulfate'
# 5: what nothing takes: water, acid, and heat
for t,c in(('water',{'water':50}),('acid',{'water':50,HCl:(.05,)})):
    run('5 sand stand-in in '+t,[bk('b',18,c),jar('j',10,Ba,1),BUR],[stir('b'),tip('j','b',Ba)]+W(300)+heat('b',90)+W(60)+R('b',Ba+'.g'))
# 37: chalk out of rust, with strong acid only, and vinegar's salt to make vinegar of it
for t,ac in(('strong acid alone',0),('vinegar made first',.06)):
    c={'water':30,HCl:(.05,)}
    if ac: c[Ac]=(ac,)
    it=[bk('b',18,c),V('m','beaker',50,[10,23],{Rust:sol(.5),Ch:sol(1)}),fun('f',30),fl('g',32)]
    run('37 '+t,it,[stir('b'),tip('m','b',Rust),tip('m','b',Ch)]+W(900)+R('b',Rust+'.g',Ch+'.g','ph')+(filt('b','f','g',Rust)+R('f',Rust+'.g',Ch+'.g') if ac else []))
# 38: chalk with sand: acid, paper, then soda for the chalk back; cooling and boiling down first
it=[bk('b',18,{'water':50,HCl:(.025,)}),V('m','beaker',50,[10,23],{Ch:sol(1),Ba:sol(1)}),fun('f',30),fl('g',32),bk('q',40,{'water':20,Soda:(.012,)}),fun('f2',46),fl('g2',48)]
run('38 chalk from sand, and back',it,[stir('b'),tip('m','b',Ch),tip('m','b',Ba)]+W(600)+filt('b','f','g',Ba)+R('f',Ba+'.g',Ch+'.g')+[dict(do='detach',item='f'),pour('q','g'),stir('g')]+W(600)+filt('g','f2','g2',Ch)+R('f2',Ch+'.g',Ba+'.g'),extra=dict(grid=[64,30]))
for sp in(Sa,Sp):
    run('22 '+sp+' into 30 mL',[bk('b',18,{'water':30}),jar('j',10,sp,10)],[stir('b'),tip('j','b',sp)]+W(120)+R('b','celsius',sp+'.g'))
end()
