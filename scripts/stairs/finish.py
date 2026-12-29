#Cuts the painting here up as what the stairs indoors are made of, toned to go with the city.  Run it from here:
#	python3 finish.py ../../Pictures
from PIL import Image
import sys
D=sys.argv[1]
s=Image.open('painted/materials.png').convert('RGB')
def tone(c,g,k,add=0):
    m=sum(c)/3; return tuple(max(0,min(255,round((m+(q-m)*k)*g+add))) for q in c)
def soft(c,a,k): return tuple(round(a[i]+(c[i]-a[i])*k) for i in range(3))
#Where it is in the painting, how bright its top is, how much of its colour and of its marks are left, and how bright its side is.
for i,(n,w,g,col,k,h) in enumerate([('concrete','worn concrete',.92,.8,.8,.8),('steel','steel',.86,.75,1,.9),('wooden','wooden',.84,.58,.6,.95)]):
    t=s.crop((i*80,0,i*80+80,80)); a=t.resize((1,1),Image.BOX).getpixel((0,0))
    b=s.crop((i*80,80,i*80+80,160))
    at=lambda x,y: tone(soft(t.getpixel((int(x)%80,int(y)%80)),a,k),g,col)
    o=Image.new('RGB',(80,40))
    for y in range(40):
        for x in range(80):
            p=(x+.5-40)/40; q=(y+.5)/20; u=max(0,min(.999,(q+p)/2)); v=max(0,min(.999,(q-p)/2))
            o.putpixel((x,y),at(u*40,v*40))
    o.convert('RGBA').save('%s/Grounds/%s stair tread.png'%(D,w))
    #Its edge, a step to every six rows: a worn nose, and the shadow of it.
    o=Image.new('RGB',(40,48))
    for y in range(48):
        for x in range(40): o.putpixel((x,y),tone(at(x,y+40),(1.12,.62,.7,.72,.72,.62)[y%6],1))
    o.convert('RGBA').save('%s/Facades/%s stair tread.png'%(D,w))
    o=Image.new('RGB',(40,48)); c=b.resize((1,1),Image.BOX).getpixel((0,0))
    for y in range(48):
        for x in range(40): o.putpixel((x,y),tone(soft(b.getpixel((20+x,16+y)),c,.8),h,.75))
    o.convert('RGBA').save('%s/Facades/side of a %s stair.png'%(D,n))
