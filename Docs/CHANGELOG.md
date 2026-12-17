# Änderungsprotokoll

## NT6 · 15.12.2026

NT5.1 praktisch bestätigt und als v2.0-native-target-5.1-confirmed gesichert. Neu sind [Auswahlvergleich](NT6-A.md), [Hover-Proben](NT6-B.md), [Spatial](NT6-C.md), Generationsprüfung und getrennte Zeitmessungen. Die Controllerbelegung bleibt erhalten. NT6 ist noch nicht praktisch abgenommen. NT6 unter Artifacts/SteamVR-Phase2/NativeTarget-6-20261215-121218-000. DLL 56684F5B921176DF0625CC0C39DDFE935BDA83F33BF0B932F7005DF080100465, ZIP 0932026DA87567BD94303E640CE2B13BE363DC285477394FD9C8DEE9BF263F97. NT5.1 4be3025 bestätigt. NT6-A Auswahlvergleich und NT6-B Hover-Proben lesend. Keine native Aktion, kein aktives World-Widget. Spatial im Headset offen. Rollback in Work/NT6-Verify-121218 geprüft.

## 15.12.2026 · NT5.1

NT5-Callbackausfälle ausgewertet, Mutex aus DLL entfernt, Grip- und Panelübergabe repariert, Schnittprüfung vereinheitlicht und Laserwiederaufbau abgesichert. Leere Tickreihen werden ausgewiesen. NT4 unverändert. [Befund](NT5-BEFUND.md).


## 15.12.2026 · NT5

NT4 getaggt, Levelwechsel der Laserkapsel abgesichert. Ergänzt wurden Auswahl- und Widget-Proben, optionale Grip-Rotation und Weltklicks außerhalb der gemessenen Oberfläche. NT4-Belegung und Haltezeiten unverändert. [Test](TARGETING-TEST.md) und [Befund](NT4-BEFUND.md).


## 15.12.2026 · Native Targeting 4

- [NT3-Analyse](NT3-BEFUND.md) und Regressionstag v2.0-nt3-hud-gaze-ok-input-regression. Keine pauschale Freigabe.
- Wiederhergestellte NT2-Laufbelegung einschließlich Rahmen, Overlay und Klick-Schließung. Synchroner HUD-Wechsel, getrennte Eingabe- und Strahl-IDs, Abbruch und Freigabe auch ohne Ziel. Neue reine Metadatenprüfung für explizite Gebäudeparameter.
- Finales Paket Artifacts/SteamVR-Phase2/NativeTarget-4-20261215-005318-877. DLL SHA256 34CEDCA5F6B65CD1F24B2F31D8183A2A0D1CD66C98A4570CF7B30CFF7D1AABE7, ZIP SHA256 BA6A59338FD3C6361AEB29F5457D4990CC2A08DC47F616F7212AFEB00D2340AA. Aufgelöster absoluter Quellpfad im Compiler-Mapping. Nur die DLL weicht vom Zwischenstand ab. Alle 604 NT2-Textzeilen in gleicher Reihenfolge und alle zwölf GUI-Werte geprüft.
- Überholt ist Artifacts/SteamVR-Phase2/NativeTarget-4-20261215-005014-448. Release x64, API 2.39.0, PDB und drei Exporte geprüft. DLL SHA256 F3E831C51F532343CA5030431F3CF740CD4A02B71558AB95BA5F22BCE1B06D51. ZIP SHA256 83291BB7547F048D7C555B0C081A4618A004CFD8CCD73039DE1F930E8C66EABD. 46 Profildateien, 29 geparste Lua-Dateien einschließlich separatem Werkzeug. Rücksicherung als Kopie mit 47 Dateien geprüft. [VR-Abnahme offen](TARGETING-TEST.md).


## 14.12.2026 · Native Targeting 3

