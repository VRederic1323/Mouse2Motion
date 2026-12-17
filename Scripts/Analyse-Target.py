import sys,re,statistics,math,csv,collections
from pathlib import Path
src,dst=map(Path,sys.argv[1:3])
dst.mkdir(exist_ok=True)
def lines(name):return (src/name).read_text(encoding="utf-8-sig").splitlines()
log=lines("UEVR.txt")
msgs=[l.split("[M2M2] ",1)[1] for l in log if "[M2M2] " in l]
assert msgs==[l.split("[M2M2] ",1)[1] for l in lines("Diagnose.txt") if "[M2M2] " in l]
def save(name,rows):
    with (dst/(name+".csv")).open("w",encoding='utf-8-sig',newline="") as f:
        out=csv.DictWriter(f,fieldnames=list(dict.fromkeys(k for row in rows for k in row)),delimiter=";")
        out.writeheader();out.writerows(rows)
def values(line):return dict(re.findall(r"(\w+)=([^\s]+)",line))
def point(txt):return tuple(map(float,txt.split(",")))
def quant(vals):
    a=sorted(vals)
    return (len(a),round(statistics.median(a),3),round(a[math.ceil(.95*len(a))-1],3),round(max(a),3)) if a else ()
errors=collections.Counter()
for l in log:
    m=re.match(r"^.*?\[(error|warning|critical)\] (.*)",l)
    if m:errors[m[1],re.sub(r"\b(?:0x)?[a-f0-9]{8,}\b","ADDR",m[2])]+=1
save("UEVR-Befunde",[dict(Level=k[0],Meldung=k[1],Anzahl=v) for k,v in errors.items()])
import datetime
day=datetime.date.fromisoformat(log[0][1:11]).strftime('%b %d %Y')
steam=[l for l in lines('SteamVR-Client.txt') if day in l and log[0][12:24]<=l[16:28]<=log[-1][12:24]]
print('steam',len(steam),len([l for l in steam if '[Info]' not in l]))
for label in ("identity","context","collision","outcomes","probeTime","panelMode","route","panelState","resident","residentText","residentBinding","residentExit","popupCheck","inventoryRoute","namePlate","nameSkip","buildingCheck","mapView","mapRay","splitCost","slateCost","windowEdge","construction","tabsRecovery","guiPanel","panelOptions","arcFrame","arcData","arcSchema","familyLink","iconFrame","iconData","residentInfo","spatialUI","microCost","spatialScale","outsideImpact","overlayKey","slowProbe","scaleSetting","popupCost","textureTest","geometry","freePose","gripPose","router","schema","selection","hover","hoverOrigin","floater","instanceProbe","renderCost","replyCost","stageCost","traceCost"):
    rows=[dict(timestamp=l[12:24],**values(l.split("[M2M2] ",1)[1])) for l in log if "[M2M2] "+label+" " in l]
    if rows:
        save(label,rows)
        if label=="outcomes":print(label,{k:sum(int(r[k]) for r in rows) for k in rows[0] if k!="timestamp"})
        if label=="probeTime":print(label,quant([float(r["ms"]) for r in rows]))
# Join by the actual ray sent for the press, never the nearest sampled hover.
def indexed(label):
    return {r['id']:r for r in (values(line) for line in msgs if line.startswith(label+' ')) if 'id' in r}
ident=indexed('identity')
ctx=indexed('context')
states={(r['id'],r['phase']):r for r in (values(line) for line in msgs if line.startswith('selection '))}
checks={(r['id'],r['phase']):r for r in (values(line) for line in msgs if line.startswith('buildingCheck '))}
trials=[]
for line in msgs:
    if not line.startswith("route action=worldDown "):continue
    r=values(line)
    if r['logical']!='left' or r['mode']!='select':continue
    k=r['id']; hit=ident.get(k,{}); context=ctx.get(k,{})
    before,after=(states.get((k,phase),{}) for phase in ('before','after'))
    actor=hit.get('actor','-')
    master=actor if actor.startswith('SMBuildingMaster/') else hit.get('master','-') if actor.startswith('SMBuilding/') else '-'
    target=master.split('/')[-1]
    result='unknown'
    if after.get('count','-1')!='-1' and before.get('count','-1')!='-1':
        if after['count']=='0':result='empty'
        elif target!='-' and target in after['members'].split(','):result='includesMaster'
        elif int(after['count'])<=6:result='other'
    trials.append(dict(ray=k,input=r['input'],panel=r['panel'],actor=actor,master=master,
        localOwner=hit.get('localOwner','?'),cursor=context.get('building','?'),
        before=before.get('members','?'),after=after.get('members','?'),observed=result,
        getterBefore=checks.get((k,'before'),{}).get('equal','?'),
        getterAfter=checks.get((k,'after'),{}).get('equal','?'),
        part=context.get('part','?'),cursorMatch=context.get('matches','?')[:1]))
