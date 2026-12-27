# runs.py guide <person>... : their run from behind, the figure's eight pictures of it, for PixelLab to paint over: guides/<person> run back <0|1> x.png, and guides/runs.txt.
# runs.py guide <person> <s>,<n>,<n>...: up to five of the eight on another sheet, <person> run back <s>, for what came out wrong.  Four or five: fewer come back square on.
# runs.py [<person>...]: what was painted cleaned, made/walks/<person> Running back <n>.png as walks.py makes the others, and which pictures are worth a look.
# runs.py walk ..., runs.py walk front ...: any of those for a walk instead, from behind or from in front: <person> walk back <0|1> x.png and guides/walks back.txt.
# PixelLab's animation turns whoever runs away from us to the side.  Painted over the figure they keep their backs to us and their feet on the way they go.
import glob,os,re,sys
from cutout import *
from score import score,split
from walks import pieces
#Which way of going, from what's asked for, as each of the processes is asked the same.
WALK="walk" in sys.argv[1:];BACK="front" not in sys.argv[1:]
Q="Walking" if WALK else "Running";WAY="walk" if WALK else "run";SIDE="back" if BACK else "front"
LIST="guides/walks %s.txt"%SIDE if WALK else "guides/runs.txt"
def guides(a):
    n,again=a;h=head(n,BACK);o=[]
    for s,K in([again] if again else [(0,(1,2,3,4)),(1,(5,6,7,8))]):
        cells=[fit(painted(n,BACK))[0]]
        for i,k in enumerate(K):
            k-=1;px,l,u=fit(headed(n,Q,k,BACK,h)[0]);cells.append(px);o.append("%s,%d,%d,%d,%d,%d"%(n,k+1,s,i+1,l,u))
        lay(cells,"guides/%s %s %s %d x.png"%(n,WAY,SIDE,s))
    return o
def takes(n,s,way=WAY,side=SIDE):
    #In a towel, or in nothing, the figure does as it is.
    if n in BATHERS:return ["guides/%s run back %d x.png"%(n,s)] if way=="run" else []
    return [f for f in sorted(glob.glob("painted/%s %s %s %d*x.png"%(n,way,side,s))) if re.search(r"%s %d( [a-z])? x\.png$"%(side,s),f)]
def legs(g,p):
    """How much of the legs' outline agrees with the guide's."""
    m=max(y for x,y in g)-22;G={q for q in g if q[1]>m};b=0.
    for dx in(-1,0,1):
        for dy in(-1,0,1):q={(x+dx,y+dy) for x,y in p if y+dy>m};b=max(b,len(G&q)/max(1,len(G|q)))
    return b
def has(n,way=WAY,side=SIDE):return bool(takes(n,0,way,side) and takes(n,1,way,side))
#Pictures whose tops aren't used, as (sheet, picture): a box, a bag or a sign that's missing, or cloth of another colour.
SPOILT={"mechanic":[(0,1),(0,2),(0,3),(0,4)],"loader":[(1,8),(4,1),(4,2),(4,8)],"gangwoman":[(4,1)],"schoolchild":[(4,1)],
 "grandmother":[(0,1),(0,2),(0,3),(0,4),(1,8)],"docker":[(0,1),(0,4),(1,8)]}
#And those whose legs aren't.
LAME={"schoolchild":[(2,1),(4,1)]}
if WALK:SPOILT={};LAME={}
def arms(g,p,who):
    """How well a picture's top keeps to the guide's, from the head's joint: its outline, its colours, and whether the pack's there."""
    R=lambda q:{k for k in q if 2<=k[1]<=17};G=R(g);b=max(len(G&q)/max(1,len(G|q)) for dx in(-1,0,1) for q in[R({(x+dx,y) for x,y in p})])
    far=lambda a,c:min(150,sum(abs(p-r) for p,r in zip(a,c)));hue=lambda c:[v/(sum(c)+30) for v in c]
    K=[k for k in G if k in p and who.get(k)=="top" and max(g[k])>30];c=sum(min(1.,3*sum(abs(u-v) for u,v in zip(hue(g[k]),hue(p[k])))) for k in K)/max(1,len(K))
    B=[k for k in g if who.get(k)=="pack" and max(g[k])>30];d=sum(far(g[k],p.get(k,(0,0,0))) for k in B)/len(B)/150 if len(B)>12 else 0
    return b-.5*c-.5*d,b
