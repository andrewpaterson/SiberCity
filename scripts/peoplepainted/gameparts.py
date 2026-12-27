# gameparts.py: what the game draws painted people from, out of cut.pickle: game/<person>.png and game/tables.txt.  gameparts check: puts people together from those as the game does, beside crowdmix's.
import sys
from mixwalk import *
from people import place,NEAR
STILLS=[q for q,_,_ in PP.POSES if q not in("Walking","Running")]
FRAMES=[(q,0) for q in STILLS]+[(q,k) for q in("Walking","Running") for k in range(1,9)]
SLOTS=("legs","top","pack","head")
OWN,FLESH_,HAIR_=0,1,2
SURE=26         #How unlike a hat's or hair's colours skin beside it has to be.
def nearness(d,y):return (d+.08333*(y+.5-57))/.82073*NEAR
def lying(n,b):
    """Someone lying, cut by which of the model each pixel's over."""
    w=list(PEOPLE[n]);w[5]=None;w[13]=tuple(i for i in w[13] if i not in("bag","back box"));m="lying "+n;PEOPLE[m]=tuple(w);HEADOF[m]=HEADOF.get(n,n)
    M=model(m,"Lying",0,b);V=seen_of(M);px=bare(grid("made/people/%s/Lying %s.png"%(n,"back" if b else "front")));o={s:{} for s in SLOTS};L={}
    #It was painted whole, so it's matched whole.
    dx,dy=moved(px,V);S=colours(n,"top","skin")
    for (x,y),c in px.items():
        v=min(((far(V[x-dx+i,y-dy+j][1],c)*.4+e*14,V[x-dx+i,y-dy+j]) for e,i,j in NEAR_ if (x-dx+i,y-dy+j) in V),default=None)
        s,_,d=v[1] if v else ("top",0,0.);L[x,y]=s;o[s][x,y]=(c,d)
    K={(s,p) for s in("top","legs") for p,(c,d) in o[s].items() if c[0]>c[1]+14 and c[1]>=c[2]-4 and any(M[s].get((p[0]-dx+i,p[1]-dy+j),((0,),))[0] in S for i in(-1,0,1) for j in(-1,0,1))}
    K={(s,p) for s,p in K if not shirt(n,o[s][p][0])}
    P=pal(n)
    for s,m_ in M.items():
        for (x,y),(c,d) in m_.items():
            p=(x+dx,y+dy)
            if p in L and L[p]!=s and s in o:
                o[s][p]=(near(c,P),min(d,o[L[p]][p][1]-.05))
                if c in S:K.add((s,p))
    X,Y=joint(n,"Lying",0,b);return {s:Part(m_,{p for t,p in K if t==s and p in m_}) for s,m_ in o.items()},(dx,dy),(X+dx,Y+dy)
NEAR_=NEAR and [(i*i+j*j,i,j) for i in range(-3,4) for j in range(-3,4)]
def headtags(n,q,b,px,X,Y):
    """What's skin and what's hair of a painted head, by its model's."""
    m={(x,y):v for s,o in parts(n,*pose(q),b) if s=="head" for (x,y),v in o.items()};J=joint(n,q,0,b);o={}
    S,H=colours(n,"top","skin"),colours(n,"top","hair");hue=lambda c:tuple(v/max(1,sum(c)) for v in c)
    for (x,y),(c,d) in px.items():
        C=[(far(colours(n,"head",v[0])[max(0,min(4,int(v[1]*5+.1)))],c)*.5+e*12,v[0]) for e,i,j in NEAR_ if e<6 for v in [m.get((x-X+J[0]+i,y-Y+J[1]+j))] if v]
        if not C:continue
        t=min(C)[1]
        if t=="skin" and c[0]>c[2]+8 and (not b or n not in("gangman2","gangwoman2") or c[0]>c[2]*1.6):o[x,y]=FLESH_
        elif t=="skin" and sum(c)<150 and not(b and n.startswith("gang")):o[x,y]=FLESH_
        elif t=="hair" and (min(far(c,h) for h in H)<90 or sum(abs(a-b) for a,b in zip(hue(c),hue(H[3])))<.16):o[x,y]=HAIR_
    #Skin that was painted past where the model's hat or hair begins: beside skin, in its colours, and not in the hat's, the hair's or a lamp's.
    F=[px[p][0] for p,g in o.items() if g==FLESH_ and sum(px[p][0])>200]
    N=[c for g in("cloth","light","hair") for c in colours(n,"head",g)];sk=lambda c:sum(c)>200 and c[0]>c[2]+25 and min((far(c,f) for f in F),default=99)<12 and min(far(c,h) for h in N)>SURE
    while True:
        m=[p for p,(c,d) in px.items() if o.get(p)!=FLESH_ and sk(c) and sum(o.get((p[0]+i,p[1]+j))==FLESH_ for i,j in((1,0),(-1,0),(0,1),(0,-1)))]
        if not m:return o
        o.update((p,FLESH_) for p in m)
