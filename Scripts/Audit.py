"""Read-only local archaeology. Run at project root with Python 3.11+."""
from pathlib import Path as P
from collections import defaultdict, Counter
import csv,hashlib,io,re,struct,uuid,zipfile,subprocess,json
out=P('Docs/Data')
out.mkdir(parents=True,exist_ok=True)
db=r'D:\vs2006\VC\Tools\MSVC\14.52.37025\bin\Hostx64\x64\dumpbin.exe'
def sha(b):return hashlib.sha256(b).hexdigest()
def save(name,head,rows):
 with (out/(name+'.csv')).open('w',encoding='utf-8-sig',newline='') as f:
  w=csv.writer(f,delimiter=';');w.writerow(head.split('|'));w.writerows(rows)
def values(rx,t):return ' | '.join(sorted(set(re.findall(rx,t))))
def pdb(b):
 u=lambda buf,p:struct.unpack_from('<I',buf,p)[0]
 bs=u(b,32);size=u(b,44);base=u(b,52)*bs
 d=b''.join(b[x*bs:x*bs+bs] for x in [u(b,base+i*4) for i in range((size+bs-1)//bs)])
 skip=0 if u(d,4)==0xffffffff else (u(d,4)+bs-1)//bs
 p=u(d,(1+u(d,0)+skip)*4)*bs
 return str(uuid.UUID(bytes_le=b[p+12:p+28])),u(b,p+8)
large={};paths=[];raw={};errors=[];archives=[];sets=defaultdict(dict)
exts='cpp h hpp lua luax json txt ini vcxproj filters slnx dll dllx pdb exp lib'.split()
def add(p,b,typ):
 h=sha(b);paths.append((p,h,typ,len(b)));raw.setdefault(h,(typ,b if len(b)<64000000 else b'',p))
 if len(b)>=64000000:large[h]=pdb(b)
 if typ in ['cpp','h','hpp','vcxproj','slnx']:sets[str(P(p).parent)][P(p).name]=h
def scan(z,p,depth=0):
 for item in z.infolist():
  n=item.filename.replace('/','\\');typ=n.split('.')[-1].lower()
  if item.is_dir() or 'sdkdump\\' in n.lower() or typ not in exts+['zip']:continue
  if item.file_size>256000000:errors.append((p+'!'+n,'>64 MB'));continue
  f=p+'!\\'+n
  try:
   b=z.read(item)
   if typ=='zip' and depth<3:
    archives.append((f,sha(b),len(b)))
    with zipfile.ZipFile(io.BytesIO(b)) as sub:scan(sub,f,depth+1)
   elif typ!='zip':add(f,b,typ)
  except Exception as e:errors.append((f,str(e)))
for r in csv.DictReader(open('Bericht/Dateien.csv',encoding='utf-8-sig'),delimiter=';'):
 p=P(r['Pfad']);typ=r['Typ'].lstrip('.').lower()
 try:
  if typ=='zip':
   with p.open('rb') as f:h=hashlib.file_digest(f,'sha256').hexdigest()
   archives.append((str(p),h,p.stat().st_size))
   if h.lower()!=r['SHA256'].lower():errors.append((str(p),'Hash geändert'))
   with zipfile.ZipFile(p) as z:scan(z,str(p))
  else:
   b=p.read_bytes()
   if sha(b)!=r['SHA256'].lower():errors.append((str(p),'Hash geändert'))
   add(str(p),b,typ)
 except Exception as e:errors.append((str(p),str(e)))
for p in [*P('Work/bin').glob('m2m.*'),*P('Recovery/src').glob('*'),*P('Recovery/include/uevr').glob('*'),P('Recovery/M2M.vcxproj'),*P('D:/Motion2MouseProjekt/UEVR_Profiles_SDK').glob('*/scripts/**/*.lua'),*P('D:/Motion2MouseProjekt/UEVR_Profiles_SDK').glob('*/scripts/**/*.luax')]:
 if not any(str(p)==r[0] for r in paths):add(str(p),p.read_bytes(),p.suffix[1:])
save('Files','Pfad|SHA256|Typ|Bytes',paths)
save('Archives','Pfad|SHA256|Bytes',archives)
bins=[];symbols=[];texts=[];functions=[];proj=[];keys={};code={}
cache=P('Work/audit');cache.mkdir(parents=True,exist_ok=True)
def dump(b,typ):
 f=cache/(sha(b)+'.'+typ)
 if not f.exists():f.write_bytes(b)
 if sha(f.read_bytes())!=f.stem:raise ValueError('Cache hash mismatch')
 return subprocess.check_output([db,'/nologo','/headers',*(['/symbols'] if typ in ('exp','lib') else ['/exports','/imports']),str(f)],stderr=subprocess.STDOUT).decode('cp1252','replace').replace('\r','')
for h,(typ,b,p) in raw.items():
 if typ in ['dll','dllx','pdb','exp','lib']:
  try:
   if typ=='pdb':
    if b.startswith(b'BSJB'):
     bins.append([h,typ,'Portable PDB','','','','','','','','',p]);continue
    g,a=large[h] if h in large else pdb(b)
    names=sorted(set(x.decode('ascii') for x in re.findall(rb'\?(\w+)@Motion2Mouse@@',b)))
    symbols.extend((h,n) for n in names)
    bins.append([h,typ,g,a,'','','',len(names),'','','',p]);continue
   d=dump(b,typ)
   def one(rx):
    m=re.search(rx,d);return m[1] if m else ''
   exports=values(r'(?m)^\s*\d+\s+[A-F0-9]+\s+[A-F0-9]{8}\s+(\S+)',d)
   if typ in ('exp','lib'):exports=values(r'\|\s+(create_plugin|uevr_plugin_\w+)',d)
   imports=values(r'(?mi)^ +([\w.-]+\.dll)\s*$',d)
   calls=values(r'(?m)^ +[A-F0-9]{1,5} ([?@\w$]+) *$',d.partition('Section contains the following imports:')[2])
   bins.append([h,typ,one(r'RSDS, \{([^}]+)').lower(),one(r'RSDS, \{.+?\}, (\d+)'),one(r'RSDS, \{.+?\}, \d+, (.*)'),one(r'(\w+) machine'),one(r'([\d.]+) linker version'),'',exports,imports,calls,p])
  except Exception as e:errors.append((p,str(e)))
  continue
 t=b.decode('utf-8-sig','replace')
 if typ in ('vcxproj','slnx'):
  proj.append((h,p,values(r'<PlatformToolset>(.*?)<',t),values(r'<LanguageStandard>(.*?)<',t),values(r'<AdditionalIncludeDirectories>(.*?)<',t),values(r'<(?:ClCompile|ClInclude|Project) (?:Include|Path)="([^"]+)',t)))
 if typ in ('cpp','h','hpp','lua','luax','txt','json','ini'):
  code[h]=t
  keys[h]=set(re.findall(r'(?:\bkey|\bk)\s*==\s*"([\w.]+)"',t))
  if typ in ('txt','ini'):keys[h].update(re.findall(r'(?m)^\s*([\w.]+)\s*=',t))
  if typ=='json':
   try:
    obj=json.loads(t)
    if isinstance(obj,dict):keys[h].update(obj.keys())
   except ValueError:errors.append((p,'JSON nicht lesbar'))
  ver=values(r'(?i)\bv\d{1,3}(?:\.\d+)*[a-z]?\b|config_version=\d+',t)
  games=values(r'(?i)(?:\[game:([^\]]+)\])',t)
  cls=values(r'(?:Class |ScriptStruct |Function )?/(?:Script|Game)/[\w./]+',t)
  reflect=values(r'(?:find_function|call_function|get_property|set_property)(?:<[^>]+>)?\(L?"([.\w]+)"',t)
  lua=values(r'(?:uevr[\w.:]+|json\.\w+|(?:motion2mouse|m2m)[\w.-]*\.(?:txt|json))',t)
  names=values(r'(?:local\s+)?function\s+([\w.:]+)\s*\(',t)
  texts.append((h,typ,p,ver,games,cls,reflect,lua,names,' | '.join(sorted(keys[h])),values(r'#include\s*[<"]([^>"]+)',t)))
  if typ=='cpp':
   # Brace counting after masking comments and literals. Store text hashes, not semantic equivalence.
   masked=re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',lambda m:' '*len(m[0]),t,flags=re.S)
   for m in re.finditer(r'(?m)^[ \t]*(?:[\w:<>,*&]+[ \t]+)+((?:\w+::)+~?\w+|create_plugin)\s*\([^;{}]*\)\s*(?:const\s*)?\{',masked):
    if m[1].startswith('std::'):continue
    depth=1
    for end in re.finditer('[{}]',masked[m.end():]):
     depth+=1 if end[0]=='{' else -1
     if not depth:
      fn=t[m.start():m.end()+end.end()]
      functions.append((h,m[1],t.count('\n',0,m.start())+1,sha(fn.replace('\r','').encode()),len(fn)));break
save('Binaries','SHA256|Typ|GUID|Age|PDB|Arch|Linker|PDB_Namen|Exporte|DLLs|Importe|Beispiel',bins)
save('PdbNames','PDB_SHA256|Motion2Mouse_Symbol',symbols)
save('Source','SHA256|Typ|Beispiel|Versionsmarker|Profile|UE_Pfade|Reflection|Lua_Bridge|Lua_Funktionen|Schlüssel|Includes',texts)
save('Functions','Datei_SHA256|Name|Zeile|Block_SHA256_LF|Zeichen',functions)
save('Projects','SHA256|Pfad|Toolset|Sprache|Includes|Dateien',proj)
save('Errors','Pfad|Befund',errors)
print('files unique archives bins texts funcs errors',len(paths),len(raw),len(archives),len(bins),len(texts),len(functions),len(errors))
print(Counter(x[1] for x in bins))
print([(x[2],x[3],x[7]) for x in bins if x[1]=='pdb'])
print([(x[-1],y[-1]) for x in bins if x[1]=='pdb' for y in bins if y[1].startswith('dll') and x[2:4]==[y[2],int(y[3] or 0)]])

groups=[];variants=[];master=sets[r'Recovery\src']
def subset(files):
 return {n:h for n,h in files.items() if n not in ['pch.cpp','pch.h','API.h','API.hpp','Plugin.hpp','framework.h'] and n.endswith(('.cpp','.h','.hpp'))}
def signature(d):return sha('\n'.join(n+'='+h for n,h in sorted(subset(d).items())).encode())
for folder,d in sorted(sets.items()):
 if 'UEVR-master.zip!' in folder or not any(n.endswith('.cpp') and n!='pch.cpp' for n in d):continue
 sub=subset(d); source='\n'.join(code[h] for h in sub.values())
 clean=re.sub(r'//[^\n]*|/\*.*?\*/','',source,flags=re.S)
 active=set.union(*(keys[h] for h in sub.values()))
 missing=set(subset(master))-set(sub)
 names=[n for h,n,*_ in functions if h in sub.values()]
 dup=sorted(k for k,v in Counter(names).items() if v>1)
 profiles=values(r'\[game:([\w.-]+)\]',source)
 tags=values(r'(?i)\b(?:Tempest|ZeroSpace|ManorLords|Frostpunk2|Ancestors|Homeworld3|TheAscent|BattlefleetGothic2|Stormgate|War Mongrels)\w*',source)
 if signature(d)==signature(master):game='Manor Lords';why='hoch: v45-Dateisatz und Profilvergleich'
 elif 'tempest' in folder.lower():game='Tempest Rising';why='mittel: Pfad/Variante'
 elif 'm2m3' in folder.lower() or 'M2M_Cable.cpp' in d:game='Mehrspiel-Zweig';why='mittel: Module und m2m3-Projekte'
 elif 'Tempest' in source and 'click_sync' in active:game='Tempest / mehrere';why='mittel: Kommentar und Klickkorrektur'
 elif 'ManorLords' in source:game='Manor Lords / mehrere';why='niedrig: Klassen oder Vorlagen'
 else:game='offen';why='kein eindeutiger Spielbeleg'
 groups.append((signature(d),folder,game,why,tags,profiles,', '.join(sorted(sub)),', '.join(sorted(missing)),', '.join(dup),len(active),len(names),values(r'(?i)\bv4\d(?:\.\d+)?[a-z]?\b',source)))
 flags=['chord','canvas_hud_class','overlay_button','ground_rect_source','overlay_source','popup_panel','nohit','panel_park','click_sync','gui_override','world_pitch','laser_hover','hover_haptics']
 variants.append([signature(d),folder,*[int(k in active) for k in flags],*[int(n in sub) for n in ('M2M_Laser.cpp','M2M_Turn.cpp','M2M_Cable.cpp')],values(r'Motion2Mouse::(\w+)\s*\(',clean)])
save('Versions','Satz_SHA256|Ordner|Zuordnung|Evidenz|Textmarker|Vorlagen|Module|Fehlt_ggü_v45|Mehrfachnamen|KeyAnzahl|Funktionen|Versionsmarker',groups)
save('Features','Satz_SHA256|Ordner|'+'|'.join(flags)+'|Laser|Turn|Cable|Methoden',variants)
print(len(groups),len(set(x[0] for x in groups)))

def matched(h):
 return next((s[0] for s in bins for x in bins if x[0]==h and x[2] and s[1]=='pdb' and (s[2],str(s[3]))==(x[2],str(x[3]))),'')
profiles=[]
for folder in sorted(P('D:/Motion2MouseProjekt/UEVR_Profiles_SDK').iterdir()):
 if not folder.is_dir():continue
 matches=[(P(n),h) for n,h,t,size in paths if n.startswith(str(folder)+'\\') and '!' not in n]
 scripts=[p.name for p,h in matches if p.suffix in ('.lua','.luax') and p.parent.name=='scripts']
 for p,h in matches:
  if p.suffix in ('.dll','.dllx'):
   profiles.append((folder.name,p.name,h,matched(h),' | '.join(sorted(scripts))))
 if scripts and not any(x[0]==folder.name for x in profiles):profiles.append((folder.name,'','','',' | '.join(sorted(scripts))))
save('Profiles','Profil|Datei|SHA256|Passende_PDB|Skripte',profiles)
def funcs(folder):
 return {(name,fn) for h,name,line,fn,length in functions if h in sets[folder].values()}
delta=[]
for sig,folder,*_ in groups:
 base=funcs(r'Recovery\src'); here=funcs(folder)
 for name in sorted({n for n,_ in base|here}):
  v={x for n,x in base if n==name};o={x for n,x in here if n==name}
  delta.append((sig,folder,name,'gleich' if v==o else 'zusätzlich' if not v else 'fehlt' if not o else 'abweichend'))
save('Delta','Satz|Ordner|Methode|Vergleich_mit_v45',delta)


