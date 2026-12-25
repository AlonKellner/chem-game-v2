# (Stage 677) the lab tried by script, for docs/roadmap/PUZZLES.md: benches and sessions written from Python, played by
# chem_tool bench, their readings printed. Four at a time, 45 s each at the most.
#   CHEM_TOOL=native/build-core/chem_tool OUT=/tmp/puzzle_tries python3 docs/roadmap/research/R11_scripts/q5.py
# A script's `pour ml|all` decants; `hold` then `pour rate` carries what is held up, as a player's hand does (q5).
import json,subprocess,os,sys,atexit
from concurrent.futures import ThreadPoolExecutor
_P=ThreadPoolExecutor(4); _F=[]
def _end():
    for f in _F: print(f.result())

S=os.environ.get('OUT','/tmp/puzzle_tries'); T=os.environ['CHEM_TOOL']
def V(id,kind,ml,at=None,c=None,wall=None,**k):
    d=dict(id=id,kind='vessel',glassware=kind,volume_ml=ml,wall='glass',wall_g=wall or {18:25,50:40,100:50,250:80,500:250}.get(ml,100))
    if at: d['at']=at
    if c: d['contents']={s:({'g':v} if not isinstance(v,(dict,tuple)) else (v if isinstance(v,dict) else {'mol':v[0]})) for s,v in c.items()}
    d.update(k); return d
BAL=dict(id='balloon',kind='balloon',wall='latex',wall_g=2,loss=0.5,capacity_ml=3000)
BUR=dict(id='burner',kind='burner',celsius=1927,conductance=0.25)
def R(item,*qs):
    out=[]
    for q in qs:
        w,_,m=q.partition('.'); r=dict(do='record',item=item,what=w)
        if m: r['measure']=m
        out.append(r)
    return out
def W(s): return [dict(do='wait',seconds=s)]
def run(*a,**k): _F.append(_P.submit(_run,*a,**k))
def _run(name,items,script,celsius=20,extra=None):
    b=dict(format='chem-bench/2',grid=[56,30],room=dict(celsius=celsius,air_mol=1000),items=items); b.update(extra or {})
    d=f'{S}/p/{name.replace("|","_")}'; os.makedirs(d,exist_ok=True)
    json.dump(b,open(d+'/b.json','w')); json.dump(dict(format='chem-session/1',bench='b.json',script=script),open(d+'/s.json','w'))
    try: r=subprocess.run([T,'bench',d+'/s.json','--export',d],capture_output=True,text=True,timeout=45)
    except subprocess.TimeoutExpired: return f'[{name}] TIMEOUT'
    o=[f'[{name}] '+('' if r.returncode==0 else 'FAILED '+r.stderr.strip()[-300:])]
    try: E=json.load(open(d+'/notebook.json')).get('entries',[]) if r.returncode==0 else []
    except OSError: E=[]
    rows={}
    for e in E: rows.setdefault(round(e['seconds']),[]).append(f"{e['label']}={e['value']:.4g}")
    return '\n'.join(o+[f'   {t:6d}s  '+'; '.join(v) for t,v in rows.items()])