[NT2-Befund](NT2-BEFUND.md), Tag v2.0-native-target-2-confirmed. [NT3-Test](TARGETING-TEST.md) noch offen. Konfigurierbare Belegung, Weltklick nach gültiger aktueller Antwort, gezielter HUD-Schutz, Rand- und Fokusprüfung, Gaze-Speicherknöpfe und VAISM-Diagnose. Keine native Auswahl oder Spawns.

Freigegeben für den praktischen Test ist ausschließlich NativeTarget-3-20261214-224337-592 mit MSVC-Pfadabbildung. DLL C5FDC36D0BA85C11C817B51BF0853011A9DC7DB35AC9A07EAA78E621DDF358F8, ZIP D8B0DF357F3206EBDBB0C4A05E47B09765A5045052BF4A48CB06BCDAB68F5651. Im Profil änderte sich nur die DLL. Der lokale und zwei separate Archiv-Builds stimmen überein.

Überholter Zwischenstand Artifacts/SteamVR-Phase2/NativeTarget-3-20261214-224035-836. DLL SHA256 2AFA344D69C19FA0441867A4EAD98DAEC9B4DFACF7E5DEF84E25C785FD7F2ED1. ZIP SHA256 4B3BF6B277BF747704FFA667B4FD09497DB1A34D1CAD6C1A2BA7E303021391CC. Mehrfache identische Rebuilds, x64, API 2.39.0, PDB, drei Exporte, Clean-Build und Regression, 29 Lua-Dateien mit optionaler Probe, 46 Importdateien, Rücksicherung als Kopie mit 47 Dateien geprüft.


## 14.12.2026 · Native Targeting 2

- [NT1 bestätigt](NT1-BEFUND.md), Tag v2.0-native-target-1-confirmed. Restpunkt und Einwohnerkollision noch offen.
- NT2 prüft Weltwechsel, Treffergeometrie, Überlappungen und Ausblendfehler. Konstante Punktoptik ohne zusätzlichen Cursor-Trace. Weltkapsel auf Cyan gesetzt. Objekt- und Kollisionsprobe bei Stichproben und linken Eingabeflanken, keine Auswahländerung.
- DeveloperTools-OFF separat. Keine unbestätigten Spielaktionen. Slotkopie und Rücksicherungsarchiv in Work geprüft.
- Artifacts/SteamVR-Phase2/NativeTarget-2-20261214-214651-840. Release x64 API 2.39.0, PDB und drei Exporte geprüft. DLL SHA256 8E8B9936A314FD6DA39712DB889D428684057A90208C88D4A98078259FB7C006. Import-ZIP SHA256 6A5C3CEEF64A0034C30B8FD2DAE36358BAF87FF3824DC051BFA010BDF719056E. 46 Profildateien, 29 Lua-Dateien inklusive separater Probe geprüft. [VR-Test offen](TARGETING-TEST.md).


## 14.12.2026 · Native Targeting 1

- v2.0-hand-ray-1-confirmed auf ce9141d. Alle 24 Aufgaben durch Frederic absolviert. [Ergebnisse](LAUFZEIT-202450.md).
- Gemeinsamer Panel-Schnitt für Koordinaten, Laser und Glow. Weltlaser und Tiefenmeldung aus demselben HitResult. Visueller Kandidatenhinweis und zusätzliche Auswertung in Logs.cmd.
- Fehlende Positionsmethode abgefangen, auffällige Vorgabe für AllowOcclusionQueries nur im neuen Profil ausgelassen. Kein automatischer Profilwechsel und keine neue Spielaktion.
- [Praktische Prüfung](TARGETING-TEST.md) noch offen.


## Manor Lords Tabletop · 14.12.2026 · hand-ray-1

- [Phase-2-Test 151307](LAUFZEIT-151307.md) verifiziert. Konfigurierten Blickanker erkannt und im Testprofil durch beweglichen Grip-Anker ersetzt. Eingabetypen werden separat gezählt.
- Lesende C++-Strahlberechnung, Unreal-Trefferabfragen über Lua und zustandsbezogene Kandidatenprotokolle. Bestehende Eingabe unverändert zuständig. In-Game-Abgleich steht aus.
- Build.cmd und Testprofil.cmd funktionieren ohne Codex. Automatischer Profilwechsel abgelöst durch ZIP-Import von Hand. [Testanleitung](TABLETOP-TEST.md).


