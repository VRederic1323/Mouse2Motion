"""Check NT3–NT5 route.csv in recorded order. IDs are optional only for NT3."""
import csv, sys
from pathlib import Path
from collections import Counter

folder = Path(sys.argv[1])
with (folder/'route.csv').open(encoding='utf-8-sig') as file:
    rows = list(csv.DictReader(file,delimiter=';'))
active, queued, ignored = {}, {}, {}
pairs, problems = [], []
print(Counter(r['action'] for r in rows))
seen = set()
for r in rows:
    a,b,k = r['action'],r['button'],r.get('input')
    if b=='-1': continue
    def check(test, why):
        if not test: problems.append((r['timestamp'], b, k, why))
    if a in ('queue','uiDown','blocked'):
        check(b not in active and b not in queued,'overlap')
        if k:
            check(k!='0' and k not in seen,'duplicate input')
            seen.add(k)
    if a=='queue': queued[b]=r
    if a=='blocked': ignored[b]=r
    if a in ('uiDown','worldDown'):
        if a=='worldDown':
            q=queued.pop(b,{})
            check(q and q.get('input')==k and r['id']!='0' and r['worldHit']=='1','world queue')
        else: check(r['uiHit']=='1' and r['panel']!='none','UI route')
        active[b]=r
    if a in ('up','cancel','retryUp','shutdownUp'):
        d=active.pop(b,{})
        if not d and b in queued and a=='cancel':
            d=queued.pop(b)
            check(d.get('input')==k,'pending cancellation')
        else:
            check(d and d.get('input')==k,'release')
            if d: pairs.append([d['timestamp'],r['timestamp'],b,k,d['id'],d['panel'],d['action'],a,r.get('reason')])
        if a=='cancel': ignored[b]=r
    if a in ('panelMoved','modeChanged','hudBlocked','cursorMismatch','expired','failed'):
        queued.pop(b,None)
        ignored[b]=r
    if a=='ignoredUp':
        old=ignored.pop(b,{})
        check(old and old.get('input')==k,'ignored release')
with (folder/'Paare.csv').open('w',encoding='utf-8-sig',newline='') as file:
    out=csv.writer(file,delimiter=';')
    out.writerow('down up button input ray panel path end reason'.split())
    out.writerows(pairs)
print('pairs',len(pairs),'active',list(active),'pending',list(queued),'unpaired physical',list(ignored),'issues',problems[:12])
if active or queued or problems: sys.exit(1)
