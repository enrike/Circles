import math
V=[(-19,-12),(-15,16),(19,23),(11,-22)]
def meas(P):
    A=[];L=[]
    for i in range(4):
        a,b,c=P[i-1],P[i],P[(i+1)%4];u=(a[0]-b[0],a[1]-b[1]);v=(c[0]-b[0],c[1]-b[1])
        A.append(math.degrees(math.acos((u[0]*v[0]+u[1]*v[1])/math.hypot(*u)/math.hypot(*v))));L.append(math.hypot(*v))
    s=sorted(L);return min(abs(a-90) for a in A),min(s[i+1]/s[i] for i in range(3)),A,L
def st(P,th,s):
    c,n=math.cos(th),math.sin(th);o=[]
    for x,y in P:
        u,v=c*x+n*y,-n*x+c*y;u*=s;v/=s**.5;o.append((c*u-n*v,n*u+c*v))
    return o
res=[]
for d in range(0,180,5):
    ok=[]
    for k in range(100,171,2):
        a,l,A,L=meas(st(V,math.radians(d),k/100)); ok.append((k,a>=8 and l>=1.07))
    # longest run
    best=(0,0);r=None
    for k,o in ok:
        if o:
            r=r or k
            if k-r>best[1]-best[0]:best=(r,k)
        else:r=None
    res.append((best[1]-best[0],d,best))
for x in sorted(res,reverse=True)[:8]:
    _,d,(a,b)=x; print(d,a,b,[ (round(m[0]),round(m[1],2),[round(q) for q in m[2]],[round(q) for q in m[3]]) for m in (meas(st(V,math.radians(d),k/100)) for k in (a,(a+b)/2,b))])
