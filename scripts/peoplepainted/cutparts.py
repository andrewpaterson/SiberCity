# cutparts.py: painted people cut into head, top, legs and pack, each with what's hidden of it filled in and how near it is, and put together again from different people.
# A part is {(x, y): (colour, nearness)}.  Models are kept in parts/, as they take a while to draw.
import os,pickle
from cutout import pal,near,nearof
from posesheet import *
from walks import pieces
from newface import newface
import functools
pal=functools.lru_cache(None)(pal);head=functools.lru_cache(None)(head)
SLOT={"legs":"legs","middle":"legs","top":"top","pack":"pack","head":"head"}
def far(a,b):return min(300,sum(abs(p-q) for p,q in zip(a,b)))
def model(n,q,f,b):
    """{slot: {(x, y): (colour, nearness)}} of the model, every part whole."""
    F="made/parts/%s %s %d %d.pickle"%(n,q,f,b)
    if os.path.exists(F):return pickle.load(open(F,"rb"))
    o={}
    for slot,px in parts(n,*pose(q,f),b):
        s=o.setdefault(SLOT[slot],{})
        for p,(tag,l,d,bone) in px.items():
            if p not in s or d>s[p][1]:s[p]=(colours(n,slot,tag)[max(0,min(4,int(l*5.0+.1)))],d)
    os.makedirs("made/parts",exist_ok=True);T=F+str(os.getpid());pickle.dump(o,open(T,"wb"));os.replace(T,F);return o
def shirt(n,c):
    """Whether a colour that's near a skin's is really what they've on."""
    return n=="homewoman2" and c[0]>1.6*c[1] and c[1]-c[2]<11
def seen_of(M):
    o={}
    for s,px in M.items():
        for p,(c,d) in px.items():
            if p not in o or d>o[p][2]:o[p]=(s,c,d)
    return o
def bare(px):
    """Without the line round them."""
    return {(x,y):c for (x,y),c in px.items() if max(c)>30 or all((x+i,y+j) in px for i,j in((1,0),(-1,0),(0,1),(0,-1)))}