def job(n):
    P=pal(n);h=head(n,BACK);top=min(y for x,y in h);out=[];odd=[];L={};T={};boxes={};W={};far=lambda a,c:min(300,sum(abs(p-r) for p,r in zip(a,c))) if a else 300
    for k in range(1,9):
        X,Y=joint(n,Q,k-1,BACK);px,who=headed(n,Q,k-1,BACK,h);W[k]={(x-X,y-Y):c for (x,y),c in px.items()},{(x-X,y-Y):w for (x,y),w in who.items()}
    for l in open(LIST):
        m,k,s,i,left,up=l.strip().split(",")
        if m!=n:continue
        k,s,i,left,up=map(int,(k,s,i,left,up));X,Y=joint(n,Q,k-1,BACK);g,who=W[k]
        for f in takes(n,s):
            t=split(f)[i]
            if not t:continue
            #From the head's joint, moved to where its head is the finished one's place.
            t={(x+left-X,y+up-Y):c for (x,y),c in clean(dict(t)).items()}
            _,i_,j=min((sum(far(t.get((x+i_,y+j)),c) for (x,y),c in h.items())/len(h)+4*(abs(i_)+abs(j)),i_,j) for i_ in range(-3,4) for j in range(-3,4))
            t={(x-i_,y-j):c for (x,y),c in t.items()}
            if (s,k) not in LAME.get(n,()):
                L.setdefault(k,[]).append((legs(g,t),s,t))
                #One foot passes the other in the third of a walk and in the seventh, and either will do for both.
                if WALK and k in(3,7):L.setdefault(10-k,[]).append((legs(W[10-k][0],t)-.1,s,t))
            #The arms swing back the way they came, so the pictures on either side of the fifth have the same ones.
            if (s,k) in SPOILT.get(n,()):continue
            for z in {k,10-k if k>1 else k}:T.setdefault(z,[]).append(arms(g,t,who)+(k,s,t))
    for k in range(1,9):
        v,s,lower=max(L[k],key=lambda v:v[0]);_,w,k1,s1,upper=max(T[k],key=lambda v:v[0]);X,Y=joint(n,Q,k-1,BACK);_,who=W[k]
        if v<.66 or w<.8:odd.append("%d (legs %.2f of %d, arms %.2f of picture %d's %d)"%(k,v,s,w,k1,s1))
        from people import place
        a=pose(Q,k-1);waist=57+place(poses.legs(PEOPLE[n][0],a[0],a[1])["hips"],BACK)[1]-Y;whole=PEOPLE[n][3] in ONEPIECE
        #A coat's skirts go with the legs.
        mine=lambda p:p[1]<waist if whole or p not in who else who[p] in("top","head","pack")
        if WALK and not whole:
            #What was painted a little outside the figure goes with whatever of it is nearest, so a hand comes with its own arm.
            near_=lambda p:next((who[p[0]+x,p[1]+y] for _,x,y in sorted((x*x+y*y,x,y) for x in range(-4,5) for y in range(-4,5)) if (p[0]+x,p[1]+y) in who),"top" if p[1]<waist else "legs")
            mine=lambda p:near_(p) in("top","head","pack")
        px={p:c for p,c in lower.items() if not mine(p)}
        px.update((p,c) for p,c in upper.items() if mine(p))
        if WALK:
            #Hands and hems that hang in the air by the hips, further out than any of the figure is.
            for p in [p for p in px if waist-7<p[1]<waist+11 and not any((p[0]+x,p[1]+y) in who for x in(-1,0,1) for y in(-1,0,1))]:del px[p]
            for g in sorted(pieces(px),key=len)[:-1]:
                for p in g:del px[p]
        px={(x+X,y+Y):c for (x,y),c in px.items()}
        for (x,y),c in h.items():
            if who.get((x,y),"head")=="head":px[X+x,Y+y]=c
        if n=="student":P=[c for c in P if c[1]<=c[2]+16 or abs(c[0]-c[1])>=20] #Grey trousers, and never olive.
        if n=="child" and not WALK:
            #The box on the back, which wasn't painted in all of them.
            at=lambda x,y:-3<=x-X<=10 and Y+3<=y<=Y+13
            if k==4:box={(x-X,y-Y):c for (x,y),c in px.items() if at(x,y) and c[2]>=c[0]}
            boxes[k]=(X,Y)
        px=boots(dict(px) if n in BATHERS else {p:nearof(n,c,P) for p,c in px.items()},n)
        if WALK and BACK and n=="meshman" and k in(5,8):
            #Worn thighs that came out as brown as skin.
            for p,c in px.items():
                if p[1]>36 and c[0]>c[2]+22 and p[0]>(33 if k==5 else 27):px[p]=nearof(n,(36,40,50),[c for c in P if c[2]>=c[0]])
        out.append(mend(n,BACK,clean(px),X,Y,top))
    if n=="child" and not WALK:
        #What's joined up and biggest of what's grey there, with the line round it.
        left=set(box);g=set()
        while left:
            a=[left.pop()];h1=set(a)
            while a:
                x,y=a.pop()
                for q in((x+1,y),(x-1,y),(x,y+1),(x,y-1)):
                    if q in left:left.remove(q);h1.add(q);a.append(q)
            g=max(g,h1,key=len)
        for k in(1,2,6,8):
            X,Y=boxes[k]
            for x,y in g:
                if (X+x,Y+y) in out[k-1]:out[k-1][X+x,Y+y]=nearof(n,box[x,y],P)
    os.makedirs("made/walks",exist_ok=True)
    for k,px in enumerate(out,1):
        writea("made/walks/%s %s %s %d.png"%(n,Q,SIDE,k),[[tuple(px[x,y])+(255,) if (x,y) in px else (0,0,0,0) for x in range(80)] for y in range(80)])
    return n,out,odd
if __name__=="__main__":
    from multiprocessing import Pool
    A=[a for a in sys.argv[1:] if a not in("walk","front")];draw=A[:1]==["guide"];who=[];again=[]
    for a in A[draw:]:
        if a[0].isdigit():again[-1]=[int(k) for k in a.split(",")]
        else:who.append(a);again.append(None)
    again=[k and (k[0],k[1:]) for k in again]
    who=who or list(PEOPLE);again=again or [None]*len(who)
    with Pool(12) as p:
        if draw:
            G=[l for o in p.map(guides,list(zip(who,again)),1) for l in o];new={tuple(l.split(",")[:3:2]) for l in G}
            old=open(LIST).read().split() if os.path.exists(LIST) else []
            open(LIST,"w",newline="\n").write("\n".join([l for l in old if tuple(l.split(",")[:3:2]) not in new]+G)+"\n");sys.exit()
        r=p.map(job,[n for n in who if has(n)],1)
    for n,out,odd in r:
        if odd:print(n,", ".join(odd))
    for i in range(0,len(r),14):sheet([out for n,out,odd in r[i:i+14]],"%ss %s %d.png"%(WAY,SIDE,i//14+1),2,60,68,2,2,(120,120,130,255))
    print(len(r),"%s, %s"%(WAY,SIDE))
