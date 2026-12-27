# gamecheck.py: people put together from game.pickle as the game does it, beside crowdmix's, and in other skins and hair.
from gameparts import *
from crowdmix import *
R=pickle.load(open(os.environ.get("PARTS","made/game.pickle"),"rb"));P={(n,b,t,q,k):px for n,b,o,T in R for (t,q,k),px in o.items()};J={(n,b):T for n,b,o,T in R}
SK=[0xe0a884,0xf0bc98,0xc89a78,0xb07c58,0x8a5a40,0x6e4634,0xd8a07c,0x9c6a4c];HR=[0x2a2624,0x4a3022,0x1c1a1e,0x6a4c34,0x80542c,0x6e2824,0x9a3a5a,0x3a6a70,0x8a8680]
rgb=lambda v:(v>>16,v>>8&255,v&255)
LEGS_=lambda q,k:("Running",k) if q.startswith("Running") else ("Walking",k) if q.startswith(("Walking","Dawdling")) else (q,0)
def game(i,t,l,q,b,k=0,skin=None,hair=None,line=True):
    l=t if t in ONE else l;lq=LEGS_(q,k);tq=(q,k) if q in("Walking","Running") else (q,0);S=skin or SKIN[PEOPLE[i][11]];o={};lie=("Lying",0) if q=="Lying" else ("Standing",0)
    a=J[l,b][lq];c=J[t,b][tq]
    for w,s,f,(X,Y,Z) in((l,"legs",lq,(0,0,0)),(t,"pack",tq,a[:3]),(t,"top",tq,a[:3]),(i,"head",lie,(a[0]+c[3],a[1]+c[4],a[2]+c[5]))):
        for (x,y),(col,g,n) in P.get((w,b,s)+f,{}).items():
            if g!=OWN:
                T=S if g==FLESH_ else hair
                if T:m=percent(w,s,g,col);col=tuple(min(255,v*m//100) for v in T)
            p=(x+X+32,y+Y+57)
            if p not in o or n+Z>=o[p][1]:o[p]=(col,n+Z)
    r={p:v[0] for p,v in o.items()}
    if line:
        for x,y in o:
            for p in((x-1,y),(x+1,y),(x,y+1),(x,y-1)):r.setdefault(p,OUTLINE)
    return r
if __name__=="__main__":
    C=pickle.load(open("made/cut.pickle","rb"));G=random.Random(3);bad={}
    for g in("men","women","children"):
        for i,t,l in several(g,6,G):
            for q in STILLS+["Walking","Running"]:
                if q=="Lying":continue
                for b in(False,True):
                    for k in([0] if q in STILLS else range(1,9)):
                        if q in STILLS and LEGS_(q,1)!=(q,0):continue
                        u=put(C,i,t,l,q,b,k);v=game(i,t,l,q,b,k);d=sum(far(u.get(p,(255,0,255)),v.get(p,(255,0,255)))>40 for p in set(u)|set(v))
                        e=bad.setdefault(q,[0,0,0,None]);e[0]+=d;e[1]+=len(u)
                        if d>e[2]:e[2]=d;e[3]=(i,t,l,b,k)
    for q,e in bad.items():print("%-22s %.2f%% worst %d %s"%(q,100*e[0]/e[1],e[2],e[3]))
    W=[n for n in PEOPLE]
    sheet([[put(C,*e[3][:3],q,*e[3][3:]) for q,e in bad.items()],[game(*e[3][:3],q,*e[3][3:]) for q,e in bad.items()]],"game worst.png",4,40,62,12,2)
    sheet([[game(n,n,n,"Lying",b) for n in W[z:z+11]] for z in(0,11) for b in(False,True)],"game lying.png",3,60,50,2,20)
    sheet([[game(n,n,n,"Standing",False,0) for n in W]]+[[game(n,n,n,"Standing",False,0,rgb(SK[s]),rgb(HR[h])) for n in W] for s,h in((0,1),(1,4),(3,2),(5,0),(6,5),(2,8),(4,6))],"game skins.png",3,30,60,18,2)
