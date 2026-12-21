"""Run the supplied 32-bit UC naming path and release plugin in Unicorn.
Usage: python tests/test_asi.py path/to/Sims2EP9RPC.exe [path/to/Sims2EP9.exe]
Only reads the supplied game image. OS drawing, the neighbourhood, resource
loader and other services are stand-ins. This is not a live game test.
"""
import json
from pathlib import Path
import pefile,struct,hashlib,sys
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EIP,UC_X86_REG_ESP
ROOT=Path(__file__).resolve().parents[1]
ASI=ROOT/'MishkaMidsummer_BabyNameDice_UC.asi'
from fixtures import NAMES,LIVE,STOCK,BAD,OTHER,image_package,png,names as name_fixture
from fixtures import PETS,PET_LIST,PET_GAME,PET_GIRLS
import os
DOCS=r'C:\Users\Test\Documents'
DOWN=DOCS+r'\EA Games\The Sims™ 2 Ultimate Collection\Downloads'
GAME=r'C:\Games\UC\Fun with Pets\SP9'
LOCAL=DOWN+r'\Namen\Live.package'
VANILLA=GAME+r'\TSData\Res\Text\Live.package'
UI=r'C:\Games\UC\Double Deluxe\Base\TSData\Res\UI\UI.package'
CUSTOM=DOWN+r'\Wunschliste.package'
WRONG=DOWN+r'\NoNames.package'
BASE,STACK,MEM,STUB=0x400000,0x21000000,0x22000000,0x23000000
SLOT=0x11ded90
GEN=0x121e844
def pk(v):return struct.pack('<I',v&0xffffffff)
def words(*v):return b''.join(map(pk,v))
class Machine:
 def __init__(self,img,dll):
  self.u=u=Uc(UC_ARCH_X86,UC_MODE_32)
  u.mem_map(0,0x1000);self.w(0,0xffffffff)
  u.mem_map(BASE,0x10d0000);u.mem_write(BASE,img[:0x10d0000])
  u.mem_map(0x1eb9000,0x3000)
  u.mem_write(0x1eb9000,img[0x1ab9000:0x1abc000])
  u.mem_map(STACK,0x80000);u.mem_map(MEM,0x100000);u.mem_map(STUB,0x10000)
  u.mem_map(0x25000000,0x2000000)
  self.infile=None;self.attempts=[];self.config={};self.icon=0;self.frames=[];self.allocs=set()
  self.files={VANILLA:STOCK,LOCAL:LIVE,CUSTOM:OTHER,WRONG:BAD}
  self.folders={DOWN+r'\*':('Namen',True),DOWN+r'\Namen\*':('Live.package',False)}
  d=pefile.PE(str(ASI))
  if d.OPTIONAL_HEADER.ImageBase!=dll:d.relocate_image(dll)
  self.dll=dll
  self.install=dll+next(x.address for x in d.DIRECTORY_ENTRY_EXPORT.symbols if x.name==b'install_baby_names')
  u.mem_map(dll,d.OPTIONAL_HEADER.SizeOfImage);u.mem_write(dll,d.get_memory_mapped_image())
  self.stubs={};self.next=STUB+0x100
  self.service=MEM+0x1000;self.mgr=MEM+0x2000;self.info=MEM+0x3000
  self.root=MEM+0x4000;self.loader=MEM+0x5000;self.attach=MEM+0x6000
  self.pet=None;self.slots=None;self.ids=None;self.parent_sexes=[0,1];self.fail_surname=None;self.lost=set()
  self.last_names=['Summer']*4+['Winter','Summer'];self.multi=None
  self.generated=[];self.gen_result=1
  self.person=MEM+0x7000;self.sim=MEM+0xb000;self.panel=MEM+0xf000
  self.ed=MEM+0x20000;self.win=MEM+0x24000;self.controller=MEM+0x30000
  self.registry=None;self.opened=False;self.queries=0;self.expect_de=None
  self.lang=MEM+0x32000;self.w(0x14ac40c,self.lang);self.w(self.lang,0x12e2070)
  self.dpi=96;self.preview=None;self.cursor=-2;self.kind="human";self.active_sim=True;self.allowed=True;self.logs=[];self.prot=[]
  for desc in d.DIRECTORY_ENTRY_IMPORT:
   for imp in desc.imports:self.w(imp.address,self.stub(imp.name.decode()))
  u.hook_add(UC_HOOK_CODE,self.pause,begin=STUB,end=STUB+0xffff)
  for va,name in [(0x7f4ac0,'generate'),(0x40d31b,'stringfind'),(0x408052,'copystr'),(0x40e008,'trimstr'),(0x40fab6,'eventdelete'),
                  (0x799a38,'getpause'),(0xec1d3f,'getdispatcher'),(0xcdce60,'modalclose'),
                  (0x427a4a,'getwm'),(0x48fc1b,'gettimer'),(0x48fc40,'freetimer'),(0x5cf36c,'toggleok'),(0x799a0d,'getservice'),(0xcde1b0,'loadroot'),(0x7c0de0,'person'),
                  (0x40e923,'allocate'),(0x40e934,'deallocate'),(0x7c10e0,'servo'),
                  (0x7c1b50,'servo'),(0x7c1120,'other')]:
   self.stubs[va]=name;u.hook_add(UC_HOOK_CODE,self.pause,begin=va,end=va)
  def observe(u,pc,size,user):
   if pc==0x493398:self.stock+=1
   elif pc==0x494151:self.setters+=1
   elif pc==0x493fca:self.validations+=1
  for va in (0x493398,0x494151,0x493fca):
   u.hook_add(UC_HOOK_CODE,observe,begin=va,end=va)
  self.profiles=MEM+0x29000
  self.dispatcher=MEM+0x90000
  self.obj(self.dispatcher,{0xc:'postevent'})
  self.obj(self.service,{0x28:'getmgr',0x68:'getmgr',0x3c:'getmgr',0x48:'pause',0x4c:'resume'})
  self.wm=MEM+0x91000
  self.obj(self.wm,{8:'release',0xc:'parent',0xa8:'stockloop'})
  self.obj(self.mgr,{0x40:'getperson',0xac:'person1',0x24:'getactive'})
  self.obj(self.info,{0x4c:'temp',0x30:'init',0x418:'setupstring',0xc:'type',0xbc:'who'})
  self.obj(self.root,{0:'query',4:'addref',0x2c:'parent',0x9c:'unusedchild',0xb4:'subpanel',0x14c:'setflags',0xf8:'setsize',0x14:'shutdown',0x150:'rootvisible'})
  self.obj(self.loader,{8:'release',0x20:'getroot',0x24:'loadflags'})
  self.obj(self.attach,{8:'release',0x1c:'attach'})
  for i in range(4):
   self.obj(self.person+0x1000*i,{0x28:'sim',0x40:'pd',0x5c:'pet',0x4c:'species',0xb8:'pet',0x20:'activeinfo',0xe4:'otherid'})
   self.obj(self.sim+0x1000*i,{0xd8:'profile',0x70:'nid',0x60:'simlabel',0x24:'setlabel',0x10:'info',0x10c:'key',0xc:'simrefresh'})
   self.obj(self.profiles+0x1000*i,{0x30:'setsurname',0x1c:'getsurname',0x14:'getname',0x2c:'setname',0x10:'associate'})
   self.obj(self.ed+0x1000*i,{0x14:'window',0x144:'select',0x148:'editflags'})
   self.obj(self.win+0x1000*i,{0x168:'writefield',0x164:'caption'})
  for i in range(2):
   off=0x90000+0x1000*i
   self.obj(self.person+off,{0x28:'sim',0x40:'pd'})
   self.obj(self.sim+off,{0xd8:'profile'})
   self.obj(self.profiles+off,{0x1c:'getsurname'})
  for i in range(15):self.obj(self.panel+i*0x1000,{8:'releasepanel',0xb4:'control',0x150:'visible',0xc4:'width',0xc8:'height',0x9c:'unusedchild'})
 def stub(self,name):
  v=self.next;self.next+=8;self.stubs[v]=name
  self.u.mem_write(v,b'\xcc');return v
 def obj(self,ptr,handles):
  self.w(ptr,ptr+0x100)
  for k,v in handles.items():self.w(ptr+0x100+k,self.stub(v))
 def pause(self,u,pc,size,user):u.emu_stop()
 def m(self,a,n):return bytes(self.u.mem_read(a,n))
 def w(self,a,v):self.u.mem_write(a,pk(v))
 def r(self,a):return int.from_bytes(self.m(a,4),'little')
 def txt(self,a):return self.m(a,320).split(b'\0')[0].decode()
 def wide(self,a):
  data=self.m(a,256)
  return data.decode('utf-16le',errors='replace').split('\0')[0]
 def call(self,fn,ecx=0,args=()):
  u=self.u;context=u.context_save()
  sp=u.reg_read(UC_X86_REG_ESP) or STACK+0x78000
  sp=(sp-0x200)&~15
  u.mem_write(sp,words(STUB,*args));u.reg_write(UC_X86_REG_ESP,sp);u.reg_write(UC_X86_REG_ECX,ecx)
  for k in range(3000):
   try:u.emu_start(fn,STUB,count=120000000)
   except Exception as e:
    print('Failure at %08X, ESP %08X'%(u.reg_read(UC_X86_REG_EIP),u.reg_read(UC_X86_REG_ESP)));raise
   fn=u.reg_read(UC_X86_REG_EIP)
   if fn==STUB:break
   esp=u.reg_read(UC_X86_REG_ESP)
   vals=struct.unpack('<16I',self.m(esp+4,64))
   if fn not in self.stubs:raise ValueError(('unknown pc',hex(fn)))
   entry=self.stubs[fn]
   n,rv=self.handle(entry,u.reg_read(UC_X86_REG_ECX),vals)
   fn=self.r(esp)
   u.reg_write(UC_X86_REG_EAX,rv&0xffffffff)
   u.reg_write(UC_X86_REG_ESP,esp+4+n*4)
  else:raise AssertionError('step limit')
  rv=u.reg_read(UC_X86_REG_EAX)
  assert u.reg_read(UC_X86_REG_ESP)==sp+4+4*len(args),hex(u.reg_read(UC_X86_REG_ESP))
  u.context_restore(context);return rv
 def wtext(self,ptr,text):
  self.u.mem_write(ptr,(text+'\0').encode('utf-16le'))
 def handle(self,op,c,a):
  if op=='PostMessageW':
   assert a[:2]==(777,0x802a)
   self.queued=(a[0],a[1],a[2],a[3]);return 4,1
  if op=='RegOpenKeyExW':
   assert a[0]==0x80000002 and a[2:4]==(0,0x201) and not self.opened
   assert self.wide(a[1])==r'SOFTWARE\EA GAMES\The Sims 2 Fun with Pets Collection\1.0'
   self.queries+=1
   if self.registry is None:return 5,2
   self.opened=True;self.w(a[4],0x1055);return 5,0
  if op=='RegQueryValueExW':
   assert self.opened and a[0]==0x1055 and self.wide(a[1])=='Language' and not a[2] and self.r(a[5])==4
   typ,value=self.registry
   self.w(a[3],typ);self.w(a[4],value);self.w(a[5],4)
   return 6,0
  if op=='RegCloseKey':
   assert self.opened and a[0]==0x1055
   self.opened=False;return 1,0
  if op=='TrackMouseEvent':return 1,1
  if op=='DefSubclassProc':return 4,1
  if op=='GetFocus':return 0,getattr(self,'focus',0)
  if op in ('malloc','calloc'):
   n=a[0]*(a[1] if op=='calloc' else 1)
   assert n<13000000
   ptr=self.heap;self.heap+=(n+15)&~15
   assert self.heap<=0x27000000
   if op=='calloc':self.u.mem_write(ptr,bytes(n))
   self.allocs.add(ptr)
   return 0,ptr
  if op=='free':
   if a[0]:self.allocs.remove(a[0])
   return 0,0
  if op in ('memcpy','memmove','memset'):
   self.u.mem_write(a[0],self.m(a[1],a[2]) if op!='memset' else bytes([a[1]&255])*a[2]);return 0,a[0]
  if op=='GetModuleHandleExW':
   assert a[0]==5 and self.dll<=a[1]<self.dll+0x200000
   self.w(a[2],self.dll);return 3,1
  if op=='GetModuleFileNameW':
   assert a[0] in (0,self.dll)
   name=GAME+('\\TSBin\\mods\\'+ASI.name if a[0] else r'\TSBin\Sims2EP9RPC.exe')
   self.wtext(a[1],name);return 3,len(name)
  if op=='GetPrivateProfileStringW':
   section,key=self.wide(a[0]),self.wide(a[1])
   assert section==('UI' if key=='Theme' else 'BabyNameDice')
   assert self.wide(a[5])==GAME+'\\TSBin\\mods\\'+ASI.with_suffix('.ini').name
   val=self.config.get(key,self.wide(a[2]))[:a[4]-1]
   self.wtext(a[3],val);return 6,len(val)
  if op=='GetCommandLineW':return 0,0
  if op=='CommandLineToArgvW':return 2,0
  if op=='SHGetFolderPathW':self.wtext(a[4],DOCS);return 5,0
  if op=='GetFileAttributesW':return 1,16 if self.wide(a[0])==DOWN else -1
  if op=='FindFirstFileW':
   mask=self.wide(a[0])
   if mask not in self.folders:return 2,-1
   name,isdir=self.folders[mask]
   self.w(a[1],16 if isdir else 32)
   self.wtext(a[1]+44,name);return 2,21+int(isdir)
  if op=='FindNextFileW':return 2,0
  if op=='FindClose':return 1,1
  if op=='GetOpenFileNameW':
   if not self.browse:return 1,0
   self.wtext(self.r(a[0]+28),self.browse);return 1,1
  if op=='CreateFileW' and a[1]!=4:
   assert a[1]==0x80000000 and a[4]==3
   name=self.wide(a[0]);self.attempts.append(name)
   if name not in self.files:return 7,-1
   assert self.infile is None
   self.infile=self.files[name]
   return 7,161
  if op=='CloseHandle' and a[0]==161:
   self.infile=None;return 1,1
  if op=='GetFileSizeEx':
   self.u.mem_write(a[1],words(len(self.infile),0));return 2,1
  if op=='SetFilePointerEx':
   assert a[2:5]==(0,0,0);self.offset=a[1];return 5,1
  if op=='ReadFile':
   data=self.infile[self.offset:self.offset+a[2]]
   assert len(data)==a[2]
   self.u.mem_write(a[1],data);self.w(a[3],len(data));return 5,1
  if op=='CreateIconFromResourceEx':
   assert a[4:6]==(160,26) and a[2:4]==(1,0x30000)
   if self.m(a[0],4)==b'\x89PNG':assert self.m(a[0],a[1])==png()
   else:assert self.r(a[0])==40 and self.r(a[0]+8)==52 and self.m(a[0]+40,4)==bytes([240,100,60,255])
   self.icon+=1;return 7,876
  if op=='SaveDC':return 1,1
  if op=='RestoreDC':return 2,1
  if op=='IntersectClipRect':self.clip=a[1:5];return 5,2
  if op=='DrawIconEx':
   assert a[3]==876 and a[4]==4*(self.clip[2]-self.clip[0]) and a[5]==self.clip[3]-self.clip[1]
   left=struct.unpack('<i',pk(a[1]))[0]
   frame=(self.clip[0]-left)//(self.clip[2]-self.clip[0])
   self.frames.append(frame)
   self.record(['dice',self.adj(self.clip),frame])
   return 9,1
  if op=='DestroyIcon':self.icon-=1;return 1,1
  if op=='IsCharAlphaW':return 1,int(chr(a[0]&0xffff).isalpha())
  if op=='strcmp':return 0,int(self.txt(a[0])!=self.txt(a[1]))
  if op=='strlen':return 0,len(self.txt(a[0]).encode())
  if op=='strncmp':return 0,int(self.m(a[0],a[2]).split(b'\0')[0]!=self.m(a[1],a[2]).split(b'\0')[0])
  if op=='SetFocus':self.focus=a[0];return 1,1
  if op=='EnableWindow':self.enabled[a[0]]=a[1];return 2,1
  if op=='generate':
   self.generated.append((c,*a[:6]))
   return 6,self.gen_result
  if op=='MultiByteToWideChar':
   assert a[0]==65001 and a[1]==8 and a[3]==0xffffffff
   data=self.txt(a[2])
   if len(data)+1>a[5]:return 6,0
   self.wtext(a[4],data);return 6,len(data)+1
  if op=='WideCharToMultiByte':
   assert a[0]==65001 and a[1]==128 and a[3]==0xffffffff
   data=self.wide(a[2]).encode('utf-8')+b'\0'
   if self.bad_encoding or len(data)>a[5]:return 8,0
   self.u.mem_write(a[4],data);return 8,len(data)
  if op=='stringfind':
   return 3,self.txt(self.r(c)).encode().find(self.txt(a[0]).encode()[:a[2]],a[1])
  if op=='copystr':
   self.setstr(c,self.txt(self.r(a[0]+4)));return 1,c
  if op=='trimstr':
   v=self.txt(self.r(c+4));assert v==v.strip()
   return 0,c
  if op=='getwm':self.w(c,self.wm);return 0,c
  if op=='gettimer':self.w(c,0);return 0,c
  if op=='rootvisible':self.visible+=1;return 1,1
  if op=='stockloop':self.native+=1;return 1,1
  if op=='modalclose':self.closemsg+=1;return 0,1
  if op=='shutdown':
   self.shutdown+=1
   assert c==self.root
   return 0,1
  if op=='profile':
   if self.kind=='noprofile':return 0,0
   if self.kind=='sharedprofile':return 0,self.profiles
   return 0,self.profiles+c-self.sim
  if op in ('getsurname','setsurname'):
   slot=(c-self.profiles)//0x1000
   if slot>=0x90:slot=slot-0x90+4
   if op=='getsurname':
    if slot>=4:self.parent_reads.append(slot)
    self.setstr(a[0],self.last_names[slot])
    return 1,1
   assert self.r(a[0])==0x12f46f0 and self.r(self.controller+0x78)==1
   assert slot<4 and not self.names and not self.events
   val=self.txt(self.r(a[0]+4))
   if self.fail_surname==slot:return 1,0
   self.last_writes.append((slot,val))
   self.last_names[slot]=val
   return 1,1
  if op in ('getname','simlabel'):
   self.setstr(a[0],{'getname':'Whiskers' if self.pet=='older' else 'Baby','simlabel':'Sim'}[op])
   return 1,1
  if op=='setname':
   slot=(c-self.profiles)//0x1000
   assert self.r(a[0])==0x12f46f0 and self.r(self.controller+0x78)==1
   assert self.m(self.controller+0x2c,1)==b'\1'
   self.names.append((slot,self.txt(self.r(a[0]+4))))
   return 1,1
  if op=='setlabel':
   self.labels.append(self.txt(a[0]));return 1,1
  if op=='associate':
   self.binds.append(((c-self.profiles)//0x1000,*a[:2]));return 2,1
  if op=='simrefresh':
   self.refreshed.append((c-self.sim)//0x1000);return 0,1
  if op=='getdispatcher':return 0,0 if self.kind=='nodispatch' else self.dispatcher
  if op=='eventdelete':self.destroyed+=1;return 1,c
  if op=='postevent':
   assert c==self.dispatcher and self.r(a[0])==0x11d41c8
   self.events.append(struct.unpack('<2IB3x8I',self.m(a[0],44)))
   return 1,1
  if op=='getactive':return 0,self.person if self.active_sim else 0
  if op=='pause':self.pause_count+=1;return 0,1
  if op=='resume':self.pause_count-=1;return 0,1
  simple={'getpause':(0,self.service),'info':(0,self.info),'type':(1,12),'key':(0,777),
          'activeinfo':(0,self.info),'who':(0,0xfffe),'otherid':(0,217),
          'init':(3,0),'setupstring':(2,1),'freetimer':(0,1),'width':(0,405),'height':(0,220),'setsize':(2,1),
          'GetModuleHandleW' :(1,BASE),'GetTempPathW':(2,1),
          'lstrcatW':(2,1),'CreateFileW':(7,32),'CloseHandle':(1,1),
          'getservice':(0,self.service),'getmgr':(0,self.mgr),'getroot':(1,self.root),
          'loadflags':(1,1),'parent':(0,0),'setflags':(2,1),'release':(0,1),'addref':(0,1),
          'unusedchild':(1,0),'visible':(1,1),'editflags':(1,1),'nid':(0,31),
          'profile':(0,0),'person':(0,self.person),'person1':(1,self.person),
          'servo':(0,int(self.kind=='servo')),'pet':(0,int(self.pet is not None)),
          'species':(0,8 if self.pet=='cat' else 4 if self.pet=='small_dog' else 2),'other':(0,0),
          'GetActiveWindow':(0,11),'GetCurrentProcessId':(0,456),'GetTickCount':(0,555),
          'GetCursor':(0,0),'deallocate':(0,0),
          'GetDC':(1,1),'ReleaseDC':(2,1),
          'DeleteObject':(1,1),'RemoveFontMemResourceEx':(1,1),'GetWindow':(2,11),
          'SetWindowRgn':(3,1),'CreateRoundRectRgn':(6,2),
          'MonitorFromWindow':(2,10),'GetWindowRect':(2,0)}
  if op in simple:return simple[op]
  if op=='ShowCursor':
   self.cursor+=1 if a[0] else -1
   return 1,self.cursor
  if op=='GetMonitorInfoW':
   self.u.mem_write(a[1]+20,words(0,0,1920,1080));return 2,1
  if op=='GetDlgCtrlID':return 1,a[0]-100
  if op=='SetWindowLongW':
   if a[0]==777 and a[1]==0xffffffeb:self.context=a[2]
   return 3,99
  if op=='GetWindowLongW':return 2,self.context
  if op=='EndDialog':self.choice=a[1];return 2,1
  if op=='MulDiv':return 3,(a[0]*a[1]+a[2]//2)//a[2]
  if op=='VirtualProtect':
   assert a[0] in (SLOT,GEN) and a[1]==4
   self.prot.append(a[2]);self.w(a[3],2);return 4,int(self.allowed)
  if op=='lstrlenA':return 1,len(self.txt(a[0]))
  if op=='WriteFile':self.logs.append(self.m(a[1],a[2]).decode().strip());return 5,1
  if op=='temp':return 1,self.slots[a[0]] if self.slots else self.batch[a[0]] if a[0]<len(self.sexes) else 0
  if op=='getperson':
   assert a[1]==1
   if a[0] in self.lost:return 2,0
   assert a[0] in (1,2,3,4,11,12),a[0]
   return 2,self.person+0x1000*((a[0]-1) if a[0]<5 else (0x90+a[0]-11))
  if op=='sim':return 0,self.sim+(c-self.person)
  if op=='pd':
   if a[0]==0x3a:return 1,4 if self.kind=='adult' or self.pet=='older' else 1
   assert a[0]==0x41
   j=(c-self.person)//0x1000
   if j>=0x90:return 1,self.parent_sexes[j-0x90]
   return 1,self.sexes[self.batch.index(j+1)] if j+1 in self.batch else 1
  if op=='loadroot':
   assert a[0]==0x2d91050a
   if self.kind=='unavailable':return 0,0
   self.w(a[3],self.loader);return 0,1
  if op=='query':
   assert a[0]==0x5386d516;self.w(a[1],self.attach);return 2,1
  if op=='attach':
   assert a[0]==self.controller
   return 1,self.call(self.r(self.r(a[0])+0x18),a[0],(self.root,0))
  if op=='subpanel':
   id=a[0]-0xcdc2caa4
   assert 0<=id<15 and a[1]==0x22ba0121
   self.ref+=1;self.w(a[2],self.panel+id*0x1000);return 3,1
  if op=='releasepanel':self.ref-=1;return 0,1
  if op=='control':
   if (self.slots and not self.pet and a[0]>2) or (self.kind=='partial' and a[0]==3):return 3,0
   if a[1]==0x231a1c57 and self.kind!='missing':
    self.w(a[2],self.ed+(a[0]-1)*0x1000);return 3,1
   return 3,0
  if op=='window':return 0,0 if self.kind=='nowindow' and self.selections else self.win+c-self.ed
  if op in ['valid','toggleok']:return 1,1
  if op=='caption':return 0,MEM+0x38000+0x300*((c-self.win)//0x1000)
  if op=='writefield':
   assert self.r(a[0])==0x12f46f0
   s=self.txt(self.r(a[0]+4));assert len(s.encode())==self.r(a[0]+8)-self.r(a[0]+4)
   i=(c-self.win)//0x1000
   self.writes.append((i,s));self.update_text(i,s)
   if self.truncate and len(s)>4:self.update_text(i,s[:4])
   return 1,1
  if op=='select':
   assert self.writes[-1][0]==(c-self.ed)//0x1000 and a[:2]==(0,len(self.writes[-1][1]))
   self.selections+=1;return 2,1
  if op=='allocate':
   self.alloc+=0x200;assert a[0]<512 and self.alloc<MEM+0x88000;return 0,self.alloc
  if op=='GetWindowThreadProcessId':self.w(a[1],999 if self.kind=='background' else 456);return 2,34
  if op=='QueryPerformanceCounter':self.w(a[0],865432);return 1,1
  if op=='DialogBoxIndirectParamW':return 5,self.modal(*a[:5])
  return self.handle_ui(op,c,a)
 def handle_ui(self,op,c,a):
  u=self.u
  if op=='GetDeviceCaps':return 2,self.dpi
  if op=='SetWindowPos':
   if not a[6]&1:self.wh=a[4:6]
   return 7,1
  if op=='SetWindowTextW':
   self.texts[a[0]]=self.wide(a[1])
   if 1300<=a[0]<1340 and a[0]%10 in (0,1,9):self.command(a[0]-100,0x300)
   return 2,1
  if op=='GetWindowTextW':
   k=self.texts[a[0]][:a[2]-1];u.mem_write(a[1],(k+'\0').encode('utf-16le'));return 3,len(k)
  if op=='AddFontMemResourceEx':
   self.w(a[3],1);return 4,88
  if op=='CreateFontW':
   self.fonts.append(((-a[0])&0xffffffff,self.wide(a[13])));return 14,300+len(self.fonts)
  if op=='CreateSolidBrush':return 1,self.gdiobj('fill',a[0])
  if op=='CreatePen':return 3,self.gdiobj('line',a[2],a[1])
  if op=='SelectObject':
   new=self.objs.get(a[1],('font',))
   kind=new[0];old=self.selected.get(kind,0)
   self.selected[kind]=a[1];return 2,old
  if op=='DrawTextW':
   if a[4]&0x400:return 5,0
   self.record(['text',self.wide(a[1]),self.rect(a[3]),self.ink,self.fonts[self.selected['font']-301][0],a[4]])
   return 5,15
  if op=='lstrcmpW':return 2,int(self.wide(a[0])!=self.wide(a[1]))
  if op=='SetWindowSubclass':
   self.subclass[a[0],a[2]]=a[1],a[3];return 4,1
  if op=='CreateWindowExW':
   if self.kind=='childfail':return 12,0
   h=a[9]+100
   self.controls[h]=(self.wide(a[1]),*a[4:8])
   self.texts[h]=self.wide(a[2])
   return 12,h
  if op=='GetClientRect':
   if a[0]==777:w,h=self.wh
   else:
    _,x,y,w,h=self.controls[a[0]]
    if self.controls[a[0]][0]=='COMBOBOX':h=self.dpi*36//96
   u.mem_write(a[1],words(0,0,w,h));return 2,1
  if op=='SendMessageW':
   h,msg,wp,lp=a[:4]
   if msg in (48,0x401,0x153,0xb1,0xc5,0xd3):return 4,1
   if msg==0x14b:self.options[h]=[];return 4,0
   if msg==0x143:
    self.options[h].append(self.wide(lp));return 4,len(self.options[h])-1
   if msg==0x14e:self.selected_option[h]=wp;return 4,wp
   if msg==0x147:return 4,self.selected_option[h]
   if msg==0x157:return 4,0
   if msg==0x149:return 4,len(self.options[h][wp])
   if msg==0x148:
    u.mem_write(lp,(self.options[h][wp]+'\0').encode('utf-16le'));return 4,len(self.options[h][wp])
   raise ValueError(('msg',h,hex(msg)))
  if op=='SetBkColor':self.background=a[1];return 2,1
  if op=='SetTextColor':self.ink=a[1];return 2,1
  if op=='InflateRect':
   x,y,b,d=struct.unpack('<4i',self.m(a[0],16))
   u.mem_write(a[0],words(x-a[1],y-a[2],b+a[1],d+a[2]));return 3,1
  if op=='RoundRect':
   self.record(['round',self.adj(a[1:5]),a[5],self.objs[self.selected['fill']][1],*self.objs[self.selected['line']][1:]])
   return 7,1
  if op=='MoveToEx':self.xy=a[1:3];return 4,1
  if op=='LineTo':
   self.record(['line',self.adj((*self.xy,*a[1:3])),*self.objs[self.selected['line']][1:]])
   self.xy=a[1:3];return 3,1
  if op=='DrawFocusRect':
   self.record(['focus',self.rect(a[1])]);return 2,1
  if op in ['SetForegroundWindow','IsWindowEnabled']:return 1,1
  if op in ['FillRect','InvalidateRect']:return 3,1
  if op in ['BeginPaint','EndPaint','SetBkMode']:return 2,1
  raise ValueError(op)
 def gdiobj(self,*obj):
  h=10000+len(self.objs);self.objs[h]=obj;return h
 def adj(self,r):
  x,y=self.origin
  return [r[0]+x,r[1]+y,r[2]+x,r[3]+y]
 def rect(self,a):return self.adj(struct.unpack('<4i',self.m(a,16)))
 def record(self,row):self.records.append(row)
 def draw(self,press=None):
  self.records=[];self.selected={};self.origin=(0,0)
  self.control_colors={}
  self.call(self.proc,0,(777,15,0,0))
  for k,(kind,x,y,w,h) in self.controls.items():
   self.origin=(x,y)
   if kind=='COMBOBOX':
    addr,data=self.subclass[k,1]
    self.call(addr,0,(k,15,0,0,1,data))
   elif kind=='BUTTON':
    p=MEM+0x35000
    self.u.mem_write(p,words(4,k-100,0,1,1 if k==press else 0 if self.enabled.get(k,1) else 4,k,1,0,0,w,h,0))
    self.call(self.proc,0,(777,0x2b,k-100,p))
   else:
    self.ink=self.background=None
    self.call(self.proc,0,(777,0x133 if kind=='EDIT' else 0x138,1,k))
    self.control_colors[k]=(self.ink,self.background)
    assert self.ink is not None and self.background is not None
    size=17 if kind=='EDIT' else 13 if k==1102 else 15
    self.record(['text',self.texts[k],self.adj((0,0,w,h)),self.ink,round(self.dpi*size/96),1 if 1300<=k<1340 and k%10==1 else 0])
  self.origin=(0,0)
  assert len([r for r in self.records if r[0]=='text'])==5+(7 if self.pet else 10)*len(self.sexes),self.records
 def setstr(self,ptr,string):
  self.alloc+=0x200
  assert self.alloc<MEM+0x88000
  self.string(ptr,self.alloc,string)
 def string(self,ptr,data,string):
  raw=string.encode('utf8')
  self.u.mem_write(data,raw+b'\0')
  self.u.mem_write(ptr,words(0x12f46f0,data,data+len(raw),data+len(raw)+1,0))
 def update_text(self,idx,string):
  ptr=MEM+0x38000+0x300*idx
  self.string(ptr,ptr+0x40,string)
 def command(self,id,code=0):
  return self.call(self.proc,0,(777,0x111,id|(code<<16),id+100))
 def edit(self,idx,text):
  self.texts[1300+10*idx]=text
  self.command(1200+10*idx,0x300)
 def get(self,i):return self.texts[1300+i*10]
 def roll(self,i):self.command(1203+10*i)
 def undo(self,i):self.command(1202+10*i)
 def generate(self,child,parents=(11,12)):
  args=(1,*parents,child,77,91)
  p=MEM+0x9a000
  assert self.call(self.r(GEN),p,args)&255==self.gen_result
  assert self.generated[-1]==(p,*args)
 def family(self,i,label):
  h=1308+10*i
  self.command(h-100,7)
  self.selected_option[h]=self.options[h].index(label)
  self.command(h-100,1);self.command(h-100,9)
 def last(self,i):return self.texts[1309+10*i]
 def custom(self,i,v):
  self.texts[1309+10*i]=v
  self.command(1209+10*i,0x300)
 def letter(self,i,f):
  self.texts[1301+10*i]=f
  self.command(1201+10*i,0x300)
 def random(self,i):self.command(1206+10*i)
 def source(self,n):
  self.selected_option[1104]=n
  self.command(1004,9)
  self.call(self.proc,0,self.queued);self.queued=None
 def modal(self,module,buf,owner,proc,state):
  self.proc=proc
  assert self.cursor==0 and owner==11 and self.r(buf+8)&65535==0
  self.context=0;self.choice=None;self.num+=1
  assert self.num==1 and not self.stock and not self.visible
  assert self.pause_count==1 and self.r(self.controller+0x78)==1
  self.controls={};self.texts={};self.options={};self.selected_option={}
  self.enabled={};self.subclass={};self.fonts=[]
  self.objs={};self.records=[];self.selected={};self.origin=(0,0);self.ink=0
  if self.kind=='dialogfail':return -1
  self.call(proc,0,(777,0x110,0,state))
  if self.kind=='childfail':return self.choice
  count=len(self.sexes)
  assert self.context==state and len(self.controls)==4+count*(8 if self.pet else 11)
  assert len(self.fonts)==8 and self.fonts[0][1]=='BirthChoice Sims2 Heading'
  expected_height=184+count*(110 if self.pet else 157)
  # Win32 fits the dialog to the monitor before scaling the controls.
  effective=min(self.dpi,(1920-24)*96//760,(1080-24)*96//expected_height)
  assert self.wh==((760*effective+48)//96,(expected_height*effective+48)//96),self.wh
  assert self.wh[0]<=1920-24 and self.wh[1]<=1080-24
  assert self.focus==1300 and self.enabled[1101]==int(self.pet=="older")
  assert 1103 not in self.controls
  german=self.expect_de if self.expect_de is not None else self.lang_no in (4,39)
  assert self.texts[1306]==('Zufall' if german else 'Random')
  assert self.texts[1305]==('Anfangsbuchstabe' if german else 'First letter')
  assert self.options[1104][0]==('Spielnamen' if german else 'Game names')
  if self.pet:
   assert self.texts[1105]==('Tiernamen' if german else 'Pet names')
   if self.pet=='older':assert self.texts[777]==('Wie soll dein Tier heißen?' if german else 'Name your pet')
   else:
    species=('Kätzchen' if german else 'Kitten') if self.pet=='cat' else ('Welpe' if german else 'Puppy')
    assert species.lower() in self.texts[777].lower() or self.pet!='cat' and 'puppies' in self.texts[777]
   for i,sex in enumerate(self.sexes):
    label=self.texts[1304+10*i]
    if self.pet!='older':assert label.startswith(species+(' '+str(i+1) if count>1 else ''))
    assert label.endswith('('+(['männlich','weiblich'] if german else ['Male','Female'])[sex]+')')
    assert 1309+10*i not in self.controls and 1308+10*i not in self.controls
   if count>2:assert self.texts[1101]==('Alle Namen bestätigen' if german else 'Confirm all names')
  elif self.multi:assert self.texts[777]==self.multi,self.texts[777]
  else:assert self.texts[777]==(('Es sind Zwillinge!' if count==2 else 'Es ist ein Mädchen!' if self.sexes[0] else 'Es ist ein Junge!') if german else ("It's twins!" if count==2 else "It's a girl!" if self.sexes[0] else "It's a boy!"))
  for k,(cl,x,y,w,h) in self.controls.items():
   assert x>0 and y>0 and x+w<=self.wh[0] and (cl=='COMBOBOX' or y+h<=self.wh[1])
  for i in range(count):
   assert self.get(i)==('Whiskers' if self.pet=='older' else '') and self.controls[1300+i*10][0]=='EDIT'
   assert self.controls[1301+10*i][0]=='EDIT'
  assert self.controls[1104][0]=='COMBOBOX' and len(self.options[1104])>=2
  self.action(self)
  assert self.choice in (1,0xffffffff),self.choice
  assert not self.names and not self.events and not self.last_writes
  return self.choice
 def begin(self,sexes,kind,lang):
  self.heap=0x25000000
  self.sexes=sexes;self.kind=kind;self.num=0
  self.batch=self.ids or list(range(1,len(sexes)+1))
  self.last_writes=[];self.parent_reads=[]
  self.alloc=MEM+0x40000
  self.writes=[];self.selections=0
  self.lang_no=lang;self.w(self.lang+0x30,lang)
  self.ref=0;self.names=[];self.events=[];self.labels=[];self.binds=[];self.refreshed=[]
  self.stock=self.native=self.visible=self.pause_count=self.shutdown=self.destroyed=self.closemsg=self.setters=self.validations=0
  self.bad_encoding=self.truncate=False
  C=self.controller
  self.u.mem_write(C,bytes(0x100))
  self.w(C,0x11dedb8);self.w(C+12,0x11ded70)
  self.call(0x493138,C+12,(self.info,))
  self.call(0x493146,C+12,(self.info,0))
  assert list(self.m(C+0x58,len(sexes)))==sexes
  return C
 def result(self):
  return self.names,self.labels,self.binds,self.refreshed,self.events,self.call(0x49331a,self.controller+12),self.ref
 def reference(self,sexes,names,pet=None):
  self.pet=pet
  C=self.begin(sexes,'reference',4)
  self.call(0x493594,C)
  self.u.mem_write(C+0x2c,b'\1')
  self.w(C+0x78,1)
  for i,n in enumerate(names):self.update_text(i,n)
  assert self.call(0x49425f,C)&255==1
  assert self.closemsg==1 and self.setters==4
  return self.result()
 def scenario(self,sexes,action,kind='normal',lang=4,pet=None):
  self.action=action;self.pet=pet
  C=self.begin(sexes,kind,lang)
  result=self.call(self.r(self.r(C+12)+0x20),C+12)&255
  assert not self.allocs and self.infile is None and not self.icon and not self.opened
  assert self.pause_count==0 and self.cursor==-2 and self.m(C+0x2c,1)==b'\0'
  if kind=='normal':
   # The controller retains its own panel until teardown, as in reference().
   panel=12 if pet=='older' else len(sexes)+(7 if pet=='cat' else 3 if pet else 0)
   assert self.ref==1 and self.r(C+0x10)==self.panel+panel*0x1000, (self.ref,hex(self.r(C+0x10)),panel,pet,self.sexes,self.logs[-4:])
   if pet:assert not self.last_writes and not self.parent_reads
   assert result==1 and self.r(C+0x78)==2
   assert self.num==self.shutdown==self.destroyed==1
   assert self.closemsg==self.stock==self.visible==self.native==0
   assert len(self.names)==self.setters==len(sexes) and self.validations>=len(sexes)
   assert [i for i,n in self.names]==self.refreshed==[x-1 for x in self.batch]
   assert len(self.binds)==len(self.labels)==len(sexes)
   assert len(self.events)==1 and self.events[0][3]==0x93 and self.events[0][5]==1
   return self.result()
  assert self.stock==1 and not self.names and not self.events and not self.setters
  if kind!='unavailable':assert self.native==self.visible==1
  if kind in ('dialogfail','childfail','close','nodispatch','declined','changed'):assert self.num==1
  else:assert self.num==0
def init(path,addr):
 img=Path(path).read_bytes()
 m=Machine(img,addr)
 assert m.r(SLOT)==0x493398
 for a in (SLOT,0x11dedc4,0x11dee20,0x11dee24,0x494151,0x493398,0x4933ac):
  old=m.r(a);m.w(a,0x11111111)
  assert m.call(m.install)==0 and not m.prot
  m.w(a,old)
 m.allowed=False;assert m.call(m.install)==0 and m.r(SLOT)==0x493398
 m.prot=[];m.allowed=True
 assert m.r(GEN)==0x7f4ac0
 assert m.call(m.install)==1 and m.prot==[4,2,4,2] and m.r(SLOT)!=0x493398 and m.r(GEN)!=0x7f4ac0,m.logs
 new=m.r(SLOT)
 assert m.call(m.install)==0 and m.r(SLOT)==new
 print('PASS',Path(path).name,'ASI base',hex(addr),'build guards and conflicts')
 return m
def manual(*names):
 def pick(m):
  for i,n in enumerate(names):m.edit(i,n)
  assert m.enabled[1101]
  m.command(1001)
 return pick
def retry(m):
 m.command(2)
 assert m.choice is None and not m.names
 m.edit(0,' Anne-Sophie ');m.edit(1,'   ')
 assert not m.enabled[1101]
 m.command(1001)
 assert m.choice is None and not m.names and m.get(0)==' Anne-Sophie '
 for c in r'\/:;*?<>|':
  m.edit(1,'Kai'+c)
  m.command(1001)
  assert m.choice is None and not m.names and not m.events and m.focus==1310
  assert m.get(0)==' Anne-Sophie ' and m.get(1)=='Kai'+c
 m.edit(1,'A'*65);assert not m.enabled[1101]
 m.command(1001)
 assert m.choice is None and not m.names
 m.edit(1,'Karl')
 m.bad_encoding=True;m.command(1001);m.bad_encoding=False
 assert m.choice is None and not m.names
 m.truncate=True;m.command(1001);m.truncate=False
 assert m.choice is None and not m.names and m.get(0)==' Anne-Sophie '
 m.command(1001)
def undo_edit(m):
 m.edit(0,"Maëlle");m.letter(0,'D')
 assert m.get(0)=='Maëlle'
 m.roll(0);a=m.get(0);assert a[0]=='D'
 m.roll(0);assert a!=m.get(0)
 m.undo(0);assert m.get(0)==a and m.texts[1301]=='D'
 m.undo(0);assert m.get(0)=="Maëlle" and m.texts[1301]=='D'
 m.roll(0);m.edit(0,'Jule');m.letter(0,'Z');m.random(0)
 assert len(m.texts[1301])==1 and m.texts[1301]!='Z' and m.get(0)=='Jule'
 m.undo(0);assert m.get(0)=='Jule' and m.texts[1301]=='Z'
 m.command(1)
def initial_button(m):
 # An empty first name stays empty. Random affects the chosen row only.
 m.custom(0,'van de Berg');m.edit(1,'Quinn');m.letter(1,'Q')
 m.random(0);first=m.texts[1301]
 assert len(first)==1 and not m.get(0) and not m.enabled[1101]
 assert m.get(1)=='Quinn' and m.texts[1311]=='Q' and m.last(0)=='van de Berg'
 m.edit(0,'  Maëlle  ');m.undo(0)
 assert m.get(0)=='  Maëlle  ' and not m.texts[1301]
 prior=''
 for _ in range(12):
  m.random(0);c=m.texts[1301]
  assert len(c)==1 and c!=prior and c.isalpha()
  n=sum(s.startswith(c) and s!='Quinn' for s in NAMES[1])
  assert n>0 and int(m.texts[1307].split()[0])==n
  assert m.get(0)=='  Maëlle  ' and m.last(0)=='van de Berg'
  assert m.get(1)=='Quinn' and m.texts[1311]=='Q' and m.last(1)=='Summer'
  prior=c
 m.roll(0);assert m.get(0).startswith(c) and m.get(0)!='Quinn'
 m.undo(0);assert m.get(0)=='  Maëlle  ' and m.texts[1301]==c
 m.random(1)
 assert m.get(1)=='Quinn' and m.texts[1311]!='Q' and m.texts[1301]==c
 m.letter(1,'');m.roll(1);assert m.get(1) in NAMES[0]
 m.command(1001)
def duplicate(m):
 m.edit(0,'qUiNn');m.letter(1,'Q')
 assert m.texts[1317].split()[0]==str(len([n for n in NAMES[m.sexes[1]] if n[0]=='Q'])-1)
 for j in range(40):
  m.roll(1)
  assert m.get(1)!='Quinn' and m.get(1).startswith('Q')
 m.edit(0,'Quinn');m.edit(1,'Quinn')
 m.command(1001)
def filtered(letter):
 def work(m):
  m.letter(0,letter.lower());m.roll(0)
  first=m.get(0)
  assert first.startswith(letter) and first in NAMES[m.sexes[0]]
  m.roll(0);assert m.get(0)!=first and m.get(0).startswith(letter)
  m.undo(0)
  assert first==m.get(0)
  m.command(1001)
 return work
def mix(m):
 m.letter(0,'D')
 k,v=m.subclass[1301,2]
 assert not m.enabled[1101]
 m.call(k,0,(1301,0x100,13,0,2,v))
 assert m.choice is None and not m.enabled[1101]
 m.edit(1,'Milo')
 assert m.get(0).startswith('D') and m.get(1)=='Milo'
 m.command(1001)
def switch(m):
 m.edit(0,'Eigener Name');m.letter(0,'ö')
 assert m.texts[1307]=='1 Name'
 assert m.get(0)=='Eigener Name' and m.texts[777]=='Es ist ein Mädchen!'
 assert m.texts[1101]=='Namen bestätigen'
 m.roll(0);assert m.get(0)=='Örn'
 m.source(0)
 assert m.get(0)=='Örn' and m.texts[1307]=='Kein passender Name' and not m.enabled[1303]
 m.letter(0,'g');assert m.texts[1307]=='2 Namen'
 m.focus=1301;m.command(1001);m.focus=1300
 assert m.get(0) in ('Grete','Greta') and m.choice is None
 m.source(1);m.roll(0);assert m.get(0) in NAMES[1]
 m.command(1001)
def chooser(m):
 m.edit(1,'Milo')
 m.browse=None;m.source(2);assert m.selected_option[1104]==1
 m.browse=WRONG;m.source(2)
 assert m.selected_option[1104]==1 and 'Keine lesbare' in m.texts[1102]
 m.browse=CUSTOM;m.source(2)
 assert m.selected_option[1104]==1 and m.options[1104][1]=='Wunschliste.package' and m.get(1)=='Milo'
 for _ in range(2):
  m.random(0);assert m.texts[1301]=='P' and m.get(0)==''
 m.roll(0);assert m.get(0) in ['Pia','Primrose']
 assert m.texts[1317]=='2 Namen (Spiel)'
 m.roll(1);assert m.get(1) in ['Timo','Till']
 m.command(1001)
def no_names(m):
 assert not m.enabled[1303] and not m.enabled[1306] and m.texts[1307]=='Keine Namensliste'
 manual('Isolde')(m)
def preview_names(m):
 if os.environ.get('PREVIEW_NAMES'):
  actual=Path(os.environ['PREVIEW_NAMES'])
  m.preview=DOWN+'\\'+actual.name
  m.files[m.preview]=actual.read_bytes()
def save_preview(m,label):
 m.draw()
 prefix='layout_cas_' if m.icon else 'layout_'
 Path(prefix+label+'.json').write_text(json.dumps([m.wh,m.records],ensure_ascii=False))
 m.command(1001)

def preview(lang,twins):
 def work(m):
  if m.preview and m.options[1104][1]!=Path(os.environ['PREVIEW_NAMES']).name:
   m.browse=m.preview;m.source(2)
   assert m.options[1104][1]==Path(os.environ['PREVIEW_NAMES']).name
  if twins:
   m.family(1,'Vater' if lang=='DE' else 'Father')
   m.edit(0,'Lina')
   m.letter(1,'X');m.roll(1)
   assert m.get(1).startswith('X')
   m.edit(1,'Xavier')
  else:
   m.letter(0,'D');m.roll(0)
   assert m.get(0).startswith('D')
   m.edit(0,'Dahlia')
   m.family(0,'Eigener Name' if lang=='DE' else 'Custom');m.custom(0,'Summer-Winter')
  save_preview(m,lang+('_Twins' if twins else ''))
 return work
def preview_pair(m,lang):
 for twins in (False,True):
  m.last_names[:2]=['Summer']*2;m.generate(1)
  if twins:m.generate(2)
  m.scenario([1,0] if twins else [1],preview(lang,twins),lang=4 if lang=='DE' else 1)

def auto_language(m):
 # Check Maxis' own locale accessor and language-family mapping in both UC images.
 for game_id,base in [(1,1),(2,1),(3,3),(4,4),(39,4)]:
  m.w(m.lang+0x30,game_id)
  assert m.call(0x730323,m.lang)==game_id
  assert m.call(0x10c27fd,m.lang,(0,))==base
 # The active service must win even if the configured locale would disagree.
 for game_id in (1,4,2,39,3,4,1):
  m.registry=(4,1 if game_id in (4,39) else 3)
  for sexes,values in (([1],('Dahlia',)),([0,1],('Milo','Anna'))):
   m.scenario(sexes,manual(*values),lang=game_id)
 assert not m.queries
 assert m.attempts.count(LOCAL)==14,m.attempts.count(LOCAL)
 print('PASS one load of the selected custom package per naming window, including first discovery.')
 cases=[(0,4,(4,3),True),(0,1,(4,1),False),(0,1,(4,0x13),False),
        (0,1,(4,4),False),(0,1,(1,3),False),(0,4,None,False),
        (m.lang,0,(4,3),True),(m.lang,999,(4,1),False)]
 for ptr,lang,reg,de in cases:
  m.registry=reg;m.expect_de=de;m.w(0x14ac40c,ptr)
  m.scenario([1,0],manual('Ida','Jasper'),lang=lang)
 assert m.queries==len(cases)
 m.w(0x14ac40c,m.lang);m.expect_de=None;m.registry=None
 print('PASS native language ID and family mapping. Automatic DE and EN, single and twin cases. Read-only installation fallback and missing or invalid settings.')
def family_cases(m):
 def edit(m):
  assert m.options[1308]==['Mutter','Vater','Eigener Name']
  assert sorted(m.parent_reads)==[4,5]
  assert m.last(0)==m.last(1)=='Summer'
  m.edit(0,'Alina');m.edit(1,'Jörn');m.family(0,'Vater')
  assert m.last(0)=='Winter' and m.last(1)=='Summer'
  m.family(1,'Eigener Name')
  assert not m.last(1) and not m.enabled[1101]
  for bad in ['   ','\u00a0','Sa/me','Bad?','X'*65,'Bad\tName']:
   m.custom(1,bad);m.command(1001)
   assert not m.last_writes and m.focus==1319 and m.choice is None
  m.custom(1,'  Müller-Sørensen  ')
  m.command(1218,7);m.selected_option[1318]=0;m.command(1218,1);m.command(1218,10)
  assert m.selected_option[1318]==2 and m.last(1).strip()=='Müller-Sørensen'
  m.family(1,'Vater');m.family(1,'Mutter');m.family(1,'Eigener Name')
  m.roll(0);m.undo(0);m.source(0);m.source(1)
  assert m.last(0)=='Winter' and m.last(1).strip()=='Müller-Sørensen'
  m.truncate=True;m.command(1001);m.truncate=False
  assert m.choice is None and not m.last_writes
  m.command(1001)
 m.generate(1,(12,11));m.generate(2)
 assert m.scenario([1,0],edit)[0]==[(0,'Alina'),(1,'Jörn')]
 assert m.last_writes==[(0,'Winter'),(1,'Müller-Sørensen')]
 assert m.last_names[:2]==['Winter','Müller-Sørensen']
 def no_parent(m):
  assert m.options[1308]==['Game default','Custom']
  m.custom(0,"O’Neill");assert m.selected_option[1308]==1
  manual('Zoë')(m)
 m.scenario([1],no_parent,lang=1)
 assert m.last_names[0]=='O’Neill'
 m.last_names[:2]=['Summer']*2
 m.gen_result=0;m.generate(1);m.gen_result=1
 def check_options(expected):
  def pick(m):
   assert m.options[1308]==expected,m.options[1308]
   manual('Maya')(m)
  return pick
 default=check_options(['Spielvorgabe','Eigener Name'])
 m.scenario([1],default)
 m.generate(2);m.scenario([1],default)
 m.generate(1);m.lost.add(11)
 m.scenario([1],check_options(['Mutter','Eigener Name']));m.lost.clear()
 m.parent_sexes=[1,1];m.generate(1)
 m.scenario([1],check_options(['Mutter 1','Mutter 2','Eigener Name']))
 m.parent_sexes=[0,0];m.generate(1)
 m.scenario([1],check_options(['Vater 1','Vater 2','Eigener Name']))
 m.parent_sexes=[0,1]
 m.last_names[0]='Brown';m.generate(1)
 def original(m):
  assert m.options[1308]==['Mutter','Vater','Spielvorgabe','Eigener Name']
  m.family(0,'Vater');m.family(0,'Spielvorgabe');assert m.last(0)=='Brown'
  manual('Stella')(m)
 m.scenario([1],original)
 assert not m.last_writes
 def reject(m):
  m.custom(0,'Wolff');m.custom(1,'Lake')
  manual('Mara','Peter')(m)
 m.fail_surname=1
 m.scenario([1,0],reject,kind='declined')
 assert m.last_writes==[(0,'Wolff'),(0,'Brown')] and m.last_names[:2]==['Brown','Summer']
 m.fail_surname=None
 m.scenario([1,0],reject,kind='nodispatch')
 assert not m.last_writes
 def changed(m):
  m.custom(0,'Miller');m.last_names[0]='Changed externally';manual('Henry')(m)
 m.scenario([0],changed,kind='changed')
 assert not m.last_writes and m.last_names[0]=='Changed externally'
 m.last_names[:4]=['Summer']*4
 print('PASS single surname read per parent for twins, parent IDs in both orders, same-sex parents, unavailable parent, unrelated child, failed generation, game default, Unicode, invalid/blank surname, draft persistence, rollback, stale surname and missing dispatcher.')

def batches():
 if os.environ.get('TWOJEFFS_CASES'):
  for line in Path(os.environ['TWOJEFFS_CASES']).read_text().splitlines():
   package,total,part,*temps=map(int,line.split())
   yield package,total,part,temps
 else:
  for total in range(1,5):
   ids=[2,1,3,4][:total]+[0]*(4-total)
   yield 0,total,0,ids
   if total>2:yield 0,total,1,ids[2:]*2

def multiple_title(total,step,de):
 if total<3:return None
 title=('Drillinge' if de else 'Triplets') if total==3 else ('Vierlinge' if de else 'Quadruplets')
 return title+('  ·  Teil %d von 2' if de else '  ·  Part %d of 2')%step

def twojeffs(m):
 scenarios=list(batches())
 for pkg,total,part,temps in scenarios:
  if not part:
   m.last_names[:4]=['Summer']*4
   for child in sorted(x for x in temps if x):m.generate(child)
  m.slots=temps
  m.ids=[x for x in temps[:2] if x]
  de=pkg==2
  m.multi=multiple_title(total,part+1,de)
  def pick(m):
   assert m.options[1308]==(['Mutter','Vater','Eigener Name'] if de else ['Mother','Father','Custom'])
   if not part:
    m.family(0,'Vater' if de else 'Father')
    m.edit(0,'Quinn')
    if total>1:m.edit(1,'Qara')
   else:
    assert m.texts[1304].startswith('Baby 3')
    assert m.last(0)=='Summer' and m.last_names[1]=='Winter'
    m.random(0);assert m.texts[1301] and not m.get(0) and m.last(0)=='Summer'
    m.letter(0,'Q')
    assert m.texts[1307].split()[0]=='2',m.texts[1307]
    for _ in range(6):
     m.roll(0);assert m.get(0) in ('Qela','Qine')
    m.custom(0,'Summer-Winter')
    if total==4:
     assert m.texts[1314].startswith('Baby 4')
     m.edit(1,'Qela');m.roll(0);assert m.get(0)=='Qine'
     m.family(1,'Vater' if de else 'Father')
    m.source(0);m.source(1)
    m.roll(0);assert m.get(0) not in ('Quinn','Qara')
   m.command(1001)
  m.scenario([1]*len(m.ids),pick,lang=4 if de else 1)
  if not part:assert m.last_writes==[(1,'Winter')]
  else:
   assert m.last_names[:total]==['Summer','Winter','Summer-Winter','Winter'][:total]
   assert m.last_writes[0]==(2,'Summer-Winter')
  m.ids=m.slots=m.multi=None
 print('PASS %d naming requests from %d TwoJeffs input sets, including 2+1 and 2+2, repeated temp IDs, reversed child order and sibling exclusions.'%(len(scenarios),len(set(x[0] for x in scenarios))))
 def next_birth(m):
  assert m.options[1308]==['Spielvorgabe','Eigener Name']
  m.letter(0,'Q');assert m.texts[1307]=='4 Namen'
  manual('Quinn')(m)
 m.scenario([1],next_birth)
 m.last_names[:4]=['Summer']*4
 for j in range(1,5):m.generate(j)
 m.multi='Vierlinge  ·  Teil 1 von 2'
 m.scenario([1,0],manual('Alina','Kevin'))
 m.multi='Vierlinge  ·  Teil 2 von 2'
 m.ids=[4,3]
 m.scenario([0,1],manual('Jake','Laura'))
 m.ids=m.multi=None
 # Carry slots still identify the two requests when the genetics service is unavailable.
 m.slots=[1,2,3,0];m.multi='Drillinge  ·  Teil 1 von 2'
 m.scenario([1,0],manual('Quinn','Karl'))
 m.slots=[3,0,3,0];m.multi='Drillinge  ·  Teil 2 von 2';m.ids=[3]
 def carry_only(m):
  assert m.options[1308]==['Spielvorgabe','Eigener Name']
  m.letter(0,'Q');assert m.texts[1307]=='3 Namen'
  m.custom(0,'Gold');manual('Laura')(m)
 m.scenario([1],carry_only)
 m.slots=m.multi=m.ids=None
 m.last_names[:4]=['Summer']*4
 print('PASS next birth isolated, filtered slots, carrier-only 2+1 without parent data.')

def multiple_layouts(m,lang,total):
 de=lang=='DE'
 suffix='Triplets' if total==3 else 'Quads'
 m.last_names[:4]=['Summer']*4
 for j in range(1,total+1):m.generate(j)
 pair=[3,4 if total==4 else 0]
 for step in (1,2):
  m.multi=multiple_title(total,step,de)
  m.slots=([1,2] if step==1 else pair)+pair
  m.ids=list(filter(bool,m.slots[:2]))
  def work(m):
   if step==1:
    m.edit(0,'Lina');m.letter(0,'L')
    m.edit(1,'Xavier');m.family(1,'Vater' if de else 'Father')
   else:
    m.edit(0,'Ivy');m.letter(0,'I')
    m.custom(0,'Summer-Winter')
    if total==4:
     m.edit(1,'Milo');m.letter(1,'M')
   save_preview(m,f'{lang}_{suffix}_{step}')
  m.scenario([1,0][:len(m.ids)],work,lang=4 if de else 1)
 m.slots=m.ids=m.multi=None
 m.last_names[:4]=['Summer']*4
def conflict(path,addr):
 m=Machine(Path(path).read_bytes(),addr)
 m.w(GEN,0x11111111)
 assert m.call(m.install)==1 and m.r(GEN)==0x11111111 and m.prot==[4,2]
 assert 'Parent lookup unavailable' in m.logs[-2]
 def pick(m):
  assert m.options[1308]==['Spielvorgabe','Eigener Name']
  m.custom(0,'Lake');manual('Mia')(m)
 m.scenario([1],pick)
 assert m.last_writes==[(0,'Lake')]
 print('PASS occupied genetics slot left alone. Custom surname and default retained.')
def pet_checks(path,addr):
 m=init(path,addr)
 m.files={VANILLA:PET_GAME,LOCAL:PET_LIST,CUSTOM:PET_GIRLS,WRONG:LIVE}
 for pet in ('dog','small_dog','cat','older'):
  for count in range(1,2 if pet=='older' else 5):
   sexes=[0,1,0,1][:count]
   for lang in (4,1):
    values=['Milo','Nala','Félix','Luna'][:count]
    def pick(m):
     for i,sex in enumerate(sexes):
      name=m.get(i)
      m.random(i);letter=m.texts[1301+i*10]
      assert letter and m.get(i)==name and any(x.startswith(letter) for x in PETS[sex])
      m.roll(i);assert m.get(i) in PETS[sex] and m.get(i).startswith(letter)
      m.undo(i);assert m.get(i)==name
      m.edit(i,values[i])
     m.command(1001)
    result=m.scenario(sexes,pick,lang=lang,pet=pet)
    assert result==m.reference(sexes,values,pet) and result[0]==list(enumerate(values))
 print('PASS 26 pet comparisons against native OK. Both languages, kittens and both dog sizes, 1-4 pets, older pet prefill, no surname writes.')
 def litter(m):
  m.edit(0,'MO');m.edit(1,'MIKA');m.edit(2,'Max')
  m.letter(3,'M');assert m.texts[1337]=='2 Namen'
  m.edit(2,'mila');assert m.texts[1337]=='1 Name'
  m.roll(3);assert m.get(3)=='Mona'
  m.edit(0,'Mona');m.roll(3);assert m.get(3)=='Mo'
  m.edit(3,'Bad?');m.command(1001)
  assert m.choice is None and not m.names and m.focus==1330
  m.edit(3,'   ');assert not m.enabled[1101]
  m.edit(3,'Möhrchen');m.random(3);assert m.get(3)=='Möhrchen'
  m.undo(3);assert m.texts[1331]=='M' and m.get(3)=='Möhrchen'
  m.truncate=True;m.command(1001);m.truncate=False
  assert m.choice is None and not m.names and not m.events and m.focus==1330
  m.command(1001)
 m.scenario([0,1,0,1],litter,pet='cat')
 m.scenario([1,0,1,0],lambda m:m.call(m.proc,0,(777,0x10,0,0)),kind='close',pet='dog')
 m.scenario([0,1,0],None,kind='sharedprofile',pet='cat')
 m.scenario([0,1,0,1],None,kind='partial',pet='dog')
 m.scenario([1],None,kind='childfail',pet='cat')
 m.scenario([1,0,1,0],manual('Alba','Alois','Alva','Anton'),kind='nodispatch',pet='cat')
 print('PASS 3 sibling exclusions, undo, invalid final name, empty and shortened names, no partial commits, emergency close and invalid panels.')
 def choose(m):
  m.browse=WRONG;m.source(2)
  assert 'Keine Tiernamen' in m.texts[1102] and m.selected_option[1104]==1
  m.browse=CUSTOM;m.source(2)
  assert m.options[1104][1]=='Wunschliste.package' and m.texts[1317]=='2 Namen (Spiel)'
  m.random(0);assert m.texts[1301]=='P' and not m.get(0)
  m.roll(0);m.roll(1);assert m.get(0) in ('Pippa','Pearl') and m.get(1) in ('Fritz','Flocke')
  m.command(1001)
 m.scenario([1,0],choose,pet='dog')
 m.files[VANILLA]=STOCK;m.files[LOCAL]=LIVE
 def human(m):
  assert m.options[1104][1]=='Live.package'
  m.letter(0,'Q');m.roll(0);assert m.get(0) in NAMES[1]
  m.source(0);m.command(1001)
 m.scenario([1],human)
 def remembered(m):
  assert m.options[1104][1]=='Wunschliste.package' and m.selected_option[1104]==1
  m.roll(0);assert m.get(0) in ('Pearl','Pippa')
  m.command(1001)
 m.scenario([1],remembered,pet='cat')
 m.files={}
 m.scenario([0],no_names,pet='dog')
 m=init(path,addr)
 m.files={VANILLA:STOCK,LOCAL:LIVE,CUSTOM:PET_LIST}
 m.scenario([1],no_names,pet='cat')
 m.files[GAME.replace(r'\SP9',r'\EP4')+r'\TSData\Res\Text\Live.package']=PET_GAME
 def game(m):
  m.roll(0);assert m.get(0) in ('Daisy','Poppy')
  m.command(1001)
 m.scenario([1],game,pet='cat',lang=1)
 m=init(path,addr)
 m.config={'PetNamesPackage':'Wunschliste.package'}
 m.files={VANILLA:PET_GAME,LOCAL:LIVE,CUSTOM:PET_GIRLS}
 m.scenario([1],remembered,pet='cat')
 print('PASS pet-only and mixed packages, EP4 game fallback, no use of Sim names for pets, independent choices, optional PetNamesPackage, manual-only mode.')
 m=init(path,addr)
 m.files={LOCAL:PET_LIST}
 if os.environ.get('PET_REFERENCE'):
  m.files[LOCAL]=Path(os.environ['PET_REFERENCE']).read_bytes()
  counts=[]
  def combined(m):
   pair=[int(m.texts[h].split()[0].replace('.','')) for h in (1307,1317)]
   assert all(pair) and m.selected_option[1104]==1
   counts.append('%d/%d'%tuple(pair))
   for i in range(2):
    m.random(i);letter=m.texts[1301+10*i]
    assert letter and not m.get(i)
    m.roll(i);assert m.get(i).upper().startswith(letter)
   m.command(1001)
  m.scenario([0,1],combined,pet='dog')
  m.scenario([0,1],combined)
  print('PASS real mixed Live.package. Pet lists %s, Sim lists %s and letter selection.'%tuple(counts))
 for lang,number in [('DE',4),('EN',1)]:
  for pet,n,label in [('dog',1,'Puppy'),('cat',1,'Kitten'),('dog',4,'Puppies'),('cat',4,'Kittens')]:
   sexes=([0,1,0,1] if pet=='dog' else [1,0,1,0])[:n]
   def preview_pet(m):
    values=['Milo','Luna','Oscar','Nala'] if pet=='dog' else ['Mila','Finn','Luna','Milo']
    for i,name in enumerate(values[:n]):
     m.letter(i,name[0])
     if m.enabled[1303+10*i]:
      m.roll(i);assert m.get(i).startswith(name[0])
     m.edit(i,name)
    save_preview(m,lang+'_'+label)
   m.scenario(sexes,preview_pet,lang=number,pet=pet)
 m.files[LOCAL]=PET_LIST
 for dpi in (120,144,192):
  m.dpi=dpi
  m.scenario([0,1,1,0],manual('Milo','Nala','Mila','Oscar'),pet='cat')
 print('PASS eight pet layout traces and four-pet windows at 96 to 192 dpi.')

def theme_checks(path,addr):
 # Expected RGB, independent of the compiled color table.
 colors={
  'Classic':('050671','99aae3','79b6c9','aebdff','050671'),
  'Starship':('ecf3ff','23273a','343b50','383f56','68758f'),
  'Clean':('1b2454','dcdfee','f5f6fb','f5f6fb','b2b8cc'),
  'Pink':('652349','f8deea','fff8fc','fff6fa','c481a2')}
 def rgb(code):return int.from_bytes(bytes.fromhex(code),'little')
 def verify(m,theme):
  m.draw()
  ink,paper,edit,button,edge=map(rgb,colors[theme])
  assert m.records[0][4]==edge
  assert m.records[int(theme=='Classic')][3]==paper
  assert [r[3] for r in m.records if r[0]=='text' and r[1]==m.texts[777]]==[ink]
  assert next(r[3] for r in m.records if r[0]=='round' and r[1][:2]==[235,73])==edit
  assert next(r[3] for r in m.records if r[0]=='round' and r[1][:2]==[298,119])==button
  assert m.control_colors[1300]==(ink,edit) and m.control_colors[1304]==(ink,paper)
 # Build a comparison directly from native draw records, including the live
 # edit and label color callbacks. Only the captions and offsets are added.
 width,height=1592,781
 sheet=[['round',[0,0,width,height],0,rgb('f6f7fb'),rgb('f6f7fb'),1]]
 controls={}
 for j,theme in enumerate(colors):
  m=init(path,addr)
  m.config={'Theme':theme}
  for sex,pet,name in [(1,None,'Dahlia'),(0,None,'Xavier'),(0,'dog','Milo'),(1,'cat','Luna')]:
   m.files={LOCAL:PET_LIST if pet else LIVE}
   def sample(m):
    m.letter(0,name[0]);m.roll(0);assert m.get(0).startswith(name[0])
    m.edit(0,name)
    assert m.controls==controls.setdefault(pet,m.controls.copy())
    verify(m,theme)
    if name==('Dahlia','Xavier','Milo','Luna')[j]:
     x,y=24+784*(j%2),60+401*(j//2)
     sheet.append(['text','Theme='+theme,[x+3,y-48,x+758,y-7],rgb('263050'),23,0])
     for entry in m.records:
      row=entry[:];i=2 if row[0]=='text' else 1
      row[i]=[coord+off for coord,off in zip(row[i],(x,y,x,y))]
      sheet.append(row)
    m.command(1001)
   m.scenario([sex],sample,lang=1,pet=pet)
  for sexes,pet in [([1,0],None),([1,0,1,0],'cat')]:
   m.files={LOCAL:PET_LIST if pet else LIVE}
   def multiple(m):
    for i,name in enumerate(('Mila','Finn','Luna','Milo')[:len(sexes)]):
     m.edit(i,name);m.random(i);assert m.get(i)==name
    verify(m,theme);m.command(1001)
   m.scenario(sexes,multiple,lang=4,pet=pet)
 Path('layout_EN_Themes.json').write_text(json.dumps([[width,height],sheet],ensure_ascii=False))
 for value,want in [(None,'Classic'),('','Classic'),('Pinkish','Classic'),('Dark','Classic'),
                    ('Starship'+' '*100,'Classic'),(' sTaRsHiP  ; dark','Starship'),
                    ('CLEAN # light','Clean'),('pInK','Pink')]:
  m=init(path,addr)
  if value is not None:m.config={'Theme':value}
  m.files={LOCAL:PET_LIST}
  def test(m):
   m.edit(0,'Luna');verify(m,want);m.command(1001)
  m.scenario([1],test,pet='cat')
 print('PASS 4 UI themes. 24 baby and pet cases across German and English, 8 INI edge cases, edit and label colors, borders, controls and Classic fallback.')

def run(path,addr):
 theme_checks(path,addr)
 pet_checks(path,addr)
 conflict(path,addr)
 m=init(path,addr)
 family_cases(m)
 twojeffs(m)
 m=init(path,addr)
 auto_language(m)
 for active in (True,False):
  m.active_sim=active
  for sexes,names in (([1],['Amélie']),([0],['Jörg']),([1,0],['Änne-Lou','Dorian']),
                      ([0,1],['Jean Luc','Zoë']),([1,1],['Łucja',"O'Neil"]),([0,0],['León','Mika'])):
   got=m.scenario(sexes,manual(*names))
   reference=m.reference(sexes,names)
   assert got==reference and got[0]==list(enumerate(names)),(got,reference)
 print('PASS 12 comparisons against native OK. Panel reference count, identity, UTF-8 name, object label, binding, refresh, notification and result match. One window, no modal-close message.')
 m.active_sim=True
 assert m.scenario([0],manual('Maximilian Alexander'))[0]==[(0,'Maximilian Alexander')]
 assert m.scenario([1,0],retry)[0]==[(0,'Anne-Sophie'),(1,'Karl')]
 assert m.scenario([1],undo_edit,lang=39)[0]==[(0,'Jule')]
 assert m.scenario([1,0],duplicate)[0]==[(0,'Quinn'),(1,'Quinn')]
 assert m.scenario([1,0],mix)[0][1]==(1,'Milo')
 for lang in (4,1):
  m.last_names[:2]=['Summer']*2
  m.scenario([1,0],initial_button,lang=lang)
  assert m.last_names[:2]==['van de Berg','Summer']
 m.last_names[:2]=['Summer']*2
 print('PASS Random and Zufall only change the initial. Empty and edited first names, last names, other twin, undo, counts and separate dice verified in English and German.')
 print('PASS blank, invalid names, edit retry with no partial twin commits, UTF-8 errors, truncation refusal, manual undo, two independent fields, automatic duplicate exclusion.')
 for kind in ['servo','adult','unavailable','missing','noprofile','nowindow',
              'dialogfail','childfail','background','nodispatch']:
  m.scenario([1],manual('Alina'),kind=kind)
 m.scenario([1,0],lambda m:m.call(m.proc,0,(777,0x10,0,0)),kind='close')
 m.scenario([0,1,1,0],None,kind='partial',pet='dog')
 m.scenario([1,0],None,kind='sharedprofile')
 print('PASS original dialog fallback for unrelated targets, missing controls and profiles, setup failure, emergency close and missing game services.')
 for sex in [0,1]:
  for key in ['']+list('ABCDEFGHIJKLMNOPQRSTUVWXYZ'):m.scenario([sex],filtered(key))
 print('PASS all 54 combinations of sex and filter in the release build.')
 for dpi in [120,144,192]:
  m.dpi=dpi;m.scenario([1,0],mix);m.scenario([0],manual('Jo'),lang=1)
 m.dpi=96
 assert LOCAL in m.attempts and VANILLA in m.attempts and UI in m.attempts
 preview_names(m)
 for lang in ('DE','EN'):preview_pair(m,lang)
 print('PASS DE/EN, singles, twins, geometry at 96 to 192 dpi. Four fallback traces produced.')
 for lang in ['DE','EN']:
  for total in (3,4):multiple_layouts(m,lang,total)
 print('PASS 8 multiple-birth traces, DE/EN, all sibling numbers, both parts, first and last names.')
 if m.preview:m.files[m.preview]=LIVE
 m.scenario([1],switch)
 m.scenario([1,0],chooser)
 def remembered(m):
  assert m.selected_option[1104]==1 and m.options[1104][1]=='Wunschliste.package'
  m.source(0);m.roll(0);assert m.get(0)=='Gamegirl'
  m.command(1001)
 m.scenario([1],remembered,lang=1)
 m.files={}
 m.scenario([1],no_names)
 print('PASS nested Downloads, game override, typed umlaut, automatic language, missing letter, picker cancellation, bad package, mixed sources, remembered selection, no files.')
 m=init(path,addr)
 m.files[UI]=image_package()
 preview_names(m)
 preview_pair(m,'EN')
 assert m.frames==[1,1,1]
 m=init(path,addr)
 m.config={'Downloads':DOWN,'NamesPackage':'Wunschliste.package','Source':'Game','DicePackage':CUSTOM+'.ui'}
 m.files[CUSTOM+'.ui']=image_package()
 def config(m):
  assert m.selected_option[1104]==0 and m.options[1104][1]=='Wunschliste.package'
  assert m.texts[1307]=='3 Namen'
  m.source(1);m.roll(0);assert m.get(0) in ('Primrose','Pia')
  m.draw();m.command(1001)
 m.scenario([1],config)
 assert m.frames==[1] and UI not in m.attempts and LOCAL not in m.attempts
 print('PASS optional INI, configured preferred file, game names on startup and UI override.')
 def grouped(m):
  count=m.texts[1307]
  assert count==('12.345 Namen' if m.lang_no==4 else '12,345 names'),count
  manual('Dahlia')(m)
 m.files[CUSTOM]=name_fixture([None,{1:['Test'+str(i) for i in range(12345)]}])
 def select_large(m):
  m.source(1);grouped(m)
 m.scenario([1],select_large)
 m.scenario([1],grouped,lang=1)
 print('PASS 5-digit name counts and German/English thousands grouping.')
 m=init(path,addr)
 m.files={VANILLA:STOCK,UI:image_package()}
 def icon(m):
  assert m.selected_option[1104]==0 and len(m.options[1104])==2
  m.roll(0);assert m.get(0) in ('Timo','Till')
  m.draw()
  m.letter(0,'Q');m.draw()
  m.letter(0,'T')
  handle=1303
  proc,kind=m.subclass[handle,1]
  m.call(proc,0,(handle,0x200,0,0,1,kind))
  m.draw();m.draw(press=handle)
  m.command(1001)
 m.scenario([0],icon)
 m.files[UI]=image_package(True)
 m.scenario([0],icon)
 assert m.frames==[1,0,2,3]*2,m.frames
 print('PASS synthetic CAS image lookup from base game, PNG and RLE TGA paths, idle, disabled, hover, pressed, clipping and cleanup. Graphics APIs simulated.')
if __name__=='__main__':
 assert len(sys.argv)>1
 for j,file in enumerate(sys.argv[1:]):run(file,0x10000000 if not j else 0x39000000)
 print('SHA256',hashlib.sha256(ASI.read_bytes()).hexdigest())
 print('Test doubles for Win32, controls, services, profiles, string helpers and saved data. No live birth test.')

