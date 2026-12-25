from a0 import *
Z='polypropylene'; I='iodine'; O='cyclohexane'
# 5: floating beads, the paper
run('5 floating beads filtered',[bk('b',18,{'water':50}),jar('j',10,Z,.76,25),fun('f',30),fl('g',32)],[tip('j','b',Z)]+W(20)+filt('b','f','g',Z)+R('f',Z+'.g')+R('g',Z+'.g','liquid_ml'))
# 6: salt and chalk, water, paper
run('6 salt water without chalk',[bk('b',18,{'water':50}),V('m','beaker',50,[10,23],{Sa:sol(3),Ch:sol(1)}),fun('f',30),fl('g',32)],[stir('b'),tip('m','b',Sa),tip('m','b',Ch)]+W(300)+filt('b','f','g',Ch)+R('f',Ch+'.g',Sa+'.g')+R('g',Ch+'.g',Sa+'_aq.g','liquid_ml'))
# 15: salt water: filtered, cooled, boiled
run('15 boiled away',[bk('b',18,{'water':40,Sa+'_aq':(.05,)}),BUR],W(10)+R('b',Sa+'.g')+[dict(do='heat',burner='burner',vessel='b')]+val(.12)+[dict(do='wait_until',item='b',species='water',below_g=.3,timeout=2500)]+val(0)+R('b',Sa+'.g'))
# 7: the oil takes the iodine and leaves the salt (the water: a12)
run('7 salt and iodine in oil',[bk('b',18,{O:40}),V('m','beaker',50,[10,23],{Sa:sol(3),I:sol(.2)}),fun('f',30),fl('g',32)],[stir('b'),tip('m','b',Sa),tip('m','b',I)]+W(600)+[pour('b','f'),tip('b','f',Sa)]+W(60)+R('f',Sa+'.g',I+'.g'))
end()
