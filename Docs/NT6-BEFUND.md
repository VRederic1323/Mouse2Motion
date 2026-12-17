# NT6-Befund · 15.12.2026 · Manor Lords / SteamVR

## Daten und Grenzen

Aus NativeTarget-6-20261215-121218-000/Logs-20261215-123603-352.zip wurden UEVR.txt, SteamVR-Client.txt, Diagnose.txt, Messwerte.txt und Profil.csv geprüft. Analyse, Profilsicherung (47 Dateien, Manifest stimmt) und SaveGames-Kopie (29 Dateien) unter Artifacts/SteamVR-Phase2/Auswertung-123603. DLL SHA256 56684F5B921176DF0625CC0C39DDFE935BDA83F33BF0B932F7005DF080100465 und Startkennung passen zu NT6. Abweichungen zum Paket betreffen config.txt, data/interaction_config_dev.json, data/motion2mouse_gui.json, imgui.ini und log.txt. Keine Speicherprüfung des geladenen Moduls.

Frederic bestätigt Fixierung, Outside-Hover und Einwohnerinformationen im Panel. Panelklicks blieben wirkungslos. Keine Aussage über einzelne Zielknöpfe aus dem Log allein.

## Eingabe und Abweichung zur Referenz

| Zeit | Eingabe | UV → Client Down | Up | Dauer |
|---|---|---|---|---|
| 12:35:51.081 | 74 Trigger rechts | 0,49877 / 0,50652 → 957 / 546 | .232 bei 1085 / 609 | 151 ms |
| 12:35:51.352 | 75 Trigger rechts | 0,62194 / 0,56420 → 1193 / 608 | .564 bei 1064 / 609 | 212 ms |

Beide im View-Modus, kein Spatial. Projektion, Panelhit, Slate, Fokus und Pose jeweils 1, Overlay und Schutzflag 0. Pixel passen zur Umrechnung auf 1920 × 1080 mit Breite und Höhe minus eins (gerundete Logwerte). Die Endpunkte liegen rund 143 bzw. 129 Pixel vom Druckpunkt entfernt. Ein Release außerhalb desselben Knopfes bleibt möglich. PostMessageA meldete Einreihung. Weder Empfang noch Slate-Capture oder OnClicked sind damit nachgewiesen.

Der Vergleich 4be3025 → 2801144 ergibt denselben Weg über Triggerhysterese, Belegung, Paneltest, Projektion ohne Panelglättung, Engine-Cursor, optionalen Windows-Cursor, Buttonausgabe und gepaarte Freigabe. Kein neuer Slate-Klick oder UMG-Handler. Neu sind Fixierung und Freigabe bei Pawn-Wechsel sowie Messungen der Weltselektion. Die Übergabe der Geometrie an Present erzeugt keinen Klick. Kein Hinweis auf einen neuen Mutex als Ursache. Sichtbares Overlay und UI-Hit bestätigen keine klickbaren Kinder.

NT5.1 hatte 45 UI-Downs über SendInput, NT6 49 plus zwei Nachrichten. Von 51 entfallen fünf aufs Menü, 37 auf Hand, sieben auf Spatial und zwei auf View. Bei 26 Hand-, allen sieben Spatial- und beiden View-Downs steht main_tabs_HB auf 3 (HitTestInvisible inklusive Kinder), bei zehn weiteren auf 1 (Collapsed), nur einmal auf 4. In NT5.1 kein UI-Down mit Leiste auf 3. Ab 12:32:19.138 ist 3 bereits vor der Klickserie sichtbar. Das erklärt blockierte Kinder dieser Leiste. Die Zustände anderer Knöpfe sind daraus nicht ableitbar.

Im Code können Solo-, Overlay- und Welt-HUD-Sicherungen den temporären Outside-Schutzwert 3 übernehmen und nach Ende des Schutzes erneut setzen. Der Weltpfad berücksichtigte nur einen Slot. Auch hud_mode=1 überschreibt den Mausweg, ohne ihn beim Ausschalten zurückzusetzen. Der Endstand enthält hud_mode=false und click_postmessage=0 in der Textkonfiguration. Der genaue Umschaltzeitpunkt und eine alleinige Ursache aller Ausfälle bleiben offen.

## Laufzeit

