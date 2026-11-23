"""Rebuild the small original transparent map glyph; standard library only."""
from pathlib import Path
import struct
import zlib
root=Path(__file__).resolve().parents[2]
path=root/'client/Data Files/textures/btwquest/objective.png'
path.parent.mkdir(parents=True,exist_ok=True)
rows=[]
for y in range(16):
    row=bytearray([0])
    for x in range(16):
        d=abs(x-7.5)+abs(y-7.5)
        row.extend((0,0,0,0)if d>7 else(55,32,12,230)if d>5 else(219,177,99,255)if d>2 else(255,242,202,255))
    rows.append(row)
def chunk(tag,data):return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data)&0xffffffff)
path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',16,16,8,6,0,0,0))+
                 chunk(b'IDAT',zlib.compress(b''.join(rows)))+chunk(b'IEND',b''))
print(path)

# Local overhead glyphs use the same transparent PNG writer and fixed palette.
def head_icon(name,glyph,colour):
    pixels=set()
    if glyph:
        for gy,row in enumerate(glyph):
            for gx,bit in enumerate(row):
                if bit=='1':
                    for dy in range(2):
                        for dx in range(2):pixels.add((5+gx*2+dx,3+gy*2+dy))
    output=[]
    for y in range(24):
        row=bytearray([0])
        for x in range(20):
            if glyph:
                value=(*colour,255)if(x,y)in pixels else(43,31,20,235)if any((x+dx,y+dy)in pixels for dx,dy in[(-1,0),(1,0),(0,-1),(0,1)])else(0,0,0,0)
            else:
                distance=abs(x-9.5)+abs(y-10.5)
                value=(0,0,0,0)if distance>8 else(24,42,59,235)if distance>6 else(*colour,255)if distance>3 else(224,244,255,255)
            row.extend(value)
        output.append(row)
    target=path.parent/name
    target.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',20,24,8,6,0,0,0))+
                       chunk(b'IDAT',zlib.compress(b''.join(output)))+chunk(b'IEND',b''))
    print(target)

head_icon('giver_hint.png',['01110','11011','00011','00110','00100','00000','00100'],(186,169,130))
head_icon('giver_available.png',['00100','00100','00100','00100','00100','00000','00100'],(245,201,102))
head_icon('giver_active.png',None,(109,180,237))