if trials:save('Gebaeudeklicks',trials)
impacts=[];panels=[];frames=[]; rays=[]; panel=None; posebad=0; poses={}; cand={}
for l in log:
    if '[M2M2] ' not in l:continue
    s=l.split('[M2M2] ',1)[1];v=values(s)
    if s.startswith('impact '):impacts.append(dict(time=l[12:24],**v))
    if s.startswith('target mode='):panels.append(dict(time=l[12:24],**v))
    if s.startswith('panel '):panel=v['anchor']
    if s.startswith('pose '):poses[s.split()[1]]=v['sane']
    if s.startswith('mapping='):
        x,y=point(v["rawUV"]);cx,cy=point(v["lastClient"])
        f=dict(time=l[12:24],mode=v["mapping"],anchor=panel or '-',aim=poses.get('R'),target=v['target'],u=x,v=y,px=cx,py=cy,
            inside=int(0<=x<=1 and 0<=y<=1 and v['target']=='1'),
            residualPx=round(math.hypot(cx-min(1,max(x,0))*1919,cy-min(1,max(y,0))*1079),2))
        frames.append(f);panel=None
    if s.startswith('cameraUE='):f.update({k:value for k,value in v.items() if k!='px'})
    if s.startswith('tick '):f.update(v)
    if s.startswith('candidate '):cand[v['id']]=v
    if not s.startswith('compare id='):continue
    row={**f,**cand[v["id"]],**v}
    def tag(key):return 'hit' if ',' in v[key] else v[key]
    flags=[]
    for k in ['hand','laser','cursor','camera']:
        if tag(k)!='hit':flags.append(k+'-'+tag(k))
    if tag('hand')=='hit':
        d=math.dist(point(v['start']),point(v['hand']))
        row["distance"]=round(d,2)
        if d>8000:flags.append('beyondLaser')
    if not f['inside']:flags.append('offscreen')
    if f['residualPx']>10:flags.append('pixelResidual')
    for key in ['handCursor','handCamera','handLaser','angleDeg','originDelta']:
        if v[key]!='na':row[key]=float(v[key])
    rays.append(row);row['flags']=flags
for k in ['handCursor','handCamera','handLaser','angleDeg','originDelta']:
    q=quant(r[k] for r in rays if r[k]!='na');print(k,q)
    if q:
        for r in rays:
            if r[k]!='na' and r[k]>q[2]:r['flags'].append(k+'AboveP95')
for r in rays:r['flags']=','.join(r['flags']) or 'regular'
for k in ['scale','channel','squadType']:print(k,collections.Counter(r[k] for r in rays).most_common(5))
for k in ['cursorUnit','cursorBuilding','part']:print(k,sum(r[k]!='-' for r in rays))
for k in ['hand','laser','camera','cursor']:print(k,collections.Counter(('hit' if ',' in r[k] else r[k]) for r in rays))
for k in ['grip','hold','-']:
    rows=[f for f in frames if f['mode']=='slate' and f['anchor']==k]
    print('slate',k,len(rows),sum(f['inside'] for f in rows),quant(f['residualPx'] for f in rows if f['inside']))
for k in [0,1]:
    rows=[r for r in rays if r['inside']==k]
    print('inside',k,len(rows),quant(r['handCursor'] for r in rows if r['handCursor']!='na'))
print('laser misses >8000',sum(r.get('distance',0)>8000 and r['laser']=='miss' for r in rays))
print('flags',collections.Counter(t for r in rays for t in r['flags'].split(',')))
if rays:print('yaw/pitch',[(round(min(a),2),round(max(a),2)) for a in [[math.degrees(math.atan2(y,x)) for x,y,z in map(lambda r:point(r['projectDir']),rays)],[math.degrees(math.asin(max(-1,min(1,z)))) for x,y,z in map(lambda r:point(r['projectDir']),rays)]]])
for f in frames:
    f['flags']=','.join(k for k,b in [('invalidPose',f['aim']=='0'),('noIntersection',f['target']=='0'),('offscreen',not f['inside']),('residual>10px',f['residualPx']>10),('peak>1ms',float(f.get('wall_max_us',0))>1000)] if b) or 'regular'
print('frameflags',collections.Counter(k for f in frames for k in f['flags'].split(',')))
save("Strahlen",rays);save("Fenster",frames)
if panels:save('Panel',panels)
if impacts:save('Welt',impacts)
both=[r for r in rays if r['cursorUnit']!='-' and r['cursorBuilding']!='-']
if both:save('Doppelt',both)
for r in both:print('both',r['id'],r['time'],r['cursorUnit'],r['handCursor'],r['hand'])
print('world',quant([float(i['dist']) for i in impacts if i.get('valid')=='1']),collections.Counter(i.get('scale') for i in impacts))
print('peak',sorted([(float(f.get('wall_max_us',0)),f['time'],f['mode']) for f in frames],reverse=True)[:5])
print('err',sum(v for (k,msg),v in errors.items() if k=='error'))

