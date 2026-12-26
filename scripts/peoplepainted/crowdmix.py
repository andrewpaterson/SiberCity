# crowdmix.py: a mixed crowd out of cut.pickle: crowd mixed <group>.png, walks mixed <n>.png and crowd.html.
import random
from mixwalk import *
G={"men":[n for n in PEOPLE if PEOPLE[n][0] is M],"women":[n for n in PEOPLE if PEOPLE[n][0] is Fm],"children":[n for n in PEOPLE if PEOPLE[n][0] is K]}
ONE=[n for n in PEOPLE if PEOPLE[n][3] in ONEPIECE]
def put(C,i,t,l,q,b,k=0):
    l=t if t in ONE else l;return mix(C,i,t,l,q,b,k)
def several(g,n,R):
    N=G[g];o=[];T=[t for t in N];
    while len(o)<n:
        #Everybody's part about as often as anybody else's.
        i,t,l=[R.choice(N) for _ in range(3)]
        if l in ONE:l=t if t in ONE else R.choice([x for x in N if x not in ONE])
        if (i,t,l) not in o and not i==t==l and all(sum(z[a]==v for z in o)<=n//len(N)+1 for a,v in((0,i),(1,t))):o.append((i,t,l))
    return o
if __name__=="__main__":
    from multiprocessing import Pool
    C=pickle.load(open("made/cut.pickle","rb"));R=random.Random(7)
    P={"men":several("men",24,R),"women":several("women",16,R),"children":[(i,t,l) for i in G["children"] for t in G["children"] for l in G["children"] if not i==t==l and (t==l if t in ONE else l not in ONE)]}
    for g,A in P.items():
        r=[]
        for i in range(0,len(A),12):
            for q in("Standing","Sitting"):
                for b in(False,True):r.append([put(C,*a,q,b) for a in A[i:i+12]])
        sheet(r,"crowd mixed %s.png"%g,4,38,60,13,4)
    n=0
    for g,A in P.items():
        for i in range(0,min(len(A),16 if g!="children" else 6),8):
            n+=1;sheet([[put(C,*a,"Walking" if j%2==0 else "Running",b,k) for b in(False,True) for k in range(1,9)] for j,a in enumerate(A[i:i+8])],"walks mixed %d.png"%n,3,40,60,12,4)
    o=["""<!DOCTYPE html><html><head><meta charset="utf-8"><title>A mixed crowd</title><style>
body{background:#10181c;color:#b8c4c8;font:14px "Segoe UI",sans-serif;margin:24px}h1{font-size:20px;font-weight:600}h2{font-size:16px;font-weight:600}
main{display:grid;grid-template-columns:repeat(auto-fill,minmax(620px,1fr));gap:10px}section{background:#172226;padding:8px 12px}
h3{font-size:13px;margin:0 0 4px;font-weight:600}div{display:flex}i{display:block;width:64px;height:68px;zoom:1.5;image-rendering:pixelated;margin-right:-8px}
i.w{animation:w 1s steps(8) infinite}i.r{animation:w .7s steps(8) infinite}@keyframes w{to{background-position:-512px 0}}</style></head><body>
<h1>A mixed crowd</h1><p>Standing, sitting, walking and running, from the front and then from behind. None of these people was painted: each is somebody's head, somebody's top and somebody's legs.</p>"""]
    for g,A in P.items():
        o.append("<h2>%s</h2><main>"%g.capitalize())
        for i,t,l in A:
            o.append('<section><h3>%s</h3><div>'%("Head of the %s, %s of the %s"%(i,PEOPLE[t][3],t) if t in ONE else "Head of the %s, top of the %s, legs of the %s"%(i,t,l)))
            for b in(False,True):
                for q in("Standing","Sitting"):o.append('<i style="background-image:url(data:image/png;base64,%s)"></i>'%strip([put(C,i,t,l,q,b)]))
                for q,c in(("Walking","w"),("Running","r")):o.append('<i class=%s style="background-image:url(data:image/png;base64,%s)"></i>'%(c,strip([put(C,i,t,l,q,b,k) for k in range(1,9)])))
            o.append("</div></section>")
        o.append("</main>")
    o.append("</body></html>");open("made/crowd.html","w").write("".join(o));print({g:len(v) for g,v in G.items()})
