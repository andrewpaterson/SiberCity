# packs.py guide|look <picture>: packs that nobody painted has on, one sheet for each build.  They're stiff, so three poses from in front and behind are
# all of them: guides/pack <build> <pack> x.png has them on somebody painted, and what comes back is cut by the model's pack.
import os,sys
#From people as they were painted: what's behind a pack is filled in from them.
os.environ.setdefault("PARTS","made/unmended.pickle")
from gamecheck import *
from posesheet import lay,fit,W0,H0
#What each is, whose build and which cloth, and who has it on in the guide.
PACKS={
 "radio woman":("radio pack","workwoman",(74,82,88),"cyan"),"radio child":("radio pack","homechild",(74,82,88),"orange"),
 "box woman":("courier's box","homewoman",(120,52,34),"orange"),"box child":("courier's box","homechild",(150,96,34),"cyan"),
 "roll man":("tool roll","mechanic",(96,72,44),"amber"),"roll child":("tool roll","homechild",(96,72,44),"amber"),
 "blanket man":("blanket","homeman",(62,84,92),"cyan"),"blanket woman":("blanket","homewoman",(96,58,66),"amber"),"blanket child":("blanket","homechild",(82,96,64),"orange"),
}
#How much nearer than the model's: painted clothes are thicker.
LIFT={"tool roll":6,"blanket":12}
UPRIGHT=[("Standing",0,False),("Standing",0,True),("Running",1,False),("Running",1,True),("CrouchingForward",0,False),("CrouchingForward",0,True)]
LAID=[("Lying",0,False),("Lying",0,True)]
def cells(n):return LAID if n.startswith("blanket") else UPRIGHT
def model_of(n,q,k,b):
    """The model's pack from its hips: {(x, y): (colour, tag's light, near)}."""
    kind,who,cloth,lamp=PACKS[n];w=list(PEOPLE[who]);w[5]=kind;w[9]=cloth;w[12]=lamp;PEOPLE["pack "+n]=tuple(w);HEADOF["pack "+n]=HEADOF.get(who,who)
    B=w[0];l,lf,ak,af=pose(q,max(0,k-1));L=poses.legs(B,l,lf);hx,hy,hn=place(L["hips"],b);o={}
    for s,px in parts("pack "+n,l,lf,ak,af,b):
        if s!="pack":continue
        for (x,y),(tag,v,d,bone) in px.items():
            o[x-32-hx,y-57-hy]=(colours("pack "+n,"pack",tag)[max(0,min(4,int(v*5+.1)))],round(nearness(d,y))-hn+LIFT.get(kind,0))
    return o
def on(n,q,k,b):
    """Somebody painted with the model's pack on: what's seen, and which pixels of it are the pack's."""
    i=PACKS[n][1];l=t=i;lq=LEGS_(q,k);tq=(q,k) if q in("Walking","Running") else (q,0);S=SKIN[PEOPLE[i][11]];o={};a=J[l,b][lq];c=J[t,b][tq];lie=("Lying",0) if q=="Lying" else ("Standing",0)
    for w,s,f,(X,Y,Z) in((l,"legs",lq,(0,0,0)),(t,"top",tq,a[:3]),(i,"head",lie,(a[0]+c[3],a[1]+c[4],a[2]+c[5]))):
        for (x,y),(col,g,v) in P.get((w,b,s)+f,{}).items():
            p=(x+X+32,y+Y+57)
            if p not in o or v-128+Z>=o[p][1]:o[p]=(col,v-128+Z,None)
    for (x,y),(col,v) in model_of(n,q,k,b).items():
        p=(x+a[0]+32,y+a[1]+57)
        if p not in o or v+a[2]>o[p][1]:o[p]=(col,v+a[2],(x,y))
    px={p:v[0] for p,v in o.items()}
    for x,y in o:
        for p in((x-1,y),(x+1,y),(x,y+1),(x,y-1)):px.setdefault(p,OUTLINE)
    return px,{p:v[2] for p,v in o.items() if v[2]}
def guide(n):
    C=[]
    for q,k,b in cells(n):
        px,m=on(n,q,k,b);px,l,u=fit(px);C.append(px)
    if len(C)==2:
        page=[[(0,0,0,0)]*128 for _ in range(64)]
        for i,(q,k,b) in enumerate(cells(n)):
            for (x,y),c in C[i].items():
                x,y=x+i*64+11,y-14
                if 0<=x<128 and 0<=y<64:page[y][x]=tuple(c)+(255,)
        writea("guides/pack %s x.png"%n,page)
    else:lay(C,"guides/pack %s x.png"%n)
#Which of the six came back seen as they were drawn.  The others are the standing one's, row by row.
GOOD={"radio woman":(0,1,3,4,5),"radio child":(0,1),"box woman":range(6),"box child":(0,1)}
KEYS={"Standing":0,"Running":2,"CrouchingForward":4}
def biggest(px):
    from walks import pieces
    return max(pieces(px),key=len)
