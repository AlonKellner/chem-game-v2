from a0 import *
BTB='sodium_bromothymol_blue_aq'; Y='bromothymol_blue_ion.mol'; B='bromothymol_blue_dianion.mol'
Cn='copper_nitrate_aq'; Fn='iron_iii_nitrate_aq'; Al='aluminium_chloride_aq'
# blue with no lye on the bench
for t,sp,g in(('chalk',Ch,2),('washing soda','sodium_carbonate',3),('table salt',Sa,3),('sal ammoniac','ammonium_chloride',2),('saltpetre',Sp,2)):
    run('b yellow cup with '+t,[bk('b',18,{'water':50,HCl:(.01,),BTB:(2e-6,)}),jar('j',10,sp,g)],[stir('b'),tip('j','b',sp)]+W(600)+R('b','ph',Y,B))
# blue solid in ammonia alone, against made from its water
for t,c in(('ammonia',{Am:(.12,)}),('ammonia after acid',{Am:(.12,),HCl:(.03,)})):
    run('c rust and blue solids in '+t,[bk('b',18,{'water':80,**c}),V('m','beaker',50,[10,23],{Rust:sol(.32),CuH:sol(.29)})],[stir('b'),tip('m','b',Rust),tip('m','b',CuH)]+W(900)+R('b',Rust+'.g',CuH+'.g','ph'))
end()
