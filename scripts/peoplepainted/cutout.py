# cutout.py <person>... : painted sheets cut back into poses, the arms that are raised, reaching or in pockets put on them, and everything cleaned.
# crowd/<person>/<pose> <side>.png, 64 by 64 with the feet's place at (32, 57) less what offsets.txt says, and crowd/<person>.png to look at.
import os,sys
from posesheet import *
from pixels import near,clean
from mend import mend
STEEL=RAMP["steel"]
COATS=("coatman","coatwoman")
#Close clothes come back with the legs further apart than their guide, and are put where their head is.
CLOSE=("suitwoman","suitman","suitwoman2","meshwoman","meshman","meshwoman2","gangwoman","gangman","gangwoman2","gangman2")+BATHERS
def byhead(n,q,b,px,h):
    """Moved to where its head is the finished one's place, and with nothing of its own head left round that."""
    X,Y=joint(n,q,0,b);far=lambda a,c:min(300,sum(abs(p-r) for p,r in zip(a,c))) if a and c else 300
    _,i,j=min((sum(far(px.get((X+x+i,Y+y+j)),c) for (x,y),c in h.items())+abs(i)+abs(j),i,j) for i in range(-7,8) for j in range(-6,7))
    o={(x-i,y-j):c for (x,y),c in px.items()};m={(X+x,Y+y) for x,y in h};x0,x1=min(x for x,y in m),max(x for x,y in m)
    if q.startswith("Running"):x1-=4
    for p in [p for p in o if p not in m and p[1]<Y+1 and x0-3<=p[0]<=x1+3]:del o[p]
    return o
BASE=[b for s in SHEETS for b in s]+["Standing"]
ARMS={"StandingToHead":"Standing","StandingReaching":"Standing","StandingInPockets":"Standing","LeaningToHead":"Leaning","LeaningInPockets":"Leaning","WalkingToHead":"Walking","WalkingInPockets":"Walking",
 "DawdlingToHead":"Dawdling","DawdlingInPockets":"Dawdling","SittingToHead":"Sitting","SittingReaching":"Sitting","CrouchingReaching":"CrouchingForward"}
_near=near
def nearof(n,c,P):
    """The nearest of their colours; for a rust shirt over brown skin, the nearest of whichever of the two it is."""
    if n=="workwoman" and c[0]>150 and c[1]>95 and c[0]-c[2]>45 and c[0]-c[1]<100 and c[2]>60:c=tuple(int(v*.58) for v in c) #Hands that came out pale.
    if n=="homewoman2" and c[0]>40:
        red=lambda p:p[0]>1.6*p[1] and p[1]-p[2]<11 and p[0]>40
        R=[p for p in P if red(p)==red(c)]
        if R:return _near(c,R)
    return _near(c,P)
