# Reads and writes 8 bit PNGs with nothing but Python: rows of (r, g, b, a).
import zlib,struct
def reada(p):
    d=open(p,'rb').read();i=8;z=b''
    while i<len(d):
        n,=struct.unpack('>I',d[i:i+4]);t=d[i+4:i+8];b=d[i+8:i+8+n];i+=12+n
        if t==b'IHDR':w,h,bd,ct=struct.unpack('>IIBB',b[:10])
        if t==b'IDAT':z+=b
    assert ct in(2,6) and bd==8,(ct,bd); z=zlib.decompress(z);c=4 if ct==6 else 3;s=w*c;o=[];pr=bytearray(s);k=0
    for y in range(h):
        f=z[k];r=bytearray(z[k+1:k+1+s]);k+=1+s
        for x in range(s):
            A=r[x-c] if x>=c else 0;B=pr[x];C=pr[x-c] if x>=c else 0
            if f==1:r[x]=(r[x]+A)&255
            elif f==2:r[x]=(r[x]+B)&255
            elif f==3:r[x]=(r[x]+(A+B)//2)&255
            elif f==4:
                q=A+B-C;e=min((abs(q-A),0,A),(abs(q-B),1,B),(abs(q-C),2,C))[2];r[x]=(r[x]+e)&255
        pr=r;o.append([tuple(r[x*c:x*c+c])+((255,) if c==3 else ()) for x in range(w)])
    return o
def writea(p,o):
    raw=b''.join(b'\0'+b''.join(bytes(q) for q in r) for r in o);f=lambda t,b:struct.pack('>I',len(b))+t+b+struct.pack('>I',zlib.crc32(t+b))
    open(p,'wb').write(b'\x89PNG\r\n\x1a\n'+f(b'IHDR',struct.pack('>IIBBBBB',len(o[0]),len(o),8,6,0,0,0))+f(b'IDAT',zlib.compress(raw,9))+f(b'IEND',b''))