## Phase 2 · SteamVR-Testbuild · 14.12.2026

- Eigenes Release-Projekt mit Konfiguration, begrenzter Tick-Messung, Pose, Eingabe, Projektion, Trace und Runtime Explorer. Neue [SDK-Matrix](MANOR_LORDS_SDK.md) und [Namensprüfung](Data/Explorer.csv).
- Lua meldet vorhandene Treffer und Brückenstatus. Optionale Widget-Schreibzugriffe abgesichert. TXT-Brücken im Spielordner entfallen, Profil-JSON bleibt.
- Test-20261214-143545-551 enthält 43 Profildateien. Die neue DLL, zwei Lua-Dateien und die Plugin-Konfiguration weichen ab. Das Referenzlog bleibt in der Sicherung. Paket mit getrenntem Benutzerpfad, Logsammlung und Rückkehr zum vorherigen Profil geprüft. Praktischer VR-Test offen.


## Bestätigter SteamVR-Stand · 14.12.2026

Frederic bestätigt den erfolgreichen praktischen Manor-Lords-Test und die Zuordnung zum aktuellen Entwicklungsstand. Tag v2.0-steamvr-confirmed.1. Der frühere offene Teststatus weiter unten ist historisch. OpenVR wird ab jetzt priorisiert. Der frühere VDXR-Starter ist für diesen Stand ungeeignet.

Die am Profilplatz geprüfte Guarded-DLL hat SHA-256 7e1cf2e19f9873927d38b56d7ad6f8c23530b40959f0adba49b8b23be005c0d5. PDB, x64, API 2.39.0 und Exporte stimmen. Unter Artifacts/SteamVR-Phase2 liegen Bestaetigt.zip (SHA-256 e231a51419c601fcfe280ef63f53cf48bc475e3d816578498fd08ce0e29cf8d6), die 44 einzeln geprüften Dateien samt UEVR-Log, PDB und SteamVR-Client.txt. Die Git-Fassung enthält das [Hashmanifest](Data/SteamVR-Confirmed.csv) und [106 Laufzeiteinträge](Data/SteamVR-HUD.csv).

Das UEVR-Log zeigt am 14.12. um 14:10:39 den Commit 4ee5c6b6, den Ladevorgang von m2m.dll, OpenVR, beide Lua-Skripte, acht GUI-Werte und später Panelwechsel und die LMB-Brücke. Eine Lua-Ausnahme beim Setzen von InteractionDistance in interaction.lua Zeile 788 bleibt als Diagnosebefund. Die Bestätigung gilt dem Gesamttest, nicht jeder Einzelfunktion.


## 14.12.2026 · Phase 1, Testvorbereitung

Nach Freigabe das gelöschte aktive Profil mit den 37 geprüften Guarded-Dateien neu angelegt. Lokale Spielstände und Steam-Metadaten gesichert, Hashvergleich der Spielinstallation und Rückkehr an Kopien geprüft. Starter und Anleitung unter Artifacts/Guarded-Test-20261214. Keine Änderung am Plugin. VR-Lauf noch offen.

## 14.12.2026 · v2.0-recovery.1

- Historische C++-, Lua-, Profil-, PDB- und Archivbestände analysiert. v45 und v1.01 als gleichen C++-Satz identifiziert.
- VS-2026-Projekt mit v145, C++20, Release x64, SDK 2.39.0 und lokaler PDB eingerichtet. API.h-Pfad und mehrfach definierte Einstiegspunkte korrigiert.
- Referenz, Recovery und isolierte Testvariante statisch geprüft. Testvariante mit 26 abgesicherten Property-Lesezugriffen und ohne automatischen Pak-Installationsaufruf gebaut.
- Wiederholte saubere Builds, Ablehnung einer fremden PDB, Prüfung aller 37 ZIP-Einträge und Wiederherstellung von 44 gesicherten Profil-Dateien in ein neues Verzeichnis getestet.
- Lokale Analyse-, Build-, Profil- und Git-Skripte sowie SDK-Index und Architekturentwurf angelegt. Keine VR-Laufzeitprüfung der neuen Builds.

