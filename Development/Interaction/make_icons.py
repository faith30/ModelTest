import struct,zlib,pathlib
root=pathlib.Path(__file__).resolve().parent
for name in ['Rock','Pine']:
 rows=[]
 for y in range(128):
  row=bytearray()
  for x in range(128):
   c=(0,0,0,0)
   if name=='Rock':
    if 25<=y<=105 and 18+abs(y-66)//3<=x<=110-abs(y-66)//4:c=(124+int(x/4),153+int(x/5),180+int(x/6),255)
    if 45<y<75 and 40<x<80:c=(190,211,226,255)
   else:
    if 54<x<73 and 80<y<116:c=(139,98,60,255)
    if any(yt<y<yt+42 and abs(x-64)<(y-yt)*0.8 for yt in [10,30,52]):c=(55,181-int(y/2),102,255)
   row.extend(c)
  rows.append(b'\x00'+row)
 def chunk(t,d):return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
 data=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',128,128,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(rows)))+chunk(b'IEND',b'')
 (root/('Icon_'+name+'.png')).write_bytes(data)
