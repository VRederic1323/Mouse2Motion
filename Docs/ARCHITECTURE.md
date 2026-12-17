# Motion2Mouse 2.0 · Architekturentwurf

## NT7.1 · Inventar und optionaler Einwohnername

Die Popup-Wache behält Solo, X zum Schließen und automatisches Öffnen. Bei aktivem Outside wird die automatische Pause für genau ein als Gebäudefenster erkanntes Inventar ausgelassen. Die zweite Pausenquelle beim Öffnen beachtet dieselbe Ausnahme. Bereits erkannte Spielerpause wird nicht per Leertaste aufgehoben. Weder ein anderes Fenster noch eine abweichende Auswahl geben die Welt frei.

Die Prüfung liest die Slots von inventory_canvas und DynamicBigPanels. Genau ein Inventory_C im ersten Container muss mit MLInventoryScreen.building denselben Master wie die einzelne Auswahl selectedBld besitzen. Keine weiteren Kinder im zweiten Container, kein aktives renameFullscreen, keine Pause, kein Menü. Bei fehlender eindeutiger Zuordnung bleibt der Zugang gesperrt. Die Klasse ist SDK-belegt. Das konkrete Kind im Lauf benötigt Bestätigung durch popupCheck. Bei einem abweichenden Wrapper ist die Ausnahme absichtlich nicht aktiv.

Nur bei diesem Fenster darf trotz Popup- und Solo-Flags der bisherige strenge Outside-Test stattfinden. Beim tatsächlichen Außenstrahl wird der Inventar-Canvas zusätzlich zum bisherigen HUD temporär gegen Hit-Tests abgeschirmt. An der Oberfläche wird der gesicherte Zustand zurückgesetzt. Der Weltklick prüft Kontext und Geometrie erneut. Es gibt keinen zweiten Mausklick. Native Auswahl bleibt gesperrt, siehe NT7-BEFUND.md.

### Namensanzeige

Separat aktivierbarer, rein lesender Namensprototyp über ein eingabefreies OpenVR-Overlay. Einziges Ziel ist die aktuelle lebende VAMP_DefaultUnit_C aus PawnCPP.hoverUnit. Geprüft werden der Originalrahmen, die Bindung an toltipBorder_ColoredRim, DisplayName, K2_GetActorLocation mit einzelner Vector-Rückgabe und anschließend die weiterhin gleiche Hover-Instanz. Kein Zugriff auf den FText-Inhalt. Kein zweites vollständiges UMG-Fenster und keine Veränderung an Kollision, Statusanzeige oder Originalwidget.

Dieselbe Kamera- und Controllerbasis wie beim Raycaster transformiert die Differenz zwischen Actor und Strahlursprung zurück in den stehenden OpenVR-Raum. Die Position berücksichtigt UU pro Meter und einen konfigurierbaren Höhenversatz. Das Quad dreht sich zum Auge, mit begrenzter entfernungsabhängiger Größe. Keine Trennung in zwei Bildschirmkoordinaten. Als Compositor-Overlay besitzt es keinen Tiefentest mit der Szene. Verdeckung, tatsächliche Lesbarkeit und Tiefe sind im Headset zu prüfen.

Aktualisierung höchstens alle 40 ms im Weltpfad, sofortige Ausblendung unter anderem bei verlorener Pose, UI-Vorrang, Karten- oder Menüwechsel. Bei Hoververlust Ausblendung zur nächsten Probe. Keine Speicherung eines dereferenzierten Actors über Ticks. Nur bei geändertem Namen wird Schrift per GDI im Speicher neu gezeichnet. Die Textur kann für dieselbe Zeichenfolge wiederverwendet werden. Das Original bleibt während der Abnahme sichtbar. BuildingFloater.lua ist weiterhin isoliert. NT8 und gemeinsame räumliche Bedienfenster bleiben Planung.

## NT7 · Karte, Auswahlvergleich und Kosten

Der Spielthread liest PawnCPP.mapViewMode als BoolProperty. Nur bei positivem Wert erweitert er den Controllersegmentbereich von 100000 auf 500000 UU. Der Wert ist eine Testgrenze aus der gemessenen Kamerahöhe und Richtung. Bit 16 im bestehenden Lua-Auftrag kennzeichnet den Kartenmodus und wird vor der Diagnose entfernt. Lua und C++ prüfen dieselbe Distanzgrenze. Der tatsächliche Treffer bestimmt den Punkt. In der Karte ersetzt das vorhandene eingabefreie OpenVR-Overlay die lange UE-Kapsel durch die ersten maximal zwei Meter der Strahlrichtung. Nur ein regulärer Miss darf diesen Strahl ohne Punkt zeigen. Ungültige Antworten, Weltwechsel und Trackingverlust löschen die Anzeige. Eine fehlende oder unerwartete Property lässt den Normalpfad aktiv. Der UI-Zweig hat weiterhin Vorrang und benutzt die gemessene Panelebene.

Der letzte Lauf belegt die Schaltwirkung der Maus und zwei lokale Zielzuordnungen. NT7 ruft ausschließlich den lesenden getSelectedBuildings am bestehenden Audit vor und nach der Mausausgabe auf. Funktionsinhaber, Flags, einziges Rückgabefeld, Arraytyp, Objektinneres, Größe und Allocator werden geprüft. Die eigene API::TArray-Rückgabe wird freigegeben, die geliehene selectedBld-Liste nie. buildingCheck.equal bedeutet 1 für identische gültige Zeigerfolge, 0 für Unterschied, -1 für fehlende Voraussetzung und -2 für gestoppte Probe. Kein Eingabeersatz. NT6-A dokumentiert den historischen Zustand.

Der Explorer prüft im bisherigen 400-ms-Raster Identitäten. Teurere Widgetdetails werden bei Wechsel oder nach zwei Sekunden erneuert. residentBinding vergleicht den Elternpfad und liest das Feld DisplayName nach der StrProperty-Darstellung von UEVR ScriptUtility.cpp. dead ist nur ein einzelner Zustand. getStatus und getTaskLabel werden auf Parameter untersucht, nicht aufgerufen. Keine Annahme über FText-Inhalte. BuildingFloater.lua bleibt außerhalb des Profils.

