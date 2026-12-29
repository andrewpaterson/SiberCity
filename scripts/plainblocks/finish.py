#Cuts the paintings here up as the ground's slabs and the plain walls, toned to go with the city.  Run it from here:
#	python3 finish.py ../../Pictures
from PIL import Image
import sys
D=sys.argv[1]
def uv(x,y):
    a=(x+.5-120)/5; b=(y+.5)/2.5; return (b+a)/2,(b-a)/2
def home(x,y):
    for i in (0,-1,1,-2,2):
        for j in (0,-1,1,-2,2):
            a,b=x+(i-j)*120,y+(i+j)*60
            if 0<=a<240 and 0<=b<120:
                u,v=uv(a,b)
                if 0<=u<24 and 0<=v<24: return a,b
    return x,y
def save(im,n):
    p=im.load(); o=Image.new('RGB',(240,120)); q=o.load()
    for y in range(120):
        for x in range(240): q[x,y]=p[home(x,y)]
    o.convert('RGBA').save('%s/Grounds/%s.png'%(D,n))
def tone(c,g,s,add=0):
    m=sum(c)/3; return tuple(max(0,min(255,round((m+(k-m)*s)*g+add))) for k in c)
def load(n): return Image.open('painted/'+n+'.png').convert('RGB')
def each(im,f):
    o=im.copy(); p=o.load()
    for y in range(120):
        for x in range(240): p[x,y]=f(x,y,p[x,y])
    return o
save(each(load('gravel'),lambda x,y,c: tone(c,1.0,.7)),'gravel slab')
save(each(load('driven gravel'),lambda x,y,c: tone(c,.85,.8,8)),'driven gravel slab')
save(each(load('glass'),lambda x,y,c: tone(c,.84,.6)),'glass roof slab')
save(each(load('old sheet'),lambda x,y,c: tone(c,.95,.75)),'old sheet roof slab')
save(each(load('mended sheet'),lambda x,y,c: tone(c,.85 if max(c)<130 else .72,.75)),'mended sheet roof slab')
# lit: each pane as bright as the others, over the dark roof's bars
lit=load('lit glass'); gl=load('glass'); pl=lit.load(); pane={}
isbar=lambda c: sum(c)<150 or c[2]>=c[0]
for y in range(120):
    for x in range(240):
        u,v=uv(x,y); k=(int(u//4)%6,int(v//4)%6) if 0<=u<24 and 0<=v<24 else None
        if k and not isbar(pl[x,y]): pane.setdefault(k,[]).append(sum(pl[x,y]))
mean={k:sum(v)/len(v) for k,v in pane.items()}
def f(x,y,c):
    a,b=home(x,y); u,v=uv(a,b); c=pl[a,b]
    if isbar(c): return tone(c,1.2,.6,6)
    r=sum(c)/mean.get((int(u//4)%6,int(v//4)%6),sum(c)); j=.93+.05*((int(u//4)*7+int(v//4)*5)%4)
    return tuple(min(255,round(k*(.35+.65*r)*j)) for k in (238,152,74))
save(each(lit,f),'lit glass roof slab')
c=Image.open('painted/concrete.png').convert('RGB')
def wall(n,strip,f=lambda c:tone(c,.9,.85)):
    o=Image.new('RGB',(40,48))
    for y in range(48):
        for x in range(40): o.putpixel((x,y),f(strip(x,y)))
    o.convert('RGBA').save('%s/Facades/%s.png'%(D,n))
# the barrier's 24 rows are the lower half
wall('concrete barrier',lambda x,y: c.getpixel((80+x,16+y%24)),lambda q:tone(q,.72,.7))
wall('concrete column',lambda x,y: c.getpixel((100+x,124+y)))
wall('conduit',lambda x,y: c.getpixel((80+x,81+(y%6)*8//6)))