NEAR=sorted(((i*i+j*j,i,j) for i in range(-4,5) for j in range(-4,5)))
def cut(n,b,px,M,h,X,Y,dx=0,dy=0,reach=2):
    """px in parts: M is the model it's nearest, moved by dx and dy, h the painted head and X, Y where its joint is."""
    M0=M;P=pal(n);V={(x+dx,y+dy):v for (x,y),v in seen_of(M).items()};M={s:{(x+dx,y+dy):v for (x,y),v in m.items()} for s,m in M.items()}
    low=max([y for t in("top","pack") for x,y in M.get(t,{})])+2
    #A foot that was painted where the model has nothing isn't theirs.
    px={(x,y):c for (x,y),c in px.items() if reach>2 or y<low-7 or any((x+i,y+j) in V for e,i,j in NEAR if e<=10)}
    SKIN0=colours(n,"top","skin");least0=lambda c,A:min(far(c,q) for q in A)
    FACE=[c for c,d in M["head"].values() if max(c)>70];FACE=list(set(FACE));least1=lambda c,A:min([far(c,q) for q in A] or [300])
    SKULL={(x+dx,y+dy) for x,y in M0["head"]};by=lambda x,y,k:any((x+i,y+j) in SKULL for e,i,j in NEAR if e<=k)
    px=bare(px);H={(X+x,Y+y):c for (x,y),c in h.items() if by(X+x,Y+y,12)};L={}
    for (x,y),c in px.items():
        if (x,y) in H and far(H[x,y],c)<60 and by(x,y,8) and (V.get((x,y),("head",))[0]=="head" or V[x,y][0]!="pack" and any(V.get((x+i,y+j),("",))[0]=="head" for i,j in((1,0),(-1,0),(0,1),(0,-1))) and max(c)<70 or V[x,y][0]=="top" and least1(c,FACE)<60):L[x,y]="head";continue
        if y>low:L[x,y]="legs";continue
        best=None
        for e,i,j in NEAR:
            if e>reach*reach+1 and best:break
            v=V.get((x+i,y+j))
            if v and not (v[0]=="head" and (x,y) not in H):
                k=far(v[1],c)+e*14
                if best is None or k<best[0]:best=(k,v[0])
        if best:L[x,y]=best[1]
    #What's further out than any of the model is of whatever it's joined to.
    left=[p for p in px if p not in L]
    while left:
        N={(x,y):next((L[x+i,y+j] for e,i,j in NEAR if 0<e<3 and L.get((x+i,y+j),"head")!="head"),None) for x,y in left}
        N={p:t for p,t in N.items() if t}
        if not N:break
        L.update(N);left=[p for p in left if p not in L]
    for p in left:L[p]="top"
    if n=="worker" and b:
        for (x,y),t in L.items():
            if t=="head" and x>X+4 and px[x,y][0]<px[x,y][2]+12 and y<Y+2:L[x,y]="pack"
    if "pack" in M:
        #An aerial's the pack's.
        for x,y in L:
            if L[x,y]=="top" and y<Y-1 and not by(x,y,12) and least0(px[x,y],SKIN0)>70:L[x,y]="pack"
    if n=="worker" and b:
        #The band on the elbow that's beside the pack is the sleeve's: the pack has nothing so orange but its lamp.
        for g in pieces([p for p,t in L.items() if t=="pack" and px[p][0]>px[p][2]*2+40]):
            if len(g)>4 or max(x for x,y in g)>=max(x for (x,y),t in L.items() if t=="pack")-1:
                for p in g:L[p]="top"
    #One pixel among others' is theirs.
    for _ in range(2):
        N=dict(L)
        for (x,y),s in L.items():
            if s=="head":continue
            C={}
            for i in(-1,0,1):
                for j in(-1,0,1):
                    t=L.get((x+i,y+j))
                    if t and (i or j) and t!="head":C[t]=C.get(t,0)+1
            if C:
                t=max(C,key=C.get)
                if t!=s and C.get(s,0)<=1:N[x,y]=t
        L=N
    TOP=[c for c,d in M["top"].values()];LEGS=[c for c,d in M["legs"].values()];SK=set(colours(n,"top","skin"));bare_legs=any(c in SK for c in LEGS)
    least=lambda c,A:min(far(c,a) for a in A)
    TOP=list(set(TOP));LEGS=list(set(LEGS))
    HEAD=list({c for c,d in M["head"].values()});LIT=[c for c in colours(n,"top","light") if c[2]>c[0] or c[1]>c[0]]
    hand=lambda c:c[0]>c[1]+20 and c[1]>=c[2]-4 and sum(c)>200
    #Hair that's blown about, and the rim of a hood, are the head's.
    for (x,y),t in L.items():
        c=px[x,y]
        if t=="top" and y<Y+3 and not hand(c) and by(x,y,24) and (least(c,HEAD)<.7*least(c,TOP) or y<Y-3):L[x,y]=""
    for p in [p for p,t in L.items() if not t]:del L[p],px[p]
    #A hem that's over the trousers is the jacket's, and what's worn on a wrist is the arm's.
    for _ in range(4 if b else 1):
        for x,y in [p for p,t in L.items() if t=="legs" and "top" in(L.get((p[0],p[1]-1)),L.get((p[0]-1,p[1])),L.get((p[0]+1,p[1])))]:
            c=px[x,y]
            if y<low+3 and (max(c)>50 and least(c,TOP)<.45*least(c,LEGS) or LIT and least(c,LIT)<50 and least(c,LEGS)>90):L[x,y]="top"
    #Trousers above the belt are still trousers, and a hand beside them is still a hand.
    for _ in range(5):
        for x,y in [p for p,t in L.items() if t=="top" and L.get((p[0],p[1]+1))=="legs"]:
            if max(px[x,y])>34 and least(px[x,y],LEGS)<.6*least(px[x,y],TOP):L[x,y]="legs"
    if not bare_legs:
        for (x,y),t in L.items():
            c=px[x,y]
            if t=="legs" and y<low+4 and c[0]>c[1]+20 and c[1]>=c[2]-4 and sum(c)>200 and least(c,SK)<.6*least(c,LEGS):L[x,y]="top"
    for g in sorted(pieces([p for p,t in L.items() if t=="legs"]),key=len)[:-1]:
        if len(g)<14 and max(y for x,y in g)<low+3:
            for p in g:L[p]="top"
    o={"head":{},"top":{},"legs":{},"pack":{}};K=set();FLESH=colours(n,"top","skin");CLOTH=[c for c,d in M["top"].values() if c not in FLESH]
    for (x,y),s in L.items():
        d=next((M[s][x+i,y+j][1] for e,i,j in NEAR if s in M and (x+i,y+j) in M[s]),0.)
        o[s][x,y]=(px[x,y],d)
        if s in("top","legs"):
            #Skin is where the model has it, and is a skin's colour.
            c=px[x,y];k=sum(c)/sum(FLESH[2]);best=min(((far(M[s][x+i,y+j][0],c)+e*10,M[s][x+i,y+j][0] in FLESH) for e,i,j in NEAR if e<=10 and (x+i,y+j) in M[s]),default=(0,False))
            if best[1] and c[0]>c[1]+12 and c[1]>=c[2]-4:K.add((s,x,y))
            elif s=="top" and c[0]>c[1]+20 and c[1]>=c[2]-4 and min(far(c,f) for f in FLESH)<.6*min((far(c,f) for f in CLOTH),default=300):K.add((s,x,y))
    #Bits of a part that touch no more of it go with what they're beside, or go.
    for s in("top","legs","pack"):
        for g in sorted(pieces(o[s]),key=len)[:-1]:
            if len(g)<5:
                for x,y in g:
                    t=next((L[x+i,y+j] for e,i,j in NEAR if 0<e<3 and L.get((x+i,y+j),s)!=s),None);v=o[s].pop((x,y))
                    if t:o[t][x,y]=v;L[x,y]=t
                    else:del L[x,y]
    #The rest of a hand, once some of it's known.
    for _ in range(2):
        for (x,y),(c,d) in o["top"].items():
            if ("top",x,y) not in K and c[0]>c[1]+16 and c[1]>=c[2]-4 and least(c,SK)<.9*least(c,CLOTH) and sum(("top",x+i,y+j) in K for i in(-1,0,1) for j in(-1,0,1))>1:K.add(("top",x,y))
    if b:
        for (x,y),(c,d) in list(o["top"].items()):
            if x>X+2 and y<Y+5 and max(c)>95 and max(c)-min(c)<60:o["top"][x,y]=(tuple(int(v*.58) for v in c),d)
    if not b:
        #What's behind the face isn't brighter than it.
        for (x,y),(c,d) in list(o["top"].items()):
            if y<Y+4 and max(c)>95:o["top"][x,y]=(tuple(int(v*.58) for v in c),d)
        f=newface(n,h)
        for (x,y),(c,d) in list(o["head"].items()):
            q=(x-X,y-Y)
            if q in h and f[q]!=h[q]:o["head"][x,y]=(f[q],d)
    for s,m in M.items():
        for p,(c,d) in m.items():
            if p in L and L[p]!=s:
                #Hidden here, so it's always behind what was painted.
                o[s][p]=(nearof(n,c,P),min(d,o[L[p]][p][1]-.05))
                if c in FLESH:K.add((s,)+p)
    if n=="workwoman":
        #Rust on the clothes is as brown as the hands are: only what's by the model's own skin is skin.
        S={p for p,(c,d) in M["top"].items() if c in SKIN0}
        K={(t,x,y) for t,x,y in K if t!="legs" and (t!="top" or any((x+i,y+j) in S for e,i,j in NEAR if e<=5))}
    #A hand may have been painted a few pixels from the model's, and no further: what's skin elsewhere is brown cloth.
    BARE={t:{p for p,(c,d) in M[t].items() if c in SKIN0} for t in("top","legs") if t in M}
    K={(t,x,y) for t,x,y in K if t in BARE and any((x+i,y+j) in BARE[t] for e,i,j in NEAR if e<=(13 if reach>2 else 5))}
    K={(t,x,y) for t,x,y in K if not(t in o and (x,y) in o[t] and shirt(n,o[t][x,y][0]))}
    if PEOPLE[n][3] in ONEPIECE:
        #All one piece.
        for p,v in o["legs"].items():
            if p not in o["top"] or v[1]>o["top"][p][1]:
                o["top"][p]=v;K.discard(("top",)+p)
                if ("legs",)+p in K:K.add(("top",)+p)
        o["legs"]={}
    #Which of it is skin goes with the part.
    return {s:Part(m,{(x,y) for t,x,y in K if t==s and (x,y) in m}) for s,m in o.items()}
