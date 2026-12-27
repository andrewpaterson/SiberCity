# runs.py guide <person>... : their run from behind, the figure's eight pictures of it, for PixelLab to paint over: guides/<person> run back <0|1> x.png, and guides/runs.txt.
# runs.py guide <person> <s>,<n>,<n>...: up to five of the eight on another sheet, <person> run back <s>, for what came out wrong.  Four or five: fewer come back square on.
# runs.py [<person>...]: what was painted cleaned, made/walks/<person> Running back <n>.png as walks.py makes the others, and which pictures are worth a look.
# PixelLab's animation turns whoever runs away from us to the side.  Painted over the figure they keep their backs to us and their feet on the way they go.
import glob,os,re,sys
from cutout import *
from score import score,split
Q="Running"
#Whose picture's from which sheet, where the outlines don't say it: a pack or a sign that's missing, or cloth of another colour.
PICK={"drifter":{2:0},"worker":{8:1},"loader":{8:3},"mechanic":{1:2,2:2,3:2,4:2},"docker":{8:2},"scavenger":{8:2},"student":{8:2},"boilerwoman":{2:0},"medicwoman":{2:0,4:0},"medicman":{2:0},"coatman":{2:0},"meshman":{1:0,2:0,4:0}}
def guides(a):
    n,again=a;h=head(n,True);o=[]
    for s,K in([again] if again else [(0,(1,2,3,4)),(1,(5,6,7,8))]):
        cells=[fit(painted(n,True))[0]]
        for i,k in enumerate(K):
            k-=1;px,l,u=fit(headed(n,Q,k,True,h)[0]);cells.append(px);o.append("%s,%d,%d,%d,%d,%d"%(n,k+1,s,i+1,l,u))
        lay(cells,"guides/%s run back %d x.png"%(n,s))
    return o
#A picture that has its top from another sheet than its legs, as that one has the pack.
TOPS={"worker":{8:3}}
def takes(n,s):
    #In a towel, or in nothing, the figure does as it is.
    if n in BATHERS:return ["guides/%s run back %d x.png"%(n,s)]
    return [f for f in sorted(glob.glob("painted/%s run back %d*x.png"%(n,s))) if re.search(r"back %d( [a-z])? x\.png$"%s,f)]
def legs(g,p):
    """How much of the legs' outline agrees with the guide's."""
    m=max(y for x,y in g)-22;G={q for q in g if q[1]>m};b=0.
    for dx in(-1,0,1):
        for dy in(-1,0,1):q={(x+dx,y+dy) for x,y in p if y+dy>m};b=max(b,len(G&q)/max(1,len(G|q)))
    return b
def has(n):return bool(takes(n,0) and takes(n,1))
def job(n):
    P=pal(n);h=head(n,True);top=min(y for x,y in h);out=[];odd=[];T={};boxes={}
    for l in open("guides/runs.txt"):
        m,k,s,i,left,up=l.strip().split(",")
        if m!=n:continue
        k,s,i,left,up=map(int,(k,s,i,left,up));g=split("guides/%s run back %d x.png"%(n,s))[i]
        if TOPS.get(n,{}).get(k)==s:over={(x+left,y+up):c for (x,y),c in split(takes(n,s)[0])[i].items()}
        if PICK.get(n,{}).get(k,s)!=s:continue
        for f in takes(n,s):
            t=split(f)[i]
            if t:w=legs(g,clean(dict(t)));v=score(g,t);T.setdefault(k,[]).append((v[0]+w,w,v,t,left,up))
    for k in range(1,9):
        _,w,v,t,left,up=max(T[k],key=lambda v:v[0])
        if w<.66:odd.append("%d (legs %.2f, outline %.2f, colours %.2f)"%(k,w,v[1],v[3]))
        px={(x+left,y+up):c for (x,y),c in clean(dict(t)).items()};X,Y=joint(n,Q,k-1,True)
        if k in TOPS.get(n,{}):px={**{p:c for p,c in px.items() if p[1]>=Y+16},**{p:c for p,c in over.items() if p[1]<Y+16}}
        #Put where its head is the finished one's place.
        far=lambda a,c:min(300,sum(abs(p-r) for p,r in zip(a,c))) if a else 300
        _,i,j=min((sum(far(px.get((X+x+i,Y+y+j)),c) for (x,y),c in h.items())/len(h)+4*(abs(i)+abs(j)),i,j) for i in range(-3,4) for j in range(-3,4))
        px={(x-i,y-j):c for (x,y),c in px.items()};_,who=person(n,*pose(Q,k-1),True,who=True)
        for (x,y),c in h.items():
            p=(X+x,Y+y)
            if who.get(p,"head")=="head":px[p]=c
        if n=="student":P=[c for c in P if c[1]<=c[2]+16 or abs(c[0]-c[1])>=20] #Grey trousers, and never olive.
        if n=="child":
            #The box on the back, which wasn't painted in all of them.
            at=lambda x,y:-3<=x-X<=10 and Y+3<=y<=Y+13
            if k==4:box={(x-X,y-Y):c for (x,y),c in px.items() if at(x,y) and c[2]>=c[0]}
            boxes[k]=(X,Y)
        px=boots(dict(px) if n in BATHERS else {p:nearof(n,c,P) for p,c in px.items()},n)
        out.append(mend(n,True,clean(px),X,Y,top))
    if n=="child":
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
        writea("made/walks/%s %s back %d.png"%(n,Q,k),[[tuple(px[x,y])+(255,) if (x,y) in px else (0,0,0,0) for x in range(80)] for y in range(80)])
    return n,out,odd
if __name__=="__main__":
    from multiprocessing import Pool
    A=sys.argv[1:];draw=A[:1]==["guide"];who=[];again=[]
    for a in A[draw:]:
        if a[0].isdigit():again[-1]=[int(k) for k in a.split(",")]
        else:who.append(a);again.append(None)
    again=[k and (k[0],k[1:]) for k in again]
    who=who or list(PEOPLE);again=again or [None]*len(who)
    with Pool(12) as p:
        if draw:
            G=[l for o in p.map(guides,list(zip(who,again)),1) for l in o];new={tuple(l.split(",")[:3:2]) for l in G}
            old=open("guides/runs.txt").read().split() if os.path.exists("guides/runs.txt") else []
            open("guides/runs.txt","w",newline="\n").write("\n".join([l for l in old if tuple(l.split(",")[:3:2]) not in new]+G)+"\n");sys.exit()
        r=p.map(job,[n for n in who if has(n)],1)
    for n,out,odd in r:
        if odd:print(n,", ".join(odd))
    for i in range(0,len(r),14):sheet([out for n,out,odd in r[i:i+14]],"runs %d.png"%(i//14+1),2,60,68,2,2,(120,120,130,255))
    print(len(r),"run away from us")