#Whose straps, trousers or lit edges are too like their skin to be told from it.
LEATHER=("executive","bruiser","workwoman","loader","medicoveralls","coatwoman")
def missed(n,t,px,o):
    if n in BATHERS and t!="head":return {p for p,(c,d) in px.items() if c[0]>c[2]+6 and sum(c)>60}-set(o)
    """Skin that was painted where the model has none: in the skin's hue, bright, and unlike anything they've on.  Darker skin beside skin is too."""
    if n in LEATHER:return set()
    s=SKIN[PEOPLE[n][11]];N=[c for w in(("head",) if t=="head" else ("top","legs")) for g in("cloth","light","hair") for c in colours(n,w,g)]
    ok=lambda c,k,e:sum(c)>sum(s)*k and not shirt(n,c) and abs(c[1]/c[0]-s[1]/s[0])<.12 and abs(c[2]/c[0]-s[2]/s[0])<.15 and min(far(c,f) for f in N)>e
    a=set(o)|{p for p,(c,d) in px.items() if ok(c,.7,60)}
    while True:
        m={p for p,(c,d) in px.items() if p not in a and ok(c,.4,35) and any((p[0]+i,p[1]+j) in a for i,j in((1,0),(-1,0),(0,1),(0,-1)))}
        if not m:return a-set(o)
        a|=m
#Whose hair hangs down their back, and what it's told from their clothes by; and whose collar stands up behind their head.
HANGING={"gangwoman":lambda c:c[0]>c[2]*1.45 and c[0]>45 and c[1]>=c[2],"gangwoman2":lambda c:c[2]>c[0]*1.6 and c[2]>60,"suitwoman2":lambda c:c[0]-c[1]<11 and c[2]>c[1]+7 and c[2]<100}
COLLARS=("gangman","gangman2")
#Whose bare hands and arms a stride may have painted darker than the rest of them.
DARKHANDS=("meshwoman","meshman","meshwoman2","gangwoman","gangman","gangwoman2","gangman2")
def hands(n,px,o):
    """All that's in the skin's own hue on their arms, whatever its light: brightened to be like the rest.  Gaps in a gang's fists are filled."""
    s=SKIN[PEOPLE[n][11]];r={};F=set(o)
    for p,(c,d) in px.items():
        if sum(c)>115 and abs(c[1]/c[0]-s[1]/s[0])<.13 and -.25<c[2]/c[0]-s[2]/s[0]<.13 and c[0]>c[2]*1.3 and c[2]<c[1]:
            k=max(1,.72*sum(s)/sum(c)) if (c[0]>c[2]*1.45 or n not in("gangman","gangman2","gangwoman2")) else 1
            if c[0]>c[2]*1.6:F.add(p)
            if k>1 or p in o:r[p]=(tuple(min(255,round(v*k)) for v in c),d)
    F|=set(r)
    while n.startswith("gang"):
        m=[p for p,(c,d) in px.items() if p not in F and sum(c)<50 and any((p[0]+i,p[1]+j) in F and (p[0]-i,p[1]-j) in F for i,j in((1,0),(0,1)))]
        if not m:break
        for p in m:r[p]=(tuple(round(v*.72) for v in s),px[p][1]);F.add(p)
    return r
