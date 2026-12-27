# faults.py [person...]: what's wrong with how people walk and run, and with their other poses, worst first, out of game.pickle: made/faults/list.txt, and a picture of each person with what's suspected marked.
# faults.py known: whether it finds everything that's been found by eye, which it has to before the rest of its list is believed.
# It changes no pictures, and can't tell whether anybody looks good: what it lists has to be looked at.
#What was found by eye is in the pictures as they were before mendparts.py.
import os,sys
if "known" in sys.argv[1:]:os.environ.setdefault("PARTS","made/unmended.pickle")
import os,sys,time
from statistics import median
from gamecheck import *
from newface import EYES
NUM=len(PEOPLE)*3*2*3         #Heads, tops and legs, from both sides, walking, running and in the other poses.
OUT_="made/faults/";ACTS=("Walking","Running");STEPS=range(1,9);POSES=[q for q in STILLS if q!="Lying"];WAY={False:"in front",True:"behind"}
NEAR3=[(e,i,j) for e,i,j in NEAR if e<=13] if isinstance(NEAR,list) else sorted((i*i+j*j,i,j) for i in range(-3,4) for j in range(-3,4) if i*i+j*j<=13)
LEAST={"changes":2.5,"skin":3,"missing":11,"filled":5,"scraps":4,"strays":3,"marked":3,"eyes":1,"order":8,"views":2.5,"gaits":2.5,"stride":4,"moves":10,"light":2.8,"splits":6,"glints":3}       #Fewer pixels than these aren't worth a look.
SEEN={"white":5,"lit":5,"skin":4,"hair":2,"green":1.5,"brown":1.2,"grey":.8,"dark":.7}        #How much more a pixel of one kind catches the eye than another.
WHY={"changes":"its colours change from step to step","skin":"how much skin it has jumps","missing":"some of it isn't there","strays":"bits left on it that aren't part of it","filled":"what was hidden shows under others' clothes, and isn't like the rest",
    "scraps":"bits that belong to something else","marked":"marked as skin where there's none","eyes":"","order":"goes in front of the top and behind it","views":"not the same in front and behind","gaits":"not the same walking and running","stride":"feet too far apart or too close",
    "moves":"what's on it isn't in the same place from step to step","light":"a limb goes darker or lighter than the pose explains","splits":"the skirt opens between the legs","glints":"a bright spot comes and goes"}

#--- the figure they were painted over
def limb(slot,bone):
    """Which limb a bone's pixels are judged with, None for what's worn on whichever limb it's nearest."""
    s,_,w=bone.partition(" ")
    if s=="x" or slot=="top" and bone=="pad" or bone=="pocket":return None
    if slot=="top":return s+" hand" if w in("fore","hand") else s+" arm" if w in("upper","sleeve") else "body"
    if slot=="legs":return bone if bone=="skirt" else s+" shin" if w in("shin","boot","foot") else s+" thigh" if s in("l","r") else "seat"
    return slot
def figure(a):
    n,q,k,b=a;o={}
    for slot,px in parts(n,*pose(q,max(0,k-1)),b):
        s=o.setdefault(SLOT[slot],{})
        for p,(tag,l,d,bone) in px.items():
            if p not in s or d>s[p][3]:s[p]=(limb(SLOT[slot],bone),tag,colours(n,slot,tag)[max(0,min(4,int(l*5.0+.1)))],d)
    for s,m in o.items():
        K={p:v[0] for p,v in m.items() if v[0]}
        for p,v in m.items():
            if not v[0]:m[p]=(min(((e,K[p[0]+i,p[1]+j]) for e,i,j in NEAR if (p[0]+i,p[1]+j) in K),default=(0,"body" if s=="top" else "seat"))[1],)+v[1:]
    return a,o
def figures():
    """Everybody's, kept as they take most of a minute to draw."""
    F=OUT_+"figures.pickle";o=pickle.load(open(F,"rb")) if os.path.exists(F) else {}
    A=[a for a in [(n,q,k,b) for n in PEOPLE for q in ACTS for k in STEPS for b in(False,True)]+[(n,q,0,b) for n in PEOPLE for q in POSES for b in(False,True)] if a not in o]
    if A:
        with Pool(12) as p:o.update(p.map(figure,A,4))
        pickle.dump(o,open(F,"wb"))
    #mendposes.py takes the far fist off, running from behind, where it's up beside the head.
    if "known" not in sys.argv[1:]:
        for (n,q,k,b),m in o.items():
            if b and q=="Running" and k in(4,5,6):m["top"]={p:v for p,v in m["top"].items() if v[0]!="r hand"}
    return o

