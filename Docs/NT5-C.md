# NT5-C · Hand, Gaze und Welt

## NT5.1 hat Vorrang

NT5 scheiterte praktisch. Neue Übergabe und transformierte Trefferprüfung siehe [Architektur](ARCHITECTURE.md). Die Messwerte unter [NT5-Befund](NT5-BEFUND.md) stammen nur aus dem fehlgeschlagenen Vorgänger.


## Betriebsarten

NT4 Hand bleibt Vorgabe. nt5_free=1 aktiviert nur im Handmodus die Rotation relativ zum ersten gültigen Grip beim Öffnen. X schließt und kalibriert beim nächsten Öffnen neu. Die bestehende Verankerung mit ui_hand_side, ui_hand_lift, ui_hand_forward und ui_hand_size bleibt Grundlage. nt5_pitch dient als lokaler Neigungsversatz von −90 bis 90 Grad. Grip-Delta um den Handpunkt dreht Mittelpunkt und alle Achsen gemeinsam. Kein Blickzwang. Ohne gültigen Grip keine Freigabe. Gaze bleibt am bisherigen Öffnungspunkt. Frei fixierte Gaze-Drehung ist zurückgestellt.

UEVR schreibt Slate in OverlayComponent.cpp beim Compositor-Submit, VR steht in Mods.cpp vor PluginLoader. Der Test setzt im Present-Callback nur die Pose des sichtbaren Slate-Overlays im Standing-Raum nach. Übergabe per kurzer Sperre, Ablauf nach 65 ms. Kein eigenes UI-Renderziel. Ob die installierte Version den gleichen Zeitpunkt nutzt und der Compositor flimmerfrei bleibt, muss im Headset geprüft werden. Keine Sicherheitsgarantie beim erzwungenen DLL-Unload, kein belegter sicherer Abschalt-Callback.

## Eingabe

nt5_mixed=1 erlaubt im Hand- oder Gaze-Modus außerhalb der Fläche die NT4-Weltprüfung bei offenem Panel. Popups, Pause durch Panel oder Popup, View und Tetris ausgenommen. Freie Rotation und Mischbetrieb verlangen sichtbares flaches Slate, vollständige Texturgrenzen, Texelaspekt 1 und plausible gemessene Größe, Position und Achsen. Die aktive Ebene kommt aus GetOverlayTransformAbsolute. Bei fehlender Bestätigung sperrt der Versuch. Bei Standard-Hand bleibt die bisherige Rechnung, bei Standard-Gaze die bisherige Messung mit Ersatzrechnung.

SteamVR legt Slate vor die Szene, daher hat der tatsächliche Vorderseitentreffer Vorrang ohne Unreal-Hit oder Bildrandsperre. Rückseitentreffer, parallele Strahlen, unklare Tiefe und äußerer Saum von 1,5 % sperren. Gemessene und angeforderte Fläche müssen für Weltaktionen beide frei sein. Bei Flächenwechsel bricht der Router die alte Ausgabe ab und verlangt Loslassen. Gültige UI-Klicks gehen direkt an den Cursor. Weltklicks brauchen aktuelle Ray-ID, Projektion, HUD-Schutz, Fokus und passenden Pawn, bei Ausgabe nochmals unverändertes Panel. Kein nachgeholter Klick. Cyan und Helligkeit bleiben gleich.

Neben W_HUD_BuildingPanel und main_tabs_HB werden für Außenaktionen top_and_side_bars und TopCluster_VB gezielt gegen Treffer geschützt, soweit per Reflection bestätigt. Umschaltung im aktuellen Tick. Nach Schutzwechsel zunächst ein Tick für Slate. Kein Verstecken des gesamten Panels. Unbekannte andere HUD-Flächen, Cursorversatz, Renderlatenz und unvollständiger Sichtbarkeitsschutz bleiben praktische Risiken. Deshalb Außenaktionen explizit zuschalten und zuerst im leeren Testgelände prüfen. Bei Verdeckung, Flackern oder falschem Typ sofort abschalten. Der klassische Rahmen bleibt für geschlossenes Panel vorgesehen.

geometry enthält Achsen, Zentrum, Größe, UV, Richtung, Messstatus und Entscheidung. router enthält Zusatzschutz und CPU-Stichprobe. route dokumentiert ID, Grund und Freigabe. geometry.us misst den Geometriepfad, router.us die Vorbereitung samt HUD. Present, GPU und vollständige Spielreaktion sind darin nicht enthalten. Die Erweiterungen erzeugen keinen zusätzlichen Weltray pro Frame.
