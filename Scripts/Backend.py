"""Static cross-check of the local UE backend, matching MSF7 PDB and reference."""
from pathlib import Path as P
import re,struct,hashlib,uuid,sys,json
folder=P(sys.argv[1]) if len(sys.argv)>1 else P.home()/'Downloads'/'uevr (2)'
dll=(folder/'UEVRBackend.dll').read_bytes()
sym=(folder/'UEVRBackend.pdb').read_bytes()
sha=lambda b:hashlib.sha256(b).hexdigest()
u=lambda b,p:struct.unpack_from('<I',b,p)[0]
assert sha(dll)=='1a34cf65e4c12002ec967ed167ddda4e1cc7ae1da82157d0e279597beddeed75'
bs=u(sym,32);size=u(sym,44);base=u(sym,52)*bs
d=b''.join(sym[x*bs:x*bs+bs] for x in [u(sym,base+i*4) for i in range((size+bs-1)//bs)])
skip=0 if u(d,4)==0xffffffff else (u(d,4)+bs-1)//bs
info=u(d,(1+u(d,0)+skip)*4)*bs
ident=sym[info+12:info+28];age=u(sym,info+8)
assert b'RSDS'+ident+struct.pack('<I',age) in dll
commit=b'4ee5c6b6162dee2291fc75f9dfc57667f6d45a2d'
assert commit in dll
# CodeView S_PUB32 and S_GDATA32 both encode segment:offset before name.
entries=[]
for name,kind in [(b'?g_plugin_version@@3UUEVR_PluginVersion@@A',0x110e),(b'g_plugin_version',0x110d)]:
 i=sym.index(name+b'\0')
 record,flags,off,segment=struct.unpack_from('<HIIH',sym,i-12)
 assert record==kind
 entries.append((segment,off))
assert entries[0]==entries[1]
pe=u(dll,60)
table=pe+24+struct.unpack_from('<H',dll,pe+20)[0]
sec=table+40*(segment-1)
assert off+12<=u(dll,sec+16)
fileoff=u(dll,sec+20)+off
api=struct.unpack_from('<III',dll,fileoff)
assert api==(2,39,0)
evidence=dict(Backend=sha(dll),Commit=commit.decode(),PDB=sha(sym),GUID=str(uuid.UUID(bytes_le=ident)),Age=age,Symbol='g_plugin_version',Section=segment,SectionOffset=hex(off),FileOffset=hex(fileoff),API='.'.join(map(str,api)))
print(evidence)
P('Docs/Data/Backend.json').write_text(json.dumps(evidence,indent=2)+'\n')
