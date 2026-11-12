import sys
def rec(t,addr,data):
    b=bytes([len(data),(addr>>8)&255,addr&255,t])+data
    return ':'+(b+bytes([(-sum(b))&255])).hex()
secs=[(0x1D00A180,'gen_exc.bin'),(0x1D00B970,'reset.bin'),(0x1D00BA00,'text.bin')]
out=[];hi=None
for a,f in secs:
    d=open(f,'rb').read()
    while len(d)%4: d+=b'\0'
    for i in range(0,len(d),16):
        aa=a+i
        if aa>>16!=hi:
            hi=aa>>16; out.append(rec(4,0,bytes([hi>>8,hi&255])))
        out.append(rec(0,aa&0xffff,d[i:i+16]))
orig=open(sys.argv[1]).read().splitlines(); inb=False
for l in orig:
    if l.startswith(':02000004'): inb = l[9:13].upper()=='1FC0'
    if inb and not l.startswith(':00000001'): out.append(l)
out.append(':00000001FF')
open('image.hex','w').write('\n'.join(out)+'\n')
print(len(out))
