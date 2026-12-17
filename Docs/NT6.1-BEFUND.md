# NT6.1 · praktische Abnahme und Laufzeitbefund vom 15.12.2026

Frederic bestätigt die wiederhergestellten Panelklicks und die übrige Bedienung. In der Kartenansicht fehlt der Laser. Referenz v2.0-native-target-6.1-confirmed auf 1d2e71a, zusätzlicher Rückweg v2.0-native-target-5.1-confirmed. Keine gesonderte Gaze-Abnahme aus diesen Logs ableiten.

## Identität und Sicherung

NativeTarget-6.1-20261215-124958-522/Logs-20261215-130740-343.zip. Initialisierung 12:54:30.704, native-target-6.1, API 2.39.0, DLL im Profilmanifest und in der extrahierten Referenz 97A4642E967347B0C8D2B68431E60CC2A210645944A57E13D4FB3AAE5976A371. Dateien unter Artifacts/SteamVR-Phase2/Auswertung-130740. Referenz 46 Dateien, laufzeitnahes Profil 47 (gegen Profil.csv geprüft), SaveGames 29, Analyse mit CSV-Tabellen sowie A.txt und B.txt. Die zwei Diagnosequellen stimmen für alle 16248 M2M2-Einträge überein.

## Eingabe und Kamera

153 Down (74 UI und 79 Welt), 152 normale Up und Abbruch 124 um 13:04:43.889 beim HUD-Schutz nach bereits gesendetem Down. 153 linke Fenster-Down und 153 Up. Acht ignorierte Up, keine offenen Paare, kein fehlender Rückruf, keine Release-Fehler. 20 Hover- und zehn Druckproben am Bauknopf (je fünf bei Probe 1 und 4). Alle UI-Downs über SendInput, 69 Hand, drei Menü, zwei Spatial.

| Eingabe | Zeitpunkt | Befund |
|---|---|---|
| 52 | 12:58:52.783 | Straßenmodus, Outside am geschützten Rand gesperrt |
| 125 | 13:04:49.120 | Handpanel verfehlt |
| 140–144 | 13:06:20.481 bis 13:06:22.106 | 28158, 28202, 28217, 28229, 28275 jeweils reason=1, kein blockierender Treffer |

Von 84 Aufträgen betrafen 82 Outside. 77 davon ausgegeben, fünf nach Trace verworfen. Zusammen mit zwei früh gesperrten Versuchen ergeben sich sieben. Kein Klick durch die UI als Ersatz. Sieben GUI-Einträge nur hand, Geometrie 320 Hand, 30 Spatial, zwölf Menü, 312 Free-Messungen. Kein Gaze in den 216 Moduswechseln oder Stichproben. Kein Beleg für defekte Gaze-Messung, explizit nachtesten.

Um 13:06:20.660 liegt die Kamera bei Z 204788,01. Vom Strahlstart Z 204735,33 endet der bisherige 100000-UU-Trace bei Z 139326,20. Hand, Kamera, Cursor und Laser verfehlen. 13 Kameraproben über 100000. Das passt zur Karte, ihr Zustand wurde bisher nicht aufgezeichnet. Im Außenpfad verbirgt Lua zunächst die UE-Kapsel, ein Miss zeichnet sie nicht neu und C++ löscht beide Overlays. UI-Treffer benutzen unabhängig davon die Slate-Ebene. 103/136 Panelproben und 370/423 Weltproben gezeichnet. 25960 gültige Antworten, 5281 Miss, ein Reset, keine Überlappungs-, Ursprungs-, ungültigen oder steckengebliebenen Antworten. Sechs ungültige Posen. 255 Vergleichsproben, Hand–Cursor Median 100,525 und P95 4506,24 UU bei 212 Paaren. Keine Gleichsetzung der Treffer.

## Auswahl

423 Identitäten, 846 Kollisionsproben. 355 Landscape, 53 leer, neun SMBuilding, fünf SMBuildingMaster, einmal Pawn. Acht Übereinstimmungen des Masters mit hitBuilding. Von 20 linken Auswahlproben endeten 18 auf Landscape. Bei 18360 und 24370 führen unterschiedliche SMBuilding-Teile zu eigenen Masters 2147461169 und 2147441572. Jeweils stimmen Eigentümer, Cursor und Mausergebnis leer → genau dieser Master. hitBuildingPart ist leer. Sechs leere Nachzustände, ein unbekannter, elf weitere ohne direkten Mastervergleich. Kein gesicherter nativer Wechsel oder Abwahl. Die zwei positiven Fälle sind keine Freigabe beliebiger Ziele.