splitCost misst Explorer-/Berichtszeit, Bauknopf- und Auswahlproben getrennt vom restlichen PreTick. Die Restzeit enthält weiterhin eingebettetes Logging und die Zeit der normalen VR-Funktionen. slateCost trennt Transform-/Größen- und Sichtbarkeitsabfragen von der strengen Prüfung. Die Messung gilt für erfolgreiche Abfragen. Keine alten Posen wiederverwenden. Lua-Antwortlatenz und Present sind getrennte Größen. Keine Ableitung von GPU-Kosten.

## NT6.1 · Eingabe und Messgrenzen

Die Konfiguration behält die fünf Mausoptionen getrennt vom temporären HUD-Modus. Bei neutralen Tasten und ohne ausstehende Ausgabe übernimmt der Spielthread das wirksame Profil. Solo, Overlay und Weltansicht sichern für genau dieselbe Widgetadresse den Wert vor dem temporären Schutz. Die sichtbare Hauptleiste darf bei interaktivem Panel von 3 auf 4 wechseln, damit nur die Kinder reagieren. Das gilt auch bei fehlendem Sicherungsslot. Risiko ist eine vom Spiel selbst auf 3 gesetzte Leiste. Verdeckte oder eingeklappte Zustände, Solo-Popups, Weltmodus und Outside-Schutz sind davon ausgenommen.

UEVR Framework.cpp kann Eingaben für ImGui vor dem Plugin abfangen. PluginLoader.cpp leitet an on_message weiter. windowEdge misst diesen Punkt mit Clientkoordinaten. Je Taste und Flanke wird atomar der letzte Wert bis zum nächsten Routingtick gespeichert. Sehr schnelle Folgen können zusammenfallen, echte Maus und Plugin sind nicht getrennt. Keine UObject-Zugriffe im Fensterthread. Kein erneutes Senden.

construction liest am Hauptreiter mainTabButton_1_Construction und dessen Button die SDK-Getter IsHovered, IsPressed sowie die Sichtbarkeit des Baufensters. Nur einzelne Rückgabe mit passendem Typ und Größe, sonst -1. Stichprobe 0 vor Down, 1 und 4 bei gehaltenem Druck, 12 am Ende bzw. nach Up. Weder Empfang noch IsPressed beweisen OnClicked. Entscheidend bleibt die sichtbare Reaktion im Headset. residentText ergänzt bei hoverUnit im bestehenden 400-ms-Raster Typen und Slot-Eltern, ohne Text oder Funktionen zu verändern.

## NT6 · Zuständigkeiten und Grenzen

[NT5.1-Referenz und Vorprüfung](NT5.1-BEFUND.md), [Auswahlvergleich](NT6-A.md), [Widget-Prototyp](NT6-B.md), [Spatial](NT6-C.md). NT6 lässt alle Spielaktionen auf dem bestätigten Pfad.

Der Spielthread hält die räumliche Verankerung als Werte. Eine SRW-geschützte Kopie enthält Matrix, Handle, Zeit und Generation, keinen geliehenen API-Zeiger. Nach publish wird die Generation per Release veröffentlicht. Present prüft per Acquire vor dem Lesen und erneut vor dem Setzen, verwirft Versionen älter als 65 ms oder mit abweichender Generation und holt die Schnittstelle im Callback. Null deaktiviert die Ausgabe. Kein UObject im Renderthread. Keine Sperre über OpenVR. Eine Änderung nach der letzten Prüfung kann noch ein laufendes Setzen betreffen. Lebensdauer der Host-API bei erzwungenem Unload ist weiterhin ungesichert. Der normale Betrieb setzt serielle Engine-Ticks voraus. Ray-Antworten nutzen vorhandene Thread-, ID-, Zeit-, Pawn- und Fokusprüfungen.

Messung ohne zusätzliche Raycasts. tick umfasst den Plugin-PreTick, geometry und router messen Teilpfade. stageCost erfasst target::finish und diag::finish. replyCost enthält Wartezeit bis zur Lua-Antwort, keine reine CPU-Zeit. traceCost und probeTime messen Haupttrace bzw. Identitätsprüfung mit begrenzter os.clock-Auflösung. renderCost meldet sporadische Stichproben jeder 32. publizierten Generation, zuletzt beobachtete Present- und Kopierdauer können aus verschiedenen Aufrufen stammen. Keine GPU-Messung, Werte nicht addieren. Keine Performancefreigabe vor Szenenvergleich.


## NT5.1 · Wiederherstellung des Zielpfads

[NT5-Befund](NT5-BEFUND.md) und [Testplan](TARGETING-TEST.md). Die freie Pose wird als vollständige 3×4-Matrix aus dem Spielthread an Present übergeben. PanelFrame.h schützt nur die Kopie per Windows-SRW. Keine OpenVR-Aufrufe unter der Sperre. Der Standardpfad benötigt keine Matrixübergabe. target::finish dispatcht die aktuelle Ray-ID ohne Mutex. Priorität und Abbruchregeln aus NT4 bleiben erhalten.

Free verwendet die absolute Grip-Translation und das Drehdelta zur Öffnung. Die lokalen Offsets drehen mit. HMD-Billboard und zusätzliche Slate-Neigung greifen dort nicht ein. Der Render-Callback setzt die vollständige Pose nach dem UEVR-Slate-Update. gripPose liefert Quaternion und Determinante, freePose die vom API-Aufruf angenommenen und abgelehnten Updates. Erst geometry measured=1 bestätigt die zurückgelesene Fläche. Ein erfolgreicher Setter allein belegt keine sichtbare Drehung.

intersect in TargetMath.h berechnet Tiefe, UV und Klassifikation für Oberfläche, Kontrollpose und erneute Freigabe. Ein paralleler Strahl wird nur bei beweisbarem Abstand zur begrenzten Fläche freigegeben. Bei Outside müssen gemessene und angeforderte Fläche frei bleiben. Bei der Antwort erneut testen, auch wenn sich die Hand etwas bewegt hat. UI-Treffer brauchen dieselbe UV-Lage. Rückseiten, Saum, Fokus-, Tracking- und Weltverlust bleiben geschützt. Bei ungültiger Laserkapsel begrenzter Wiederaufbau. Kein zweiter Legacy-Strahl im nativen Frame.