#--- what the game draws
def placed(n,b,q,k):
    """{slot: {(x, y): (colour, whose, how near)}} of somebody in their own things, where the figure's drawn."""
    T=J[n,b][q,k];A={"legs":(0,0,0),"top":T[:3],"pack":T[:3],"head":(T[0]+T[3],T[1]+T[4],T[2]+T[5])};o={}
    for s,(X,Y,Z) in A.items():
        f=("Standing",0) if s=="head" else (q,k);o[s]={(x+X+32,y+Y+57):(c,g,d+Z) for (x,y),(c,g,d) in P.get((n,b,s)+f,{}).items()}
    return o
def front(o):
    r={}
    for s in SLOTS:
        for p,v in o[s].items():
            if p not in r or v[2]>=r[p][1]:r[p]=(s,v[2])
    return {p:v[0] for p,v in r.items()}
def kind(c,g=OWN):
    """What a colour is, coarsely enough that shading alone doesn't change it."""
    if g==FLESH_:return "skin"
    if g==HAIR_:return "hair"
    h,l=max(c),min(c)
    if h<52:return "dark"
    if l>150:return "white"
    if h-l>95 and h>150:return "lit"
    if h-l<12 or c[2]>=h-4:return "grey"
    return "brown" if c[0]==h else "green"
def bits(F):
    F=set(F);o=[]
    while F:
        t=[F.pop()]
        for p in t:
            for i in(-1,0,1):
                for j in(-1,0,1):
                    m=(p[0]+i,p[1]+j)
                    if m in F:F.remove(m);t.append(m)
        o.append(t)
    return o
def nearest(m,p,to=NEAR3):return next(((e,m[p[0]+i,p[1]+j]) for e,i,j in to if (p[0]+i,p[1]+j) in m),None)
def shares(H):
    """How each kind's share of a limb strays from what's usual for it, in pixels: [{kind: pixels}] by step."""
    K={k for h in H for k in h};N=[sum(h.values()) for h in H];o=[{} for _ in H]
    for k in K:
        f=[h.get(k,0)/n for h,n in zip(H,N) if n>5]
        if not f:continue
        m=median(f)
        for i,(h,n) in enumerate(zip(H,N)):
            if n>5:o[i][k]=h.get(k,0)-m*n
    return o
def weight(s):return max((abs(v)*SEEN[k] for k,v in s.items()),default=0)
def ranges(S):
    """How far each kind's share goes up and down over the steps, by how much it catches the eye."""
    return {k:SEEN[k]*(max(s.get(k,0) for s in S)-min(s.get(k,0) for s in S)) for k in {k for s in S for k in s}}
lum=lambda c:.3*c[0]+.59*c[1]+.11*c[2]
def differ(A,B):
    """How many pixels of two pictures of the same thing aren't alike, moved to where they're most so."""
    return min(sum(far(c,B[x+i,y+j])>95 or max(c)>=52<=max(B[x+i,y+j]) and kind(c)!=kind(B[x+i,y+j]) for (x,y),c in A.items() if (x+i,y+j) in B) for i in(-1,0,1) for j in(-1,0,1))

def beside(n,b,q,k,m):
    """Somebody as the game draws them and what's in front at each place, the figure moved to where they are and the same of it, and the limb that each pixel's of and how far off."""
    o=placed(n,b,q,k);A=set().union(*[o[s] for s in SLOTS]);B=set().union(*[set(v) for v in m.values()])
    dx,dy=max((len(A&{(x+i,y+j) for x,y in B})-.5*(abs(i)+abs(j)),i,j) for i in range(-2,3) for j in range(-2,3))[1:]
    m={s:{(x+dx,y+dy):v for (x,y),v in v_.items()} for s,v_ in m.items()};f=front(o);g={};l={}
    for s in SLOTS:
        for p in m.get(s,{}):
            if p not in g or m[s][p][3]>m[g[p]][p][3]:g[p]=s
    for s in("top","legs"):
        for p,v in o[s].items():
            e=nearest(m.get(s,{}),p)
            l[s,p]=(e[1][0],e[0]) if e else (None,99)
    return o,f,m,g,l
