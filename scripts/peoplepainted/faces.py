# faces.py: everybody's face from in front, as the game has it, put right by one rule: two near-black eyes that nobody's hair or skin changes, each right under
# its brow, and skin between them.  Places are from the head's joint.  Whose head was painted well keeps it: the gangs' and the second suit woman's.
from posesheet import *
import os,sys
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","propmodels"))
from png import reada
from newface import EYES,light,shade
EYE=(20,14,20)
#Whose eyes only have to be one colour: where newface.py put them.
PLAIN=("drifter","executive","singer","punk","bruiser","operator","grandmother","student","courier","loader","seer")
#Those whose faces were lost under a peak or came out muddled, row by row from a place: l the skin's light, m, b and d darker, e an eye, . as it was.
DRAWN={
 "mechanic":(-1,1,("mmmmm","lellem","lllllm","mllmmm")),
 "docker":(-1,1,("mmmmm","lellem","lllllm","mllmmm")),
 "teenager":(-1,2,("mellem","mllllm",".mllm")),
 "child":(-2,1,("mmbbmbm","mlellem",".mllllm",".bmllm")),
 "schoolchild":(-2,1,("mlbbmb","mlelem",".llllm")),
 "worker":(-2,3,(".mbbmb","mlelem","mlllmb")),
}
#Goggles pushed up from the eyes.  Y, O and D are the lens, k its frame.
GOGGLES=(-2,-2,("mlllmlm","mmbbmbb","kYOOkYO","kODDkOD","mlllmlm","mmllbbm"))
LENS={"Y":(255,204,128),"O":(255,146,36),"D":(236,100,20),"k":(38,34,36)}
def like(n):
    """Whose painted head it is."""
    return n if n in EYES and n not in HEADOF else HEADOF.get(n,n)
def pilots(n):return like(n)=="pilot" or n=="medicoveralls"
def face(n,h):
    """h, {(x, y): (colour, whose, how near)}, from in front.  whose: 0 their own, 1 skin."""
    w=like(n);o=dict(h);px={p:v[0] for p,v in h.items()};L=light(n,px) if n not in("medicoveralls",) else (184,122,84)
    def put(x,y,c,g):
        if (x,y) in o:o[x,y]=(c,g,o[x,y][2])
    def rows(X,Y,R):
        for j,r in enumerate(R):
            for i,k in enumerate(r):
                if k==".":continue
                if k in LENS:put(X+i,Y+j,LENS[k],0)
                elif k=="e":put(X+i,Y+j,EYE,0)
                else:put(X+i,Y+j,shade(L,k) if k!="b" else shade(L,"b"),1)
    if pilots(n):
        #Over the eyes, no taller than two eyes, with the strap level with them; and hair where they were pushed up to.
        rows(*GOGGLES)
        for p in((2,-3),(3,-3),(4,-3)):
            if p in o and (2,-4) in o:o[p]=((76,52,44),2,o[p][2])
        for x in(-5,-4,-3):
            for y,c in((-1,(76,52,44)),(0,(44,52,60)),(1,(44,52,60))):
                if (x,y) in o:o[x,y]=(c,2 if y<0 else 0,o[x,y][2])
        for p in((5,-1),(5,0),(5,1)):put(*p,LENS["k"],0)
    elif w in DRAWN:rows(*DRAWN[w])
    elif w in PLAIN:
        a,b,r,_,_=EYES[w];put(a,r,EYE,0);put(b,r,EYE,0)
        for x in range(min(a,b)-1,max(a,b)+2):
            #Nothing between them or about them is dyed with the hair.
            if x not in(a,b) and (x,r) in o and o[x,r][1]==2 and min(a,b)<x<max(a,b):put(x,r,shade(L,"l"),1)
    for (x,y),(c,g,v) in list(o.items()):
        #Olive in the shadow of a chin.
        if y>=2 and g!=2 and abs(x)<5 and c[1]>c[2]*2 and c[0]<c[1]*1.7 and 90<sum(c)<260:o[x,y]=(shade(L,"b"),1,v)
    o=tidy(n,o,L)
    return painted(o,w,EYES_[w]) if w in("bruiser","worker") else repainted(o,w,L) if w in FACES else o