## NT6.1 · Befund
NT6-Protokolle ausgewertet, UI-Ausgabe und tatsächliche Verarbeitung getrennt. Siehe NT6-BEFUND.md.

## NT6.1 · Input Recovery · 15.12.2026

- Hauptleiste im interaktiven Panel wieder für Kindtreffer öffnen. Beim Sichern von Welt-, Solo- und Overlay-HUD den eigenen vorübergehenden Schutz aller vier Slots herausrechnen. Reiner HUD-Modus überlagert die Mausoptionen nur bis zur Rückkehr. Keine zweite Eingabe, keine Belegungsänderung.
- windowEdge, construction und residentText getrennt messen. Klickmatrix Hand aufrecht, Free, Gaze und Spatial jeweils mit Outside an und aus. Keine native Auswahl oder neue Stereoausgabe.
- Release x64, API 2.39.0, SHA256 97A4642E967347B0C8D2B68431E60CC2A210645944A57E13D4FB3AAE5976A371. Build.cmd, Test-SteamVR.ps1 -Rebuild, Build.ps1 -Clean und Test.ps1 -Rebuild erfolgreich mit Exitcode 0. Beide SteamVR-Rebuilds identisch. Guarded zweimal sauber gebaut und 37 Einträge überprüft. Messwert- und CSV-Test mit synthetischen Zusatzzeilen bestanden. Protokolle unter Artifacts/SteamVR-Phase2/Auswertung-123603/*61Final.txt.
- Sicherung vor NT6.1 unter Auswertung-123603/ManorLords-Win64-Shipping.zip (SHA256 99AF1D653055B29DD100982810DC855DD845E98E8207915C9CD690E08DCDF6AF). Wiederherstellung in getrenntem Work-Ordner, 47/47 Dateien gleich. Aktives Profil und 29 Spielstandsdateien unverändert. NT5.1 bleibt die stabile Referenz.
- Testpaket Artifacts/SteamVR-Phase2/NativeTarget-6.1-20261215-124958-522, ZIP SHA256 AE80C345DA05766E465B7C7209E562718DC550B1B3C7958C91AB07C555BB4B07. 46 Profildateien, 29 Lua-Dateien geprüft. Gegenüber NT6 nur DLL und GUI-Beschriftung geändert. Referenzarchiv NT5.1 verifiziert.
- Soma-Archiv Artifacts/Quelle-NT6.1-2f96cb4.zip SHA256 5BDB591BE262D6A9CF05DD425A577BC56A70AFDE2716D2F6FB1AE778C859A9AB. Alle Git-Dateien von 2f96cb4 plus OpenVR-Header und Lizenz. Build.cmd aus frischer Extraktion liefert dieselbe DLL wie das Testprofil.

## NT7 · 15.12.2026
NT6.1 in 1d2e71a mit Einschränkung Kartenlaser bestätigt und lokal getaggt. NT5.1 bleibt verfügbar. Siehe NT6.1-BEFUND.md.
- Kartenpfad über PawnCPP.mapViewMode. Nur dort bis 500000 UU, bei echtem Miss lediglich Richtungsstrahl, kein Punkt und keine Klickfreigabe. Release-Testbuild DB54D2A2… und synthetische Karten-, UI- und Rückkehrtests bestanden. VR offen.

### NT7 · gezielte Proben und Prüfung

- Vor und nach den vorhandenen linken Auswahlklicks getSelectedBuildings mit selectedBld vergleichen. Nur lesend, keine alternative Klickausgabe. Identitäts-, Reihenfolge-, Leerlisten- und Aliasfälle synthetisch geprüft. Der echte Getteraufruf steht im Spiel noch aus.
- Name, Zustand dead, Slot-Eltern und Funktionsmetadaten bei Hover-Wechseln messen. Originalanzeige bleibt aktiv. Aktualisierung teurer Details bei Identitätswechsel oder nach zwei Sekunden. Separate Messungen der Diagnose und der Slate-Geometrie. Neue CSV- und Messwertfelder mit synthetischen Daten geprüft.
- Release x64, API 2.39.0, SHA256 925415E7B63584A667A134E658FA3ABF8F80DDBB731839F1C196E31F092974A8. Build.cmd, Test-SteamVR.ps1 -Rebuild, Build.ps1 -Clean und Test.ps1 -Rebuild je Exitcode 0. Zwei gleiche SteamVR-DLLs, zwei gleiche Guarded-DLLs. Protokolle in Artifacts/SteamVR-Phase2/Auswertung-130740/*7Final.txt.
- Rücksicherung im Work-Verzeichnis getestet. Auswertung-130740/ManorLords-Win64-Shipping.zip SHA256 7C1B36EA9B45462DA171160918866348E734B741ED104283A06FA7FD6D6B9767. Aktives Profil (47), SaveGames (29) und Referenzpakete NT6.1 sowie NT5.1 unverändert.
- Testpaket Artifacts/SteamVR-Phase2/NativeTarget-7-20261215-132226-637, ZIP SHA256 4864010C116195C1ADCC473CA83AEAA0188E1E6DE308F1B1FACA6CF7AD75F081. Profil mit 46 Einträgen und 29 geparsten Lua-Dateien. Gegenüber NT6.1 nur m2m.dll, interaction.lua, m2m_target.lua und die GUI-Versionsbeschriftung geändert. Teststart und Logs bereit, kein Profilwechsel.
- Artifacts/Quelle-NT7-a3973c9.zip, SHA256 26531A1B7361042F1026D75943D9ABF1882EC9E400B29C8937CC8F66F28E81B0. Alle Git-Dateien von a3973c9, OpenVR-Header und Lizenz. Aus frischer Extraktion bytegleiche DLL mit Build.cmd erzeugt.

## NT7.1 · 15.12.2026
NT7 mit bestätigtem Kartenlaser und bekannter Popup-Sperre auf 9c83e80 getaggt. NT6.1 bleibt erhalten. Siehe NT7-BEFUND.md.
- Eng begrenzte Outside-Ausnahme für einziges Inventory_C mit building identisch zur Einzelauswahl, ohne DynamicBigPanels oder Pause. Erneute Prüfung beim Klick, temporärer Hit-Test-Schutz des Inventar-Canvas. Synthetische Zustandsmatrix und SteamVR-Testbuild F1801E00… bestanden. Tatsächlicher Slot im Spiel offen.
- Einwohnername als optionales OpenVR-Overlay, Names ON und Names OFF im Profil, Startwert aus. Originale Anzeige und Kollisionsregeln bleiben aktiv. NT8 und interaktive Gebäude-Widgets bleiben ausschließlich geplant. Win32-GDI-Import nur im SteamVR-Build zugelassen. Testlink mit User32 und GDI32 korrigiert.
- Release x64 API 2.39.0 SHA256 7FD22BBB42C9C63871A72051EFF0BB1D74871FFE417BABDE2A4511FA892777C5. Build.cmd, Test-SteamVR.ps1 -Rebuild, Build.ps1 -Clean und Test.ps1 -Rebuild jeweils Exitcode 0. Beide SteamVR- und beide Guarded-Rebuilds reproduzierbar. Popup-Matrix, Koordinatenrücktransformation, Textwechsel im Speicherbitmap, Regressionen und Auswertungsfelder mit synthetischen Daten geprüft. Reale Anzeige, Klassenbindung und Laufzeitkosten offen.
- Auswertung-134153/ManorLords-Win64-Shipping.zip SHA256 AFB4DC1D1EC966AE0F24AF897231B3F3235C2109BC2FA3AE8A8595D3A544D97D. Rücksicherung im getrennten Work-Verzeichnis mit 47 Dateien identisch. 29 Spielstandsdateien unverändert.
- Artifacts/SteamVR-Phase2/NativeTarget-7.1-20261215-135844-313, ZIP SHA256 CF10A6BF7698C2C9AAEABACA2535DD968934D260D8AEA9008B51FDA579D974DE. 46 Profildateien, 29 Lua-Dateien geprüft. Gegenüber NT7 nur Plugin, drei optionale Namenswerte und GUI geändert. NT7 sowie NT6.1 über Prüfsummen bestätigt.
- Artifacts/Quelle-NT7.1-515e26e.zip SHA256 03CC086989BF1B20916C3EDCFEBE83E506191F0E3E14BE8901C694CA09DB98BC. Alle Projektdateien von 515e26e plus OpenVR-Header und Lizenz. Build.cmd aus frischer Extraktion bytegleich zum Profil.
- NT7.2 schützt Inventarwechsel vor automatischer Pause, prüft eigene Overlay-Schlüssel beim Neustart und erhält die Sperre während unklarer Bindungen.
- NT7.2 verwendet die aktuelle Weltskala und die endliche Outside-Trefferprojektion. Keine Änderung der Controllerbelegung.
- NT7.2 · Originalausschnitte über SteamVR als getrennte Versuche, Instanz-Welttransformation für Names, Inventarinteraktion über eine einzige Eingaberoute. Keine Freigabe für native Auswahl oder Abschalten der 2D-Ausgabe.
- NT7.2-Paket NativeTarget-7.2-20261215-173928-980 nach Rückvergleich der 46 Dateien, NT2-Belegung und DLL/PDB freigegeben für den manuellen Test. Praktische Abnahme offen.
- Soma-Archiv Quelle-NT7.2-9fc9f76.zip aus dem Paketcommit mit OpenVR-Header und Lizenz. Frischer Archivbuild stimmt bytegenau per SHA-256 mit dem Paket überein.
- NT7.3 entkoppelt im Outside-Modus die automatische Pausentaste von der Dialogsperre. Sichtbarkeit der Vorfahren und Pawn-Pause werden getrennt geprüft.
- NT7.3 · Separater Slate Texture Test, Building Micro Panels und Resident Tooltip Panels mit gemeinsamem UV-Ausschnitt, Ankerverfolgung, lesender Diagnose und Legacy Resident Names. Keine bestätigte GPU-Ausgabe. DLL 4D2C1419A40D479E04AC9DA16CFBE77C72AAFA24CF4DAB5FAC718F657DEED967.
- NT7.3-Testpaket NativeTarget-7.3-20261215-185237-036 mit Teststart.cmd, Logs.cmd und LIESMICH.md geprüft. Alle neuen Optionen beginnen ausgeschaltet.
- Soma-Neubau aus Quelle-NT7.3-ffb6925.zip stimmt mit der ausgelieferten DLL überein. Kein VR-Test durch den Agenten.
- NT8 freigegeben. NT7.3 experimentell gesichert. Texturtest und Micro-Panel-Routing aus dem aktiven Build entfernt. Outside und ursprüngliche Controllerbelegung beibehalten.
- NT8 · HUD-Proben für drawArcs, workerFamilies, drawList und Ressourcennamen. Keine erzwungenen Spielaufrufe und keine neuen Beziehungen.
- NT8 · Transparente Einwohner-Tooltips mit weißer Schrift, 60 % Standardgröße, optionalem Schatten, Filtern und separater Aktualisierung. Lokalisierte Zusatzzeilen erfordern passende Originalbindung. Familienproben enthalten direkte Mitglieder und Actor-Positionen. Release x64 9E5A1951A62FCE1F4A6A07FA75F4CE3864DE93F31AF9B46BFDD8365714A1DDAD.
- NT8-Paket NativeTarget-8-20261215-192935-868 geprüft. ZIP 4AF2FF8395ABB8C7E340C78978563B4BD954C921C123963B115590516CBDF1EE. Proben und Einwohneranzeige beim Import aus.
