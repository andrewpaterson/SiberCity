# mixwalk.py: people's walks and runs cut into parts, and put together from different people.
import base64
from cutparts import *
def moved(px,V):
    """How far px is from the model V."""
    def cost(dx,dy):
        hit=0;col=0
        for (x,y),v in V.items():
            c=px.get((x+dx,y+dy))
            if c:hit+=1;col+=far(v[1],c)
        return hit/(len(px)+len(V)-hit)-col/max(1,hit)/1500
    return max((cost(i,j)-.004*(abs(i)+abs(j)),i,j) for i in range(-3,4) for j in range(-3,4))[1:]
def frame(a):
    n,q,b,k=a;s="back" if b else "front";px=grid("made/walks/%s %s %s %d.png"%(n,q,s,k));M=model(n,q,k-1,b);h=head(n,b);X,Y=joint(n,q,k-1,b)
    dx,dy=moved(bare(px),seen_of(M))
    #The head's as high as the figure's, and the hips are where the figure's are, so that anybody's legs and top go together without bobbing.
    _,hx=min((sum(far(px.get((x+X+i,y+Y),(255,0,255)),c) for (x,y),c in h.items())/len(h)+abs(i)*.5,X+i) for i in range(-3,4))
    return a,(cut(n,b,px,M,h,hx,Y,dx,dy,3),(0,0),(hx,Y))
def mix(C,i,t,l,q,b,k):
    H,T,L=C[i,q,b,k],C[t,q,b,k],C[l,q,b,k];X,Y=L[1][0]-T[1][0],L[1][1]-T[1][1]
    return join({"head":H[0]["head"],"top":skins(t,i,T[0]["top"]),"pack":T[0]["pack"],"legs":skins(l,i,L[0]["legs"])},
        {"top":(X,Y),"pack":(X,Y),"head":(T[2][0]-H[2][0]+X,T[2][1]-H[2][1]+Y)})
def strip(F):
    a=[[(0,0,0,0)]*(64*len(F)) for _ in range(68)]
    for k,px in enumerate(F):
        for (x,y),c in px.items():
            if 0<=x<64 and 0<=y<68:a[y][k*64+x]=tuple(c)+(255,)
    writea("made/strip.png",a);d=base64.b64encode(open("made/strip.png","rb").read()).decode();os.remove("made/strip.png");return d