#Grown faces painted again with two pixels between the eyes: which picture, whose place in it, the near eye, and how much of the face there is under it.
FACES={
 "drifter":("a left strong",0,(0,1)),"executive":("a right strong",1,(0,0)),"singer":("a right",2,(0,0)),"punk":("a left",3,(-1,0)),
 "courier":("b left",0,(0,0)),"loader":("b left",1,(0,0)),"operator":("b right",2,(0,0)),"grandmother":("b left",3,(-1,0)),
 "student":("c left",0,(0,1)),"seer":("c left",1,(0,0)),"mechanic":("d right",1,(0,2)),"docker":("d left strong",1,(0,2))}
#How far down each one's head joint is in those pictures.
DOWN={'drifter':19,'executive':17,'singer':19,'punk':17,'courier':17,'loader':19,'operator':19,'grandmother':19,'student':17,'seer':19,'worker':17,'gangman':17,'gangman2':17,'mechanic':17,'docker':17}
def picture(f):
    P=reada(os.path.join(os.path.dirname(os.path.abspath(__file__)),"painted",f+" x.png"));return P[-1] if isinstance(P,tuple) else P
def repainted(o,n,L):
    """o with the skin of its face as it was painted again; its hair or hat is as it was."""
    f,i,(a,r)=FACES[n];P=picture("faces "+f);X,Y=32+i*64,DOWN[n];warm=lambda c:sum(c)>105 and c[0]>c[2]*1.2;eyes=((a,r),(a+3,r));o=dict(o)
    for (x,y),(c,g,v) in list(o.items()):
        if not(g==1 or c==EYE) or not r-4<=y<=r+(4 if n in("executive","courier","punk") else 3):continue
        q=P[Y+y][X+x];w=tuple(q[:3])
        if q[3]>127 and warm(w):o[x,y]=(w,1,v)
        elif q[3]>127 and y==r-1 and a-1<=x<=a+4 and sum(w)<150:o[x,y]=(w,0,v)
        elif c==EYE:o[x,y]=(shade(L,"m"),1,v)
    for x in range(a+1,a+3):
        #No darker between them than the side of a nose.
        if (x,r) in o and sum(o[x,r][0])<.55*sum(L):o[x,r]=(shade(L,"b" if x==a+1 else "m"),1,o[x,r][2])
    for p in eyes:o[p]=(EYE,0,o[p][2] if p in o else o[a+1,r][2])
    if n=="docker" and (-2,2) in o:o[-2,2]=(shade(L,"b"),1,o[-2,2][2])
    return o
#Eyes in the heads that were painted again, and the bit of nose between them that was as dark as an eye.
EYES_={"bruiser":((-1,0),(2,0)),"gangman":((0,0),(3,0)),"gangman2":((0,-2),(3,-2)),"worker":((1,2),(4,2))}
def painted(o,n,eyes):
    """o with the head that was painted again for n on it."""
    f,X,ROWS=HEADS[n];P=picture(f);Y=DOWN.get(n,17);V=o[0,0][2] if (0,0) in o else 128
    #None of the old one is left beside it.
    o={p:v for p,v in o.items() if p[1]>max(ROWS)}|{(x,y):o.get((x,y),(0,0,V)) for y,(a,b) in ROWS.items() for x in range(a,b+1)}
    for y,(a,b) in ROWS.items():
        for x in range(a,b+1):
            c=tuple(P[Y+y][X+x][:3]);g=2 if c[2]>c[1]*1.25 and c[0]>c[1]*1.5 and y<-2 else 1 if sum(c)>75 and c[0]>c[2]*1.3 and (n!="worker" or y>=2) else 0
            if n=="bruiser" and (x,y)==(0,0):c=tuple(P[Y-1][X-2][:3])
            o[x,y]=(EYE if (x,y) in eyes else c,0 if (x,y) in eyes else g,o[x,y][2])
    if n=="worker":
        #A neck in the face's own skin, where his face is now.
        o={p:v for p,v in o.items() if p[1]<=max(ROWS)}
        for y in(6,7,8):
            for x in range(-1,3):
                if (x,y) not in o or o[x,y][1]!=1:o[x,y]=((108,72,48) if x<2 else (70,46,32),1,V)
    return o