## NT5 · optionaler Panelbetrieb

[Auswahlprobe](NT5-A.md) und [Hover-Probe](NT5-B.md) lesen den Spielzustand. [Freie Rotation und Außenaktionen](NT5-C.md) erweitern den NT4-Router. Die Steuerung bleibt klassisch. Die Abschnitte zu NT4 und älter dokumentieren die Basis.


## NT4 · aktive Eingabelogik am 15.12.2026

Ausgangspunkt ist die getestete NT2-Laufkonfiguration. Das ursprüngliche NT2-Export-JSON hatte vertauschte rechte Slots gegenüber seinem Spielabschnitt. Der Lauf-Snapshot enthält Trigger rechts LMB und Grip rechts RMB. Alle zwölf GUI-Werte stimmen in NT4 überein. ground_rect_source=trigger und overlay_source=grip sind zur Klarheit zusätzlich gespeichert. Der Textvergleich enthält ausschließlich ml_guard=1, ml_swap_buttons=0 und ui_click_close=0 als Ergänzungen. Die Gaze-Schaltflächen bleiben im Skript. Die Welt-Lua liest weiter den Zustand der gesendeten linken Taste, ohne Mausklicks zu erzeugen.

| Eingang | NT4 bei ml_swap_buttons=0 |
|---|---|
| Trigger rechts | LMB, gehalten ziehen, Quelle des Bodenrahmens |
| Grip rechts | RMB/Abbruch, nach der Haltezeit Info-Overlay mit Weltabbildung und Laseranker |
| Grip links und Trigger rechts | Chord hat Vorrang. Beim Wechsel der Reihenfolge bleibt eine gemeinsame linke Flanke |
| Grip links allein | Kurzer Tap unter 350 ms MMB, beim Chord unterdrückt |
| Trigger links | Shift |
| X, A, B, Y | Panel, Space, Escape, Escape. UI-Toggle hat Vorrang vor normalem X-Binding |
| Steuerkreuz oben/unten/links/rechts | 1, 2, Q, E. Bestehende Tetris-Priorität bleibt |
| Linker Stick, rechter Stick | WASD, F/G und vorhandenes Scroll-/Zoomverhalten |
| Back, L3 und Radialmenü | F10, L3 ohne Standardaktion, Quick-Action Wheel wie NT2 deaktiviert, acht leere Slots |
| Timing | Drag-Sperre 120 ms, Glättungsfaktor 2,5, Chord-Tap 350 ms, Grip-Drag aus, Schwellen aus unveränderten Controllerprofilen |

Die Primär- und Sekundärflanken des Testprofils bleiben bei GUI-Neuladung unabhängig von den ersetzten Binding-Objekten. Der geschützte Modus legt die beiden rechten Rollen in C++ fest. Option 1 ist das beanstandete Alternativlayout. Keine zweite Invertierung in Lua. Das untere 12-Prozent-Band ist ausschließlich eine Übergangslösung für emulierte Weltklicks. Ein bestätigter Panelpunkt am unteren Rand bleibt gültig. Bei geöffnetem UEVR-Konfigurationsfenster werden Spielklicks gesperrt.

NT4 synchronisiert die alte 300-ms-HUD-Liste direkt beim Umschalten. Der normale Poll bleibt zur Korrektur von Spieländerungen aktiv. Nur eigene Sichtbarkeitsänderungen des NT3-Schutzes werden gezielt zurückgenommen. Die interaktive Fläche ist das aktuelle Panel. Erst nach gültiger Projektion, Fokus, Tracking und stabilem Kontext wird ein neuer Druck akzeptiert. Ein Wechsel verwirft den bisherigen Kontext. Nach Fokusverlust oder Wechsel gehaltene Tasten vor neuer Eingabe lösen.

Ein UI-Druck geht direkt an den Ausgabeweg. Für die Welt reserviert der Pre-Tick die nächste Strahl-ID. Der Post-Tick muss auf dem Tick-Thread in derselben offenen Anforderung antworten. Maximalalter 100 ms seit Pose und Anforderung, erneute Prüfung von Cursor, HUD, Pawn und Spielmodus. Nur explizite Tap-Aktionen dürfen im Antwortpfad sofort drücken und loslassen. Eine gewöhnliche Freigabe vor Antwort verwirft die Aktion. Bereits ausgegebene Tasten können ohne neuen Treffer freigegeben werden. Ein fehlgeschlagenes Up bleibt bis zum erneuten Versuch belegt. Bei Fokusverlust und Fensterende werden SendInput-Freigaben unabhängig vom nächsten Tick atomar beansprucht.

UEVR 2.39.0 bietet in der lokalen Plugin.hpp keinen Vorab-Unload-Callback. PluginLoader.cpp entfernt beim direkten Entladen die Callbacks vor FreeLibrary. Der reguläre Weg über die UEVR-Oberfläche hebt gehaltene Eingaben beim nächsten Tick auf. Kein User32-Aufruf aus DllMain. Bei erzwungenem DLL-Entladen oder Prozessabbruch ohne vorherige Benachrichtigung lässt sich eine Freigabe nicht garantieren.

Bei diag_enabled=1 und diag_input=1 verknüpft input die Ausgaben einer Taste. physical benennt den logischen UEVR-Slot der Testbelegung, trigger, grip und modifier liefern die jeweiligen Rohzustände. id bleibt die Strahl-ID. panelAgeMs und worldAgeMs messen die Zeit seit der Pose bis zur Meldung, -1 bedeutet keine passende Geometrie in dieser Meldung. reason erklärt Sperre oder Abbruch. route und die bestehende Stichprobe beweisen keinen konkreten Slate-Empfänger.


## Native Targeting 1 · visueller Stand

