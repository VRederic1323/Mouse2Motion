from pathlib import Path as P
import re,csv,hashlib,collections
base=P('Original/sdkdump_manorlords')
ref=P('Work/ref')
out=P('Docs/Data')
def write(name,header,rows):
 with (out/(name+'.csv')).open('w',newline='',encoding='utf-8-sig') as f:
  w=csv.writer(f,delimiter=';');w.writerow(header.split('|'));w.writerows(rows)
topics={
'PlayerController':'MLPlayerController_C PlayerController',
'PlayerPawn':'MyPawnCPP_BP3_C PawnCPP Pawn',
'Kamera':'PlayerCameraManager CameraComponent SpringArmComponent PawnCPP',
'Enhanced Input':'EnhancedInputLocalPlayerSubsystem InputMappingContext InputAction EnhancedInputComponent EnhancedPlayerInput',
'Maus':'PlayerController MyPawnCPP_BP3_C',
'Gebäude':'SMBuildingMaster SMBuilding PawnCPP MLBuildingCardWidget',
'Straßen':'Road RoadFork RoadLink PawnCPP RTSMultiEngineCPP',
'Gelände':'LandscapeProxy HitResult GameplayStatics RTSMultiEngineCPP PawnCPP',
'Einheiten':'Squad SquadHandle SMUnit UnitMovementComponent PawnCPP',
'Auswahl':'PawnCPP RTSMultiEngineCPP MainUICPP_C',
'HUD':'HudCPP BP_HudCPP_C MainUICPP_C HUD',
'UMG':'UserWidget Widget WidgetLayoutLibrary CanvasPanelSlot',
'Slate':'PointerEvent Geometry InputEvent Anchors SlateBrush',
'Menüs':'MenuPawn MLGameStartScreen MainUICPP_C',
'Ressourcen':'Resource ResourceNode ResourceLookup RTSMultiEngineCPP'}
cat=collections.defaultdict(list)
for topic,names in topics.items():
 for n in names.split():cat[n].append(topic)
cfg=(ref/'plugins/motion2mouse_config.txt').read_text(encoding='utf8',errors='replace')
names=set()
for k,v in re.findall(r'(?m)^(hud_move|popup_hide|popup_containers|nohit|popup_nohit)=(.*)$',cfg.split('[game:Frostpunk2')[0]):
 names.update(x.strip() for x in (v.split(',')[:1] if k=='hud_move' else v.split(',')) if x.strip())
mats=set(re.findall(r'prop = "(\w+)"',(ref/'scripts/motion2mouse_world.lua').read_text(encoding='utf8',errors='replace')))
records=[];matches=collections.defaultdict(list);hashes=[];found=set()
for f in sorted(base.rglob('*.hpp')):
 b=f.read_bytes();p=str(f.relative_to(base));hashes.append((p,hashlib.sha256(b).hexdigest()))
 t=b.decode('utf8','replace')
 for key in re.findall(r'\bget_(\w+)\(',t):
  if key in names|mats:matches[key].append(p)
 if f.stem in cat:
  found.add(f.stem)
  for line,s in enumerate(t.splitlines(),1):
   if ('(' in s and s.strip().endswith(';')) or re.match(r'struct \w+.*\{',s):
    records.append((', '.join(cat[f.stem]),p,line,'Accessor' if re.search(r'\b(get|set)_',s) else 'Typ' if s.startswith('struct ') else 'Methode',s.strip()))
write('SDK','Themen|Header|Zeile|Art|Deklaration',records)
write('Headers','Header|SHA256',hashes)
write('Bindings','Name|Ziel|Direkt_im_Ziel|Alle_Getter',[(k,'RTSMultiEngineCPP' if k in mats else 'MainUICPP_C',int(any(P(p).stem==('RTSMultiEngineCPP' if k in mats else 'MainUICPP_C') for p in matches[k])),' | '.join(matches[k])) for k in sorted(names|mats)])
print(len(hashes),len(records),len(found),cat.keys()-found,len(names),len(mats))
print('missing',[(k,matches[k][:1]) for k in sorted(names|mats) if not any(P(p).stem==('RTSMultiEngineCPP' if k in mats else 'MainUICPP_C') for p in matches[k])])

