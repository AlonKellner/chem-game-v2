# combinations: does one element change what another does?
from h import *
import h
from c import tip,pour,P
A='hydrochloric_acid_aq'; L='sodium_hydroxide_aq'; N='ammonia_aq'; NA='nitric_acid_aq'
def sol(id,x,c): return V(id,'beaker',250,[x,14],{'water':50,**{k:(v,) for k,v in c.items()}})
def seq(tag,start,adds,watch,solid=None,t=300):
    it=[V('b','bottle',500,[26,22],{'water':50,**{k:(v,) for k,v in start.items()}},wall=150)]; s=[dict(do='stir',vessel='b',on=True)]
    if solid: it.append(V('j','beaker',50,[2,23],{solid[0]:{'g':solid[1],**P}})); s.append(tip('j','b',solid[0]))
    s+=W(t)+R('b',*watch,'ph')
    for i,a in enumerate(adds): it.append(sol(f'x{i}',8+6*i,a)); s+=[pour(f'x{i}','b')]+W(t)+R('b',*watch,'ph')
    run(tag,it,s)
# acid moves it, base puts it back, acid moves it again
seq('there_and_back',{A:.02},[{L:.02},{A:.02}],['copper_hydroxide.g','copper_oxide.g'],('copper_oxide',.4))
# leftover acid eats the base: the same base after too much acid does nothing
seq('acid_eats_base',{'copper_nitrate_aq':.005,NA:.02},[{L:.012},{L:.02}],['copper_hydroxide.g'])
# too much base: zinc falls, then goes again; iron stays; then acid brings zinc back down, then up
for m,h1 in(('zinc','zinc_hydroxide'),('iron_iii','iron_iii_hydroxide'),('copper','copper_hydroxide'),('aluminium','aluminium_hydroxide')):
    k={'zinc':'zinc_nitrate_aq','iron_iii':'iron_iii_nitrate_aq','copper':'copper_nitrate_aq','aluminium':'aluminium_chloride_aq'}[m]
    n=.01 if m in('zinc','copper') else .015
    seq('base_twice_'+m,{k:.005},[{L:n},{L:.04},{A:.04}],[h1+'.g'])
    seq('ammonia_'+m,{k:.005},[{N:n},{N:.1},{A:.12+n}],[h1+'.g'])
# the locked pair: ammonia opens it, acid shuts it again
seq('locked_pair',{},[{N:.1},{NA:.12}],['silver_chloride.g'],('silver_chloride',.7))
# metals: swap, and acid eating the metal instead
seq('swap',{'copper_nitrate_aq':.005},[],['copper.g','zinc.g'],('zinc',.6),t=900)
seq('swap_in_acid',{'copper_nitrate_aq':.005,A:.02},[],['copper.g','zinc.g'],('zinc',.6),t=900)
h._end()
