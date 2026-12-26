# things.py guide|cut: what people carry and what lies about (../peoplemodels/things.py), painted: guides/things <n> x.png, five or four of them to
# a canvas, from in front and under that from behind.  cut puts what came back into Pictures/People/Things.png, over the model's shape.
import sys
from crowd import *
from posesheet import grid
sys.path.append("../peoplemodels")
import things as T
N=len(T.THINGS);W1,H1=T.WIDE,T.HIGH;OUT_=T.HERE+"../../Pictures/People/Things.png"
SETS=[[0,1,3,2],[4,5,6,8],[7]]
def cell(j,b):return j*32,b*64
def model():
    a=reada(OUT_);o={}
    for i in range(N):
        for b in(0,1):o[i,b]={(x,y):tuple(a[b*H1+y][i*W1+x][:3])+(a[b*H1+y][(N+i)*W1+x][0],) for y in range(H1) for x in range(W1) if a[b*H1+y][i*W1+x][3]}
    return o
def guide():
    M=model()
    for n,S in enumerate(SETS):
        page=[[(0,0,0,0)]*128 for _ in range(128)]
        for j,i in enumerate(S):
            for b in(0,1):
                X,Y=cell(j,b)
                for (x,y) in M[i,b]:
                    for u,v in((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
                        if (u,v) not in M[i,b]:page[Y+18+v][X+2+u]=tuple(OUT)+(255,)
                for (x,y),c in M[i,b].items():page[Y+18+y][X+2+x]=c[:3]+(255,)
        writea("guides/things %d x.png"%n,page)
#What came back as no more than the model, or as something else.
SMALLER={2:(7,9),3:(11,6)}       #Painted larger than they'd be.
KEEP=[(T_,b) for T_,b in((0,0),(0,1),(1,0),(1,1),(5,0),(5,1))]
def small(px):
    """A pile of clothes that was painted large, a quarter of the size."""
    x0,y0,y1=min(x for x,y in px),min(y for x,y in px),max(y for x,y in px);G={}
    for (x,y),c in px.items():G.setdefault(((x-x0)//5,(y-y0)//5),[]).append(c)
    o={p:tuple(sorted(c)[len(c)//2]) for p,c in G.items() if len(c)>11};w=max(x for x,y in o)//2;h=max(y for x,y in o)
    return {(x-w,y-h):c for (x,y),c in o.items()}
def shrunk(px,w,h):
    """To w by h, each pixel the usual one of those it's made of."""
    x0,y0,x1,y1=min(x for x,y in px),min(y for x,y in px),max(x for x,y in px)+1,max(y for x,y in px)+1;G={};o={}
    for i in range(w):
        for j in range(h):
            q=[px.get((x0+int((i+(u+.5)/4)*(x1-x0)/w),y0+int((j+(v+.5)/4)*(y1-y0)/h))) for u in range(4) for v in range(4)];c=[a for a in q if a]
            if len(c)>7:o[(x0+x1-w)//2+i,y1-h+j]=tuple(sum(a[k] for a in c)//len(c) for k in range(3))
    return o
def cut():
    T.main();M=model();a=reada(OUT_)
    for n,S in enumerate(SETS):
        g=grid("painted/things %d a x.png"%n)
        for j,i in enumerate(S):
            for b in(0,1):
                if (i,b) in KEEP:continue
                m=M[i,b];X,Y=cell(j,b)
                if n==2:
                    #Two of them side by side, painted large beside the small ones.
                    px=small({(x,y):c for (x,y),c in g.items() if x>=30 and 64*b<=y+(4 if b else 0) and (y<64*b+60)});low=max(y for x,y in m);mid=(min(x for x,y in m)+max(x for x,y in m)+1)//2;px={(x+mid,y+low):c for (x,y),c in px.items()}
                else:
                    c0=[(x,y) for x,y in m];cx=X+2+sum(x for x,y in c0)//len(c0);cy=Y+18+sum(y for x,y in c0)//len(c0)
                    from walks import pieces
                    px={p:c for p,c in g.items() if abs(p[0]-cx)<15 and abs(p[1]-cy)<13};px=max(pieces(px),key=len);px={(x-X-2,y-Y-18):g[x,y] for x,y in px}
                    #The line round it is the game's.
                    px={p:c for p,c in px.items() if max(c)>30 or all((p[0]+u,p[1]+v) in px for u,v in((1,0),(-1,0),(0,1),(0,-1)))}
                if i in SMALLER:px=shrunk(px,*SMALLER[i])
                for y in range(H1):
                    for x in range(W1):a[b*H1+y][i*W1+x]=a[b*H1+y][(N+i)*W1+x]=(0,0,0,0)
                for (x,y),c in px.items():
                    v=min(m.items(),key=lambda q:(q[0][0]-x)**2+(q[0][1]-y)**2)[1][3];a[b*H1+y][i*W1+x]=tuple(c)+(255,);a[b*H1+y][(N+i)*W1+x]=(v,v,v,255)
    writea(OUT_,a)
if __name__=="__main__":{"guide":guide,"cut":cut}[sys.argv[1]]()
