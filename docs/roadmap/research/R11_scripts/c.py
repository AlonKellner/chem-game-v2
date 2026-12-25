from h import *
def tip(a,b,s,g=None):
    d=dict(do='tip',to=b,species=s); d['from']=a
    if g: d['g']=g
    else: d['all']=True
    return d
def pour(a,b,ml=None,**k):
    d=dict(do='pour',to=b,**k); d['from']=a
    if ml: d['ml']=ml
    else: d['all']=True
    return d
P={'particles':1000000}
