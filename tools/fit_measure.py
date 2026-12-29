import math,collections,sys
R=28/15
def load(p):
    P=collections.defaultdict(list)
    for l in open(p):
        n,i,c,r,w,h=l.split();P[n].append((i,int(c),int(r),int(w),int(h)))
    return P
def stack_h(it):
    best=0
    for a in it:
        top=a[2];bot=a[2]+a[4];ch=True
        while ch:
            ch=False
            for b in it:
                if b[0]!=a[0] and not(b[1]>=a[1]+a[3] or a[1]>=b[1]+b[3]) and b[2]+b[4]==top:  # b stands right over a's top
                    top=b[2];ch=True
        best=max(best,bot-top)
    return best
def measure(it,K=1.5):
    x0=min(c for i,c,r,w,h in it);x1=max(c+w for i,c,r,w,h in it)
    y0=min(r for i,c,r,w,h in it);y1=max(r+h for i,c,r,w,h in it)
    W=max(x1-x0,(y1-y0)*R);A=W*W/R
    s=sum(w*h for i,c,r,w,h in it);hmin=max(stack_h(it),1)
    n=len(it);best=None
    for k in range(1,6):
        Wk=(s_w(it)+max(n//k-1,0)) if False else (sum(w for i,c,r,w,h in it)+n-k)/k
        Hk=k*hmin+(k-1)
        Wr=max(Wk,Hk*R);Ar=Wr*Wr/R
        best=Ar if best is None else min(best,Ar)
    L=best
    return A/L,x1-x0,y1-y0,A,L
if __name__=='__main__':
    P=load(sys.argv[1]);rows=sorted(((measure(it),n) for n,it in P.items()),reverse=True)
    for n in ['four_clear_cups','filter_hot','balloon_full']:print(n,[round(v,2) for v in dict((nn,m) for m,nn in rows)[n]])
    import statistics;print('median',statistics.median(m[0] for m,n in rows),'>2:',sum(1 for m,n in rows if m[0]>2),'of',len(rows))
    print([ (n,round(m[0],2)) for m,n in rows[-8:]])
