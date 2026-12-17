# Manor Lords · natives Tabletop-VR

SteamVR bleibt primär. NT7.3 ist experimentell gesichert. [NT8-Test](TARGETING-TEST.md) und [NT7.3-Befund](NT7.3-BEFUND.md).

## NT8 – Spatial Floating Icons & Assignment Visualization

Frederic hat NT8 ausdrücklich freigegeben. Die originalen räumlichen Tooltips und Gebäudefenster sind keine Voraussetzung mehr. Vorrang haben die gelben Bögen, danach Floating Icons. Parallel wird die bestätigte eigene Einwohneranzeige erweitert.

1. **Gelbe Zuordnungsbögen zuerst.** Für jeden Bogentyp den ursprünglichen Renderpfad und die Quelldaten verfolgen. Start- und Endpunkte mit den zugehörigen Spielobjekten, Gültigkeitsdauer, Sichtbarkeit, Aktualisierung und Entfernung dokumentieren. Jede Beziehung muss durch die originale Zuordnungslogik belegt sein. Keine Ableitung allein aus räumlicher Nähe.
2. Alle originalen Floating Icons inventarisieren, insbesondere Ressourcen-, Gebäude- und Einwohnerindikatoren. Je Element anhand der Laufzeit zwischen UMG, Canvas HUD, SplineComponents, Meshes, Materialien, Niagara oder einem anderen Renderpfad unterscheiden. Keine dieser Möglichkeiten ist vorab als Ergebnis gesetzt.
3. In beiden Augen Tiefe, Verdeckung, Sichtbarkeit und Lesbarkeit prüfen. Bereits korrekte Darstellung belassen. Wo Korrekturen nötig sind, originale Ressourcen, Renderpfade, Zustände und Spielinformationen erhalten. Keine doppelte Anzeige.
4. Anker und Bogenenden bei World Grab, World Scale und World Rotation gemeinsam mit der Spielwelt transformieren. Aktualisierungen bei Bewegung, neuer Zuordnung, Objektverlust, Laden und Weltwechsel prüfen. CPU- und GPU-Kosten, Skalierung und Lebensdauer bei vielen sichtbaren Elementen messen.

## Spatial Interactive Building Panels

Zurückgestellt wie die originalen räumlichen Tooltips. Nach dem gescheiterten SteamVR-Texturversuch später FWidgetRenderer, ein separates Unreal RenderTarget und native WidgetComponent mit originaler Klasse und Datenbindung für einzelne Widgets prüfen. Die technische Machbarkeit ist offen. Das vollständige originale Gebäudeinformationsfenster soll über dem ausgewählten Gebäude als interaktives stereoskopisches World-Space-Widget erscheinen. Vor jeder Anzeige den tatsächlich ausgewählten BuildingMaster eindeutig dem Fenster zuordnen. Bei Wechsel, Abwahl, Objektverlust oder Weltwechsel Bindung und Eingabefokus bereinigen.

Eine gemeinsame Spatial-Widget-Architektur für Tooltips, Floating Icons und interaktive Gebäude- und Einheitenfenster untersuchen. Originale UMG-Widgets über WidgetComponent und eine native Laserinteraktion prüfen. Alle Schaltflächen, Funktionen, Datenbindungen und Aktualisierungen erhalten. Ankerposition, Größe und Ausrichtung gemeinsam mit der Welt bei World Grab, World Scale und World Rotation aktualisieren.

Nur der tatsächliche Flächentreffer erhält UI-Vorrang, sonst bleibt die Welt bedienbar. Echte Modalität und Pause beachten. Keine doppelte Eingabe. Originale 2D-Ausgabe erst nach vollständiger praktischer Bestätigung von Darstellung und Bedienung deaktivieren. Bei Ausfall zum Original zurückkehren.

## Funktionsumfang Manor Lords

1. Belegung bestätigt, militärischer Rahmen offen.
2. Cyan-Laser und Hitmarker bestätigt.
3. [Gebäudeauswahl](NT6-A.md) nach Eigentümer-, Treffer- und Auswahlbelegen.
4. [Originalanzeigen](NT6-B.md) nach gesicherter Bindung und Renderprüfung.
5. Free bestätigt, [Spatial](NT6-C.md) räumlich bestätigt, UI-Reaktion erneut prüfen.
6. Outside bestätigt, für fixiertes Panel erneut abnehmen.
7. Native Einheitenauswahl nach eindeutiger Zuordnung zum SquadHandle.
8. Native Mehrfachauswahl.
9. Native Truppenbefehle.
10. Native Gebäudeplatzierung und Straßenbau.
11. Räumliche Symbole und Zuordnungsbögen gemäß NT8.
12. Weitere räumliche UMG-Oberflächen.
13. World Grab nach bestätigter Zielerfassung.
14. Zweihand-Skalierung.
15. Weltrotation.
16. Vollständiger Tabletop-Modus.
17. Performance-Optimierung.
18. OpenXR und VDXR erst danach.
19. Optional Mixed Reality und Passthrough.
20. Virtuelle Hände und Fingeranimationen.

First Person bleibt ausgeschlossen. Keine zusätzliche Engine oder anderen Spiele.

## Erst nach vollständiger Fertigstellung von Manor Lords

Geplante Umbenennung von Motion2Mouse zu Mouse2Motion, Abkürzung M2M. Langfristige Ziele sind ein gemeinsamer M2M Core, spielspezifische Game Adapters und ein grafischer M2M Launcher mit Spielebibliothek, Mod-Installation, Headsetauswahl, Controllereditor, automatischer Profilsicherung und Updates sowie ein integriertes VR-Backend. Nur dokumentiert. Keine Umbenennung, keine neuen Buildpfade, kein Launcher und keine Vorarbeiten an anderen Spielen.
