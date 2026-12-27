# mendparts.py: what goes wrong between one step of a walk or a run and the next, put right in the parts that gameparts.py has cut, before gamesheets.py writes them.
# faults.py finds most of it, and says how much of it's left.  mendparts.py <pickle from> <pickle to> does it to a file, to look at.
import sys,time
from crowd import BATHERS,GANGS,ONEPIECE
from statistics import median
from limbs import *
OWN,SKIN_,HAIR__=0,1,2
GAITS=("Walking","Running");STEPS=range(1,9)
def body(F,s,x,y):
    """Whether a top's pixel, from where the feet are, is of the trunk and not of an arm."""
    m=F[0].get(s,{})
    for e,i,j in NEAR:
        v=m.get((x+32+i,y+57+j))
        if v:return v[0]=="body"
    return True
def collars(a):
    """The neck of a top is the same, and as near as it was, in all the steps of a gait, as the head's always the same distance above it: what's about anybody's
    neck doesn't come and go.  Z: where anybody's head of that build is, from its joint."""
    n,b,o,T,F,Z=a;r={}
    for q in GAITS:
        S={}
        for k in STEPS:
            X,Y,_,U,V,W=T[q,k]
            for (x,y),(c,g,v) in o["top",q,k].items():
                p=(x-U,y-V)
                if p in Z:S.setdefault(p,{})[k]=(c,g,v-W,body(F[q,k],"top",x+X,y+Y))
        for k in STEPS:r["top",q,k]=dict(o["top",q,k])
        for p,s in S.items():
            B={k:e for k,e in s.items() if e[3]}
            if len(B)<len(s) and len(s)-len(B)>2:continue          #An arm goes past it.
            if len(B)>=4:
                E=list(B.values());c,g=min(((e[0],e[1]) for e in E),key=lambda e:sum(far(e[0],f[0]) for f in E));d=round(median(e[2] for e in E))
                for k in STEPS:
                    U,V,W=T[q,k][3:]
                    if k in B or k not in s:r["top",q,k][p[0]+U,p[1]+V]=(c,g,max(1,min(255,d+W)))
            else:
                for k in B:U,V,W=T[q,k][3:];del r["top",q,k][p[0]+U,p[1]+V]
    return n,b,r
def chest(n,o,T):
    """What shows of somebody's neck and chest in an open collar is skin, so that it's their colour whoever has the top on.  Not if the top's own cloth is near skin's colour."""
    hue=lambda c:tuple(e/max(1,sum(c)) for e in c[:3]);h=hue(SKIN[PEOPLE[n][11]]);off=lambda c:sum(abs(i-j) for i,j in zip(hue(c),h));C=min(off(c) for c in colours(n,"top","cloth"))
    robe=PEOPLE[n][2]=="house robe"
    if C<.2 and not robe:return
    for (s,q,k),t in o.items():
        if s!="top" or q=="Lying" or (q,k) not in T:continue
        X,Y=T[q,k][3:5];A={p for p in t if abs(p[0]-X)<=4 and 3<=p[1]-Y<=(20 if robe else 12)};S={p for p in A if t[p][1]==SKIN_ or off(t[p][0])<=(.1 if C>.2 else .07) and sum(t[p][0])>90}
        #The darkest of it is redder.
        S|={p for p in A-S if t[p][0][0]>t[p][0][2]*1.5 and sum((p[0]+i,p[1]+j) in S for i,j in((1,0),(-1,0),(0,1),(0,-1)))>=2}
        for g in bits_(S):
            if len(g)>2 and (robe or min(p[1] for p in g)-Y<=7):
                for p in g:t[p]=(t[p][0],SKIN_,t[p][2])
def deep(a):
    """How near a top's trunk is at each place about the neck, from the head's joint."""
    n,b,o,T,F,Z=a;D={}
    for q in GAITS:
        for k in STEPS:
            X,Y,_,U,V,W=T[q,k]
            for (x,y),(c,g,v) in o["top",q,k].items():
                p=(x-U,y-V)
                if p in Z and body(F[q,k],"top",x+X,y+Y):D[p]=max(D.get(p,-999),v-W)
    return n,b,D
