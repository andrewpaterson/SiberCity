# posesheet.py <person>... : a person's poses, five to a 128 by 128 canvas with their painted standing picture first for the rest to match.
# g/<person> <side> <sheet> x.png, and g/places.txt has which pose is where and how far it was moved.
import sys
from crowd import *
from pixels import crop,note
SHEETS=[["StandingForward","Leaning","Walking","WalkingForward","Dawdling"],["Running","RunningForward","Sitting","SittingForward","CrouchingForward"]]
W0,H0=42,64
def grid(p):
    a=reada(p);return {(x,y):c[:3] for y,r in enumerate(a) for x,c in enumerate(r) if c[3]>128}
def painted(n,b):
    return {(x-64*b,y):c for (x,y),c in grid("painted/pair %s x.png"%n).items() if 64*b<=x<64*b+64}
def joint(n,q,f,b):
    B=PEOPLE[n][0];l,lf,k,g=pose(q,f);L=poses.legs(B,l,lf);A=poses.arms(B,k,g,L["lean"],L["hips"]);s=seen(A["head"],b);return round(s[0]+32),round(s[1]+57)
def head(n,b):
    """The painted head, from its joint: what the model's head covers, and a pixel round it, down to the chin."""
    n=n if n in MATCHED else HEADOF.get(n,n)
    px=painted(n,b);_,who=person(n,*pose("Standing"),b,who=True);X,Y=joint(n,"Standing",0,b);r=round(PEOPLE[n][0].head*7)
    m={q for q,w in who.items() if w=="head"};m={(x+i,y+j) for x,y in m for i in(-1,0,1) for j in(-1,0,1)}
    top=min(y for x,y in px)
    return {(x-X,y-Y):c for (x,y),c in px.items() if ((x,y) in m or y<Y-2 and abs(x-X)<r+6) and y<=Y+r-1}
def headed(n,q,f,b,h=None):
    """A pose's guide with the painted head on it, and what each pixel's of."""
    px,who=person(n,*pose(q,f),b,who=True)
    if q=="Lying":return px,who
    h=h or head(n,b);X,Y=joint(n,q,f,b);r=round(PEOPLE[n][0].head*7)
    behind=person(n,*pose(q,f),b,only="top")
    for p,w in who.items():
        if w=="head" and p[1]<=Y+r-1:
            if p in behind:px[p]=behind[p]
            else:del px[p]
    for x,y in list(px):
        if px[x,y]==OUT and y<Y+r-1 and not any((x+i,y+j) in px and px[x+i,y+j]!=OUT for i,j in((1,0),(-1,0),(0,1),(0,-1))):del px[x,y]
    for (x,y),c in h.items():
        p=(X+x,Y+y)
        #A hand or an arm in front of the face stays there.
        if p in who and who[p]!="head" and y>1 and q.endswith(("ToHead","Reaching")):continue
        px[p]=c
    return px,who
def lay(cells,out):
    page=[[(0,0,0,0)]*128 for _ in range(128)]
    for i,px in enumerate(cells):
        X,Y=i%3*W0,i//3*H0
        for (x,y),c in px.items():
            if 0<=x<W0+(i%3==2)*2 and 0<=y<H0:page[y+Y][x+X]=tuple(c)+(255,)
    writea(out,page)
def fit(px):
    """Moved to the middle of a cell: (pixels, left, up)."""
    xs=[x for x,y in px];ys=[y for x,y in px];l=(min(xs)+max(xs)+1)//2-W0//2;u=max(ys)-61
    return {(x-l,y-u):c for (x,y),c in px.items()},l,u
def job(a):
    n,b,k=a;s="back" if b else "front";cells=[fit(painted(n,b))[0]];o=[];h=head(n,b)
    for i,q in enumerate(SHEETS[k]):px,l,u=fit(headed(n,q,0,b,h)[0]);cells.append(px);o.append("%s,%s,%s,%d,%d,%d,%d"%(n,q,s,k,i+1,l,u))
    lay(cells,"guides/%s %s %d x.png"%(n,s,k));return o
if __name__=="__main__":
    from multiprocessing import Pool
    J=[(n,b,k) for n in(sys.argv[1:] or PEOPLE) for b in(False,True) for k in range(len(SHEETS))]
    with Pool(12) as p:r=p.map(job,J,1)
    note("guides/places.txt",[l for o in r for l in o])
