from gamecheck import *
import sys
S=rgb(SK[1]);H=rgb(HR[1]);r=[]
for n in sys.argv[1:]:
    f=[(q,0) for q in STILLS if q=="Lying" or LEGS_(q,1)==(q,0)]+[(q,k) for q in("Walking","Running") for k in range(1,9)]
    for b in(False,True):r.append([game(n,n,n,q,b,k,S,H) for q,k in f])
sheet(r,"pale.png",2,52,62,8,2)
