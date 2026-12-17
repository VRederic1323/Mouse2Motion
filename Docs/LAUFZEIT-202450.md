# Hand-ray-1 · Test am 14.12.2026

Frederic hat alle 24 Aufgaben durchgeführt. Handmenü und bisherige Funktionen bestätigt, Abweichung zwischen Laser und Cursor je nach Gaze-Panelposition. Git-Tag v2.0-hand-ray-1-confirmed auf ce9141d.

## Beweiskette

Logs-20261214-202450-836.zip SHA-256 B483A0D857C3A1F43090BBB1A399EDC73A14CAC640676F4F30812BCFABDCA46C. UEVR.txt entspricht log.txt im Profilmanifest. PluginLoader meldet m2m.dll, init meldet hand-ray-1 und API 2.39.0. DLL SHA-256 C1537C48E83A831581BD749695B31CC1395F1772E324B594ACE443234EB1C996 stimmt in Testpaket, Profil.csv und aktuell gesicherter Datei überein. x64 und PDB verifiziert. Gegenüber dem Import änderten sich config.txt, data/motion2mouse_gui.json und imgui.ini, log.txt kam hinzu. Der spätere Snapshot unterscheidet sich vom Archiv in config.txt, imgui.ini und log.txt. Das spätere Profil-Log gehört zu einem neuen Lauf ab 20:26:39. Aussagen hier beziehen sich nur auf das ZIP von 20:06:55 bis 20:24:42.

Alle 6362 M2M2-Einträge aus Diagnose.txt mit UEVR.txt abgeglichen. Die Messwerte aus Messwerte.txt wurden anhand der Rohdaten überprüft. Unter Artifacts/SteamVR-Phase2/Auswertung-202450/Analyse stehen Fenster.csv, Strahlen.csv und UEVR-Befunde.csv mit allen Zeilen bzw. gruppierten Befunden. Reproduktion mit Python und Scripts/Analyse-Target.py gefolgt von Log- und Ausgabeordner. Die CSVs enthalten keine Spieldateien.

## Fehler und Risiken

- Alle 163 Error-Zeilen bis 20:07:06. UEVR-Start und Grafik initialisieren sich trotz 60 D3D12-Fehlversuchen und sechs Backbuffer-/Setup-Meldungen. Die Reflection- und Renderer-Suche meldet unter anderem 62 vfunc-Fehlversuche, fehlende Slate-Symbole, alternative Suchpfade, Stereo-, Viewport-, Instruktions- und Emulationsfehler. PostInitProperties wird ausdrücklich mit Absturzrisiko gemeldet. Keine pauschale Entwarnung. Die vollständige Liste mit Häufigkeiten steht in UEVR-Befunde.csv.
- Konfigurationsfehler bei camera_state.json und config_default.json. Nicht gefundene Grafik-CVars. Beim Fixieren von r.AllowOcclusionQueries blockierte UEVR einen potenziell schädlichen Schreibzugriff. Das alte Profil enthält den auffälligen Wert 1606871760. Diesen Eintrag im neuen Testprofil auslassen. Kein Beleg für tatsächlich korrumpierten Speicher. Eingabe-Hooks für xinput1_3 und dinput8 liefen in Timeouts, Controllerdaten und Eingaben blieben vorhanden.
- Sechs Warnungen betreffen SceneView-Suche, UObjectArray-Ersatzgröße und vier bereits registrierte Stereo-Hooks. Die 112 SteamVR-Zeilen im Testzeitraum enthalten drei Warnungen zu button::click rechts für x, y und system. Bestehende Bindungen beibehalten. Weitere Info-Meldungen betreffen übersprungene Suchkandidaten, Emulation und Slate-Suchalternativen.
- Eine eigene Lua-Ausnahme als Info um 20:08:00.109. In interaction.lua 728 fehlte K2_GetComponentLocation während eines Übergangs. Der bisherige Gültigkeitstest allein genügt nicht. Aufrufe absichern und alte Treffer verwerfen. Keine C++-Tick-Ausnahmen oder Vergleichsfehler.
- 531 OpenVR-Messungen, 72.839 Ticks über 530 nichtleere Fenster. Mittel 165,22 µs, Fenster-P95 235,91 µs. 31 Fenster mit Einzelspitze über 1 ms, Maximum 18,7873 ms. CPU-Zeitanteil der Diagnostik und GPU-Zeit sind nicht isoliert. 2091 Eingabemeldungen, kein Detailverlust. Zehn Brückenschreibvorgänge ohne gemeldeten Fehler, je 531 Lua-Antworten. Acht unplausible Einzelposen, darunter Trackingverlust am Ende mit zweimal gehaltenem Menüanker.