def poses_(a):
    """The same of somebody's other poses, where each limb's judged beside what it is in the rest of them.  Their steps are the places of POSES, from 1."""
    n,b,FIG=a;R=[];net=any("mesh" in str(v) or "net" in str(v) for v in PEOPLE[n][1:5])
    BARE=set(colours(n,"top","skin"));isskin=lambda v:v[1]=="skin" or v[2] in BARE
    def add(check,size,slot,part,i,note="",marks=()):
        if size>=LEAST[check]:R.append(dict(check=check,size=round(size,1),who=n,back=b,slot=slot,part=part,act="Poses",steps=[i+1],note="%s: %s"%(POSES[i],note),marks={i+1:[(slot,p) for p in marks]}))
    D=[beside(n,b,q,0,FIG[n,q,0,b]) for q in POSES]
    for s in("top","legs"):
        #Whoever walks or runs with something in their hands has the legs of a walk or a run.
        I=[i for i,q in enumerate(POSES) if s=="top" or not q.startswith(("Walking","Running","Dawdling"))]
        for t in sorted({v[0] for i in I for v in D[i][2].get(s,{}).values()}):
            H=[];G=[];X=[]
            for i in I:
                o,f,m,g,l=D[i];whole=s=="legs" and n not in ONE;px=[p for p in o[s] if (whole or f[p]==s) and l[s,p][0]==t];mp=[p for p in m.get(s,{}) if (whole or g[p]==s) and m[s][p][0]==t];h={};e={}
                for p in px:k=kind(*o[s][p][:2]);h[k]=h.get(k,0)+1
                for p in mp:k="skin" if isskin(m[s][p]) else kind(m[s][p][2]);e[k]=e.get(k,0)+1
                H.append(h);G.append(e);X.append(px);V=set(mp)
                y=[p for p in V if all((p[0]+a,p[1]+c) in V for a,c in((1,0),(-1,0),(0,1),(0,-1))) and nearest(o[s],p,NEAR3[:9]) is None]
                add("missing",len(y),s,t,i,"%d of the figure's %d"%(len(y),len(mp)),y)
            A,B=shares(H),shares(G);z=median(sum(h.values()) for h in H) or 1;r=[h.get("skin",0)/e["skin"] for h,e in zip(H,G) if e.get("skin",0)>3];r=median(r) if r else 0
            for j,i in enumerate(I):
                d={k:SEEN[k]*(abs(v)-.8*abs(B[j].get(k,0))) for k,v in A[j].items()}
                if d:
                    k=max(d,key=d.get);add("changes",d[k]/max(z,sum(H[j].values()))**.5,s,t,i,"%s is %d of it, usually %d"%(k,H[j].get(k,0),H[j].get(k,0)-A[j][k]),[p for p in X[j] if kind(*D[i][0][s][p][:2])==k and A[j][k]>0])
                if r>.2 and "skirt" not in t:
                    h,e=H[j].get("skin",0),G[j].get("skin",0);add("skin",abs(h-r*e)/z**.5*3,s,t,i,"skin %d, the figure's %d"%(h,e),[p for p in X[j] if D[i][0][s][p][1]==FLESH_])
        for i in I:
            o,f,m,g,l=D[i];S0={p:1 for p,v in m.get(s,{}).items() if isskin(v) or v[1]=="net"};F={p for p,v in o[s].items() if v[1]==FLESH_ and f[p]==s};w=set()
            for t in bits(F):
                if not net and len(t)<4 and len(F)>len(t):w|=set(t)
            w|={p for p in F if (nearest(S0,p,NEAR3) or (99,))[0]>5 and l[s,p][1]<5}
            add("marked",len(w),s,"",i,"%d pixels"%len(w),w)
            if s=="top":
                V={p for v in SLOTS for p in m.get(v,{})};x={p for t in bits(o[s]) if len(t)<20 for p in t}|{p for p,v in o[s].items() if max(v[0])>50 and not any((p[0]+a,p[1]+c) in V for e,a,c in NEAR3)}
                add("strays",len(x),s,"",i,"%d pixels"%len(x),x)
    return R