PawnCPP-Laufzeitschema und SDK stimmen hinsichtlich der Parameterformen überein. setBuildingSelected (0x20401, 16 Bytes, Objekt und Bool), selectBuildingSilent und deselectBuilding (0x4020401, je 8 Bytes, Objekt), deselect_buildings (0x20401, keine Argumente), getSelectedBuildings (0x14020401, 16 Bytes, Array von Objektzeigern). Offen sind Rückgabevergleich mit selectedBld, Wechsel A → B, Abwahl eines zuvor tatsächlich selektierten Ziels und Nebenwirkungen der Schreibfunktionen auf HUD und Spielzustand. Silent garantiert keine sichtbare Aktualisierung. Nächste Probe nur über den lesenden Getter an denselben Klickgrenzen.

## Einwohner und Originalanzeige

56 residentText-Proben, 55 VAMP_DefaultUnit und ein Ochse, elf verschiedene Instanznamen, 27 Wechsel zwischen aufeinanderfolgenden Proben. Immer MainUICPP_C_2147475197, WidgetTree_2147475196, RichTextBlock WhiteTooltipRT sichtbar mit vis4. Direkter Parent ist toltipBorder_ColoredRim, nie whiteTooltipBorder. Der weiße Rahmen war bei allen 56 sichtbar, aber auch 604-mal ohne Einheit. whiteTooltip vorhanden, DisplayName ist StrProperty, translatedTooltipText ist TextProperty. Diese Metadaten beweisen keine konkrete Textbindung oder Statusquelle. Zeitlich wiederverwendeter Textblock, kein Nachweis zur Zerstörung durch Weltwechsel.

Elf Strahlproben mit fünf Einheiten und fünf Mesh-Instanzen. Beispiel 1973 um 12:55:40.430, VAMP_DefaultUnit_C_2147467033, Index 1 von 2, Position -8765,0 / 78046,7 / 2211,0. Nie hitComponentMatch oder sameItem. Das Spiel liefert den Hover. Kein direkter Einheitentreffer. floaterWidgets in allen 1911 Proben nicht als Objektarray lesbar. BuildingFloater.lua und WidgetComponent bleiben isoliert, weil eindeutige Bindung, Rendernachweis und sichere Vermeidung einer zweiten Anzeige fehlen.

## Aufwand und Fehler

49894 Ticks in 390 Fenstern, Mittel 1152,88 µs (NT4 183,47, NT5.1 387,87, NT6 398,42), Fenster-P95 2202,96, Spitze 24663,1 um 12:55:36.434. Nach Modus der Endprobe gewichtet Welt 1123,94 und Slate 1206,36 µs. Szenen und Modusanteile unterscheiden sich.

| Stichprobe in µs | Median | P95 |
|---|---:|---:|
| Panelgeometrie inkl. OpenVR | 1039,6 | 2079,7 |
| NT6 zum Vergleich | 328,2 | 709,4 |
| Routing | 19,2 | 35,5 |
| Hover inkl. Widgetabfragen | 25,9 | 31,6 |
| Diagnose am Berichtstick | 259,9 | 313,9 |
| Target-Finish | 38,2 | 52,5 |
| Present bei veröffentlichter Pose | 2,0 | 2,1 |
| Synchronisierte Kopie | 0,1 | 0,2 |
| Versand bis Lua-Antwort | 1407 | 2040,1 |

Messungen liegen teils auf anderen Threads oder in anderen Phasen. Nicht addieren. Die Geometrie ist der wichtigste beobachtete Kandidat. Der Zeitunterschied ist durch die 56 Textproben allein nicht plausibel. 391 Lua-Welt- und Interaktionsmeldungen sowie 89 Ereignismeldungen sind Stichproben. Lua-Trace und Inspektion mit grober Uhr (0–1 ms). Keine vollständigen UObject-Scans. Keine GPU-Messung.

Keine Present-, PreTick-, Drop-, Fault-, Schreib-, Lua-, Identitäts-, Target-, Vergleichs- oder Hide-Fehler. 162 UEVR-Fehler (62 Utility, 60 DX12-Initialisierung, je acht Scan und Stereo, sieben CVar, sechs D3D12, vier Emulation, sieben weitere zu Typ, Slate, Viewport, UObject, JSON und Eingabe-Hooks). Vier Warnungen. Details in Analyse/UEVR-Befunde.csv. 108 SteamVR-Zeilen im Zeitfenster, drei außerhalb Info. Kein Beleg für einen konkreten Karten-Overlayfehler.
