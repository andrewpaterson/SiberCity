from crowd import *
from pixels import crop
def job(n):
    page=[[(0,0,0,0)]*128 for _ in range(64)]
    for i,b in enumerate((False,True)):
        px,l,u=crop(person(n,*pose("Standing"),b))
        for (x,y),c in px.items():
            if 0<=x<64 and 0<=y<64:page[y][x+i*64]=tuple(c)+(255,)
    writea("guides/pair %s x.png"%n,page)
if __name__=="__main__":
    from multiprocessing import Pool
    with Pool(12) as p:p.map(job,list(PEOPLE))