def hangs(h,b,D):
    """Hair that hangs below the neck is in front of the back and the shoulders, whatever's on them, and behind an arm that's raised to it."""
    if not b:return h
    return {p:(c,g,max(v,min(255,D[p]+1)) if g==HAIR__ and p[1]>=1 and p in D else v) for p,(c,g,v) in h.items()}
#Skirts: their cloth from dark to light, how many pleats go across them, their hem, and whether what's under them is their own legs in shoes.
SKIRTS={
 "teenager":(((14,15,22),(29,31,43),(44,47,62),(62,66,84)),5,None,False),
 "operator":(((15,15,28),(27,27,46),(38,38,64),(52,55,82)),0,None,True),
 "grandmother":(((18,26,32),(33,43,49),(51,62,66),(70,83,85)),4,None,True),
 "singer":(((38,10,28),(66,20,46),(98,34,66),(126,50,84)),3,(66,72,88),True)}
SHOE=((8,9,14),(20,21,32),(34,37,54),(52,57,78))
def tone(R,l):return R[max(0,min(len(R)-1,int(l*len(R)*1.02)))]
def skirt(a):
    """The legs of whoever's in a skirt, from the figure's: it's in one piece however long the stride is, of one cloth from the waist to the hem."""
    n,b,o,T,F=a;C,N,hem,shoes=SKIRTS[n];r={}
    for (q,k),(O,J) in F.items():
        L=O["legs"];S=None if shoes else samples_(n,b,q,o,T,F);m=r["legs",q,k]={};rows={}
        cloth={p for p,v in L.items() if v[0] in("skirt","seat") and v[1]!="skin"}
        for x,y in cloth:e=rows.setdefault(y,[x,x]);e[0]=min(e[0],x);e[1]=max(e[1],x)
        for (x,y),v in L.items():
            z,tag,l,d,p=v;g=OWN
            if (x,y) in cloth:
                x0,x1=rows[y];u=(x-x0+.5)/(x1-x0+1);i=max(0,min(3,int(l*4.1)))
                if tag=="trim" and hem:c=hem if l>.45 else tuple(e*6//10 for e in hem)
                else:
                    if N and (u*N)%1<.34 and z=="skirt":i-=1
                    if x==x1 or (x,y+1) not in L and hem is None:i=min(i,1)-(x==x1)
                    if tag=="dark":i=0
                    c=C[max(0,i)]
            elif shoes and tag in("skin","shin"):c=tuple(int(e*f) for e,f in zip(SKIN[PEOPLE[n][11]],[(.52,.72,.88,.98)[max(0,min(3,int(l*4.1)))]]*3));g=SKIN_
            elif shoes:c=tone(SHOE,l)
            else:
                w=painted_(S.get(z,()),*where(v,J,b));c,g=(w[0],OWN) if w and w[1]!=SKIN_ and w[0][0]<=w[0][2]+30 else (tone(SHOE,l),OWN)
            m[x-32,y-57]=(c,g,near_v(d,y))
        settle(m,{(x-32,y-57) for x,y in cloth})
    return n,b,r
_S={}
def samples_(n,b,q,o,T,F):
    if (n,b,q) not in _S:_S[n,b,q]=samples(n,b,q,o,T,{k:F[q,k] for k in STEPS},"legs")
    return _S[n,b,q]
def near_v(d,y,Z=0):
    from people import NEAR as N_
    return max(1,min(255,128+round((d+.08333*(y+.5-57))/.82073*N_)-Z))
def hips(a):
    """What a top hides of somebody's trousers, which shows under a shorter one: in their own cloth, by how the light falls on the figure, and with no skin."""
    n,b,o,T,F=a;r={}
    for (q,k),(O,J) in F.items():
        L=dict(o["legs",q,k]);t=o["top",q,k];X,Y,Z=T[q,k][:3];M=O["legs"];H=set();U=[]
        for (x,y),(c,g,v) in L.items():
            w=t.get((x-X,y-Y));f=M.get((x+32,y+57));z=f and f[0]
            if w and w[2]+Z>v:H.add((x,y))
            elif z in("seat","l thigh","r thigh","skirt") and g!=SKIN_ and max(c)-min(c)<70:U.append(c)
        if len(U)<12:continue
        U.sort(key=sum);U=U[len(U)//10:max(len(U)//10+4,len(U)*9//10)]
        for x,y in H:
            f=min(((e,M[x+32+i,y+57+j]) for e,i,j in NEAR if (x+32+i,y+57+j) in M),default=None,key=lambda e:e[0])
            if not f or f[1][0] not in("seat","l thigh","r thigh","skirt"):continue
            if f[1][1]=="skin":continue
            l=f[1][2];c=tone(U,min(.99,l));L[x,y]=((tuple(e*5//10 for e in c) if f[1][1]=="dark" else c),OWN,L[x,y][2])
        r["legs",q,k]=L
    return n,b,r
#Whose hands are made as the figure's are: bare ones that some pictures have as a stump, a mitt, white or gloved.  Not those whose arms are to be made whole.
LEFT=BATHERS+GANGS+("meshwoman","meshman","meshwoman2")
def bare_hands(a):
    """How much of the figure's hands is bare, in front: (bare, all)."""
    n,b,o,T,F=a;C=[0,0]
    for O,J in F.values():
        for z in("l hand","r hand"):
            for p in hand(O["top"],J,z):C[1]+=1;C[0]+=O["top"][p][1]=="skin"
    return n,b,C
def low_(n):
    """The figure walking, from behind, with its arms lowered.  Kept as limbs.py's are."""
    f="made/limbs/%s low.pickle"%n
    if not os.path.exists(f):
        with open(f+str(os.getpid()),"wb") as g:pickle.dump({k:figure(n,"Walking",k,True) for k in STEPS},g)
        os.replace(f+str(os.getpid()),f)
    return pickle.load(open(f,"rb"))
#Those in tight suits, mesh and gang clothes, whose walks and runs from behind are made whole out of one picture of each limb.
WHOLE=("suitwoman","suitman","suitwoman2","meshwoman","meshman","meshwoman2")+GANGS
def whole(a):
    n,b,o,T,F=a;r={}
    for q in GAITS:
        F0={k:F[q,k] for k in STEPS};r.update(dress(n,b,q,{f:v for f,v in o.items() if f[1]==q},T,{},True,F0,low_(n) if q=="Walking" else F0))
    return n,b,r
def bared(n,F):
    """Which halves of the figure's arms are bare or in mesh."""
    C={}
    for O,J in F.values():
        for v in O["top"].values():
            if v[0] and v[0][2:] in("arm","hand"):e=C.setdefault(v[0],[0,0]);e[1]+=1;e[0]+=v[1] in("skin","mesh")
    return tuple(z for z,(i,j) in C.items() if i>.8*j)
def arm(a):
    """Tops with their bare arms made whole, of one size and one skin in every step; and from behind, walking, with the near arm hanging lower: their own, out of
    the steps it was painted best in, with what was behind it filled in."""
    n,b,o,T,F,BARE=a;r={};N=bared(n,F)
    for q in GAITS:
        A=N+(("l arm","l hand") if b and q=="Walking" else ())
        if A:arm_(n,b,q,o,T,F,BARE,A,r,N)
    return n,b,r
def arm_(n,b,q,o,T,F,BARE,A,r,N):
    F0={k:F[q,k] for k in STEPS};F1=low_(n) if b and q=="Walking" else F0;S=samples(n,b,q,o,T,F0,"top")
    for k in STEPS:
        X,Y,Z=32+T[q,k][0],57+T[q,k][1],T[q,k][2];t=dict(o["top",q,k]);M={(x-X,y-Y):v for (x,y),v in F0[k][0]["top"].items()};dx,dy=fits(set(t),set(M));O,J=F1[k];new={(x-X,y-Y):v for (x,y),v in O["top"].items()}
        for x,y in list(t):
            at=(x-dx,y-dy);z=next((M[at[0]+i,at[1]+j][0] for e,i,j in NEAR if (at[0]+i,at[1]+j) in M),None)
            if z in A:del t[x,y]
            elif z=="body" and N and at in M and any((at[0]+i,at[1]+j) in M and M[at[0]+i,at[1]+j][0] in N for e,i,j in NEAR if e<=8):
                #What an arm was painted with that they've bare, where it was painted past the figure's.
                c=painted_(S.get(z,()),*where(M[at],F0[k][1],b))
                if c and far(c[0],t[x,y][0])>75 and max(t[x,y][0])>110:t[x,y]=c+(t[x,y][2],)
        H=hand(O["top"],J,"l hand") if BARE and "l hand" in A else ()
        for p,v in new.items():
            z,tag,l,d,at=v
            if z not in A and (p in t or p not in M or M[p][0] in A and z!="body"):continue
            if z in A and tag=="mesh":t[p]=net(n,v,p[0]+X,p[1]+Y,J,b)+(near_v(d,p[1]+Y,Z),);continue
            c=painted_(S.get(z,()),*where(v,J,b)) or (colours(n,"top",tag)[max(0,min(4,int(l*5+.1)))],OWN)
            if z in A:
                if (p[0]+X,p[1]+Y) in H or tag=="skin":c=(bare_(n,l),SKIN_)
                elif c[1]==SKIN_ and tag!="skin":c=(near(c[0],colours(n,"top",tag)),OWN)
            t[p]=(c[0],c[1],near_v(d,p[1]+Y,Z))
        settle(t,{p for p,v in new.items() if v[0] not in A or v[1] in("skin","mesh")}|{p for p in t if p not in new})
        for g in sorted(bits_(set(t)),key=len)[:-1]:
            if len(g)<4:
                for p in g:del t[p]
        r["top",q,k]=t
def hands_(a):
    """A top without scraps of what's under it, with skin only where the figure has some, and a bare hand that's of one shape and one colour in every step."""
    n,b,o,T,F,BARE,skirted=a;r={};s=SKIN[PEOPLE[n][11]];LEGS=colours(n,"middle","cloth")+colours(n,"legs","dark");TOP=[c for g in("cloth","trim","dark","metal","light") for c in colours(n,"top",g)]
    low=low_(n) if b else {}
    for (q,k),(O,J) in F.items():
        if b and q=="Walking":O,J=low[k]
        X,Y,Z=T[q,k][:3];t=dict(o["top",q,k]);M={(x-32-X,y-57-Y):v for (x,y),v in O["top"].items()};S={p for p,v in M.items() if v[1] in("skin","mesh")};waist=place(J["hips"],b)[1]-Y-5
        by=lambda p,A,e_:any((p[0]+i,p[1]+j) in A for e,i,j in NEAR if e<=e_)
        #Scraps by the hips that are off the figure's own top.
        for p in [p for p,(c,g,v) in t.items() if p[1]>=waist and not by(p,M,2)]:
            c=t[p][0]
            if skirted or min(far(c,u) for u in LEGS)<min(far(c,u) for u in TOP) or t[p][1]==SKIN_ and not by(p,S,5):del t[p]
        #Skin that none of the figure's is by is brown cloth.
        for g in bits_({p for p,v in t.items() if v[1]==SKIN_}):
            on=[p for p in g if by(p,S,2)]
            if not on or len(on)*3<len(g):
                for p in g:
                    if p not in on:t[p]=(t[p][0],OWN,t[p][2])
        for z in("l hand","r hand"):
            if not BARE:continue
            H=hand(M,J,z)
            #The arm may not have been painted where the figure's is.
            if not H or sum(by(p,t,2) for p in H)*3<2*len(H):continue
            #A running fist is painted well enough wherever there is one.
            if q=="Running" and sum(1 for p,v in t.items() if v[1]==SKIN_ and sum(v[0])>.45*sum(s) and by(p,H,2))>=4:continue
            for p in H:
                v=M[p];l=max(0,min(3,int(v[2]*4.1)));c=tuple(min(255,int(e*(.55,.74,.90,1.)[l])) for e in s);w=t.get(p)
                if w and w[1]==SKIN_ and .5*sum(s)<sum(w[0]):c=w[0]
                t[p]=(c,SKIN_,w[2] if w else near_v(v[3],p[1]+Y+57,Z))
            S=S|H
            #What's left of a bigger one, or of a glove.
            for p in [p for p in t if p not in M and by(p,H,8) and not by(p,H,1) and not by(p,set(M)-H,2)]:del t[p]
            for p in [p for p,v in t.items() if v[1]==SKIN_ and p not in H and not by(p,S-H,1) and by(p,H,13) and not by(p,H,1)]:
                if p in M:t[p]=(near(t[p][0],TOP),OWN,t[p][2])
                else:del t[p]
        for g in sorted(bits_(set(t)),key=len)[:-1]:
            if len(g)<4:
                for p in g:del t[p]
        r["top",q,k]=t
    return n,b,r
#Limbs of a top that are to be the same in every step, and which steps they're to come from: (who, from behind): {limb: (gait, steps)}.
SAME={("pilot",True):{"l arm":("Running",(5,4,6))},("medicman",True):{"body":("Walking",(1,3,5,7))}}
def same(a):
    n,b,o,T,F=a;r={}
    for z,(g,K) in SAME[n,b].items():
        S=samples(n,b,g,o,T,{k:F[g,k] for k in STEPS},"top")[z];S=[next(v for v in S if v[1]==k) for k in K if any(v[1]==k for v in S)]
        for (q,k),(O,J) in F.items():
            if b and q=="Walking":O,J=low_(n)[k]
            X,Y=32+T[q,k][0],57+T[q,k][1];t=r.setdefault(("top",q,k),dict(o["top",q,k]))
            for (x,y),v in list(t.items()):
                w=O["top"].get((x+X,y+Y))
                if w and w[0]==z and v[1]==OWN:
                    c=painted_([e for e in S],*where(w,J,b))
                    if c:t[x,y]=c+(v[2],)
    return n,b,r
#The step whose chest or back somebody's others are painted from, where it's not the one that's most like the figure's: (who, from behind, gait): steps.
TRUNK={("coatwoman",True,"Walking"):(8,)}
#In a coat, and their back's painted that way all the same.
COATBACKS=("coatwoman",)
def trunk(a):
    """A top's chest or back, painted the same in every step, out of the one that it came out best in; and nothing sticks out of it in only some of them."""
    n,b,o,T,F=a;r={}
    for q in GAITS:
        S=samples(n,b,q,o,T,{k:F[q,k] for k in STEPS},"top").get("body",[]);K=TRUNK.get((n,b,q),())
        if not S:continue
        S=[v for k in K for v in S if v[1]==k]+[v for v in S if v[1] not in K];A={};N={}
        for k in STEPS:
            O,J=low_(n)[k] if b and q=="Walking" else F[q,k];X,Y=32+T[q,k][0],57+T[q,k][1];t=r["top",q,k]=dict(o["top",q,k]);M=O["top"];x0,y0,_=seen(J["neck"],b)
            for (x,y),v in list(t.items()):
                w=M.get((x+X,y+Y))
                if w and w[0]=="body":
                    c=painted_(S,*where(w,J,b))
                    if c:t[x,y]=c+(v[2],)
                elif not w:
                    e=next((M[x+X+i,y+Y+j][0] for e,i,j in NEAR if (x+X+i,y+Y+j) in M),"")
                    if e=="body":A.setdefault((round(x+X-x0),round(y+Y-y0)),[]).append((k,(x,y)))
        for p,l in A.items():
            if sum(len(A.get((p[0]+i,p[1]+j),())) for i in(-1,0,1) for j in(-1,0,1))<14 and len(l)<4:
                for k,m in l:r["top",q,k].pop(m,None)
    return n,b,r
def loose(a):
    """What's left over: bits of a top that hang on nothing where the figure has none, and bits of a hand that were cut into the legs."""
    n,b,o,T,F=a;r={};N=bared(n,F);N=N+tuple(z[0]+" hand" for z in N)
    for (q,k),(O,J) in F.items():
        was={p for p,v in O["top"].items() if v[0]=="l hand"} if b and q=="Walking" else ()
        if b and q=="Walking":O=low_(n)[k][0]
        X,Y,Z=T[q,k][:3];t=dict(o["top",q,k]);M=O["top"];L=dict(o["legs",q,k]);G=O["legs"]
        #An arm that's been made whole was painted somewhere else.
        for x,y in [p for p in t if N and not any((p[0]+X+32+i,p[1]+Y+57+j) in M for e,i,j in NEAR if e<=2)]:
            z=min((((x+X+32-i)**2+(y+Y+57-j)**2,v[0]) for (i,j),v in M.items() if v[0]))[1]
            if z in N:del t[x,y]
        for g in sorted(bits_(set(t)),key=len)[:-1]:
            if len(g)<40 and not any((x+X+32+i,y+Y+57+j) in M for x,y in g for e,i,j in NEAR if e<=2):
                for p in g:del t[p]
        if was:
            #Where the hand was before the arm was lowered.
            old=lambda x,y,m:(x+32,y+57) not in m and any((x+32+i,y+57+j) in was for e,i,j in NEAR if e<=8) and not any((x+32+i,y+57+j) in m for e,i,j in NEAR if e<=1)
            for p in [p for p in L if old(*p,G)]:del L[p]
            S=samples_(n,b,q,o,T,F);K=F[q,k][1]
            #At the fourth step it was painted out by the knee.
            for x,y in [p for p in L if min(((p[0]+32-i)**2+(p[1]+57-j)**2 for i,j in was),default=99)<=(26 if k==4 else 2)]:
                v=G.get((x+32,y+57))
                if not v and L[x,y][0][0]>L[x,y][0][2]+40:del L[x,y];continue
                c=v and painted_([e for e in S.get(v[0],()) if e[1]!=k],*where(v,K,b))
                if c:L[x,y]=c+(L[x,y][2],)
            for x,y in [p for p in t if old(p[0]+X,p[1]+Y,M)]:del t[x,y]
        cloth=[p for p,(c,g,v) in L.items() if g==OWN and G.get((p[0]+32,p[1]+57),("",))[0] in("l thigh","r thigh","seat","skirt")];s=SKIN[PEOPLE[n][11]]
        for p,(c,g,v) in list(L.items()):
            if g!=SKIN_:continue
            f=[G[p[0]+32+i,p[1]+57+j] for e,i,j in NEAR if e<=4 and (p[0]+32+i,p[1]+57+j) in G]
            if any(w[1] in("skin","mesh","shin") for w in f) or f and f[0][0][2:] in("foot","shin"):continue
            if (p[0]+32,p[1]+57) not in G:del L[p]
            elif cloth:w=min(cloth,key=lambda w:(w[0]-p[0])**2+(w[1]-p[1])**2);L[p]=(L[w][0] if abs(c[1]/max(1,c[0])-s[1]/s[0])<.12 and sum(c)>.55*sum(s) else c,OWN,v)
        r["top",q,k]=t;r["legs",q,k]=L
    return n,b,r
def bits_(F):
    F=set(F);o=[]
    while F:
        t=[F.pop()]
        for p in t:
            for i in(-1,0,1):
                for j in(-1,0,1):
                    m=(p[0]+i,p[1]+j)
                    if m in F:F.remove(m);t.append(m)
        o.append(t)
    return o
def heads(R):
    """Everybody's face from in front, and the gangs' collars taken off their heads and put on their jackets, where the head is in each picture."""
    import faces
    D={(n,b):(o,T) for n,b,o,T in R};k="head","Standing",0;B={n:dict(D[n,False][0][k]) for n in("bruiser","punk")}
    for (n,b),(o,T) in D.items():
        if b:continue
        o[k]=faces.face(n,o[k])
        if n not in GANGS:continue
        old=o[k];o[k],C=faces.gang(n,old,B)
        if n not in("gangman","gangman2"):continue
        for (s,q,i),t in o.items():
            if s!="top" or q=="Lying" or (q,i) not in T:continue
            X,Y,Z=T[q,i][3:]
            #What was left of the old head.
            for p in [p for p,(c,g,v) in t.items() if (g==1 or c[0]>c[2]*1.6 and sum(c)>130) and any((p[0]-X+a,p[1]-Y+b) in old for a in(-1,0,1) for b in(-1,0,1)) and p[1]-Y<5]:del t[p]
            for (x,y),(c,v) in C.items():
                p=(x+X,y+Y);w=max(1,min(255,v+Z))
                if p not in t or w>=t[p][2]:t[p]=(c,OWN,w)
            for g in sorted(bits_(set(t)),key=len)[:-1]:
                if len(g)<3:
                    for p in g:del t[p]
    faces.hats(D)
def mended(R):
    from multiprocessing import Pool
    G=figures();D={(n,b):(o,T) for n,b,o,T in R};B={n:id(PEOPLE[n][0]) for n in PEOPLE};H=("head","Standing",0);Z={}
    for (n,b),(o,T) in D.items():
        if n in B:Z.setdefault((B[n],b),set()).update(p for p in o[H] if p[1]>=1)
    J=lambda:[(n,b,o,{f:T[f] for f in T if f[0] in GAITS},{(q,k):G[n,q,k,b] for q in GAITS for k in STEPS},Z[B[n],b]) for (n,b),(o,T) in D.items() if n in B]
    legs=lambda N:[(n,b,{f:v for f,v in o.items() if f[0] in("legs","top") and f[1] in GAITS},{f:T[f] for f in T if f[0] in GAITS},{(q,k):G[n,q,k,b] for q in GAITS for k in STEPS}) for (n,b),(o,T) in D.items() if n in N]
    with Pool(FEW) as p:
        for n,b,r in p.map(skirt,legs(SKIRTS),1)+p.map(hips,legs([n for n in PEOPLE if n not in SKIRTS and n not in BATHERS and PEOPLE[n][3] not in ONEPIECE]),2):D[n,b][0].update(r)
        W=[n for n in PEOPLE if n not in LEFT];C={n:c[0]>=.1*c[1] for n,b,c in p.map(bare_hands,legs(W),2) if not b}
        for n,b,r in p.map(arm,[a+(C.get(a[0],False),) for a in legs([n for n in PEOPLE if n not in GANGS]) if not(a[1] and a[0] in WHOLE)],1):D[n,b][0].update(r)
        for n,b,r in p.map(whole,[a for a in legs(WHOLE) if a[1]],1):D[n,b][0].update(r)
        for n,b,r in p.map(hands_,[a+(C[a[0]],a[0] in SKIRTS) for a in legs(W) if not(a[1] and a[0] in WHOLE)],2):D[n,b][0].update(r)
    small=lambda A:[(n,b,{f:o[f] for f in o if f[0]=="top" and f[1] in GAITS},T,F,z) for n,b,o,T,F,z in A]
    with Pool(FEW) as p:
        for n,b,r in p.map(trunk,[a for a in legs([n for n in PEOPLE if n not in BATHERS and PEOPLE[n][3] not in ONEPIECE or n in COATBACKS]) if not(a[1] and a[0] in WHOLE) and (a[1] or a[0] not in COATBACKS)],1):D[n,b][0].update(r)
        for n,b,r in p.map(same,[a for a in legs(PEOPLE) if a[:2] in SAME],1):D[n,b][0].update(r)
        for n,b,r in p.map(loose,legs(PEOPLE),2):D[n,b][0].update(r)
        for n,b,r in p.map(collars,small(J()),2):D[n,b][0].update(r)
        for (n,b),(o,T) in D.items():
            if n in B and not b and PEOPLE[n][2] in("house robe","t-shirt"):chest(n,o,T)
        M={}
        for n,b,d in p.map(deep,small(J()),2):
            m=M.setdefault((B[n],b),{})
            for q,v in d.items():m[q]=max(m.get(q,-999),v)
    for (n,b),(o,T) in D.items():
        if n in B:o[H]=hangs(o[H],b,M[B[n],b])
    return R
if __name__=="__main__":
    t=time.time();R=mended(pickle.load(open(sys.argv[1],"rb")));pickle.dump(R,open(sys.argv[2],"wb"));print("%.0fs"%(time.time()-t))