## Geometrie und Ausreißer

230 Vergleiche, Kanal 0 und stets 100 Unreal-Einheiten pro Meter. 201 Hand-, 201 Kamera-, 215 Cursor- und 124 Lasertreffer. Die separat erfassten 531 Mesh-Abfragen enthielten 284 Fehlschläge und 61 Treffer am gerundeten Ursprung. Nullentfernung und ungültige Posen nicht für einen Trefferpunkt verwenden.

| Betrag | Anzahl | Median | P95 | Maximum |
|---|---:|---:|---:|---:|
| Hand zu Cursor | 201 | 93,95 | 2815,04 | 57125,54 |
| Hand zu Kamera | 201 | 53,79 | 239,48 | 3302,85 |
| Hand zu Laser | 124 | 17,445 | 430,63 | 1292,94 |
| Winkel in Grad | 230 | 0,179 | 2,897 | 8,173 |
| Differenz der Ursprünge | 230 | 7,94 | 8,12 | 9,34 |

Abstände in Unreal-Einheiten. 74 der 106 Laserfehlschläge liegen bei Handtreffern über der alten Reichweite von 8000. Ein stabiler Versatz der Ursprünge um rund 8 cm ist mit unterschiedlichen Ankern vereinbar. Der Vergleich allein beweist weder einen Grip-Fehler noch eine bestimmte Achsenvertauschung. Aus projectDir folgen horizontale Zielrichtungen von −170,24 bis 161,48 Grad und vertikale von −50,98 bis 31,74 Grad. Das sind Strahlrichtungen. Die vollständige Kamerarotation wurde nicht geloggt. Bei world_flat=1 verwendet die Projektion Kamera-Yaw und entkoppelte Neigung. Die Handposition ist relativ zum Standing Origin mit inverser Referenzbasis ausgedrückt. Änderungen des Maßstabs sind in den 230 Vergleichen nicht beobachtbar.

25 Vergleiche außerhalb des Viewports. Bei acht davon mit Hand- und Cursortreffer beträgt die Mediandifferenz 7039,555 gegenüber 86,82 innerhalb. Der alte Cursor klemmt an den Bildrand. 85 Vergleiche zeigen mehr als 10 Pixel Restabweichung zwischen geklemmtem UV und letztem Clientpixel. Glättung, Drag-Sperre und zeitlicher Versatz sind mögliche Beiträge. Die Flags in Strahlen.csv markieren fehlende Treffer, Reichweite, Rand, Pixelabweichung und alle Werte oberhalb des jeweiligen P95. Keine Kausalität aus einzelnen Ausreißern ableiten.

279 Slate-Fenster, davon 97 Grip, zwei Hold und 180 ohne Anker-Meldung. 69 Grip- und 159 weitere gültige UV-Punkte liegen im Panel. Ihr Pixelrest bei 1920 × 1080 hat Median 9,1 bzw. 5,37 und P95 69,14 bzw. 78,49. Kein geloggter Handanker beweist keinen Gaze-Modus. Die Panelpose wurde für diese Fenster nicht gespeichert. Eine Regression nach exakter Gaze-Position ist daher nicht quantifizierbar. Der bisherige sichtbare Strahl traf Weltgeometrie über eine andere Komponente als der analytische Slate-Schnitt. Parallaxe wächst bei einem nahen oder schräg gesehenen Panel. Die alte Glättung und Randbegrenzung vergrößern den sichtbaren Versatz. Im neuen Test Modus, Lage, UV, Tiefe und ausgegebenen Cursor zusammen protokollieren.

## Entscheidung

63 Gebäudehinweise, 29 Einheitenhinweise, zehn gleichzeitig. Keine Gebäudeteile identifiziert. hoverSquadID ist StructProperty, kein validierter SquadHandle. Kein bestätigter Besitzer oder Abgleich mit einem tatsächlichen Treffer-Actor. Deshalb nur visueller Test. Keine native Auswahl und keine zusätzliche Eingabe.