Target.cpp und TargetMath.h sind der gemeinsame Zustand für den Zeigestrahl. Je Engine-Tick beginnt ein neuer Auftrag. Der Schalter native_target=1 im Profil aktiviert ihn unabhängig von diag_ray. Die alte Vergleichsmessung bleibt als getrennte, seltene Stichprobe aktiv. Bei 0 bleibt der klassische Pfad. Der aktive Strahl ist kein neuer Auslöser von Spielaktionen.

- Die Eingabe liefert Aim-Ursprung, normalisierte Richtung und Kopfposition im Standing-Raum. Bei UI-Vorrang gilt nur ein positiver Schnitt innerhalb des Panels. Die ausgerichtete Handfläche folgt dem Grip. Beim Gaze-Modus wird über die von UEVR bereitgestellte IVROverlay-Schnittstelle die absolute Slate-Matrix samt Texturseitenverhältnis geprüft. Nur bei sichtbarer Fläche, plausibler Größe, Ausrichtung und Abstand unter 15 cm wird sie übernommen. Sonst bleibt der rechnerische Panelrahmen. Kein im Raum verschobener Ersatzcursor durch nachträgliche Kalibrierung, Glättung oder Rand-Clamping auf diesem Pfad.
- Der Schnitt liefert Tiefe und UV. SteamVR zeichnet einen weichen Leuchtpunkt und im UI-Modus einen schmalen Strahl als räumliche, eingabefreie Overlays. Die Texturen werden einmal berechnet. Helligkeit auf dem Panel nutzt vorhandene Tooltip-Sichtbarkeit als Hinweis. Das ist keine sichere Widget-Identität. Ein ungültiger Schnitt sperrt vom Plugin erzeugte neue Mausklicks und die Weltabfrage. Freigaben bereits gesendeter Tasten bleiben möglich. Der Spielclient verarbeitet gültige Klicks weiterhin selbst. Transparente Bereiche im Panel können ohne validierten Slate-Hitpfad nicht sicher abgefangen werden.
- Im Weltmodus gehen Kamerabasis, Standing Origin, Rotation und WorldToMeters × VR_WorldScale in Ray.h ein. Der Skalierungsfaktor wird alle 200 ms aktualisiert. Eine Änderung der Kameralage wird bei der nächsten gültigen Projektion berücksichtigt. Das Weltsegment ist 100.000 Unreal-Einheiten lang. Der bisherige Diagnosevergleich benutzt zusätzlich die kürzere Reichweite der alten Komponente.
- Lua konsumiert nur den neuesten Auftrag im Post-Tick. Die vorhandene UE-Kapsel endet an HitResult.Location. HitResult.Distance desselben Treffers bestimmt über die aktuelle Skalierung die Position des Stereo-Punktes entlang des ursprünglichen Trackingstrahls. Nur eine passende ID vom Engine-Thread wird akzeptiert. Nach Miss, veralteter Antwort oder unbrauchbarer Distanz wird der Marker ausgeblendet. Hinweise auf Gebäude oder Einheit werden höchstens zehnmal pro Sekunde ermittelt. Aufhellung nur bei eindeutigem Hover-Typ außerhalb von Bau und Straße sowie einem bestätigenden Cursortreffer auf Kanal 0 innerhalb von 15 Unreal-Einheiten. Kein Eigentumsnachweis.
- Die SteamVR-Punktfläche hat keinen Zugriff auf die Szenentiefe. Sichtbarkeit bei Verdeckung, Übergänge, sehr nahe Treffer, Perspektive und Performance müssen gemessen werden. Das bisherige Tickprofil umfasst nicht den gesamten Lua-Post-Tick oder GPU-Anteil. Keine zusätzlichen UObject-Gesamtsuchen. Zurzeit keine native Auswahl, Platzierung oder Weltmanipulation.

### Beobachtung im nächsten Lauf

init build=native-target-1, overlay created, target mode, measured, centerDelta, uv, pixel, blocked, impact, targetError und impact missing auswerten. drawn zeigt Erfolg des API-Aufrufs. Nur der Headset-Test belegt tatsächliche Sichtbarkeit. Der Abschnitt zu hand-ray-1 weiter unten dokumentiert den Ausgangspunkt.


## Phase 2 · Implementierter Stand

Recovery/SteamVR baut getrennt von Recovery/src und Work/Guarded. Die Release-DLL nutzt die vorhandene UEVR-API. Weder ein neuer OpenVR-Link noch Header aus dem Spieldump sind nötig. SteamVR ist das Testziel. Pose, Haptik und Lua-Ereignisse kommen über die UEVR-Funktionstabellen. Die bisherige Eingabeausgabe, Projektion, Hand-UI und HUD-Logik bleiben im Guarded-Zweig erhalten.

### Diagnose im Engine-Tick

- Diagnostics.cpp umschließt tick_impl einschließlich früher Rückgaben. Die Ausgabe erfolgt über das UEVR-Log mit [M2M2]. Beim Start erscheinen API-Version und Hook-Status. tracking liefert OpenVR-Status und Controlleraktivität, pose enthält Geräteindex, XYZ und Quaternion XYZW. sane beurteilt endliche Werte und Quaternionlänge. Ein plausibler Wert garantiert kein gültiges Tracking.
- mapping protokolliert Slate-Ebenenschnitt, Engine-Projektion oder FOV-Ersatz, rohe UV vor Einrasten und zuletzt bekannte Clientpixel. cameraUE und projectDir entstehen nur bei erfolgreicher Engine-Projektion. Der Projektionsstrahl beginnt an der Kamera. Lua meldet den jeweils nächsten vorhandenen Mesh- oder Widget-Trace mit Anfang, Ende und Treffer. lastGround ist der letzte Cursor-Bodentest. Dies beschreibt die alte Mesh-Stichprobe. Der getrennte Tabletop-Vergleich wird über diag_ray aktiviert.
- M, K und W erfassen Maus-, Tasten- und Rad-Ausgabeanforderungen im Plugin. Ein begrenzter Puffer zählt verworfene Einträge. Er ist keine Bestätigung der Verarbeitung durch das Spiel. Es gibt keinen systemweiten Eingabe-Logger.
- tick zeigt Anzahl abgeschlossener Messungen, mittlere und maximale Dauer in Mikrosekunden per steady_clock und mittlere Threadzyklen per QueryThreadCycleTime. Die Dauer enthält Wartezeiten und Diagnoseanteile. Zyklen sind keine Mikrosekunden. Erfasst wird der Plugin-Engine-Tick, keine vollständige Lua-, GPU- oder Framezeit. Die erste Meldung kann n=0 enthalten. Die Kosten der Ausgabe fallen ins nächste Fenster.
- diag_enabled ist im Code aus, im Testprofil an. Unter [global] steuern diag_tracking, diag_projection, diag_input, diag_lua, diag_cpu und diag_explorer jeweils 0 oder 1. diag_ms ist auf 500–60000 begrenzt, Standard 2000. diag_explore_ms ist auf 100–10000 begrenzt, Standard 200. diag_detail 0 erfasst Identitäten, 1 zusätzlich gezielte Felder und Funktionen, 2 zusätzlich bis zu 24 direkte Klassenfelder. Änderungen laufen über das bestehende Nachladen. Für einen Vergleich explizit 0 setzen.

