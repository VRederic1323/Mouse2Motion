# Funktionsmatrix

## NT6 · 15.12.2026

| Bereich | Nachweis |
|---|---|
| NT5.1 Laser, Free, Outside | praktisch bestätigt |
| NT6 Eingabe, Pose, Fixierung, UV, Threadübergabe | synthetisch und statisch geprüft |
| NT6 Spatial und Outside im selben Test | für VR bereit |
| Gebäudeauswahl und Abwahl | klassischer Pfad mit Zustandsvergleich, native Funktion gesperrt |
| Hover | lesende Instanzprüfung, isolierte Widget-Simulation, Stereoskopie offen |
| Truppenspawn | deaktiviert |

## NT5.1 · ausschließlich Regressionen

NT5 praktisch fehlgeschlagen. NT4 bleibt bestätigt. NT5.1 enthält Korrekturen für Laser, Outside-Klicks und freie Pose. Synthetische Prüfungen bestanden, VR ausstehend. Auswahl- und Hover-Zusatzproben aus.


## NT5 · Vorrang vor älteren Angaben

| Bereich | Stand |
|---|---|
| NT4-Belegung, Menü, Platzierung, Gaze | praktisch bestätigt, Rahmen mit eigenen Truppen offen |
| Auswahl A/B, Abwahl, Teile | klassisch, native Funktionen nur vermessen |
| Original-Hover | 2D aktiv, Zuordnung und Weltposition als Probe, 3D offen |
| Handrotation und Außeninteraktion | optisch und in VR ungeprüft, einzeln zuschaltbar |
| Rückseite, Rand, Rotation, Release | synthetische Teilprüfungen |
| Räumliches Gaze, Spawns und Teleport | nicht freigegeben |


## Aktueller Funktionsstand

| Funktion | Nachweis |
|---|---|
| Bisherige Eingabe und Handmenü | Von Frederic in hand-ray-1 bestätigt |
| Panelstrahl und räumlicher Leuchtpunkt | NT1 im Headset bestätigt, auch bei veränderter Panellage. NT3 misst Gaze 35/35 und bestätigt den Wechsel zur Hand |
| Weltziel | NT1 auf Gelände und Gebäuden bestätigt. NT2 bestätigt Cyan, Himmel und Rand. NT3 bestätigt Trackingverlust und Wiederkehr. Himmel erneut prüfen |
| Objektzuordnung | NT2 fünf direkte Master und 13 Teile. Keine Einwohner-Hits. NT3 38 Gebäudetreffer, 95 VAMP-Hover ohne direkten Komponententreffer |
| Entwicklerwerkzeug | Separate manuelle Metadatenprobe und Testslot-Kopie. Kein Spawn oder Teleport |
| UI und Welt | NT3 bestätigt Bau auch fast senkrecht ohne unerwünschten Typwechsel. NT4 prüft sofortige Menürückkehr |
| Tasten | NT4 Trigger rechts LMB, Grip rechts RMB. Konfiguration gegen NT2-Lauf verifiziert. Praktische Freigabe offen |
| Native Gebäude- und Einheitenauswahl | Bewusst gesperrt. Mausemulation bleibt aktiv |

## Historische Rekonstruktion


| Bereich | Recovery v45 | Spätere oder andere Stände | Empfehlung |
|---|---|---|---|
| Bindings | set_default_bindings, parse_binding, apply_binding, Chord, Grip-Drag | Radial-Lua, Diagnose und Laser-Trigger | Zustände zentral halten, Bindings pro Profil |
| Pose und Projektion | resolve_reflection, engine_project, SetMouseLocation | world_pitch, Parallaxe und Laser-Rückkanal | Koordinatenräume explizit trennen |
| Welt | tick_impl trennt ground_rect_source und overlay_source | ZeroSpace nutzt LineTraceSingle vom Controller | Zwei austauschbare Trefferverfahren |
| Popups | update_popup_watch, Solo, Widget-Übersetzung, nohit | v46 zählt auch Versuche ohne gefundene Klasse | Fallback übernehmen, erst im Spiel prüfen |
| Klick | Mausausgabe, UI-Klickzonen | click_sync, Tempest-Mini-Auswahl | Synchronisation optional, Mini-Auswahl nur im Adapter |
| Kamera | Self-Turn und Scroll | M2M_Turn mit gekoppelter Kameradrehung | Spielabhängige Drehrate kalibrieren |
| Laser | Lua-Laser und Decal | M2M_Laser nutzt Quaternionen, M2M_Cable setzt CableComponent voraus | Mathematik teilen, Darstellung nach Verfügbarkeit |
| Haptik | Hover und Panelwechsel | Profile mit eigenen Laser-Skripten | Rate begrenzen, je Hand konfigurierbar |
| Konfiguration | apply_kv, GUI-JSON, Befehlsdatei, Hot Reload | gui_override und Diagnosezweige | Effektive Werte mit Herkunft protokollieren |

