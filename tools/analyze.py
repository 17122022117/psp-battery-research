import re,sys,glob
from collections import Counter
R=re.compile(r'rt:(\d+):(\d+):(\d+), batt:(\d+), eq:(\d+) mAh /(\d+) mAh , bV:([\d.]+)V v, life:(\d+):(\d+)')
for f in sys.argv[1:]:
    L=open(f,errors='replace').read().splitlines(); d=[]; bad=[]
    for l in L[1:]:
        m=R.search(l)
        if m:
            g=m.groups(); d.append((int(g[0])*60+int(g[1])+int(g[2])/60,int(g[3]),int(g[4]),int(g[5]),float(g[6]),int(g[7])*60+int(g[8])))
        else: bad.append(l)
    if len(d)<10: continue
    T=d[-1][0]
    print('\n##',f,L[0][L[0].find(' on '):],f'end {T:.0f} min; unparsed {len(bad)}',bad[:3])
    print(' fullcap values',Counter(x[3] for x in d))
    print(' t(min)  true%  shown%  mAh  V  impliedmA')
    for k in range(0,21):
        x=min(d,key=lambda y:abs(y[0]-T*k/20)); i=(x[2]-72)*60/x[5] if x[5]>1 else 0
        print(f'{x[0]:6.0f} {100*(1-x[0]/T):6.0f} {x[1]:6d} {x[2]:6d} {x[4]:5.2f} {i:6.0f}')
    fl=[x for x in d if x[2]==72]; 
    if fl: print(f' first 72mAh at {fl[0][0]:.0f} min, then {T-fl[0][0]:.0f} min more; rows after not 72: {sum(x[2]!=72 for x in d if x[0]>fl[0][0])}')
    z=[x for x in d if x[1]==0]
    if z: print(f' first 0% at {z[0][0]:.0f}')
    st=[(b[2]-a[2]) for a,b in zip(d,d[1:])]
    print(' steps per sample',sorted(Counter(st).items()))
    up=[(round(a[0]),a[2],b[2],a[4],b[4]) for a,b in zip(d,d[1:]) if b[2]>a[2]]
    print(' rises',up[:12])
    v={}
    for x in d: v.setdefault(x[4],[]).append(x[2])
    print(' V->mAh range',' '.join(f'{k}:{min(q)}-{max(q)}' for k,q in sorted(v.items())))