def person_(a):
    """Everything that can be seen of one person by themselves."""
    global FIG
    n,b,FIG=a;R=[];net=any("mesh" in str(v) or "net" in str(v) for v in PEOPLE[n][1:5])
    def add(check,size,slot,part,q,steps,note="",marks=None):
        if size>=LEAST[check]:R.append(dict(check=check,size=round(size,1),who=n,back=b,slot=slot,part=part,act=q,steps=steps,note=note,marks=marks or {}))
    U={};BARE=set(colours(n,"top","skin"));isskin=lambda v:v[1]=="skin" or v[2] in BARE
    for q in ACTS:
        O=[];M=[];L=[]
        for k in STEPS:
            o,f,m,g,l=beside(n,b,q,k,FIG[n,q,k,b]);O.append((o,f));M.append((m,g));L.append(l)
        for s in("top","legs"):
            limbs=sorted({v[0] for m,g in M for v in m.get(s,{}).values()});flesh=[]
            for t in limbs:
                H=[];G=[];Z=[];Y=[];X=[]
                for (o,f),(m,g),l in zip(O,M,L):
                    #Trousers and skirts are judged whole, as anybody's jacket may be over them.
                    whole=s=="legs" and n not in ONE;px=[p for p in o[s] if (whole or f[p]==s) and l[s,p][0]==t];h={};e={}
                    for p in px:k=kind(*o[s][p][:2]);h[k]=h.get(k,0)+1
                    mp=[p for p in m[s] if (whole or g[p]==s) and m[s][p][0]==t]
                    for p in mp:k="skin" if isskin(m[s][p]) else kind(m[s][p][2]);e[k]=e.get(k,0)+1
                    H.append(h);G.append(e);X.append(px)
                    Z.append((h.get("skin",0),e.get("skin",0)))
                    #What the figure has here and they've nothing of, an edge's width in.
                    I=set(mp);Y.append({p for p in I if all((p[0]+i,p[1]+j) in I for i,j in((1,0),(-1,0),(0,1),(0,-1))) and nearest(o[s],p,NEAR3[:9]) is None})
                S=shares(H);W=[weight(d) for d in S];N=median(sum(h.values()) for h in H) or 1;V,Q=ranges(S),ranges(shares(G));V={k:v-.8*Q.get(k,0) for k,v in V.items()};u=max(V.values(),default=0)/N**.5
                if W and max(W)>0:
                    k=max(V,key=V.get);W=[abs(d.get(k,0)) for d in S];c=[h.get(k,0) for h in H];bad=[i+1 for i,w in enumerate(W) if w>=.6*max(W)]
                    mk={}
                    for i in bad:
                        mk[i]=[(s,p) for p in X[i-1] if kind(*O[i-1][0][s][p][:2])==k and S[i-1].get(k,0)>0]
                    add("changes",u,s,t,q,bad,"%s by step %s"%(k,c),mk)
                r=[h/e for h,e in Z if e>3];r=median(r) if r else 0
                if r>.2 and "skirt" not in t:
                    d=[h-r*e for h,e in Z];i=max(range(8),key=lambda i:abs(d[i]))
                    add("skin",(max(d)-min(d))/N**.5*3,s,t,q,[j+1 for j in range(8) if abs(d[j])>=.6*abs(d[i])],"skin by step %s, the figure's %s"%([h for h,e in Z],[e for h,e in Z]),{i+1:[(s,p) for p in X[i] if O[i][0][s][p][1]==FLESH_]})
                i=max(range(8),key=lambda i:len(Y[i]));add("missing",len(Y[i]),s,t,q,[j+1 for j in range(8) if len(Y[j])>=.6*len(Y[i])],"by step %s"%[len(y) for y in Y],{j+1:[(s,p) for p in Y[j]] for j in range(8) if Y[j]})
                U[q,s,t]=(H,G)
                #Too small to change how much of a limb's bright, but it's the first thing that's seen.
                a=[];c=[]
                for (o,f),(m,g),px in zip(O,M,X):
                    a.append(max(bits([p for p in px if kind(*o[s][p][:2]) in("white","lit")]),key=len,default=[]));c.append(sum(kind(m[s][p][2]) in("white","lit") for p in m[s] if (whole or g[p]==s) and m[s][p][0]==t))
                #Only where the limb's in sight, and not where the figure's comes and goes as well.
                z=[len(v) for v in a];y=[len(v) for v,px in zip(a,X) if len(px)>9]
                if y:add("glints",max(y)-min(y)-(max(c)-min(c)),s,t,q,[i+1 for i in range(8) if z[i]>=.6*max(z)],"by step %s, the figure's %s"%(z,c),{i+1:[(s,p) for p in v] for i,v in enumerate(a) if v})
                #Its light beside the figure's, which knows how the pose lights it.
                E=[]
                for (o,f),(m,g),px in zip(O,M,X):
                    mp=[m[s][p][2] for p in m[s] if (whole or g[p]==s) and m[s][p][0]==t];E.append((sum(lum(o[s][p][0]) for p in px)/len(px)+12)/(sum(map(lum,mp))/len(mp)+12) if len(px)>9 and len(mp)>9 else None)
                z=[e for e in E if e];z=median(z) if len(z)>3 else 0
                if z:
                    d=[abs(e/z-1) if e else 0 for e in E];i=max(range(8),key=lambda i:d[i]);add("light",d[i]*len(X[i])**.5,s,t,q,[j+1 for j in range(8) if d[j]>=.7*d[i]],"light by step %s of the usual"%" ".join("%.1f"%(e/z) if e else "-" for e in E),{i+1:[(s,p) for p in X[i]]})
                if t in("body","skirt"):
                    a=[{p:o[s][p][0] for p in px} for (o,f),px in zip(O,X)];c=[{p:m[s][p][2] for p in m[s] if m[s][p][0]==t and g[p]==s} for m,g in M];d=[differ(a[i],a[(i+1)%8])-.6*differ(c[i],c[(i+1)%8]) for i in range(8)]
                    e=sorted(d,reverse=True);add("moves",e[0]*.5+e[1]*.5,s,t,q,[i+1 for i in range(8) if d[i]>=.7*e[0]],"pixels unlike the next step's %s"%[round(v) for v in d])
                if t=="skirt":
                    d=[]
                    for (o,f),(m,g) in zip(O,M):
                        I={p for p,v in m[s].items() if v[0]==t};low=max(y for x,y in I);I={(x,y) for x,y in I if y<=low-2 and all((x+i,y) in I for i in(-2,-1,1,2))};d.append([(s,p) for p in I if p not in o[s] or max(o[s][p][0])<34])
                    z=[len(v) for v in d];add("splits",max(z),s,t,q,[i+1 for i in range(8) if z[i]>=.6*max(z)],"gaps by step %s"%z,{i+1:v for i,v in enumerate(d) if v})
            #Skin where the figure has none, little bits of it by themselves, and what isn't the colour of skin at all.
            C=[];E=[];V=[]
            for (o,f),(m,g),l in zip(O,M,L):
                S0={p:1 for p,v in m.get(s,{}).items() if isskin(v) or v[1]=="net"};F={p for p,v in o[s].items() if v[1]==FLESH_ and f[p]==s};w=set()
                for t in bits(F):
                    if not net and len(t)<4 and len(F)>len(t):w|=set(t)
                w|={p for p in F if (nearest(S0,p,NEAR3) or (99,))[0]>5 and l[s,p][1]<5}        #Off the figure altogether, it's an arm that's held differently.
                C.append(w)
                #A scrap's in the legs' place and not the top's, and more like the legs.
                x=set()
                if s=="top":
                    A={o[s][p][0] for p in o[s] if f[p]==s and l[s,p][1]<=1};B={v[0] for p,v in o["legs"].items() if f[p]=="legs"}
                    for p,v in o[s].items():
                        if f[p]==s and l[s,p][1]>2 and nearest(m["legs"],p,NEAR3[:9]) and B and A and min(far(v[0],c) for c in B)<=min(20,min(far(v[0],c) for c in A)+8) and max(v[0])>40:x.add(p)
                E.append(x);x=set()
                #Hair, chins and the like cut out with a top, which float about anybody else's head.
                if s=="top":
                    I={p for v in("top","pack") for p in m.get(v,{})};x={p for p,v in o[s].items() if max(v[0])>50 and not any((p[0]+i,p[1]+j) in I for e,i,j in NEAR3)}
                    H={(p[0]+i,p[1]+j) for p in o["head"] for i in(-1,0,1) for j in(-1,0,1)};low=max(y for _,y in o["head"])-3;loose=set().union(*[t for t in bits(o[s]) if len(t)<20]) if o[s] else set()
                    x={p for p in x if p in loose or p in H and p[1]<low}
                V.append(x)
            for c,D in(("marked",C),("scraps",E),("strays",V)):
                z=[len(x) for x in D]
                if max(z)-min(z)>1 or c!="marked":add(c,max(z)+.25*(sum(z)-max(z)),s,"",q,[i+1 for i in range(8) if z[i]>=max(1,.6*max(z))],"pixels by step %s"%z,{i+1:[(s,p) for p in D[i]] for i in range(8) if D[i]})
        if q=="Walking":KEEP={k+1:{s:{p for p in o[s] if f[p]!=s} for s in SLOTS} for k,(o,f) in enumerate(O)}
    #The head's the same picture in every step.
    h=P[n,b,"head","Standing",0];m=FIG[n,"Standing",0,b]["head"];X,Y=joint(n,"Standing",0,b);m={(x-X,y-Y):v for (x,y),v in m.items()}
    T=J[n,b]["Standing",0];S0={p:1 for p,v in m.items() if isskin(v)}
    w=[p for p,(c,g,d) in h.items() if g==FLESH_ and ((nearest(S0,p) or (99,))[0]>5 or c[0]<c[2]+8 and sum(c)>40)]
    add("marked",len(w),"head","","Walking",[1],"%d of the head's %d pixels of skin"%(len(w),sum(g==FLESH_ for _,g,_ in h.values())),{1:[("head",p) for p in w]})
    if not b and n in EYES:
        x,z,r=EYES[n][:3];g=[h[i,r][1] if (i,r) in h else None for i in(x,z)];hat=PEOPLE[n][1];note=[]
        if hat in("goggles","visor","gas mask"):note.append("eyes drawn under %s"%hat)
        #A face that was painted again has its eyes where it was painted with them: two of one colour, two apart.
        import faces
        e=sorted(p for p,v in h.items() if v[0]==faces.EYE and v[1]==OWN)
        if len(e)==2 and e[0][1]==e[1][1]:g=[OWN,OWN]
        if set(g)!={OWN}:note.append("the near one's marked as %s and the far one as %s"%tuple({OWN:"their own",FLESH_:"skin",HAIR_:"hair",None:"nothing"}[i] for i in g))
        if note:add("eyes",3+3*(HAIR_ in g)+3*(g[0]!=g[1])+9*(hat in("goggles","visor","gas mask")),"head","eyes","Walking",[1],", ".join(note),{1:[("head",(i,r)) for i in(x,z)]})
    return R,(n,b),U,KEEP

