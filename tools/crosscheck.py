# Learn true charge vs voltage on one full run, test it on the others.
import re
R=re.compile(r'rt:(\d+):(\d+):(\d+), batt:(\d+), eq:(\d+) mAh /\d+ mAh , bV:([\d.]+)V')
B='logs/batterysteve/'
F={'3000 222MHz 60%':'score.final.txt','1000 222MHz 40%':'run_0020/log.final_0001.txt','1000 222MHz 100%':'run_0015/log.final_0001.txt','1000 222MHz 100% partial':'run_0018/log.final_0001.txt','1000 333MHz 100% partial':'run_0010/log.final_0001.txt'}
def load(f):
    o=[]
    for l in open(B+f):
        m=R.search(l)
        if m: h,mi,s,p,c,v=m.groups(); o.append((int(h)*60+int(mi)+int(s)/60,int(p),int(c),float(v)))
    return o
D={k:load(v) for k,v in F.items()}
def curve(d):
    T=d[-1][0]; q={}
    for t,_,_,v in d: q.setdefault(round(v*100),[]).append(100*(1-t/T))
    c={k:sum(x)/len(x) for k,x in q.items()}; ks=sorted(c); out={}; last=0
    for k in range(ks[0],ks[-1]+1):
        if k in c: last=max(last,c[k])
        out[k]=last
    return out
def look(c,v): k=round(v*100); return c[max(min(c),min(max(c),k))]
for a in ('1000 222MHz 40%','3000 222MHz 60%'):
    c=curve(D[a]); print('\ncurve from',a)
    for b,d in D.items():
        if b==a: continue
        T=d[-1][0]; s0=look(c,sum(x[3] for x in d[:5])/5)
        tr=[s0*(1-x[0]/T) for x in d]; scale=100
        for n,e in (('battery shown',[x[1]-y for x,y in zip(d,tr)]),('voltage curve',[look(c,x[3])-y for x,y in zip(d,tr)])):
            print(f'  {b:26s} start~{s0:3.0f}% {n:14s} mean|err| {sum(map(abs,e))/len(e):4.1f}  worst {max(e,key=abs):+5.1f}')
# is mAh a function of voltage? spread across all runs, ignoring samples falling at the max rate
q={}
for d in D.values():
    for a,b in zip(d,d[1:]):
        if b[2]-a[2]>-12: q.setdefault(b[3],[]).append(b[2])
print('\nmAh spread at same voltage over all runs (settled samples): median',sorted(max(x)-min(x) for x in q.values())[len(q)//2],'mAh, max',max(max(x)-min(x) for x in q.values()))
print('fastest fall per 30 s:',{k:min(b[2]-a[2] for a,b in zip(d,d[1:])) for k,d in D.items()})
