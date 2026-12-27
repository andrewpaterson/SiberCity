# walks.py [<person>...]: the animated walks and runs cleaned.  Reads a/<person> <pose> <side> frame<n> x.png and
# writes w/<person> <pose> <side> <n>.png, 80 by 80 with the feet's place at (32, 57) as in crowd/, then
# walks <Walking|Running>.png to look at, and says which frames are worth a look.
# The run from behind is runs.py's, and so is any walk, for whoever has been painted for it.
import os,sys
from anim import *
from cutout import amber,pal,boots,near,clean,nearof
from posesheet import head,joint,pose,poses,PEOPLE
from mend import mend
def far(a,b):return min(300,sum(abs(p-q) for p,q in zip(a,b))) if a and b else 300
def pieces(px):
    left=set(px);o=[]
    while left:
        s=[left.pop()];g=set(s)
        while s:
            x,y=s.pop()
            for q in((x+i,y+j) for i in(-1,0,1) for j in(-1,0,1)):
                if q in left:left.remove(q);g.add(q);s.append(q)
        o.append(g)
    return o
def level(n,q,k,b,px,Y):
    """With their head as high as the figure's is in the picture, from Y where it was painted.  The animations stretch the
    legs of whoever's on one foot, so it's from the thighs that rows go, and to them that they're added."""
    from people import place
    l,lf,_,_=pose(q,k-1);hips=57+place(poses.legs(PEOPLE[n][0],l,lf)["hips"],b)[1];up=joint(n,q,k-1,b)[1]-Y;first=hips-up+2;N=abs(up)
    if not up:return px
    rows=[first+(2*i+1)*10//(2*N) for i in range(N)];o={}
    for (x,y),c in px.items():
        #What's above comes down by the rows that go below it.
        if up>0:
            if y not in rows:o[x,y+sum(1 for r in rows if r>y)]=c
        else:
            d=sum(1 for r in rows if r>y);o[x,y-d]=c
            if y in rows:o[x,y-d-1]=c
    return o
def job(a):
    n,q,s,l,u=a;b=s=="back";name="%s %s %s"%(n,q,s)
    F=["walks/%s frame%d x.png"%(name,k) for k in range(1,9)]
    F=[f for f in F if os.path.exists(f)]
    if not F:return name,[],[]
    P=pal(n);first=grid("walks/%s x.png"%name);X,Y=joint(n,q,0,b)
    #The finished head as it is in the first picture, but for what's in front of it.
    H=head(n,b);h={(X+x-l,Y+y-u):c for (x,y),c in H.items()}
    h={p:first[p] for p,c in h.items() if p in first and far(first[p],c)<90}
    top=min(y for x,y in h);low=max(y for x,y in h);mid=top+(low-top)*6//10
    out=[];odd=[]
    lx=min(x for x,y in h);rx=max(x for x,y in h)
    for k,f in enumerate(F,1):
        px=clean(grid(f))
        cost,dx,dy=min((sum(far(px.get((x+i,y+j)),c) for (x,y),c in h.items())/len(h),i,j) for i in range(-6,7) for j in range(-11,8))
        #What's grown out of the head since the first picture.
        new={(x,y) for x,y in px if y<=mid+dy and (x-dx,y-dy) not in first and any((x-dx+i,y-dy+j) in h for i in(-3,-2,-1,0,1,2,3) for j in(-1,0,1,2,3,4,5,6,7))}
        hair=[c for (x,y),c in h.items() if y<=mid]
        for g in pieces(new):
            #A fist or a pack that's gone up beside the head isn't any of it.
            other=sum(1 for p in g if max(px[p])>60 and min(far(px[p],c) for c in hair)>45)
            on=sum(1 for x,y in g if lx<=x-dx<=rx)
            if (len(g)<14 and on>0) or on*10>=len(g)*7 or (other*4<len(g) and min(y for x,y in g)<top+dy):
                for p in g:del px[p]
        for (x,y),c in h.items():
            v=px.get((x+dx,y+dy))
            if y<=mid or v is None or far(v,c)<150 or name in("boilerwoman Running front","suitman Walking front"):px[x+dx,y+dy]=c
        if name=="suitman Walking front":
            #A lamp that was painted on his forehead, and where his head's risen too far, a row or two less of his thighs.
            for p in [p for p in px if (p[0]-dx,p[1]-dy) not in h and p[1]<=mid+dy and p[0]>=lx+dx and p not in first and px[p][0]>70 or p[1]<top+dy]:del px[p]
            up=max(0,-3-dy);cy=max(y for x,y in px)-22
            if up:px={(x,y+up if y<cy else y):c for (x,y),c in px.items() if not cy<=y<cy+up};dy+=up
        if n=="homewoman2":
            #Wisps of white hair that fly off behind the head.
            for p in [p for p in px if min(px[p])>95 and (p[0]-dx,p[1]-dy) not in h]:del px[p]
            if not b:
                for p in [p for p in px if p[0]<lx+dx and p[1]<low+dy-2]:del px[p]
        if name=="guardwoman Running front":
            #A fin that grew behind the helmet.
            for p in [p for p in px if p[0]<lx+dx and p[1]<low+dy-1]:del px[p]
        if name in("guardwoman Running back","medicwoman Running back","workwoman Running back") and k in(5,6):
            for p in [p for p in px if p[0]<lx+dx+1 and p[1]<low+dy+(-1 if (p[0]-dx,p[1]-dy) in h else 4)]:del px[p]
        if name=="boilerwoman Running back" and k in(4,5,6):
            #A second hand beside the head.
            for p in [p for p in px if (p[0]<lx+dx and p[1]<low+dy+3) or (p[0]<lx+dx+5 and p[1]<low+dy+7 and px[p][0]>130 and px[p][0]-px[p][2]>40 and px[p][1]>90)]:del px[p]
        if n in("suitwoman","suitwoman2","meshwoman","meshwoman2","gangwoman","gangwoman2") or n=="suitman" and b:
            #Hair that flies up, and a lamp that grew: behind the head, where only that is, but for hair down the back.
            y1=low+dy-1 if n!="suitman" else top+dy+7
            for p in [p for p in px if p[1]<y1 and (p[0]-dx,p[1]-dy) not in h and (p[0]>lx+dx if b else p[0]<rx+dx)]:del px[p]
            if n in("suitwoman","suitwoman2") and not b:
                for p in [p for p in px if p[1]<low+dy+2 and p[0]<lx+dx-1 and (p[0]-dx,p[1]-dy) not in h]:del px[p]
        if n in("meshwoman","meshwoman2"):
            #White hair that streams out lower down, and fists that were painted white.
            for x,y in list(px):
                if (x-dx,y-dy) in h or min(px[x,y])<(125 if b and x>lx+dx+3 and y<low+dy+9 else 185):continue
                if y<low+dy+9 and b and x>lx+dx+3:del px[x,y]
                elif n=="meshwoman" and y<max(v for u,v in first)-22:px[x,y]=(150,88,54)
        px=boots({p:nearof(n,c,P) for p,c in clean(px).items()},n)
        if n=="homewoman2" and not b or q=="Running" and b and k in(4,5,6) and n in("boilerwoman","guardwoman","medicwoman","workwoman"):
            #Threads of outline with nothing left inside them, about the head.
            for _ in range(3):
                for p in [p for p in px if p[1]<low+dy+(4 if n in("homewoman2","boilerwoman") else 8) and (n=="homewoman2" or p[0]<lx+dx) and max(px[p])<60 and sum(1 for i in(-1,0,1) for j in(-1,0,1) if max(px.get((p[0]+i,p[1]+j),(0,0,0)))>=60)<2]:del px[p]
        if b and n in("meshwoman","meshwoman2","gangwoman","gangwoman2"):
            #And of the hair that streamed out.
            for _ in range(4):
                for p in [p for p in px if lx+dx+3<p[0] and p[1]<low+dy+(7 if n=="meshwoman2" else 12) and (p[0]-dx,p[1]-dy) not in h and max(px[p])<60 and not any(max(px.get((p[0]+i,p[1]+j),(0,0,0)))>=48 for i in(-1,0,1) for j in(-1,0,1))]:del px[p]
        if b and n=="meshwoman":px=amber(px)
        size=len(px)/len(first)
        if cost>110 or not .8<size<1.2:odd.append("%d (head %d, size %.2f)"%(k,cost,size))
        #Bits that are left in the air.
        for g in sorted(pieces(px),key=len)[:-1]:
            for p in g:del px[p]
        if name in("scavenger Running front","coatman Running front") and k in(5,6):
            #A bit of strap, or a wisp of the hair, that stood up behind the head.
            for p in [p for p in px if p[0]<lx+dx and p[1]<low+dy-1]:del px[p]
        if name=="coatwoman Running front":
            #A strip of the coat's edge that flew up over the hood.
            for p in [p for p in px if p[1]<low+dy-3 and (p[0]-dx,p[1]-dy) not in h and p[0]<rx+dx+2]:del px[p]
        out.append(level(n,q,k,b,mend(n,b,{(x+l,y+u):c for (x,y),c in px.items()},X+dx,Y+dy,min(y for x,y in H)),Y+dy))
    os.makedirs("made/walks",exist_ok=True)
    for k,px in enumerate(out,1):
        writea("made/walks/%s %d.png"%(name,k),[[tuple(px[x,y])+(255,) if (x,y) in px else (0,0,0,0) for x in range(80)] for y in range(80)])
    return name,out,odd
if __name__=="__main__":
    from multiprocessing import Pool
    who=sys.argv[1:] or list(PEOPLE)
    J=[l.strip().split(",") for l in open("walks/places.txt")]
    from runs import has
    J=[(n,q,s,int(l),int(u)) for n,q,s,l,u in J if n in who and not((q,s)!=("Running","front") and has(n,"run" if q=="Running" else "walk",s))]
    with Pool(12) as p:r=p.map(job,J,1)
    for name,out,odd in r:
        if out and (odd or len(out)<8):print(name,len(out),"frames;",", ".join(odd))
    for q in("Walking","Running"):
        R=[out for name,out,odd in r if out and " %s "%q in name]
        for i in range(0,len(R),14):sheet(R[i:i+14],"walks %s %d.png"%(q,i//14+1),2,60,68,2,2,(120,120,130,255))
    print(sum(1 for x in r if x[1]),"of",len(r))