def between(a):
    """What only shows on somebody else: a head on every top, and every top over a pair of legs."""
    n,b,HID=a;R=[];same=[m for m in PEOPLE if PEOPLE[m][0]==PEOPLE[n][0]]
    def add(check,size,**k):
        if size>=LEAST[check]:R.append(dict(check=check,size=round(size,1),who=n,back=b,**k))
    h=P[n,b,"head","Standing",0]
    #An arm that's raised to the head is in front of it, so those poses aren't looked at.
    for q,F in((ACTS[0],[(ACTS[0],k) for k in STEPS]),(ACTS[1],[(ACTS[1],k) for k in STEPS]),("Poses",[(v,0) for v in POSES if not v.endswith(("ToHead","Reaching"))])):
        B=[]
        for t in same:
            C={}
            for f in F:
                T=J[t,b][f];o=P[(t,b,"top")+f]
                for (x,y),(c,g,d) in h.items():
                    v=o.get((x+T[3],y+T[4]));C.setdefault((x,y),[]).append(v is None or d+T[5]>=v[2])
            w=[p for p,v in C.items() if 0<sum(v)<len(F)];B.append((len(w),t,w))
        B.sort(reverse=True);z=[c for c,_,_ in B];add("order",z[0]*.5+median(z)*.5,slot="head",part="",act=q,steps=[],note="worst on %s; %d in their own things, usually %d"%(", ".join("%s %d"%(t,c) for c,t,_ in B[:3]),next(c for c,t,_ in B if t==n),median(z)),marks={1:[("head",p) for p in B[0][2]]},on=B[0][1])
    #What's hidden by their own top and shows under a shorter one.
    if n not in ONE:
        Z=[];ODD={}
        for k in STEPS:
            o=P[n,b,"legs","Walking",k];hid=HID[k]["legs"];S={(x,y):v for (x,y),v in o.items() if (x+32,y+57) not in hid};low,top=max(y for x,y in S),min(y for x,y in S)
            #A colour's odd if it isn't in what's seen above the knees, or there's far more of it where it's hidden.
            C={};H={}
            for (x,y),v in o.items():
                if y<low-22 or y<top+9:D=H if (x+32,y+57) in hid else C;D[v[0]]=D.get(v[0],0)+1
            N,M=sum(C.values()) or 1,sum(H.values()) or 1;D={c for c,i in H.items() if max(c)>44 and C and (min(far(c,j) for j in C)>44 or i/M>.08 and i/M>4*C.get(c,0)/N)}
            ODD[k]=[(x,y,v[2]) for (x,y),v in o.items() if v[0] in D and (x+32,y+57) in hid]
        for t in same:
            if t in ONE:continue
            w={}
            for k in STEPS:
                T=J[n,b]["Walking",k];u=P[t,b,"top","Walking",k]
                for x,y,d in ODD[k]:
                    e=u.get((x-T[0],y-T[1]))
                    if e is None or d>e[2]+T[2]:w.setdefault(k,[]).append(("legs",(x+32,y+57)))
            Z.append((max(map(len,w.values()),default=0),t,w))
        Z.sort(key=lambda z:-z[0]);z=[c for c,_,_ in Z];add("filled",z[0]*.5+median(z)*.5,slot="legs",part="hips",act="Walking",steps=sorted(k for k,v in Z[0][2].items() if len(v)>=.6*z[0]),note="worst under %s"%", ".join("%s %d"%(t,c) for c,t,_ in Z[:3]),marks=Z[0][2],on=Z[0][1])
    return R