Die [Methodendifferenzen](Data/Delta.csv) vergleichen erkannte C++-Blöcke mit v45. Von 65 v45-Blöcken ändern sich gegenüber v44 apply_kv und tick_impl, gegenüber v46 update_popup_watch und write_default_config. Original/M2M.zip hat 47 identische, 18 abweichende und 15 zusätzliche Namen. DLL_C++ hat 46 identische, 19 abweichende und 27 zusätzliche. [Functions](Data/Functions.csv) enthält Dateihash, Namen, Zeile und Blockhash nach CR-Entfernung. Kommentare ändern den Hash. Die lexikalische Suche erfasst vor allem extern definierte Methoden. Inline-Funktionen etwa von MotionMouseLite und Überladungen sind nur teilweise abgedeckt. Null Treffer bedeuten keinen Funktionsnachweis.

[Source](Data/Source.csv) erfasst Versionskommentare, Spielpfade, Reflection-Literale, Lua-Funktionen, Schlüssel und Includes. Flags in [Features](Data/Features.csv) zeigen erkannte Schlüsselvergleiche und Modulnamen. Dynamisch zusammengesetzte Namen können fehlen. Ein Eintrag in einer Vorlage belegt keine Verwendung. Insbesondere steht popup_panel=open in der Profilkonfiguration, v45 hat dafür keinen expliziten key-Vergleich.

## Spielprofile

[Profiles](Data/Profiles.csv) führt DLL, deaktiviert benannte Varianten und Skripte pro Profil auf. Die Identität eines Profils belegt die Ablage, nicht den ursprünglichen Buildzweck. DLL-Kürzel sind SHA-256-Präfixe. Die meisten Namen werden durch den Module-path-Eintrag älterer lokaler UEVR-Logs gestützt.

| Titel und Kennung | DLL | Befund und Sicherheit für Profil |
|---|---|---|
| Manor Lords | 881e76f6 | Referenz, World- und GUI-Skript, hoch |
| Tempest Rising / Tempest | f19acb6a | m2m_tempest.dll und world_tempest, hoch für Profil, exakte Quelle offen |
| ZeroSpace / RTS | 319ac337 | Log nennt ZeroSpace und RTS.exe, world_zerospace, hoch |
| War Mongrels / WM | 319ac337 | Log nennt War Mongrels, mehrere World-Skripte, hoch |
| The Ascent | e1c99bf9 | DLL und PDB-Zuordnung zu DLL_C++, hoch |
| Ancestors Legacy / Anc | a3f38ec0 | Log, Laser-BP und Lasertests, hoch |
| Homeworld 3 | 46ecd30f | Log, ZeroSpace-Skript im Profil, hoch |
| Battlefleet Gothic Armada II | a3f38ec0 | Log und Laser-BP, hoch |
| Frostpunk 2 | c1b8a0dd | Log, alternative DLLX und World-Skript, hoch |

Weitere Profile umfassen Age of Darkness (Achilles), Calyx, Cepheus Protocol, Code of Shadows, CorsairCove, Frozenheim, How We Became Heroes, HumanitZ, Monomyth (ProjectAriath), Space Hulk Deathwing, SpaceshipBattleDemo, SurrounDead, Town To City, Last Train Home, TRAINCORE und Tropico 6. Für einzelne Ordner sind nur Skripte belegt. Achilles und Tropico 6 enthalten dieselbe m2m.dll wie Manor Lords. Der Dateiname world_zerospace.lua taucht in mehreren Profilen auf. Stormgate steht in Vorlagen. Ein eigener lauffähiger Stand ist dafür nicht belegt.