def lit(c):return max(c)>150 and max(c)-min(c)>90
def pal(n):
    """This person's own colours: those of their painted standing picture and their model's."""
    from collections import Counter
    C=Counter()
    for b in(False,True):
        for c in painted(n,b).values():C[tuple(v//8*8+4 for v in c)]+=1
    P=[]
    for c,_ in C.most_common():
        if all(sum((a-b)**2 for a,b in zip(c,q))>300 for q in P):P.append(c)
        if len(P)==40:break
    return P
def boots(px,n):
    """Nothing's lit on the feet."""
    lo=max(y for x,y in px)
    for (x,y),c in list(px.items()):
        if y>lo-(9 if PEOPLE[n][0] is not K else 5) and lit(c) and c[0]<c[1]+60:px[x,y]=STEEL[2]
    return px
def amber(px):
    """A hand that was painted as if it's all lamp."""
    return {p:(150,88,54) if c[0]>195 and 90<c[1]<c[0]-40 and c[2]<90 else c for p,c in px.items()}
def cell(n,s,k,i):
    p="painted/%s %s %d x.png"%(n,s,k)
    a=reada(p);X,Y=i%3*W0,i//3*H0
    return clean({(x,y):a[Y+y][X+x][:3] for y in range(H0) for x in range(W0+(i%3==2)*2) if a[Y+y][X+x][3]>128})
def shades(px,S,T):
    """S's pixels, dark to light, in T's colours, dark to light: everything that was one shade stays one shade."""
    A={}
    for i,p in enumerate(S):A.setdefault(px[p],[]).append(i)
    for c,I in A.items():
        t=T[min(len(T)-1,sum(I)//len(I)*len(T)//len(S))]
        for i in I:px[S[i]]=t
def likepaint(n,q,b,px):
    """A built figure in the colours the standing one was painted in, each of its clothes by how light it is."""
    h=head(n,b);lum=lambda c:c[0]*3+c[1]*6+c[2];skin=[c for p,c in h.items() if c[0]>c[2]+35 and lum(c)>550 and p[1]>-9];skin+=colours(n,'top','skin')[1:];sk=lambda c:any(sum(abs(i-j) for i,j in zip(c,s))<50 for s in skin)
    _,w=person(n,*pose(q),b,who=True);_,v=person(n,*pose("Standing"),b,who=True);P=painted(n,b);o=dict(px)
    #Leggings aren't mixed up with the dress over them.
    red=lambda c:n=="dresschild" and c[0]>c[2]+25
    for g,r in((("top",),True),(("top",),False),(("middle","legs"),True),(("middle","legs"),False)):
        if n!="dresschild" and r:continue
        T=sorted((c for p,c in P.items() if v.get(p) in g and max(c)>30 and red(c)==r and not sk(c) and not lit(c)),key=lum);S=sorted((p for p,c in px.items() if w.get(p) in g and max(c)>34 and red(c)==r and not sk(c) and not lit(c)),key=lambda p:lum(px[p]))
        T=T[len(T)//12:len(T)*11//12] or T
        if T:
            shades(o,S,T)
    return o
def swap(n,base,q,b,px,h):
    """A painted pose with another's arms on it."""
    u=headed(n,base,0,b,h)[0];v=headed(n,q,0,b,h)[0]
    d={p for p in set(u)|set(v) if u.get(p)!=v.get(p)};d={(x+i,y+j) for x,y in d for i in(-1,0,1) for j in(-1,0,1)}
    o={p:c for p,c in px.items() if p not in d};N={p:v[p] for p in d if p in v}
    if n in MATCHED:
        #The sleeve in the colours the clothes were painted in, by how light it is, and the skin left as it is.
        _,who=person(n,*pose(q),b,who=True);_,w2=person(n,*pose(base),b,who=True);lum=lambda c:c[0]*3+c[1]*6+c[2]
        skin=[c for p,c in h.items() if c[0]>c[2]+35 and lum(c)>550 and p[1]>-9];skin+=colours(n,'top','skin')[1:];sk=lambda c:any(sum(abs(i-j) for i,j in zip(c,s))<50 for s in skin)
        for g in(("top","arms","arm"),("middle","legs")):
            T=sorted((c for p,c in px.items() if w2.get(p) in g and max(c)>30 and (n!="hoodchild" or g[0]!="top" or c[2]>c[1]+12) and not sk(c) and not lit(c)),key=lum)
            S=sorted((p for p,c in N.items() if max(c)>34 and not sk(c) and not lit(c) and who.get(p) in g),key=lambda p:lum(N[p]))
            if T and S:
                T=T[len(T)//12:len(T)*11//12] or T
                shades(N,S,T)
        #Bands and lamps in the colours they have on the body that was painted.
        B=[c for p,c in px.items() if lit(c) and w2.get(p) not in("head",None) and not sk(c)]
        for p,c in N.items():
            if B and lit(c) and not sk(c) and who.get(p) not in("head",None):N[p]=min(B,key=lambda t:sum((a-b)**2 for a,b in zip(c,t))+(20000 if n=="medicoveralls" and t[1]>90 else 0))
    o.update(N);clean(o)
    if n in CLOSE:
        #Lines left of the painted arm, where it was further out than its guide: thin, by where that was, and outside the body.
        y1=max(y for x,y in d)+3;by={(x+i,y+j) for x,y in d for i in range(-5,6) for j in(-3,0,3)};solid=set()
        for x,y in o:
            t={(x+i,y+j) for i in(0,1,2) for j in(0,1,2)}
            if t<=set(o):solid|=t
        for p in [p for p in o if p not in v and p not in solid and p in by and p[1]<=y1]:del o[p]
    if n in COATS:
        #What's left of a hand that was painted further out than its guide.
        from walks import pieces
        for g in sorted(pieces(o),key=len)[:-1]:
            for p in g:del o[p]
    return o
def kept(built,base,px):
    """Whether the arm's still where it was built, and not back where it is on the body it was put on."""
    far=lambda a,b:min(300,sum(abs(p-q) for p,q in zip(a,b))) if a and b else 300
    d=[p for p in set(built)|set(base) if far(built.get(p),base.get(p))>60]
    return sum(far(px.get(p),built.get(p)) for p in d)<.8*sum(far(px.get(p),base.get(p)) for p in d)
def suited(n,b,R):
    """The suit's the same in every pose: the steel pad on the shoulder, the box and its lamp on the back, and nothing lit on the shins."""
    orange=lambda c:c[0]>150 and c[0]>c[1]*1.7
    def take(q,base,box):
        """Those of base's pixels that are in a box, put where they'd be in q."""
        (X,Y),(U,V)=joint(n,q,0,b),joint(n,base,0,b);x0,y0,x1,y1=box
        return {(x+X-U,y+Y-V):c for (x,y),c in R[base].items() if x0<=x<=x1 and y0<=y<=y1}
    if not b:
        R["Standing"].update(take("Standing","Leaning",(17,20,25,25)))
        for q in("Leaning","Walking","WalkingForward"):
            lo=max(y for x,y in R[q])
            for (x,y),c in list(R[q].items()):
                if y>lo-14 and orange(c):R[q][x,y]=STEEL[2]
        return
    #From the shoulders down to the waist as he's strolling, with that arm down to its hand; the other arm's behind the box.
    S=R["Standing"];T={**take("Standing","Dawdling",(0,16,79,34)),**take("Standing","Dawdling",(0,35,27,40))}
    for x,y in list(S):
        if (y<34 and (x,y) not in T and (y>20 or x<28 and y>15)) or (y<45 and (x>37 or x<24)):del S[x,y]
    S.update({p:c for p,c in T.items() if not (p[1]<21 and p in S and S[p][0]>S[p][2]+25)})
    for q in("Walking","WalkingForward"):
        for w in(take(q,"Dawdling",(31,16,38,23)),take(q,"Dawdling",(31,24,36,32))):
            R[q].update({p:c for p,c in w.items() if not c[0]>c[2]+25 or orange(c)})
def job(a,painted_arms=True):
    from score import best
    n,b=a;s="back" if b else "front";P=pal(n);h=head(n,b);R={"Standing":painted(n,b)}
    for l in open("guides/places.txt"):
        m,q,t,k,i,left,up=l.strip().split(",")
        if m==n and t==s:
            v=best(n,s,int(k))[int(i)]
            if not v:continue
            #An open coat swings a long way past its guide.
            if v[1]<(.40 if n in COATS+CLOSE else .80 if n=="medicman" else .85 if n in MATCHED else .75):R[q]=likepaint(n,q,b,headed(n,q,0,b,h)[0]) if n in MATCHED else headed(n,q,0,b,h)[0];continue
            if (n,s) in(("guardwoman","front"),("officewoman","front")):
                #What was painted outside the guide's outline, a pack or a box at the hip, isn't theirs.
                g=headed(n,q,0,b,h)[0];g={(x-int(left),y-int(up)) for x,y in g};v=v[:-1]+({p:c for p,c in v[-1].items() if p in g},)
            px=clean(dict(v[-1]));R[q]={(x+int(left),y+int(up)):c for (x,y),c in px.items()}
            if n in CLOSE:R[q]=byhead(n,q,b,R[q],h)
    #Bare feet that were painted dark.
    if n=="homewoman" and not b:
        for q in("Sitting","SittingForward"):
            if q in R:
                g=headed(n,q,0,b,h)[0];lo=max(y for x,y in g)
                for p,c in g.items():
                    if p[1]>lo-6 and p in R[q] and c[0]>c[2]+40:R[q][p]=c
    #The finished head goes back on each, so it's the same one everywhere.
    for q in R:
        if q=="Standing":continue
        X,Y=joint(n,q,0,b);px=R[q];_,who=person(n,*pose(q),b,who=True)
        for (x,y),c in h.items():
            if (X+x,Y+y) in px and who.get((X+x,Y+y),"head")=="head":px[X+x,Y+y]=c
    if n in COATS:
        cloth=[c for c in P if c[0]<c[2]+4 and not lit(c)]
        #What stood out round the finished head, of the one that was painted there.
        for q in R:
            if q.startswith(("Standing","Running")):continue
            X,Y=joint(n,q,0,b);px=R[q];m={(X+x,Y+y) for x,y in h};x0,x1=min(x for x,y in m),max(x for x,y in m)
            for p in [p for p in px if p not in m and p[1]<Y+1 and x0-3<=p[0]<=x1+3]:del px[p]
        if b and n=="coatman":
            #Rust that was painted on the back of the cloth.
            for q in R:
                X,Y=joint(n,q,0,b)
                for p,c in R[q].items():
                    if p[1]>Y+8 and c[0]>c[2]+4 and not lit(c):R[q][p]=near(c,cloth)
    if n=="medicwoman" and b:
        #The coat hangs between the legs, and doesn't cling to them.
        for q in("Walking","WalkingForward","Dawdling","Running","RunningForward"):
            if q not in R:continue
            px=R[q];y0=max(y for x,y in px);top0=min(y for x,y in px);waist=top0+(y0-top0)*56//100
            grey=lambda c:85<max(c)<230 and max(c)-min(c)<40
            hem=y0-11;r=0;edge=min(x for (x,v),c in px.items() if v==waist and grey(c))
            for y in range(waist,hem+1):
                xs=[x for x,v in px if v==y and grey(px[x,v]) ]
                r=max(xs or [r]);l=edge-(y-waist)//5
                for x in range(l-1,r+1):
                    c=px.get((x,y));body=c and grey(c)
                    if x==l-1:
                        if not c:px[x,y]=(8,10,14)
                    elif not body:px[x,y]=(76,84,90) if (x-l)%4==2 else (112,120,126) if x-l<4 else (94,102,108)
            for x,y in list(px):
                if y==hem+1 and x<=r or y==hem and x==l-1:px[x,y]=(8,10,14)
                elif y>hem and grey(px[x,y]):px[x,y]=(38,42,50)
            for x in range(l,r+1):px[x,hem+1]=(8,10,14)
    if n=="suitman":suited(n,b,R)
    for q,base in ARMS.items():
        if base in R:R[q]=swap(n,base,q,b,R[base],h)
        if n=="suitman" and b and base=="Standing":
            #What's beside the head comes with the arm, from a figure whose box is the other way round.
            for p in [p for p in R[q] if p not in R[base] and p[1]<21]:del R[q][p]
    #Arms that were painted, where they kept to their guide.
    if painted_arms and not b and os.path.exists("guides/%s front 2 x.png"%n) and best(n,"front",2)[0]:
        v=best(n,"front",2)
        for l in open("guides/arms.txt"):
            m,q,_,_,i,left,up=l.strip().split(",")
            if m==n and v[int(i)][1]>.92 and v[int(i)][2]<.5:
                px=clean(dict(v[int(i)][-1]));px={(x+int(left),y+int(up)):c for (x,y),c in px.items()}
                if n!="grandmother" and kept(R[q],R[ARMS[q]],px):R[q]=px
    if n in CLOSE:
        #What's left of a hand that was painted further out than its guide.
        from walks import pieces
        if b and "CrouchingForward" in R:R["CrouchingReaching"]=dict(R["CrouchingForward"])
        for q in R:
            for g in sorted(pieces(R[q]),key=len)[:-1]:
                for p in g:del R[q][p]
    f="painted/lie %s x.png"%n
    if os.path.exists(f):
        l,u=[tuple(map(int,z.strip().split(",")[2:])) for z in open("guides/lies.txt") if z.startswith("%s,%s,"%(n,s))][0]
        R["Lying"]={(x-64*b+l,y-64+u):c for (x,y),c in grid(f).items() if y>=64 and 64*b<=x<64*b+64}
    if "Lying" not in R:R["Lying"]=person(n,*pose("Lying"),b)
    top=min(y for x,y in h);o={}
    for q,px in R.items():
        if q=="Lying" and n in("medicman","medicoveralls"):
            #They were laid down in white: their clothes as they are standing up, and the face left alone.
            f=lambda c:max(c)>70 and max(c)-min(c)<45;L=lambda c:sum(c);T=sorted((c for p,c in painted(n,False).items() if f(c) and p[1]>min(y for x,y in painted(n,False))+14),key=L);S=sorted((p for p,c in px.items() if f(c)),key=lambda p:L(px[p]))
            px=dict(px)
            shades(px,S,T)
            o[q]=boots(px,n);continue
        px=boots(dict(px) if n in BATHERS else {p:nearof(n,c,P) for p,c in px.items()},n)
        if b and n=="meshwoman":px=amber(px)
        o[q]=px if q=="Lying" else mend(n,b,px,*joint(n,q,0,b),top)
    return n,s,o
if __name__=="__main__":
    from multiprocessing import Pool
    who=sys.argv[1:]
    with Pool(12) as p:r=p.map(job,[(n,b) for n in who for b in(False,True)],1)
    N=[q for q,_,_ in PP.POSES]
    for n in who:
        A={s:R for m,s,R in r if m==n};os.makedirs("made/people/"+n,exist_ok=True)
        for s,R in A.items():
            for q,px in R.items():writea("made/people/%s/%s %s.png"%(n,q,s),[[tuple(px[x,y])+(255,) if (x,y) in px else (0,0,0,0) for x in range(80)] for y in range(80)])
        sheet([[A[s].get(q,{}) for q in N[i:i+12]] for s in("front","back") for i in(0,12)],"made/people/%s.png"%n,3,54,66,6,4)