def span(n,b,q,k):
    o=P[n,b,"legs",q,k];low=max(y for x,y in o);X=[x for x,y in o if y>low-12];return max(X)-min(X)+1
def wide():
    """Strides beside what's usual for their build, and limbs beside the same ones from the other side."""
    R=[]
    for q in ACTS:
        for b in(False,True):
            for B in {id(v[0]):v[0] for v in PEOPLE.values()}.values():
                N=[n for n in PEOPLE if PEOPLE[n][0] is B];S={n:[span(n,b,q,k) for k in STEPS] for n in N};u=[median(S[n][i] for n in N) for i in range(8)]
                for n in N:
                    d=[abs(v-w) for v,w in zip(S[n],u)]
                    if max(d)>=LEAST["stride"]:R.append(dict(check="stride",size=2*max(d),who=n,back=b,slot="legs",part="",act=q,steps=[i+1 for i in range(8) if d[i]>=.7*max(d)],note="feet %s apart by step, usually %s"%(S[n],[int(v) for v in u]),marks={}))
    return R
def usual(H):
    N=sum(sum(h.values()) for h in H) or 1;o={}
    for h in H:
        for k,v in h.items():o[k]=o.get(k,0)+v/N
    return o,N/8
def apart(A,B):
    """How unlike two lots of steps of a limb are, the smaller's size, and the kind that's most to blame."""
    (a,x),(c,y)=usual(A),usual(B);d={k:SEEN[k]*abs(a.get(k,0)-c.get(k,0)) for k in set(a)|set(c)}
    return sum(d.values())/2,min(x,y),max(d,key=d.get,default=""),a,c
