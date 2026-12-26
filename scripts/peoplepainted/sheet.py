# Lays people out: sheet(rows, path, scale) with rows of {(x,y): colour} pictures, feet at (32,57) of 64x64.
import os,sys
HERE=os.path.dirname(os.path.abspath(__file__));P=os.path.dirname(HERE).replace("\\","/")+"/"
os.chdir(HERE);os.makedirs("made",exist_ok=True)
sys.dont_write_bytecode=True
sys.path[:0]=[P+"peoplemodels",P+"propmodels"]
from png import reada,writea
BG=(16,24,28,255)
def sheet(rows,path,scale=4,w=44,h=62,ox=10,oy=0,bg=BG):
    """Into the folder made, unless path has a folder of its own."""
    path=path if "/" in path else "made/"+path
    n=max(len(r) for r in rows); page=[[bg]*(n*w) for _ in range(len(rows)*h)]
    for j,r in enumerate(rows):
        for i,p in enumerate(r):
            for (x,y),c in (p or {}).items():
                X,Y=x-ox,y-oy
                if 0<=X<w and 0<=Y<h: page[j*h+Y][i*w+X]=tuple(c[:3])+(255,)
    big=[]
    for row in page:
        R=[c for c in row for _ in range(scale)]
        big+= [R]*scale
    writea(path,big)
