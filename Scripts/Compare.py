"""Static PE comparison. Work/<variant>/bin/m2m.dll are optional experiment inputs."""
from pathlib import Path
import struct,re,collections,hashlib,csv
def parts(p):
 b=p.read_bytes()
 pe=struct.unpack_from('<I',b,60)[0]
 n,_,_,_,sz=struct.unpack_from('<HIIIH',b,pe+6)
 sections={}
 for i in range(n):
  name,vsize,va,size,off=struct.unpack_from('<8sIIII',b,pe+24+sz+40*i)
  sections[name.rstrip(b'\0')]=b[off:off+min(size,vsize)]
 r=sections[b'.rdata']
 strings=set(re.findall(rb'[ -~]{5,}',r))|{s[::2] for s in re.findall(rb'(?:[ -~]\0){5,}',r)}
 lengths=collections.Counter(y-x for x,y,z in struct.iter_unpack('<III',sections[b'.pdata']))
 code=sections[b'.text']
 return strings,lengths,code
ref,lengths,code=parts(Path('Work/ref/plugins/m2m.dll'))
with open('Docs/Data/Comparison.csv','w',encoding='utf-8-sig',newline='') as f:
 w=csv.writer(f,delimiter=';')
 w.writerow(['Stand','SHA256','TextBytes','Strings','Fehlend','Extra','Unwind','GleicheLängen','Gemeinsame16Byte'])
 chunks=set(code[i:i+16] for i in range(0,len(code)-15,16))
 for p in [Path('Work/ref/plugins/m2m.dll'),*sorted(Path('Work').glob('*/bin/m2m.dll')),Path('Work/bin/m2m.dll')]:
  s,l,c=parts(p)
  name=p.parts[1]
  row=[name,hashlib.sha256(p.read_bytes()).hexdigest(),len(c),len(s),len(ref-s),len(s-ref),sum(l.values()),sum((lengths&l).values()),len(chunks&set(c[i:i+16] for i in range(0,len(c)-15,16)))]
  w.writerow(row)
  print(name,*row[2:])
  if name in ['v44','v42','v432','v45','bin']: print('missing', sorted(ref-s)[:8],'extra',sorted(s-ref)[:6])
