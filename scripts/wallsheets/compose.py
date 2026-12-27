"""compose.py [style...]: what PixelLab painted, cut into the city's wall sheets: one plain wall for all of a sheet's storeys, and on it each piece."""
import sys,os
import sheets as V
from png import reada,writea
from collections import Counter
W=V.W;P=V.P+"Facades/";L,T,CW,CH=V.L,V.T,V.CW,V.CH
lum=lambda c:c[0]*.3+c[1]*.59+c[2]*.11
def cut(a,i):
    X,Y=V.cell(i);return [[tuple(a[Y+y][X+x][:3]) for x in range(CW)] for y in range(CH)]
def grow(m,n):
    for _ in range(n):m=m|{(x+a,y+b) for x,y in m for a,b in((1,0),(-1,0),(0,1),(0,-1)) if 0<=x+a<CW and 0<=y+b<CH}
    return m
def sat(c):return max(c)-min(c)
def compose(s,k,where):
    old=reada(V.OLD+s+".png");g=reada(V.G+s+".png");m=reada(W+"painted/%s %d.png"%(s,k));curtain=s not in V.MORE
    more=None if curtain else reada(W+"painted/%s more %d.png"%(s,k));gm=None if curtain else reada(V.G+s+" more.png")
    out=[[tuple(old[y][x]) for x in range(256)] for y in range(256)];outm=[list(r) for r in out]
    GP=cut(g,5)   # the guide's plain wall
    def mask(gg,i,n=2):
        c=cut(gg,i);return grow({(x,y) for y in range(CH) for x in range(CW) if c[y][x]!=GP[y][x]},n)
    # candidates for the plain wall: the upper row of both sheets, the least cluttered first
    C=[(m,g,i) for i in (range(6))]+([] if curtain else [(more,gm,i) for i in range(6)])
    cells=[(cut(a,i),mask(gg,i,3)) for a,gg,i in C]
    med=[[None]*CW for _ in range(CH)]
    for y in range(CH):
        for x in range(CW):
            v=sorted((c[y][x] for c,mk in cells if (x,y) not in mk),key=lum) or sorted((c[y][x] for c,_ in cells),key=lum)
            med[y][x]=v[len(v)//2]
    def clutter(c,mk):
        n=t=0
        for y in range(CH):
            for x in range(CW):
                if (x,y) not in mk:t+=1;n+=abs(lum(c[y][x])-lum(med[y][x]))
        return n/max(t,1)+(CW*CH-t)*.004
    order=sorted(cells,key=lambda q:clutter(*q))
    plain=[[None]*CW for _ in range(CH)]
    for y in range(CH):
        for x in range(CW):
            for c,mk in order:
                if (x,y) not in mk and abs(lum(c[y][x])-lum(med[y][x]))<26:plain[y][x]=c[y][x];break
            else:plain[y][x]=med[y][x]
    # its light evened out, and its colour brought near what the style's was
    n=CW*CH;mean=[sum(plain[y][x][j] for y in range(CH) for x in range(CW))/n for j in range(3)]
    O=cut(old,5);om=[sum(O[y][x][j] for y in range(CH) for x in range(CW))/n for j in range(3)]
    want=[.35*a+.65*b for a,b in zip(mean,om)];gain=[max(.5,min(1.9,w/max(1,a))) for w,a in zip(want,mean)]
    def level(c):
        if sat(c)>58 and max(c)>105:return tuple(int(v) for v in c)
        # rust to cold steel, by how light it is
        if c[0]-c[2]>20 and c[0]>c[1]:l=lum(c)/max(1,lum(mean));c=tuple(l*v for v in mean)
        c=tuple(int(max(0,min(255,v*q))) for v,q in zip(c,gain))
        return (c[0],c[1],min(c[2],max(c[1]+9,c[0]+9)))
    low=[[0]*CW for _ in range(CH)];R=9
    for y in range(CH):
        for x in range(CW):
            v=[lum(plain[y+b][ (x+a)%CW]) for b in range(-R,R+1,3) if 0<=y+b<CH for a in range(-R,R+1,3)];low[y][x]=sum(v)/len(v)
    ml=lum(mean);oml=lum(om);w={1:.6,2:.42,3:.34}[k];base=[[None]*CW for _ in range(CH)]
    for y in range(CH):
        for x in range(CW):
            c=plain[y][x];f=(ml/max(4,low[y][x]))**.8 if GP[y][x]==GP[30][20] else 1
            if GP[y][x]==GP[30][20]:
                d=lum(c)*f-ml                                   # a blotch that comes back every game cell is seen as one
                e=max(-13,min(9,d)) if abs(d)>9 else d;f=min(1.7,(ml+e)/max(1,lum(c)))
            n_=level(tuple(v*f for v in c));b_=tuple(int(a*w+b*(1-w)) for a,b in zip(O[y][x],n_));base[y][x]=(b_[0],b_[1],min(b_[2],max(b_[0],b_[1])+7))
    def put(dst,i,src,mk,own=None):
        X,Y=V.cell(i)
        for y in range(CH):
            for x in range(CW):
                c=level(src[y][x]) if (x,y) in mk else base[y][x]
                dst[Y+y][X+x]=tuple(c)+(255,)
    def glass(gg,i):
        """Where the light is in a lit window's guide, or the glass of its dark one."""
        c=cut(gg,i);return {(x,y) for y in range(CH) for x in range(CW) if sat(c[y][x])>70 and max(c[y][x])>120}
    def pair(dst,a,gg,lit,dark,keep=None):
        """The dark window has the lit one's frame."""
        G=glass(gg,lit);l=cut(a,lit);d=cut(a,dark);X,Y=V.cell(dark)
        put(dst,dark,[[d[y][x] if (x,y) in G else l[y][x] for x in range(CW)] for y in range(CH)],mask(gg,lit))
        for x,y in mask(gg,lit):   # nothing's lit behind it
            c=dst[Y+y][X+x][:3];q=lum(c)
            if ((x,y) in G and q>62) or (sat(c)>40 and max(c)>70):t=min(40,10+q*.18);dst[Y+y][X+x]=(int(t*.62),int(t*.95),int(t*1.12),255)
    om5=O
    def source(a,gg,i,b):
        """The cell as it was painted, or as another of the style's sheets has it if this one's window isn't lit."""
        G=glass(gg,i)
        for f in [None]+[W+"painted/%s%s %d.png"%(s,b,j) for j in (1,2,3) if j!=k]+[W+"in/%s%s.png"%(s,b)]:
            if f and not os.path.exists(f):continue
            c=cut(reada(f) if f else a,i)
            if not G or sum(1 for x,y in G if sat(c[y][x])>45 and max(c[y][x])>100)>len(G)*.3:return c
        return cut(a,i)
    for i in range(12):put(out,i,source(m,g,i,""),mask(g,i))
    def soften(dst,gg,i):
        G=glass(gg,i);X,Y=V.cell(i)
        if not G:return
        v=sorted((dst[Y+y][X+x][:3] for x,y in G),key=lum);lit=v[len(v)*4//5]
        if lum(lit)<90:return
        for x,y in G:
            c=dst[Y+y][X+x][:3];q=min(1,lum(c)/lum(lit))
            if q<.75:f=.4+.45*q;dst[Y+y][X+x]=tuple(int(.8*l*f*(1 if j else 1.06)+.2*v) for j,(l,v) in enumerate(zip(lit,c)))+(255,)
    # what turns or goes from storey to storey is the old one's, lightened as much
    for i in (3,4):
        c=cut(old,i);mk=mask(g,i,1);X,Y=V.cell(i)
        put(out,i,cut(m,i),set())
        for x,y in mk:out[Y+y][X+x]=c[y][x]+(255,)
    for i in (1,2,6,7):soften(out,g,i)
    if not curtain:
        pair(out,m,g,1,0)
        for i in range(12):put(outm,i,source(more,gm,i," more"),mask(gm,i))
        # steel sheets over a window that's boarded
        X,Y=V.cell(5);c=cut(gm,5);v=Counter(c[y][x] for y in range(30,64) for x in range(CW) if c[y][x]!=GP[y][x] and 14<x<26);board=v.most_common(1)[0][0]
        B=[(x,y) for y in range(CH) for x in range(CW) if c[y][x]==board];x0=min(x for x,_ in B);y0=min(y for _,y in B);x1=max(x for x,_ in B);y1=max(y for _,y in B)
        for x,y in B:
            r=(y-y0+(x-x0)//9)//6;e=(y-y0+(x-x0)//9)%6;q=(46,54,56) if r%3==0 else (38,48,52) if r%3==1 else (54,60,60)
            f=1.35 if e==0 else .5 if e==5 else 1+.08*((x*7+r*5)%3-1)
            if e==2 and x in(x0+1+r%2,x1-2):f=1.9
            outm[Y+y][X+x]=tuple(int(t*f) for t in q)+(255,)
        for i in (2,7,9,11):soften(outm,gm,i)
        for l,d in((2,1),(7,6),(9,8)):pair(outm,more,gm,l,d)
        # cables join from storey to storey: their top and bottom rows are made alike
        X,Y=V.cell(3)
        for y in range(10):
            for x in range(CW):
                if (x,y) in mask(gm,3) or (x,CH-1-y) in mask(gm,3):
                    outm[Y+CH-1-y][X+x]=outm[Y+20+(9-y)][X+x] if False else outm[Y+CH-12-(y%4)][X+x]
    nm=lambda b:where+b+("" if k==1 else " %d"%k)+".png"
    writea(nm(s),out)
    if not curtain:writea(nm(s+" more"),outm)
    return out,outm
if __name__=="__main__":
    where=sys.argv[1];os.makedirs(where,exist_ok=True)
    from concurrent.futures import ProcessPoolExecutor
    S=sys.argv[2:] or V.STYLES;J=[(s,k,where) for s in S for k in (1,2,3) if os.path.exists(W+"painted/%s %d.png"%(s,k)) and (s not in V.MORE or os.path.exists(W+"painted/%s more %d.png"%(s,k)))]
    with ProcessPoolExecutor(8) as ex:
        for f in [ex.submit(compose,*j) for j in J]:f.result()
    print(len(J),"sheets")