class Part(dict):
    def __init__(self,m,skin=()):dict.__init__(self,m);self.skin=set(skin)
def skins(n,to,part):
    """A part with the skin on it as somebody else's."""
    if PEOPLE[n][11]==PEOPLE[to][11]:return part
    A,B=SKIN[PEOPLE[n][11]],SKIN[PEOPLE[to][11]];o=Part(part,part.skin)
    for p in part.skin:c,d=part[p];o[p]=(tuple(min(250,int(v*sum(c)/sum(A))) for v in B),d)
    return o
def mix3(C,i,t,l,key,move={}):
    """i's head, t's top and pack, l's legs."""
    return join({"head":C[(i,)+key]["head"],"top":skins(t,i,C[(t,)+key]["top"]),"pack":C[(t,)+key]["pack"],"legs":skins(l,i,C[(l,)+key]["legs"])},move)
OUTLINE=(3,6,10)
def join(P,move={}):
    """Parts, each moved by move[slot], as one picture with a line round it."""
    o={}
    for s,px in P.items():
        X,Y=move.get(s,(0,0))
        for (x,y),(c,d) in px.items():
            q=(x+X,y+Y)
            if q not in o or d>o[q][1]:o[q]=(c,d)
    r={p:c for p,(c,d) in o.items()}
    for x,y in list(o):
        for q in((x-1,y),(x+1,y),(x,y+1),(x,y-1)):
            if q not in r:r[q]=OUTLINE
    return r