#--- scraps of a collar, a strap or a far shoulder, which were cut out with the heads
#Whose sides are only skin, whose left side is hair, and whose left side is only hair above the jaw.
BALD=("mohawk","shaved");RIGHT=("bob","long hair","headset","short hair","tied hair","beanie","goggles")
LOW={"short hair":1,"tied hair":1,"goggles":2,"beanie":2,"bob":9,"long hair":9,"headset":9}
def tidy(n,o,L):
    k=PEOPLE[n][1];o=dict(o);warm=lambda c:sum(c)>105 and c[0]>c[2]*1.2
    if k in("cap","school cap"):
        for x,y in list(o):
            c=o[x,y][0]
            if k=="cap" and y>=4 and x<=-3:del o[x,y]
            elif y>=1 and x<=(-2 if k=="cap" else -5) and (not warm(c) or c[0]>c[1]*1.9) and (k!="cap" or y>=2):del o[x,y]
    if k not in BALD+RIGHT:return o
    if k in BALD:
        #A bar down the right that isn't an ear.
        for x,y in((3,-1),(3,0),(3,1),(3,2),(3,3)):
            if (x,y) in o and not warm(o[x,y][0]):o[x,y]=(shade(L,"b"),1,o[x,y][2])
    for (x,y),(c,g,v) in list(o.items()):
        if x<=-3 and (y>=3 and k in("tied hair","beanie","goggles","short hair") or y>=3 and g!=2 and k=="long hair") or x>=4 and (y>=3 or y>=0 and k=="tied hair") or k=="goggles" and x>=5:del o[x,y];continue
        if c==EYE or warm(c) and x<5 and g==1:continue
        if k in BALD:
            if y>=-2 and (x>=4 or x<=-2 and not warm(c) or y>=4 and abs(x)>=3):del o[x,y]
        elif x>=4 and y>=1 and not(k=="goggles" and warm(c)) or x>=3 and y>=3:del o[x,y]
        elif x<=-3 and y>=LOW[k] and not(warm(c) and g==1):del o[x,y]
    for (x,y),(c,g,v) in list(o.items()):
        #And across the neck.
        if y>=3 and -2<=x<=2 and not warm(c) and c!=EYE and (g!=2 or k in BALD or k=="headset"):o[x,y]=(shade(L,"b"),1,v)
    #What hangs on to nothing.
    left=set(o);best=set()
    while left:
        q=[left.pop()]
        for x,y in q:
            for p in((x+1,y),(x-1,y),(x,y+1),(x,y-1)):
                if p in left:left.remove(p);q.append(p)
        if len(q)>len(best):best=set(q)
    return {p:v for p,v in o.items() if p in best}
#--- the gangs, whose own collars were cut out with their heads
def gang(n,h,B):
    """h without the collar, with the sides of a head where that was, as somebody shaved has them, B, for the men: the head, and the collar as {(x, y): (colour, how near)}."""
    m={"gangman":"punk"}.get(n,"bruiser");s=SKIN[PEOPLE[n][11]];of=SKIN[PEOPLE[m][11]];o=dict(h);C={};hue=lambda c:sum(c)>110 and c[0]>c[2]*1.35
    if n=="gangman2":
        for p,(c,g,v) in h.items():
            if p[1]>-5 and p[1]<6 and (abs(p[0])>3 or not hue(c) and p[1]>1):C[p]=(c,v);del o[p]
    elif n=="gangman":
        for p,(c,g,v) in h.items():
            if p[0]<=-2 and -1<=p[1]<6 and not hue(c) and c[2]>=c[0]:C[p]=(c,v);del o[p]
    else:
        for p,(c,g,v) in h.items():
            if (p[0]<-5 or p[0]>4) and p[1]>=0 or p[0]<-3 and p[1]>=3 and c[2]>=c[0]:C[p]=(c,v);del o[p]
        return o,C
    #The men's own faces were too rough to read, so they were painted again, over somebody's plain one in their skin; that one's neck is under it.
    B=face(m,B[m]);o={(0,0):h[0,0]}
    for (x,y),(c,g,v) in B.items():
        if y>=(5 if n=="gangman" else 4) and g==1:o[x+(n=="gangman"),y]=(tuple(min(255,round(a*i/j)) for a,i,j in zip(c,s,of)),1,v)
    o=painted(o,n,EYES_[n])
    return o,C