def sides(U):
    R=[]
    for (n,b),u in U.items():
        for (q,s,t),(H,G) in u.items():
            for check,on,o,said in(("views",q=="Walking" and not b and t not in("body","seat"),((n,True),(q,s,t)),"in front and %d%% behind"),("gaits",q=="Walking",((n,b),("Running",s,t)),"walking and %d%% running")):
                if not on or o[1] not in U[o[0]]:continue
                E=U[o[0]][o[1]];d,m,k,a,c=apart(H,E[0]);z=(d-apart(G,E[1])[0])*m**.5*1.5
                if check=="views" and t.endswith("hand") and max(a.get("skin",0)*m,c.get("skin",0)*m)>=1 and min(a.get("skin",0),c.get("skin",0))*m<.3:z=max(z,5);k="skin"
                if z>=LEAST[check]:R.append(dict(check=check,size=round(z,1),who=n,back=b,slot=s,part=t,act=q,steps=[],note=("%s is %d%% of it "+said)%(k,100*a.get(k,0),100*c.get(k,0)),marks={}))
    return R

def everyone():
    """Always everybody, as each is judged beside the rest."""
    N=list(PEOPLE);F={}
    for a,m in figures().items():F.setdefault((a[0],a[3]),{})[a]=m
    with Pool(12) as p:
        A=p.map(person_,[(n,b,F[n,b]) for n in N for b in(False,True)],1);R=[r for a in A for r in a[0]]
        for r in p.map(between,[(a[1]+(a[3],)) for a in A],1):R+=r
        for r in p.map(poses_,[(n,b,F[n,b]) for n in N for b in(False,True)],1):R+=r
    U={a[1]:a[2] for a in A};R+=sides(U)+wide()
    return R
def pieces_(R):
    """What's suspected, a piece of somebody at a time, worst first.  For each check, 1 is as bad as the worst sixth of everybody's."""
    #Bodies, skirts, limbs, hands and heads are each beside their own sort.
    Z={};G={};sort=lambda r:(r["check"],r["act"]=="Poses","head" if r["slot"]=="head" else "skirt" if r["part"]=="skirt" else "big" if r["part"] in("body","seat") else "hand" if r["part"].endswith("hand") else "limb")
    for r in R:Z.setdefault(sort(r),{}).setdefault((r["who"],r["slot"],r["back"],r["act"]),[]).append(r["size"])
    for c,v in Z.items():
        a=sorted(max(x) for x in v.values())+[];a=[0]*(len(PEOPLE)*(2 if c[1] else 4)-len(a))+a;Z[c]=max(a[int(len(a)*.84)],LEAST[c[0]]*1.5) if c[0]!="eyes" else 6
    for r in R:r["bad"]=round(r["size"]/Z[sort(r)],2);G.setdefault((r["who"],r["slot"],r["back"],r["act"]),[]).append(r)
    o=[]
    for k,v in G.items():
        v.sort(key=lambda r:-r["bad"]);C={}
        for r in v:C.setdefault(r["check"],r["bad"])
        z=sorted(C.values(),reverse=True);o.append((round(z[0]+.3*sum(z[1:]),2),k,v))
    return sorted(o,key=lambda x:-x[0])
def said(x):
    bad,(n,s,b,q),v=x;return "%5.2f  %-14s %-5s %-9s %s\n"%(bad,n,s,WAY[b],q)+"".join("         %5.2f %-8s %-8s %-17s %s\n"%(r["bad"],r["check"],r["part"],"steps "+" ".join(map(str,r["steps"])) if r["steps"] else "",r["note"]) for r in v if r["bad"]>=.6 or r is v[0])

