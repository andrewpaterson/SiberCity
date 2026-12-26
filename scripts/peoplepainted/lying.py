# g/lie <person> x.png: 128 by 128, their standing pictures above and them lying below, on their back, seen from each side.  g/lies.txt has how far each was moved.
from posesheet import *
def fit2(px):
    xs=[x for x,y in px];ys=[y for x,y in px];l=(min(xs)+max(xs)+1)//2-32;u=(min(ys)+max(ys)+1)//2-32;return {(x-l,y-u):c for (x,y),c in px.items()},l,u
def job(n):
    page=[[(0,0,0,0)]*128 for _ in range(128)];o=[]
    for b in(False,True):
        for (x,y),c in fit2(painted(n,b))[0].items():
            if 0<=x<64 and 0<=y<64:page[y][x+64*b]=c+(255,)
        w=list(PEOPLE[n]);w[5]=None;w[13]=tuple(i for i in w[13] if i not in("bag","back box"));PEOPLE["lying"]=tuple(w);HEADOF["lying"]=HEADOF.get(n,n)      #Without what's on their back.
        px,l,u=fit2(person("lying",*pose("Lying"),b));o.append("%s,%s,%d,%d"%(n,"back" if b else "front",l,u))
        for (x,y),c in px.items():
            if 0<=x<64 and 0<=y<64:page[y+64][x+64*b]=tuple(c)+(255,)
    writea("guides/lie %s x.png"%n,page);return o
if __name__=="__main__":
    from multiprocessing import Pool
    with Pool(12) as p:r=p.map(job,sys.argv[1:],1)
    note("guides/lies.txt",[l for o in r for l in o])
    N=(sys.argv[1:]*2)[:6]
    sheet([[grid("guides/lie %s x.png"%n) for n in N[:3]],[grid("guides/lie %s x.png"%n) for n in N[3:]]],"lies.png",3,128,128,0,0,(120,120,130,255))