59 Ausgaben (51 UI, acht Welt, davon sechs Outside nach sechs Aufträgen), 58 reguläre Up und ein Abbruch bei Flächenwechsel um 12:34:04.362 (61). 18 ignorierte Up, 17 gesperrte Versuche (9 Rand, 5 Panel verfehlt, 3 außerhalb des Bildes). Keine fehlende Freigabe oder Antwort. 85 Free- und 13 Spatial-Messungen, vier Gaze-Messungen. 82/103 Panel- und 74/114 Weltstichproben gezeichnet. Sechs ungültige Posen. 78 Vergleiche (38 Cursor- und Kamerapaare, 31 Laserpaare, 78 Winkel), P95 Hand–Cursor 58186,31, Hand–Kamera 311,68, Hand–Laser 357,85, Winkel 5,575 Grad. Keine Gleichsetzung der Treffer.

6267 M2M2-Einträge. 26535 Ticks in 189 Fenstern, Mittel 398,42 µs, P95 der Fenster 776,4 µs, Spitze 49872,6 µs. Die Spitze bleibt relevant, keine Zuordnung zu einem Klick oder GPU-Zeit möglich. Keine Present-, PreTick-, Lua-, Target-, Identitäts-, Release-, Schreib- oder Drop-Fehler. 161 UEVR-Fehler umfassen 60 DX12-Initialisierungsfehler, sechs Backbuffer/Retry-Meldungen, 62 vfunc-Suchfehler, weitere Scan-, Stereo-, Slate-, CVar-, Hook-, Typ- und Konfigurationsmeldungen. Auch die Slate-Hook-Fehler und DInput/XInput-Zeitüberschreitungen sind keine knopfbezogenen Empfangsnachweise. 375 UEVR-Warnungen betreffen 373-mal die bereits eingehängte vtable und je einmal FSceneView und die UObject-Chunkgröße. Das Fenster 12:31:15.131 mit der höchsten Spitze lag im Weltmodus. Von 988 SteamVR-Zeilen liegen 115 im Laufzeitfenster, darunter drei Warnungen um 12:29:34.521 zu rechts X/Y/System. Keine davon benennt den rechten Trigger.

## Einwohner und räumliche Anzeige

934 Hover-Proben. PawnCPP.hoverUnit lieferte 74 VAMP_DefaultUnit, drei Ochsen und zwei Hasen. Bei diesen 79 Proben war MainUICPP_C.whiteTooltipBorder 76-mal sichtbar, dreimal eingeklappt. Auch ohne Einheit 86-mal sichtbar. SquadTooltip (squadTooltip_C, CanvasPanel_0) war bei den Einheitentreffern eingeklappt. 102 Proben ohne auflösbare Anzeige. Originalrenderpfad, floaterWidgets durchgehend -1 (kein lesbares Array), 14 Instanzproben mit Einheit ohne gesicherte Übereinstimmung. Um 12:30:59.141 bei Ray 1213 lag VAMP_DefaultUnit_C_2147467120 bei 21807,9 / 34619,5 / 782 (Index 0 von 4). InstancedStaticMeshComponent_2147467097 hatte das Profil Custom und hitComponentMatch=0. Kein Beleg für einen direkten nativen Treffer.

SDK-Kandidaten unter Original/sdkdump_manorlords sind _Game_UI_HUD_MainUICPP/MainUICPP_C.hpp mit whiteTooltip(), WhiteTooltipRT und translatedTooltipText sowie _Script_ManorLords/SMUnit.hpp mit DisplayName. Wahrscheinlich ist der weiße Tooltip beteiligt. Aufruf, Statusquelle, Bindung des Textes und eindeutige Instanz sind offen. Nächste Prüfung über Slot.Parent, WidgetTree und Typen bei wechselnden hoverUnit-Instanzen. Erst nach Übereinstimmung von Inhalt, Instanz und Weltposition eine getrennte Stereoanzeige erwägen. Keine Kollisions- oder Widgetänderung.

## Gebäude

5642 gültige Rays, 5108 Fehlschläge, ein Reset. 113 Identitätsproben (74 Landscape, 39 leer), 226 zusätzliche Kollisionsproben. Sieben linke Auswahlversuche auf Landscape mit Cursor-Master, fünf Übergänge leer → eins (940, 3822, 5172, 5778, 8242), 7692 unklar, 7707 gleich. Kein direkter Gebäudebeleg. PawnCPP-Schemata für setBuildingSelected (16 Bytes, Objekt und Bool), selectBuildingSilent und deselectBuilding (je 8), deselect_buildings und selectHoveredBuilding (0), getSelectedBuildings (16, Objektarray als Rückgabe) wurden gelesen. Keine Funktionsausführung daraus ableiten. Vor nativer Auswahl wiederholt dasselbe Ziel über Treffer, Gebäudeteil, Eigentümer, Cursor-Master und Auswahl vor/nach A → B → leer nachweisen. Bis dahin nur bestehende Mausauswahl.