def still(a):
    n,q,b=a;s="back" if b else "front";h=head(n,b);X,Y=joint(n,q,0,b)
    return a,cut(n,b,grid("made/people/%s/%s %s.png"%(n,q,s)),model(n,q,0,b),h,X,Y)
FLAT={"head":(230,80,80),"top":(80,200,90),"legs":(80,120,240),"pack":(230,200,60)}
if __name__=="__main__":
    from multiprocessing import Pool
    W=["punk","courier","mechanic"];Q=["Standing","Sitting"]
    with Pool(12) as p:C=dict(p.map(still,[(n,q,b) for n in W for q in Q for b in(False,True)],1))
    R=[]
    for q in Q:
        for b in(False,True):
            s="back" if b else "front";r=[]
            for n in W:
                c=C[n,q,b];g=grid("made/people/%s/%s %s.png"%(n,q,s));r+=[g,join(c),join({k:{p:(FLAT[k],v[1]) for p,v in m.items()} for k,m in c.items()})]+[{p:v[0] for p,v in c[k].items()} for k in("head","top","legs")]
            R.append(r)
    sheet(R,"parts1.png",3,34,60,15,4)
    M=[]
    for q in Q:
        for b in(False,True):
            r=[]
            for t in W:
                for i in W:
                    for l in W:r.append(mix3(C,i,t,l,(q,b)))
            M+=[r[:14],r[14:]]
    sheet(M,"parts2.png",4,34,60,15,4)
