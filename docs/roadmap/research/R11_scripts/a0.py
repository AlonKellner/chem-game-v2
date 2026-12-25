# what the a*.py runs share: the vessels by name, the steps by verb (as q5.py's)
from h import *
import h
from c import tip,pour,P
sol=lambda g,n=1000000:{'g':g,'particles':n}
bk=lambda id,x,c=None,ml=250,**k:V(id,'beaker',ml,[x,22],c,**k); jar=lambda id,x,s,g,n=1000000:V(id,'beaker',50,[x,23],{s:sol(g,n)})
fun=lambda i,x:V(i,'filter_funnel',100,[x,8],wall=40); fl=lambda i,x,c=None:V(i,'conical_flask',250,[x,22],c)
stir=lambda v,o=True:dict(do='stir',vessel=v,on=o); val=lambda v:[dict(do='valve',burner='burner',to=v)]
upto=lambda v,c,t=3000:dict(do='wait_until',item=v,above_c=c,timeout=t)
heat=lambda v,c,p=.2:[dict(do='heat',burner='burner',vessel=v)]+val(p)+[upto(v,c)]+val(0)+[dict(do='unheat',burner='burner')]
filt=lambda b,f,g,*s:[dict(do='attach',item=f,to=g),pour(b,f)]+[tip(b,f,x) for x in s]+W(120)
HCl='hydrochloric_acid_aq'; HNO3='nitric_acid_aq'; H2SO4='sulfuric_acid_aq'; Vin='acetic_acid_aq'
NaOH='sodium_hydroxide_aq'; KOH='potassium_hydroxide_aq'; BaOH='barium_hydroxide_aq'; Am='ammonia_aq'; Soda='sodium_carbonate_aq'; Ac='sodium_acetate_aq'
Sa='sodium_chloride'; Sp='potassium_nitrate'; Ch='calcium_carbonate'; Rust='iron_iii_hydroxide'; ZnH='zinc_hydroxide'; AlH='aluminium_hydroxide'; CuH='copper_hydroxide'; CuO='copper_oxide'
end=h._end