### Explorer und Lebensdauer

Explorer.cpp prüft pro Intervall eine von 20 Rollen. Ein Durchlauf dauert standardmäßig mindestens vier Sekunden. Auflösung über Controller, Pawn und die bestehende MainUI-Erkennung. Vor Zugriffen Hook-Status, Objekt und Klasse prüfen. Objektfelder werden nur als ObjectProperty verfolgt. Nur bestätigte IntProperty- und BoolProperty-Werte werden als Skalare gelesen. Der Explorer behält Zahlen zur Identität und Texte, keine eigenen langlebigen UObject-Zeiger. Die Meldungen acquired, lost, replaced und unresolved sind Stichproben. Kurze Zustände und Adresswiederverwendung können entgehen. Die Klassenfunktion liefert maximal zwölf Parameterfelder zur Diagnose. Keine neuen globalen Objektsuchen, keine Spielaktionen. Die älteren zeitgesteuerten Klassenabfragen der HUD-Funktionen bleiben erhalten.

### Kommunikation

PluginLoader.cpp dispatch_lua_event leitet an LuaLoader.cpp und ScriptContext.cpp on_lua_event weiter. m2m2.sample fordert Lua-Diagnose an. m2m2.chord übermittelt Änderungen der Bodenauswahl. Die Profil-JSON bleibt für ältere Ereignispfade erhalten. Das Lua-Skript prüft sie vor dem ersten Chord-Ereignis wie bisher alle 50 ms, danach nur alle zwei Sekunden. Die Diagnose eröffnet keine eigenen Logdateien. GUI und Konfiguration nutzen weiterhin die bestehenden Dateien. Die alten TXT-Ausgaben im Spielordner entfallen. Der Pak-Installer wird beim Start nicht aufgerufen. Fehlgeschlagene optionale Widget-Zuweisungen werden pro Komponente unterdrückt und bei Neuerstellung erneut zugelassen. Ereigniszustellung und Widget-Verhalten im Spiel sind offen.

## Auswertung 151307 · [Laufzeitprotokoll](LAUFZEIT-151307.md)

OverlayComponent.cpp 345–376 setzt die UEVR-Fläche relativ zum Standing Origin mit inverser Offsetrotation. Im Modus hand folgt der Mittelpunkt Grip, ersatzweise Aim. Die Fläche bleibt aufrecht. 2 mm Schwelle, gemeinsamer Mittelpunkt für Projektion und Cursor. Mausradbewegungen werden je Richtung gezählt.

## Manor Lords Tabletop

C++ berechnet mit Ray.h den Handursprung und den Kameravergleich. Die Skalierung stammt aus dem Stereo-Callback und VR_WorldScale. Keine neue Engine oder spielübergreifende Schicht.

Die Nachricht m2m2.ray ruft in libs/m2m_ray.lua für die beiden C++-Segmente und die aktuelle Laserkomponente LineTraceSingle auf. GetHitResultUnderCursorByChannel wird im selben Callback gelesen. Eigene HitResult-Objekte, keine Eingabe und keine zusätzlichen Renderobjekte. Bis zu vier Abfragen pro Messintervall. Nach drei Fehlern stoppt der Vergleich.

Build.cmd startet Scripts/Build-SteamVR.ps1 und prüft das x64-Ergebnis unabhängig von Codex. Keine automatische Installation.

Das Import-ZIP enthält config.txt, data, scripts und plugins auf Profilebene. Die Hilfsprogramme liegen daneben. Teststart sichert nur, prüft und startet mit separatem Benutzerpfad. Logs erzeugt nach dem Test ein lokales Archiv. Kein automatischer Wechsel.

### Messgrenzen

diag_enabled, diag_lua und diag_ray müssen für den Vergleich aktiv sein. Die Geometrie ist an eine gültige Engine-Projektion, aktive Controller, MyPawnCPP_BP3_C und eine plausible Pose gebunden. Die Weltstrahlen sind 100.000 Unreal-Einheiten lang. Die Laserabfrage nutzt die vorhandene Laserreichweite. Ein Fehlschlag ist bei ungleicher Reichweite kein Beweis für einen Transformationsfehler. Der bisherige Cursor kann durch Glättung oder Frameversatz abweichen. handCursor, handCamera, handLaser und originDelta stehen in Welt-Einheiten, angleDeg in Grad. Fehlende, ungleiche Kanalvergleiche und Startüberlappungen werden nicht als gültige Entfernung ausgewertet. Das Protokoll verbindet candidate und compare über id. Es liest hoverUnit, hitBuilding, hitBuildingPart und den Typ von hoverSquadID über Reflection. Die Kandidaten gehören zum bestehenden Spielcursor. Noch keine verbindliche Zuordnung von Handtreffer und Actor. Keine Aufrufe von Auswahl- oder Baufunktionen.