def job(a):
    n,b,C=a;B=PEOPLE[n][0];o={};T={}
    C=dict(C);C["Lying",0]=lying(n,b)
    for q,k in FRAMES:
        P,s,h=C[q,k];l,lf,ak,af=pose(q,max(0,k-1));L=poses.legs(B,l,lf);A=poses.arms(B,ak,af,L["lean"],L["hips"])
        hx,hy,hn=place(L["hips"],b);gx,gy,gn=place(A["head"],b);O={"legs":(32,57,0),"top":(32+hx+s[0],57+hy+s[1],hn),"pack":(32+hx+s[0],57+hy+s[1],hn),"head":h+(gn,)}
        T[q,k]=(hx+s[0],hy+s[1],hn,h[0]-O["top"][0],h[1]-O["top"][1],gn-hn)
        if b and n in COLLARS and q!="Lying":
            U={p:P["head"].pop(p) for p in [p for p,(c,d) in P["head"].items() if p[1]-h[1]>-2 and not c[0]>c[2]*1.6]};P["top"].update((p,(c,d+.3)) for p,(c,d) in U.items())
            #Their head's whole under it, as a shaved one is, for when they've another's jacket on.
            to=SKIN[PEOPLE[n][11]];of=SKIN[PEOPLE["bruiser"][11]]
            H=head("bruiser",b);chin=max(y for x,y in H)-3
            for (x,y),c in H.items():
                p=(h[0]+x-(2 if y<=chin else 1),h[1]+y)      #Theirs are held a little to the left of it.
                if sum(c)<60:continue
                if p in P["head"] and sum(P["head"][p][0])<60:P["head"][p]=(tuple(min(255,round(v*i/j)) for v,i,j in zip(c,to,of)),P["head"][p][1]);P["head"].skin.add(p)
                if p not in P["head"] and p in P["top"]:P["head"][p]=(tuple(min(255,round(v*i/j)) for v,i,j in zip(c,to,of)),U[p][1] if p in U else P["top"][p][1]-.3);P["head"].skin.add(p)
        if b and n in COLLARS and q!="Lying":
            #The collar stands up behind the neck and not over the head, or there's hardly any of the head to be seen.
            for p,(c,d) in list(P["top"].items()):
                if p[1]-h[1]<4 and abs(p[0]-h[0])<10:P["top"][p]=(c,d-1.6)
        if n=="meshwoman" and not b:
            for p in [p for p,(c,d) in P["top"].items() if p[0]-s[0]-hx-32<-4 and p[1]-s[1]-hy-57<-12 and max(c)-min(c)<45 and sum(c)>150]:del P["top"][p]
        if n in DARKHANDS:
            t=P["top"];r=hands(n,t,{p for p in t if p in t.skin});t.update(r);t.skin|=set(r)
        N={};W={}
        for t,px in P.items():
            for p,(c,d) in px.items():
                N[t,p]=round(nearness(d,p[1]-s[1]))
                if p not in W or d>W[p][0]:W[p]=(d,t)
        for t,px in P.items():
            if t=="head" and (q,k) not in(("Standing",0),("Lying",0)):continue
            X,Y,Z=O[t];G=headtags(n,q,b,px,X,Y) if t=="head" else {}
            if b and t=="top" and n in HANGING and q!="Lying":G={p:HAIR_ for p,(c,d) in px.items() if HANGING[n](c) and -1<=p[1]-h[1]<17 and abs(p[0]-h[0])<9}
            if t!="pack":G.update((p,FLESH_) for p in missed(n,t,px,{p for p in px if G.get(p,FLESH_ if p in px.skin else OWN)==FLESH_}) if t!="head" or G.get(p)!=HAIR_)
            for p,(c,d) in px.items():
                g=G.get(p,FLESH_ if p in px.skin else OWN);v=N[t,p]
                if t=="legs" and n in("gangwoman2","suitman","meshman"):g=OWN        #Straps and scuffs: they've no skin there.
                if W[p][1]!=t:v=min(v,N[W[p][1],p]-1)
                o.setdefault((t,q,k),{})[p[0]-X,p[1]-Y]=(c,g,max(1,min(255,128+v-Z)))
    return n,b,o,T