#--- the hard hats
HAT={"H":(244,160,29),"M":(179,122,26),"D":(136,96,32)}
def hats(D):
    """The worker's hat a row lower on him, with his chin off his chest, and the same hat from behind; and the boiler woman's own head in a smaller one, where she had his."""
    k="head","Standing",0;o,T=D["worker",False];h=o[k];V=h[0,0][2];U=h[0,8][2]
    up={(x,y-(y>-1)):v for (x,y),v in h.items() if y!=-1};up.update({(x,8):h[x,8] for x in range(-1,3)});o[k]=up
    front={p:v[0] for p,v in up.items() if p[1]<0};back={}
    for (x,y),c in front.items():
        #No lamp at the back.
        back[-x,y]=c if c in HAT.values() else HAT["D" if (x+1,y) not in front else "M" if (x+2,y) not in front else "H"]
    def on(h,t,low):
        """h in a hat, t, with nothing of what it had on above the row under it."""
        v=h[0,0][2];r={p:c for p,c in h.items() if p[1]>low}
        r.update({p:(c,0,v) for p,c in t.items()});return r
    b=D["worker",True][0];h=dict(b[k])
    for (x,y),(c,g,v) in list(h.items()):
        #What was under the old one's edge is hair.
        if y in range(5):
            if g==2 and y>2:continue
            if -4<=x<=4 and y<3:h[x,y]=((44,28,20),2,v)
            else:del h[x,y]
    b[k]=on(h,{(x,y+1):c for (x,y),c in back.items()},0)
    rows={-8:-7,-6:-6,-5:-5,-4:-4,-3:-3,-2:-2,-1:-1}
    def small(t,m):
        r={}
        for (x,y),c in t.items():
            x*=m
            if y in rows and x not in(-3,0):r[(x+(x<-3)-(x>0))*m,rows[y]]=c
        return r
    for q,t,m in((False,front,1),(True,back,-1)):
        o=D["boilerwoman",q][0];o[k]=on(o[k],small(t,m),-1)
    #Her suit was up to her chin, so its collar's open in front.
    o,T=D["boilerwoman",False]
    for (s,q,i),t in o.items():
        if s!="top" or q=="Lying" or (q,i) not in T:continue
        X,Y=T[q,i][3:5]
        for x,y in [(x,y) for x,y in t if y-Y<=4 and x-X>=-1 or y-Y==5 and 0<=x-X<=2 or y-Y==6 and 0<=x-X<=1]:del t[x,y]
#The take each is out of, where his joint is in it, and which pixels of each row are his head.
HEADS={
 "gangman":("faces d left",224,{-8:(0,2),-7:(-1,3),-6:(-2,4),-5:(-2,3),-4:(-3,4),-3:(-3,4),-2:(-3,4),-1:(-4,4),0:(-4,4),1:(-4,4),2:(-3,4),3:(-1,4),4:(-1,3)}),
 "gangman2":("faces d right",32,{-6:(-2,2),-5:(-3,3),-4:(-4,4),-3:(-4,4),-2:(-5,4),-1:(-5,4),0:(-4,4),1:(-3,3),2:(-3,3),3:(-1,3),4:(-1,2)}),
 "worker":("faces c right strong",160,{-8:(-2,1),-7:(-3,2),-6:(-5,5),-5:(-5,5),-4:(-6,6),-3:(-6,6),-2:(-6,6),-1:(-6,6),0:(-6,7),1:(-6,4),2:(-3,4),3:(-3,4),4:(-3,4),5:(-1,4),6:(0,3)}),
 "bruiser":("bruiser head",160,{-4:(-2,1),-3:(-3,2),-2:(-4,3),-1:(-4,3),0:(-5,3),1:(-5,3),2:(-4,3),3:(-3,3),4:(-3,3)})}
