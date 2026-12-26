# borrowhead.py guide|paste [person...]: the new people's standing pairs, with somebody else's painted head on them, before and after they're painted.
import sys
from posesheet import *
from crowd import HEADOF
NEW=MATCHED
def borrowed(n,b):
    """The painted head they have, and nothing of what was beside it."""
    o=HEADOF[n];h=head(o,b);_,who=person(o,*pose("Standing"),b,who=True);X,Y=joint(o,"Standing",0,b)
    m={(x-X+i,y-Y+j) for (x,y),w in who.items() if w=="head" for i in(-1,0,1) for j in(-1,0,1)}
    return {p:c for p,c in h.items() if p in m and not (n in("homeman","robeman","robewoman") and p[1]>3 and max(c)-min(c)<40 and max(c)>60)}
def pair(n,A,f):
    page=[[(0,0,0,0)]*128 for _ in range(64)]
    for b,px in A.items():
        for (x,y),c in px.items():
            if 0<=x<64 and 0<=y<64:page[y][x+b*64]=tuple(c)+(255,)
    writea(f%n,page)
def guide(n):pair(n,{b:headed(n,"Standing",0,b,borrowed(n,b))[0] for b in(False,True)},"guides/pair %s x.png")
def put(px,n,b):
    h=borrowed(n,b);X,Y=joint(n,"Standing",0,b);top=min(y for x,y in h)
    #Whatever head was painted goes, and the finished one's put there.
    xs=[x for x,y in h];px={p:c for p,c in px.items() if not (p[1]<Y+2 and X+min(xs)-2<=p[0]<=X+max(xs)+2)}
    o=dict(px)
    for (x,y),c in h.items():
        if y<3 or (X+x,Y+y) not in px or max(c)>60:o[X+x,Y+y]=c
    return o
def paste(n,f="painted/raw %s x.png"):
    pair(n,{b:put({(x-64*b,y):c for (x,y),c in grid(f%n).items() if 64*b<=x<64*b+64},n,b) for b in(False,True)},"painted/pair %s x.png")
if __name__=="__main__":
    from multiprocessing import Pool
    with Pool(8) as p:p.map(guide if sys.argv[1]=="guide" else paste,sys.argv[2:] or NEW)
    k="guides/pair %s x.png" if sys.argv[1]=="guide" else "painted/pair %s x.png"
    N=sys.argv[2:] or NEW;sheet([[grid(k%n) for n in N[i:i+4]] for i in range(0,len(N),4)],"newpairs.png",3,128,64,0,0,(120,120,130,255))