Der Vergleich erzeugt keine sichtbare Linie und keine GPU-Ressourcen. Die zusätzlichen Abfragen laufen im Messintervall. Die CPU-Kosten werden im Tick mit erfasst. GPU-Zeiten liegen nicht vor. Die Orientierung des Menüs bleibt am UEVR-Raum ausgerichtet. Recenter, Kamerarotation und Restfehler am Rand müssen im Headset geprüft werden.

[Auswertung 202450](LAUFZEIT-202450.md) zeigt getrennte Laser- und Cursorursprünge. Auswahl bleibt gesperrt.

Native Targeting 1 hält pro Tick einen Zustand. Der Panelpunkt wird in Standing-Koordinaten aus dem gleichen Schnitt wie UV und Strahl erzeugt. Der bisherige Windows-Pfad bleibt der einzige Ausgabekanal.

Die Weltabfrage wird erst im Lua-Post-Tick ausgeführt. m2m2.hit sendet ID und Trefferdistanz zurück. Kein Rückruf innerhalb des Plugin-Pre-Tick-Locks. Ein Cursor-Gegentest prüft bei exklusivem Hover-Kandidaten die Nähe zum Weltpunkt.

Im Gaze-Modus wird die absolute SteamVR-Fläche Slate geprüft. Bei ungültiger, geparkter oder abweichender Fläche gilt die UEVR-Sollgeometrie. Der Controllerstrahl wird auf die Panelgrenzen begrenzt.

NT1 trennt impact und unabhängige Vergleichsstrahlen. Hover autorisiert keine Aktion.

NT2 • Nur numerische Tick-ID und frischer Weltstrahl aus Kamerabasis, Pose und aktueller Skala. Lua verwirft ersten Strahl je Weltadresse, Startüberlappung und inkonsistente Positionen. Keine UObject-Haltung über Ticks. Antwortgründe 0 gültig, 1 leer, 2 Überlappung, 3 Ursprung, 4 ungültig, 5 Weltreset. OpenVR-Hide bei Fehler wiederholen. outcomes zählt je Fenster, stuck ist interner Sichtbarkeitsstatus. Bei Stichprobe (Bit 1) oder weitergegebener linker Flanke (2 Druck, 4 Freigabe) nach dem Tick getrennte Objektprobe. Keine Eingabe aus Probe. probeTime misst Lua über os.clock, außerhalb des C++-Ticks.

Nur bei manuell ergänzter ML_Probe.lua wird der optionale Hash geprüft. Teststand.cmd akzeptiert nur lokale TestUser-Slots und erwartet neu erstelltes Config/Windows.

NT2 nutzt die bestehende UE-Kapsel mit RGBA 60/235/255/255. Der konstante SteamVR-Punkt bleibt ohne Szenentiefenpuffer. Nur die DLL, zwei Zielmodule und die Interaktionskonfiguration unterscheiden sich von NT1.

NT2-Fehlerbild betrifft den Typ im Baumenü. Geparktes Slate garantiert keinen Schutz des Flatscreen-HUDs.

NT3 trennt das Panel vom Weltklick. Der Weltpfad puffert nur den aktuellen Druck bis zur passenden Post-Tick-Antwort. Er prüft lokales Fenster, Rohprojektion und geglätteten Cursor, Pawn, Bau- und Straßenmodus, HUD und Cursorposition. W_HUD_BuildingPanel und main_tabs_HB erhalten bei geschlossenem Panel gezielt HitTestInvisible statt SelfHitTestInvisible. Nur eigener Zustand wird zurückgesetzt. Der unterste 12-Prozent-Bereich ist vorsorglich im Weltmodus gesperrt. Kein Umleiten auf den Rand. Hold und Chord teilen sich eine logische linke Flanke.

ml_swap_buttons=1 ordnet den rechten Grip der linken und den rechten Trigger der rechten Taste zu. 0 stellt die NT2-Laufbelegung her. Nur C++ entscheidet, linke Haupttaste und Chord teilen sich einen Haltezustand. Auswahlrahmen folgt der gesendeten linken Taste, Overlay der rechten Quelle. Weltklick erst bei erfolgreicher Antwort, Freigabe bei Abbruch ohne zweiten Druck. GUI-Speicherknöpfe ändern nur den Panelmodus und speichern die aktuelle Konfiguration.

NT3-Strahl-IDs sind nicht eindeutig je Eingabe. NT4 trennt beide Kennungen.

NT4 stellt beim Öffnen erst die Overlay-Liste, dann die HUD-Positionen und die selbst geschützten Widgets wieder her. Beim Schließen wird der Ausgangszustand vor neuem Schutz gesichert. Die Pollrate bleibt unverändert.

NT4 protokolliert Eingabe-ID unabhängig von Strahl-ID, Quelle, logische Taste, Kontext, Alter und Sperrgrund. Weltanforderungen auf den aktuellen Tick und 100 ms begrenzt. Freigaben ohne Zielprüfung, mit Wiederholung bei Ausgabefehler. WM_KILLFOCUS, WM_CLOSE und WM_DESTROY beanspruchen gehaltene SendInput-Tasten atomar. Bei sichtbarer UEVR-Konfiguration wird der Spielpfad gesperrt. Kein sicherer Vorab-Callback bei erzwungenem FreeLibrary.

NT5-A siehe NT5-A.md. Auswahlprobe an Ray-ID, klassischer Klick bleibt alleinig.

NT5-B siehe NT5-B.md. Nur temporär geliehene Objektarrays, keine Widget-Verschiebung.
## NT7.2 · Projektion

UEVR VR.hpp (WorldScale, Slider 0,01 bis 10) und FFakeStereoRenderingHook.cpp (world_to_meters × get_world_scale) interpretieren 1.000, 2.000, 5.000 und 10.000 als Faktoren 1, 2, 5 und 10. Die stereoskopische HMD- und Augentranslation gehört UEVR. Motion2Mouse rechnet den Aim-Ursprung relativ zur Standing-Origin in Metern über vorwärts (−Z), rechts und oben in die Kamerabasis um, mit World Flat nur Yaw. Grip bleibt für das Handpanel zuständig. Die Kamera liefert Ursprung und Orientierung, die Engine projiziert mit aktuellem Zoom. Keine zweite HMD-Translation. Reichweite 100000 UE, Karte 500000 UE. Markerabstand ist Trefferdistanz geteilt durch effektive Skala.

