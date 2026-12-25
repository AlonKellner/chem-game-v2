# metals: each against each other's dissolved salt, and against acid and lye; the share of the metal used up in 15 min, stirred
from h import *
import h,re
from c import tip,P
M=dict(magnesium=24.3,zinc=65.4,iron=55.8,copper=63.5,silver=107.9,aluminium=27.0)
E=dict(zinc={'zinc_sulfate_aq':(.01,)},iron={'iron_ii_sulfate_aq':(.01,)},copper={'copper_nitrate_aq':(.01,)},silver={'silver_nitrate_aq':(.02,)},acid={'hydrochloric_acid_aq':(.05,)},lye={'sodium_hydroxide_aq':(.05,)})
for m,w in M.items():
    for e,c in E.items():
        it=[V('b','beaker',250,[26,22],{'water':50,**c}),V('j','beaker',50,[18,23],{m:{'g':.005*w,'particles':3000}})]
        s=[dict(do='stir',vessel='b',on=True),tip('j','b',m)]+W(900)+R('b',m+'.g')
        if e in M and e!=m: s+=R('b',e+'.g')
        run(f'{m}|{e}',it,s)
out={}
for f in h._F:
    r=f.result(); m,e=r[1:r.index(']')].split('|'); g=[float(x) for x in re.findall(r'\(g\)=([\d.e+-]+)',r)]
    out.setdefault(m,{})[e]=(f"{100-100*g[0]/(.005*M[m]):.0f}% used"+(f", {1000*g[1]:.0f} mg" if len(g)>1 else '')) if g else r[-70:]
print('metal'.ljust(11),*[('+ '+e).ljust(20) for e in E])
for m,r in out.items(): print(m.ljust(11),*[r[e].ljust(20) for e in E])
