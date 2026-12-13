"""Build the original Arcwake window icon with no runtime assets."""
import struct
from pathlib import Path

def image(n):
    pixels = bytearray()
    for y in reversed(range(n)):
        for x in range(n):
            u, v = (x+.5)*64/n-32, (y+.5)*64/n-32
            a = 255 if max(0,abs(u)-19)**2 + max(0,abs(v)-19)**2 < 13**2 else 0
            color = (19,23,57)
            if -21 < v < 18:
                s = (v+21)/39
                if -24*s-1 < u < -11*s+2 or 11*s+1 < u < 22*s+2:
                    color=(58,254,238)
                if 3 < v and abs(u)<(v-3)*.49:
                    color=(244,255,255)
            pixels.extend((*color[::-1],a))
    return struct.pack('<IIIHHIIIIII',40,n,2*n,1,32,0,len(pixels),0,0,0,0)+pixels+bytes(n*n//8)

sizes=[16,32,64,128]
offset=6+16*len(sizes)
directory=struct.pack('<HHH',0,1,len(sizes))
data=bytearray()
for n in sizes:
    b=image(n)
    directory+=struct.pack('<BBBBHHII',n,n,0,0,1,32,len(b),offset)
    data+=b
    offset+=len(b)
Path('src/icon.ico').write_bytes(directory+data)