Der 200-ms-Cache entfällt. Diagnose und Weltstrahl teilen einen Skalenschnappschuss. Outside verschiebt den Cursor bei freiem Zeigen erst mit passender Lua-Antwort auf die Projektion des endlichen Handtreffers. Frist 100 ms, HUD-Rand, Panel, Fokus und sichtbarer Marker bleiben Pflicht. Bei Drag, Karte und klassischer Panelbedienung bleibt der bestehende Pfad. Der vorläufige Fernpunkt bleibt eine konservative Vorprüfung. Ein Treffer außerhalb dieser Freigabe kann weiterhin gesperrt sein. VR-Abgleich und tatsächliche Spielreaktion offen.

## NT7.2 · Objektgebundene Originalanzeige (Versuch)

SpatialWidget.h, Ray.h, Target.cpp und interaction.lua teilen eine validierte Probe aus Objekt, Widget, Mesh, Instanzindex, Weltpunkt und UV-Ausschnitt. Nur der Engine-Tick fordert per m2m2.bind synchron im UEVR ScriptContext eine Probe an. m2m2.bound muss auf demselben Thread mit derselben Sequenz eintreffen. Adressen dienen ausschließlich dem Identitätsvergleich. Suche nach MainUICPP_C nur bei fehlender oder geänderter Instanz und mit Wiederholsperre. Zwei gleiche Bindungen vor der Anzeige, danach höchstens 40 Hz für Bounds, Widgetgeometrie und Textur, maximal 75 ms Alter. Weltprojektion und Identitätsprüfung im Tick. Keine UObjects im Present-Pfad. spatialUI protokolliert höchstens einmal pro Sekunde Stufe, Status, Zuordnung, Rechteck und Zeit. Auch DX11-Geräteerstellung und Texturübergabe können Last verursachen. Die tatsächliche Laufzeit ist offen.

Die 2D-Instanz bleibt im ursprünglichen Baum. SetWidget an einem zweiten Parent, Klonen von Inventory_C ohne belegte Initialisierung sowie ein zweites WidgetInteractionComponent mit konkurrierenden Presses sind nicht freigegeben. Der Offline-Versuch BuildingFloater.lua benutzt eine andere Klasse. Die Versuchsausgabe liest über IVROverlayView die bereits komponierte Slate-Textur. UEVR bietet hierfür get_vr_overlay_view, das lokale OpenVR-SDK akzeptiert DX11 oder Vulkan. Bei DX12 wird dafür einmalig ein DX11-Gerät auf derselben Adapter-LUID angefordert. Keine Verwendung der Engine-Ressource außerhalb ihrer Lebenszeit. Bei fehlender Freigabe, ungültiger Geometrie, verdecktem Slate oder Objektverlust bleibt das klassische Panel. Eine Freigabe für echte Tiefenverdeckung, die Übernahme ausgeklappter Fenster außerhalb des Ausschnitts oder die Unterdrückung des Originals fehlt. Das ist ein OpenVR-Versuch, kein natives UWidgetComponent.

Nur Outside bei geöffnetem Panel. Priorität haben der ursprüngliche Panelhit, dann das räumliche Inventar mit Randabschirmung, dann die Welt. Tooltips haben keinen Eingabepfad. Der Weltfensterstrahl wird auf ursprüngliche Slate-UV zurückgeführt, Laser und Marker verwenden die Schnittdistanz. Vor Down werden die Auswahl, die aktuelle Instanz, der Ausschnitt und IsHovered erneut geprüft. Bei ungelöster Zuordnung kein Ersatzklick. Der bestehende Windows/UE-Mauspfad bleibt der einzige Auslöser. Die Kamera und Trackingbasis werden pro Strahl neu ermittelt. Höhen und Größen der neuen Flächen sind Meter. Face Player OFF hält die anfängliche Ausrichtung im Trackingraum. Dynamische Tischrotation bleibt Zukunftsarbeit.

## NT7.3 · Objektgebundene Micro Panels

Die erste Abnahme gilt dem Renderpfad. Slate Texture Test zeigt bei gemessener Hauptfläche eine Kopie mit 32 Prozent Breite unmittelbar darüber. Die Probe erfordert weder Inventory_C noch einen Einwohner und reicht keine Eingaben weiter. Sie sperrt Outside beim geöffneten Panel. Das Original bleibt aktiv. Bei Erfolg folgt der separate Ausschnittversuch. Eine Texturübergabe mit Rückgabecode 0 bestätigt allein keine Sichtbarkeit.

