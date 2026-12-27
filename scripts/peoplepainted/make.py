# make.py [person...]: everything from the paintings to the game: the poses, the walks, the parts, the sheets and the tables.  Ten minutes for everyone.
import sys,subprocess,time
from sheet import *
from crowd import PEOPLE
if __name__=="__main__":
    who=sys.argv[1:];t=time.time()
    fix=lambda f,N:[[f]+[n for n in who or N if n in N]] if not who or set(who)&set(N) else []
    for a in(["cutout.py"]+(who or list(PEOPLE)),["walks.py"]+who,["runs.py"]+who,["runs.py","walk"]+who,["runs.py","walk","front"]+who,*fix("trousers.py",("scavenger","loader","drifter","child")),*fix("seam.py",("executive",)),["allparts.py","first"]+who,["allparts.py","rest"]+who,["allparts.py","cut"]+who,["gameparts.py"],["gamesheets.py"]):
        print(" ".join(a[:3]),flush=True)
        if subprocess.run([sys.executable]+a).returncode:sys.exit(1)
    print("%.0fs"%(time.time()-t))
