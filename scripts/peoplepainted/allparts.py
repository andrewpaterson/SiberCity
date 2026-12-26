# allparts.py [first|rest|cut] [person...]: everybody's models drawn, then everybody cut: cut.pickle has {(person, pose, back, frame): (parts, sway, where the head is)}, frame 0 for the still poses.
import sys,time
from mixwalk import *
Q=[q for q,_,_ in PP.POSES if q not in("Walking","Running","Lying")]
A=[(n,q,k,b) for n in PEOPLE for q in("Walking","Running") for k in range(1,9) for b in(False,True)]
B=[(n,q,0,b) for n in PEOPLE for q in Q+["Lying"] for b in(False,True)]
def draw1(a):n,q,k,b=a;model(n,q,max(0,k-1),b)
def one(a):
    n,q,k,b=a
    if k:return (n,q,b,k),frame((n,q,b,k))[1]
    return (n,q,b,0),(still((n,q,b))[1],(0,0),joint(n,q,0,b))
if __name__=="__main__":
    from multiprocessing import Pool
    t=time.time();w=sys.argv[1];W=sys.argv[2:] or list(PEOPLE);A=[a for a in A if a[0] in W];B=[a for a in B if a[0] in W]
    with Pool(12) as p:
        if w=="first":p.map(draw1,[a for a in B if a[1] in("Standing","Sitting")]+A,2)
        if w=="rest":p.map(draw1,B,2)
        if w=="cut":
            C=pickle.load(open("made/cut.pickle","rb")) if sys.argv[2:] else {}
            C.update(p.map(one,A+[a for a in B if a[1]!="Lying"],4));pickle.dump(C,open("made/cut.pickle","wb"))
    print(w,"%.0fs"%(time.time()-t),len(os.listdir("made/parts")))