- Der Spielthread liest über get_vr_overlay_view die bereits eingereichte Slate-Textur. IVROverlayView_003 stellt bis ReleaseOverlayView eine schreibgeschützte Ansicht bereit. Jeder Versuch gibt die Ansicht wieder frei. SetOverlayTexture wird innerhalb der Leihe aufgerufen. Keine CPU-Kopie von Bilddaten. Ein DX11-Gerät wird bei DX12 auf der Adapter-LUID des Spiels angefordert. Falls der Zugriff scheitert, beschreiben negative Codes die lokale Stufe. −1 fehlende API, −2 keine Lesefreigabe, −3 Gerät, −4 Quell-UV, −5 fehlende Schnittstelle, −6 falsches Handle, −7 kein Bild, −8 Texturtyp, −10 Quelle, −11 Overlay, −12 Einrichtung. Positive Codes kommen von OpenVR.
- Das Quellrechteck folgt GetCachedGeometry und den in physische Viewportpixel umgerechneten Ecken. Absolute Slate-Position und DPI werden separat gemessen, die DPI wird nicht nochmals multipliziert. Eine ungültige, gedrehte oder abgeschnittene Fläche wird verworfen. Die gemessenen TextureBounds werden gegen die angeforderten UV geprüft. Die Höhe in Metern ist Breite × (UV-Höhe × Texturhöhe) / (UV-Breite × Texturbreite). Der Mittelpunkt liegt auf der Welt-Hochachse über dem Anker. Nur die Ausrichtung folgt bei Face Player dem Kopf.
- Der Gebäudeanker bleibt auch beim Zeigen auf das Hauptpanel berechnet. Dessen Treffer hat Priorität. Außerhalb werden Micro-Panel-Schnitt, Randabschirmung, UV-Umrechnung, IsHovered und erneute Identitätsprüfung vor Down verwendet. Bei Wegfall der Fläche entscheidet die bestehende Freigabelogik über Abbruch oder Release. Es gibt keine zweite Eingabequelle. Die Einwohnerfläche ist nicht interaktiv und versucht auch beim geschlossenen Panel eine Ausgabe, solange die Slate-Quelle weiter sichtbar gerendert wird. Die bewährte Namensoption bleibt exklusiv.
- Die volle Bindung mit Geometrie und Textur wird frühestens nach 45 ms erneuert. Dazwischen folgt die globale Instanzposition frühestens nach 16 ms. Alter über 75 ms oder wechselnde Identität verwerfen die Ausgabe. Die Position wird in jedem Tick neu in den aktuellen Trackingraum übertragen. Messungen über microCost, spatialUI, popupCost, scaleSetting und slowProbe. Keine zusätzliche Arbeit im Present-Callback.
- Begrenzt bleibt die Isolation des Originalwidgets. Das Rechteck kann überlagernde Slate-Inhalte enthalten und außerhalb liegende Popups abschneiden. Bei Fehlern bleibt das Original erhalten. Als Alternative wäre ein eigener WidgetComponent-RenderTarget nach sicherer Instanz- und Datenbindung zu prüfen. Die lokale API für das gesamte UI-RenderTarget liefert keine separaten Widgetpixel. Eine zweite aktive Inventory_C-Instanz könnte Ereignisse doppelt auslösen. Ohne Laufzeitnachweis sind Reparenting, Widgetklon und ein weiterer RenderTarget nicht freigegeben.

## NT8 · Assignment Arcs, Floating Icons und Einwohner

Frederics Freigabe löst die alte NT8-Bedingung ab. Der Quellstand v2.0-native-target-7.3-experimental enthält die frühere Slate-Übertragung. NT8 bindet SlateView nicht ein und ignoriert frühere Testschalter. Die HUD-Proben haben keine Verbindung zum Eingaberouting. Das Spiel erzeugt weiterhin seine eigenen Gebäudefenster, Bögen und Symbole.

### Originales HUD

[Zuordnungs- und Ressourcenprüfung](NT8-HUD.md). HudProbe.inl prüft zwei Zeitpunkte am Engine-Thread. Zeilen und Member werden nur nach Prüfung von Klassen, Feldtypen, Array-Grenzen, reflektierter Strukturgröße und Feldgrenzen gelesen. Die Daten bleiben Eigentum des Spiels. Die rotierende Familiensuche erfasst direkte Verweise auf Arbeit, Wohnhaus und Stand sowie nachweisbare Familienmitglieder und workerFamilyID. K2_GetActorLocation wird nur für einen einzelnen reflektierten Vector-Rückgabewert in passender Größe aufgerufen. Die protokollierten Actor-Positionen dienen zum Vergleich mit den Bogenenden. Sie sind keine Ersatzziele. Keine nativen Auswahlaufrufe und kein Nachzeichnen in diesem Nachweisbuild.

### Einwohner

Der aktive Pfad bleibt hoverUnit → RootComponent → InstancedComponent und InstanceIndex → GetInstanceTransform in Weltkoordinaten. actorLocation wird für die Einwohner nicht mehr zusätzlich abgefragt. Ray.h liefert die gemeinsame inverse Transformation mit dem aktuellen WorldToMeters × VR_WorldScale. Positionsprüfung frühestens alle 40 ms. Textprüfung spätestens beim nächsten fälligen Positionsupdate nach 250 ms sowie bei Identitäts- oder Einstellungswechsel. Die Ausrichtung folgt dem Spieler. Wegfall des Hovers, ungültige Zuordnung oder ein Menü blendet die Anzeige aus. Kein Overlay-Eingabekanal.

ResidentRead.inl prüft die Getter-Signaturen und Rückgabetypen vor Aufrufen. getTaskLabel liefert im NT7.3-Log NameProperty, getStatus ArrayProperty. Die Array-Elemente dürfen nur bei NameProperty ausgelesen werden. getWorkplace muss einen Objektverweis liefern. getDisplayNameKey ist nur ein Vergleichsschlüssel. Die sichtbaren Texte stammen ausschließlich aus der Originalanzeige. Die Konvertierung des gebundenen FText über KismetTextLibrary.Conv_TextToString verlangt die passende konstante Referenz, Größen- und Typprüfung. Der originale Text wird nur synchron ausgeliehen, die zurückgegebene Zeichenfolge wird freigegeben. Keine direkten Zugriffe auf interne FText-Felder.

WhiteTooltipRT.Text hat Vorrang, danach translatedTooltipText. Nur ein zum bestätigten DisplayName passender Titel erlaubt weitere Textzeilen. Entfernt werden Format-Tags, keine lokalisierten Texte werden selbst erfunden. Alle Details eingeschaltet übernimmt bis zu zehn Folgezeilen. Teilfilter behalten nur exakt zuordenbare Zeilen, sodass lokalisierte Beschriftungen bei abweichenden internen Schlüsseln entfallen können. Bei fehlender Bestätigung bleibt die reine Namensanzeige. Die korrekte Darstellung von Tätigkeit, Beruf und Status ist praktisch offen.

ResidentLabel.h misst die Zeilen mit GDI und erstellt eine transparente RGBA-Textur mit dunklem optionalem Schatten. 60 Prozent entsprechen 30 statt 50 Pixeln für den Namen, weitere Zeilen starten mit 27 Pixeln. Die Breite in Metern wird proportional zur gemessenen Pixelbreite gewählt. Kein Vergrößern kurzer Namen auf die frühere volle Fläche. Rasterung und SetOverlayRaw nur bei geändertem Inhalt oder geänderter Gestaltung. Schriftfarbe als sechsstelliger RGB-Hexwert. Keine Auslesung von GPU-Pixeln.
