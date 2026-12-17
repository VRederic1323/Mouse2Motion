# NT8 · Zuordnungsbögen und Floating Icons

## Priorität 1 · gelbe Bögen

Beleg aus Original/sdkdump_manorlords/_Script_ManorLords, keine Laufzeitfreigabe. SMBuildingMaster.hpp 189–190 und 496–497 enthält bDrawPeopleConnections, drawPeopleArcs() und drawMarketArcs(). Es gibt also getrennte Kandidaten für Personen und Märkte. HudCPP.hpp 105 ff. enthält drawArcs, DrawHUD(), drawArc(Vector& Start, Vector& End, Color& Color, float& Thickness) und clearDrawList(). Der Dump enthält für drawArcs nur void*. Die generierten .cpp-Dateien enthalten keine Spiellogik. BP_HudCPP_C wurde in NT7.3 als aktives HUD gesehen. Damit ist der Canvas-HUD-Pfad der erste Prüfkandidat. Der tatsächliche Aufruf, der Zusammenhang der drei Methoden, die Farbe, Bogenform und das Bezugssystem der Endpunkte bleiben offen. Feld- und Truppenpfade des Pawn sind keine Nachweise für gelbe Familienbögen. Kein belegter Spline-, Material-, Mesh- oder Niagara-Pfad dafür.

SMBuildingMaster.assignedFamilyIDs und occupantFamilyIDs, Region.workerFamilies, WorkerFamily.familyMembers, familyHome, assignedTo, familyStall und SMUnit.workerFamilyID erlauben getrennte Abgleiche. Auch Markt, Saison, Vieh und Zugverbindungen sind voneinander zu trennen. Die Position eines nahegelegenen Gebäudes oder eine Array-Zeilennummer gilt nie als Zuordnungsbeleg.

Assignment Arcs ON aktiviert ausschließlich lesende Stichproben vor und nach dem Engine-Tick (vier Paare pro Sekunde). arcSchema prüft Funktionen am tatsächlich ausgewählten Gebäude und am HUD. arcFrame protokolliert Flag, Typ und Listenlänge mit den Familien-IDs. arcData liest höchstens drei Originalzeilen mit reflektierten Feldnamen, Vektoren, Farben und numerischen Werten. familyLink prüft rotierend höchstens 48 Familienzeilen je Nachprobe und meldet nur direkte Objektgleichheit. Keine Fremdarrays übernehmen oder freigeben. Namen und Adressen werden nicht über Weltwechsel als Identität fortgeschrieben. Ein fehlender Listeneintrag kann auch durch Clear innerhalb von DrawHUD entstehen.

Erst nach positiver Zuordnung und bestätigtem 2D-Fehler die Originalvektoren in beiden Augen über die gemeinsame Ray.h-Transformation prüfen. Sichtbarkeit, Neuzuweisung, Auswahlverlust, Löschung und Weltwechsel aus dem Spiel übernehmen. Ohne diese Belege würde ein neuer Bogen eine Beziehung oder eine Geometrie erfinden.

## Priorität 2 · Symbolinventar

| Anzeige | SDK-Kandidaten | Zu klären |
|---|---|---|
| Ressourcen | HudCPP.resIron, resStone, resClay, resBerries, resBg und DT_HudIcons, HudIconData.iconTexture | Listen-ID und Originaltextur zum konkreten Vorkommen |
| Gebäude und Produktion | MainUICPP_C.floaterWidgets, UpdateOrRemoveBuildingFloaterWidgets, BuildingFloater_C.building, bldType, problemIcon, extAvailable, HudCPP.buildProgress | UMG-Instanz, Sichtbarkeit und Weltobjekt |
| Warnungen | HudCPP.warningFood, warningJobs, problem_storage, problem_water, problem_homeless | tatsächlicher Anzeigepfad und Kontext |
| Einwohner und Status | HudCPP.alertSick, alertDead, NeedIcon.screenPos und ItemId | Einheit und Anzeigezeitpunkt |
| Truppen | PawnCPP.squadIconDrawList, SquadIcon.screenPos und squadID, HudCPP.squadRibbon, recruitProgress | Identität und Screen-Space gegen echte Tiefe |

HudCPP.drawIconTexture(Icon&), drawIcon und drawList sowie Icon.ID, Pos, scale, progress, Tint und Texture sind konkrete Kandidaten. IconCluster enthält Icons und iconIDs. Ein Texture2D-Verweis belegt keine sichere Übernahme seiner GPU-Ressource. UMG-Image/SlateBrush, MaterialInstance, Sprite, Billboard, Mesh und WidgetComponent sind anhand einer sichtbaren Originalinstanz zu prüfen. Floating Icons ON erfasst zweimal pro Sekunde gepaarte iconFrame- und rotierende iconData-Proben. Größeneinstellungen sind vorgemerkt. Es werden keine Ersatzsymbole erzeugt.

Je Element erst im Headset zuordnen. A bedeutet bereits korrekt räumlich, B weltgebunden mit falscher Stereotiefe, C nur Bildschirmkoordinaten, D nur Hauptpanel. A bleibt unangetastet. C und D haben im SDK Kandidaten, ohne praktischen Nachweis bleibt die Zuordnung offen. Die gelben Bögen haben Vorrang. Keine World-Grab- oder Skalierungsgesten.
