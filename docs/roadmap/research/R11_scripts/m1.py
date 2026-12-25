# the interaction table: each solid against each element that could make it move; how much of it is still solid after 10 min stirred
from h import *
import h
from c import tip,pour,P
M=dict(sodium_chloride=58.4,copper_oxide=79.5,malachite=221.1,copper_hydroxide=97.6,iron_iii_hydroxide=106.9,zinc_hydroxide=99.4,aluminium_hydroxide=78.0,calcium_carbonate=100.1,magnesium_hydroxide=58.3,silver_chloride=143.3,barium_sulfate=233.4)
E=dict(water={},acid={'hydrochloric_acid_aq':(.03,)},lye={'sodium_hydroxide_aq':(.06,)},ammonia={'ammonia_aq':(.1,)})
for s,m in M.items():
    for e,c in E.items():
        if s=='silver_chloride' and e=='acid': c={'nitric_acid_aq':(.03,)}
        it=[V('b','beaker',250,[26,22],{'water':50,**c}),V('j','beaker',50,[18,23],{s:{'g':.005*m,**P}})]
        run(f'{s}|{e}',it,[dict(do='stir',vessel='b',on=True),tip('j','b',s)]+W(600)+R('b',s+'.g','ph'))
out={}
for f in h._F:
    r=f.result(); n=r[1:r.index(']')]; s,e=n.split('|')
    import re
    g=re.search(r'\(g\)=([\d.e+-]+)',r); ph=re.search(r'pH=([\d.]+)',r)
    out.setdefault(s,{})[e]=(f"{100*float(g[1])/(.005*M[s]):.0f}%" if g else r[-90:])+(f" pH{float(ph[1]):.1f}" if ph else '')
print('solid left'.ljust(22),*[e.ljust(14) for e in E])
for s,r in out.items(): print(s.ljust(22),*[r[e].ljust(14) for e in E])
