"""Synthetic DBPF fixtures only. No game files or downloaded names distributed."""
import struct,zlib
from pathlib import Path
from string import ascii_uppercase
from sys import argv
NAMES=[[c+s for c in ascii_uppercase for s in endings]+['Quinn','Änne','Örn','Ümit']
       for endings in (('ron','lin','vin'),('ara','ela','ine'))]
NAMES[0].append('Xavier')
NAMES[1].append('Dahlia')
def dbpf(rows,stride=24):
 out=bytearray(96)
 entries=bytearray()
 for typ,group,i,data in rows:
  entries+=struct.pack('<III',typ,group,i)+bytes(stride-20)+struct.pack('<II',len(out),len(data))
  out+=data
 struct.pack_into('<4sII',out,0,b'DBPF',1,1)
 struct.pack_into('<IIII',out,32,7,len(rows),len(out),len(entries))
 struct.pack_into('<I',out,60,2 if stride==24 else 1)
 return bytes(out+entries)
def qfs(data):
 stream=bytearray(b'\x10\xfb'+len(data).to_bytes(3,'big'))
 while len(data)>=4:
  n=min(28,len(data)//4)
  stream.append(0xdf+n)
  stream+=data[:4*n]
  data=data[4*n:]
 stream+=bytes([0xfc+len(data)])+data
 return struct.pack('<I',len(stream)+4)+stream
def names(rows,compressed=False,stride=24,group=0xffffffff,pets=False):
 entries=[]
 for f,locales in enumerate(rows):
  if not locales:continue
  sex=b'Female' if f else b'Male'
  name=b'EP4 Pet Names - '+sex if pets else sex+b' first names'
  strings=[bytes([loc])+(s if type(s)==bytes else s.encode())+b'\0\0' for loc,pool in locales.items() for s in pool]
  data=name.ljust(64,b'\0')+struct.pack('<HH',65533,len(strings))+b''.join(strings)
  entries.append((0x53545223,group,(234 if pets else 150)+f,qfs(data) if compressed else data))
 return dbpf(entries,stride)
def png():
 # Generated solid color test pixels. The Windows icon decoder is mocked.
 def chunk(t,x):
  return struct.pack('>I',len(x))+t+x+struct.pack('>I',zlib.crc32(t+x))
 data=(b'\0'+bytes([20,99,200,255])*160)*26
 return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>2I5B',160,26,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(data))+chunk(b'IEND',b'')
def image_package(tga=False):
 if tga:
  im=struct.pack('<BBB9xHHBB',0,0,10,160,26,32,40)
  im+=(bytes([255,240,100,60,255])*32+bytes([191,240,100,60,255]))
 else:im=png()
 return dbpf([(0x856ddbac,0x499db772,0xca200480,qfs(im))])
STOCK=names([{1:['Gameboy','Gameonly'],4:['Timo','Till']},{1:['Gamegirl'],4:['Greta','Grete','grete','<bad>','  ',b'Le\xf6nie']}],True,20,0xffddaa00)
LIVE=names([{1:x} for x in NAMES])
OTHER=names([None,{1:['Primrose','Pia']}])
BAD=LIVE[:102]
PETS=[['Milo','Max','Mo','Mika','Finn','Oscar','Äksel'],['Mila','Mona','Mo','Mika','Luna','Nala','Özge']]
PET_LIST=names([{1:pool} for pool in PETS],True,pets=True)
PET_GAME=names([{1:['Spot','Buddy'],4:['Flocke','Fritz']},{1:['Poppy','Daisy'],4:['Flocke','Frieda']}],stride=20,pets=True)
PET_GIRLS=names([None,{1:['Pippa','Pearl']}],pets=True)
def backrefs():
 # Literal ABCD followed by short, medium and long copies at offset 4.
 stream=b'\x10\xfb\0\0\x14\xe0ABCD\x04\x03\x80\x00\x03\xc0\x00\x03\x03\xfc'
 broken=b'\x10\xfb\0\0\x0a\x04\x33\xfc'
 return dbpf([(1,2,3,stream),(1,2,4,broken)])
if __name__=='__main__':
 path=Path(argv[1]);path.mkdir(exist_ok=True,parents=True)
 for name,content in [('test',LIVE),('stock',STOCK),('icons',image_package()),('pets',PET_LIST),('animalgame',PET_GAME),('one',OTHER),('refs',backrefs())]:
  (path/(name+'.package')).write_bytes(content)