#--- pictures
#Red: skin.  Yellow: something missing.  Orange: scraps, and what was hidden.  White: bright spots.  Pink: colours.  Blue: markings that move.  Green: eyes, and what flickers about the head.
MARK={"skin":(255,60,60),"marked":(255,60,60),"missing":(255,255,0),"splits":(255,255,0),"scraps":(255,140,0),"strays":(255,140,0),"filled":(255,140,0),"glints":(255,255,255),"changes":(255,0,255),"moves":(120,120,255),"light":(80,200,255),"order":(0,255,120),"eyes":(0,255,120)}
def show(n,R):
    """Each way somebody's suspected, eight steps of it: as they are, and under that faded with what's suspected in its check's colour."""
    rows=[]
    for b,q,on,slot in sorted({(r["back"],r["act"],r.get("on",""),r["slot"] if r.get("on") else "") for r in R}):
        h,t,l=(n,on,on) if slot=="head" else (n,on,n) if slot else (n,n,n)
        F=[(v,1 if v.startswith(("Walking","Running","Dawdling")) else 0) for v in POSES] if q=="Poses" else [(q,k) for k in STEPS];a=[game(h,t,l,v,b,k) for v,k in F];D=[{p:tuple(int(v*.4) for v in c) for p,c in f.items()} for f in a];ok=0
        for r in sorted(R,key=lambda r:r["bad"]):
            if (r["back"],r["act"],r.get("on",""))!=(b,q,on) or on and r["slot"]!=slot or r["check"]=="light":continue
            for k,w in r["marks"].items():
                for s,p in w:
                    for i in(range(1,len(F)+1) if s=="head" else [k] if k in r["steps"] else []):
                        T=J[t,b][(F[i-1][0],0) if q=="Poses" else F[i-1]];D[i-1][(p[0]+T[0]+T[3]+32,p[1]+T[1]+T[4]+57) if s=="head" else p]=MARK[r["check"]];ok=1
        for i in range(0,len(F) if ok else 0,11):rows+=[a[i:i+11],D[i:i+11]]
    if rows:sheet(rows,OUT_+n+".png",3,48,62,2,2)

#--- what's been found by eye: (what of, whose, slot, from behind, which checks would say so)
KNOWN=[
 ("long hair flickers on the back","gangwoman","head",True,("order",)),
 ("eyes under goggles","pilot","head",False,("eyes",)),("eyes under goggles","medicoveralls","head",False,("eyes",)),
 ("odd eyes","drifter","head",False,("eyes",)),("eyes take the hair's dye","executive","head",False,("eyes",)),
 ("strides jump","meshwoman2","legs",True,("stride",)),("black boot, and mesh that comes and goes","meshwoman2","legs",True,("changes","skin","light")),
 ("the vest's V neck comes and goes","meshwoman","top",True,("changes","moves")),
 ("rust taken as skin","workwoman","top",True,("marked","skin")),("scraps of trousers","workwoman","top",False,("scraps","marked")),
 ("hands change size","teenager","top",False,("skin","marked","changes")),("gloved behind and bare in front","teenager","top",False,("views",)),
 ("brown patches in the skirt","grandmother","legs",False,("changes","marked","moves")),("boots in front and bare behind","grandmother","legs",False,("views",)),
 ("bare arms change shape","homeman","top",True,("skin","missing","changes")),
 ("the shoulder pops","meshman","top",True,("changes","skin","marked","missing")),("the stripe jumps","suitman","legs",True,("changes",)),
 ("a collar for skin","gangman2","head",False,("marked",)),
 ("the bare hand's a block and then a mitt","mechanic","top",False,("skin","marked")),
 ("the hand turns white","scavenger","top",False,("glints",)),
 ("grey patch on the hip","teenager","legs",False,("filled","changes")),("the skirt splits","teenager","legs",False,("splits",)),
 ("the dress splits","singer","legs",False,("splits",)),("one pale knee and one brown","operator","legs",False,("changes","skin","views")),
]
def known(L):
    ok=0;print("%-44s %-14s where on the list of %d, and what said so"%("found by eye","whose",len(L)))
    for what,n,s,b,C in KNOWN:
        F=[(i+1,r) for i,(z,k,v) in enumerate(L) if k==(n,s,b,"Walking") for r in v if r["check"] in C and r["bad"]>=.6];ok+=bool(F)
        print("%-44s %-14s %s"%(what,n,"%4d  "%F[0][0]+"; ".join("%s %s %.1f"%(r["check"],r["part"],r["bad"]) for i,r in F[:3]) if F else "NOT FOUND"))
    print("%d of %d"%(ok,len(KNOWN)));return ok==len(KNOWN)

if __name__=="__main__":
    from multiprocessing import Pool
    t=time.time();os.makedirs(OUT_,exist_ok=True);W=[a for a in sys.argv[1:] if a in PEOPLE];R=everyone();L=[x for x in pieces_(R) if x[0]>=1]
    open(OUT_+"list.txt","w").write("\n".join(["%s: %s"%(k,v) for k,v in WHY.items() if v]+[""]+[said(x) for x in L])+"\n")
    if "known" in sys.argv[1:]:
        print("%d of %d pieces suspected, %.0fs"%(len(L),NUM+len(PEOPLE),time.time()-t));sys.exit(not known(L))
    if W:L=[x for x in L if x[1][0] in W]
    N=W or list(PEOPLE);R=[r for r in R if r["bad"]>=.6]
    with Pool(12) as p:p.starmap(show,[(n,[r for r in R if r["who"]==n]) for n in N],1)
    print("\n".join(said(x) for x in(L if W else L[:12])));print("%d pieces of %d people suspected, %.0fs"%(len(L),len({x[1][0] for x in L}),time.time()-t))