def percent(n,s,g,c):
    """How bright a pixel of skin or hair is, of what's usual for it: on a head, the face's own brightest usual colour."""
    from newface import light,EYES
    f=n in EYES and s=="head" and g==FLESH_
    return min(112 if g==FLESH_ else 200,100*sum(c)//(sum(lit_(n)) if f else sum(SKIN[PEOPLE[n][11]]) if g==FLESH_ else sum(HAIR[PEOPLE[n][10]])))
@functools.lru_cache(None)
def lit_(n):
    from newface import light
    return light(n,head(n,False))
#Poses that came out wrong, with the top or the legs that the same person has in another: (who, from behind, pose, which, whose pose).
#The gangs, and those in coats, suits and mesh, spread their arms when they should have reached in front of them.
NEW=("coatman","coatwoman","suitwoman","suitman","suitwoman2","meshwoman","meshman","meshwoman2","gangwoman","gangman","gangwoman2","gangman2")
LENT=[(n,b,"WalkingForward","top","StandingForward") for n in NEW for b in(False,True)]+[(n,False,"RunningForward","top","StandingForward") for n in NEW]+[
    ("mechanic",False,"StandingToHead","top","LeaningToHead"),("mechanic",False,"StandingToHead","legs","Standing"),
    ("mechanic",False,"StandingInPockets","top","LeaningInPockets"),("mechanic",False,"StandingInPockets","legs","Standing"),
    ("bruiser",False,"StandingToHead","top","LeaningToHead"),("bruiser",False,"StandingToHead","legs","Standing"),
    ("singer",False,"StandingInPockets","top","LeaningInPockets"),("singer",False,"StandingInPockets","legs","Standing"),
    ("child",False,"CrouchingForward","top","CrouchingReaching"),
    ("suitman",True,"Sitting","top","Standing"),("suitman",True,"SittingToHead","top","StandingToHead"),("suitman",True,"SittingReaching","top","StandingReaching"),
    ("suitman",True,"Sitting","legs","SittingForward"),("suitman",True,"SittingToHead","legs","SittingForward"),("suitman",True,"SittingReaching","legs","SittingForward"),
    ("gangwoman",True,"SittingForward","top","StandingForward"),("gangwoman2",True,"SittingForward","top","StandingForward"),
    ("gangman2",False,"SittingForward","top","StandingForward"),("coatwoman",False,"SittingForward","top","StandingForward"),
    ("mechanic",False,"WalkingToHead","top","LeaningToHead"),("mechanic",False,"SittingToHead","top","LeaningToHead"),("runner",False,"SittingForward","legs","Sitting")]
#Who leans with a foot up behind them that can't be seen: they've the legs they stand on, slanted.
ONELEGGED=("suitwoman2","meshman","meshwoman2","gangman2")
def slant(n,b,px,A,B):
    """The legs of the pose whose place is A as those of a pose whose place is B."""
    foot=lambda q:[sum(v)/2 for v in zip(*(place(L[s+" ankle"],b) for s in("r","l")))] if (L:=poses.legs(PEOPLE[n][0],*pose(q)[:2])) else None
    f,g=foot("Standing"),foot("Leaning");o={};H=A[1]-f[1];low=max(y for x,y in px)
    for y1 in range(min(y for x,y in px)-2,low+4):
        t=(y1-g[1])/(B[1]-g[1]);y=round(f[1]+t*H);t=max(0,min(1.2,t));dx=round((1-t)*(g[0]-f[0])+t*(B[0]-A[0]));dn=(1-t)*(g[2]-f[2])+t*(B[2]-A[2])-B[2]+A[2]
        for (x,v),(c,s,d) in px.items():
            if v==y:o[x+dx,y1]=(c,s,max(1,min(255,round(d+dn))))
    return o
def lend(R):
    for n,b,o,T in R:
        for m,s,q,w,f in LENT:
            if (m,s)!=(n,b):continue
            for t in(("legs",) if w=="legs" else ("top","pack")):
                if (t,f,0) in o:o[t,q,0]=o[t,f,0]
            T[q,0]=T[f,0][:3]+T[q,0][3:] if w=="legs" else T[q,0][:3]+T[f,0][3:]
        if n in ONELEGGED and not b:
            for q in("Leaning","LeaningToHead","LeaningInPockets"):o["legs",q,0]=slant(n,b,o["legs","Standing",0],T["Standing",0],T[q,0])
        if n=="coatwoman" and not b:        #The end of the arm that was there before the lent one.
            q=o["legs","SittingForward",0]
            for p in[p for p in q if p[0]<-5 and -13<p[1]<-7]:del q[p]
    return R
if __name__=="__main__":
    from multiprocessing import Pool
    C=pickle.load(open("made/cut.pickle","rb"));D={}
    for (n,q,b,k),v in C.items():D.setdefault((n,b),{})[q,k]=v
    with Pool(12) as p:R=p.map(job,[(n,b,v) for (n,b),v in D.items()],1)
    R=lend(R)
    #As they were painted, which "faults.py known" looks at.
    pickle.dump(R,open("made/unmended.pickle","wb"))
    import mendparts
    mendparts.mended(R);mendparts.heads(R)
    import mendposes
    mendposes.mended_poses(R)
    pickle.dump(R,open("made/game.pickle","wb"));E={}
    for n,b,o,T in R:
        for (t,q,k),px in o.items():
            e=E.setdefault(t,[0,0,0,0])
            for x,y in px:e[:]=[min(e[0],x),min(e[1],y),max(e[2],x),max(e[3],y)]
    print(E)