def seen_cell(n,i):
    """A painted cell, from where the hips are, and which of the model's pack is seen in it."""
    q,k,b=cells(n)[i];px,m=on(n,q,k,b);_,l,u=fit(px);a=J[PACKS[n][1],b][LEGS_(q,k)];g=grid("painted/pack %s a x.png"%n)
    X,Y,w,h=(i*64+11,-14,64,64) if len(cells(n))==2 else (i%3*W0,i//3*H0,W0,H0);o={}
    for (x,y),c in g.items():
        if (i*64<=x<i*64+64) if len(cells(n))==2 else (X<=x<X+w and Y<=y<Y+h):o[x-X+l-a[0]-32,y-Y+u-a[1]-57]=c
    return o,set(m.values())
def filled(M,o,seen):
    """The model's pack in what was painted: what's hidden is as what's seen beside it."""
    s={p:o[p] for p in seen if p in o};r={}
    for p,(c,v) in M.items():r[p]=(s[p] if p in s else min(s.items(),key=lambda a:(a[0][0]-p[0])**2+(a[0][1]-p[1])**2)[1],OWN,max(1,min(255,128+v)))
    return r
def carried(M,A,a):
    """Another pose's pack, with the paint a has on the model A's: by how far down it is, and how far across its row."""
    def rows(m):
        r={}
        for x,y in m:r.setdefault(y,[]).append(x)
        return r
    R,Q=rows(M),rows(A);y0,y1,z0,z1=min(R),max(R),min(Q),max(Q);o={}
    for (x,y),(c,v) in M.items():
        z=z0+round((y-y0)*(z1-z0)/max(1,y1-y0));z=min(Q,key=lambda k:abs(k-z));r,s=sorted(R[y]),sorted(Q[z])
        o[x,y]=(a[s[round(r.index(x)*(len(s)-1)/max(1,len(r)-1))],z][0],OWN,max(1,min(255,128+v)))
    return o
def blanket(n,i):
    q,k,b=LAID[i];o,seen=seen_cell(n,i);M=model_of(n,q,k,b);C=ramp(PACKS[n][2]);
    hue=lambda c:tuple(v/max(1,sum(c)) for v in c);H=hue(PACKS[n][2])
    px={p for p,c in o.items() if sum(abs(u-v) for u,v in zip(hue(c),H))<.13 and max(c)>40};px=set(biggest(px))
    #Its folds are darker than that.
    for _ in range(3):px|={p for p,c in o.items() if p not in px and max(c)>12 and sum(c)<230 and sum((p[0]+u,p[1]+v) in px for u,v in((1,0),(-1,0),(0,1),(0,-1)))>=3}
    r={}
    for p in px:v=min(M.items(),key=lambda a:(a[0][0]-p[0])**2+(a[0][1]-p[1])**2)[1][1];r[p]=(o[p],OWN,max(1,min(255,128+v)))
    return r
def cut(n):
    """{back: ({(pack, pose, frame): pixels}, joints)}, as gameparts has a person."""
    r={}
    for b in(False,True):
        o={}
        if n.startswith("blanket"):o["pack","Lying",0]=blanket(n,int(b))
        else:
            I={q:next(i for i,(p,k,c) in enumerate(UPRIGHT) if p==q and c==b) for q in KEYS};M={q:model_of(n,q,UPRIGHT[i][1],b) for q,i in I.items()};D={}
            if n.startswith("roll"):
                #The workwoman's, on another's back.
                for q in M:
                    A={p:(c,v-128) for p,(c,g,v) in P["workwoman",b,"pack",q,1 if q=="Running" else 0].items()};A={p:A[p] for p in biggest(A)};m={p:M[q][p] for p in biggest(M[q])};D[q]=carried(m,A,A)
            else:
                D["Standing"]=filled(M["Standing"],*seen_cell(n,I["Standing"]))
                for q in("Running","CrouchingForward"):D[q]=filled(M[q],*seen_cell(n,I[q])) if I[q] in GOOD[n] else carried(M[q],M["Standing"],D["Standing"])
            for q,k in FRAMES:
                if q!="Lying":o["pack",q,k]=D["Running" if q.startswith("Running") else "CrouchingForward" if q.startswith("Crouching") else "Standing"]
        r[b]=(o,{f:(0,0,0,0,0,0) for f in FRAMES})
    return r
if __name__=="__main__":
    if sys.argv[1]=="guide":
        for n in sys.argv[2:] or PACKS:guide(n)
    else:
        #As the game puts them on somebody else.
        S0=sys.argv[2];r=[];C={n:cut(n) for n in PACKS}
        for n in PACKS:
            R=C[n];i=PACKS[n][1];row=[]
            for q,k in([("Lying",0)] if n.startswith("blanket") else [("Standing",0),("Walking",3),("Leaning",0),("Sitting",0),("Running",1),("Running",5),("CrouchingForward",0)]):
                for b in(False,True):
                    P[i,b,"pack",q,k]=R[b][0].get(("pack",q,k),{});row.append(game(i,i,i,q,b,k))
            r.append(row)
        sheet(r,S0,3,50,62,4,2)
