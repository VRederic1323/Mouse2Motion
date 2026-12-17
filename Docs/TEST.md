# Testprotokoll für Frederic

## NT6 · 15.12.2026

[NT6-Testanleitung](TARGETING-TEST.md) ist maßgeblich. Testprofil.cmd, PDB einschließlich Negativtest, API, Exporte, Lua-Parser, Ray-Tests, Panelgeometrie, SRW-Paralleltest und Widget-Simulation bestanden. Nach der Unterbrechung war der Exitcode der Clean-Regression nicht mehr verfügbar. Das erzeugte Stage-20261215-022739-089 wurde separat gegen alle 37 Archiveinträge und die PDB geprüft. Rücksicherung der 47 Profildateien in Work/NT6-Verify-121218 bestanden. Keine Headset-Abnahme für NT6. Erzwungener DLL-Unload bleibt ungesichert.

## Aktuell · NT5.1

[Praktischer Test](TARGETING-TEST.md). Die folgenden NT5-Angaben sind historisch. Prüfen, ob PresentErrors, PreTickErrors und CancelMissing verschwinden, Tickfenster, impact und worldDown zurückkehren und OutsideDown tatsächlich mit dem Spiel übereinstimmt. FreeMeasured, gripPose, freePose, geometry und sichtbare Fläche vergleichen. Statisch geprüft sind API, PDB, drei Exporte, Lua und fehlende _Mtx-Importe. Synthetisch geprüft sind 100000 Schreib- und Lesevorgänge je Thread, Translation und Drehungen mit identischen erwarteten UVs, paralleler Strahl und Eingabeschutz. Kein Nachweis der realen Compositor-Reihenfolge oder Spielreaktion.


**Aktuell gilt [Native Targeting 5](TARGETING-TEST.md).** [NT4-Befund](NT4-BEFUND.md) als Referenz. Zwei identische Release-Rebuilds, 29 Lua-Dateien im Pakettest einschließlich separater Probe, API, Exporte, passende und fremde PDB, SDK-Namen, NT4-Routenwiedergabe und Rollback in Work/NT5-Verify-013615 geprüft. Synthetisch geprüft sind Grip-Delta, Rand, Rückseite, flache Winkel, ungültige Daten, Eingabepaarung und Ray-Adapter. Praktisch offen bleiben Tracking, Fokus, Weltwechsel, UI-Schutz, Laserkapsel, Rotation und Mischbetrieb unter NT5. Native Aktionen und 3D-Widget-Lebenszyklus sind nicht freigegeben. Ältere Prüfpläne folgen als Historie.

Nach Logs.cmd die ZIP separat entpacken. Measure-SteamVR.ps1 auf den Logordner anwenden. Mit Python Scripts/Analyse-Target.py <Logordner> <CSV-Ordner> ausführen, anschließend Scripts/Analyse-Input.py <CSV-Ordner>. Paare.csv und route.csv nebeneinander prüfen. input identifiziert die Geste, id den Weltstrahl. Ein blockierter Druck hat keine Ausgabe. Ein abgebrochener aktiver Druck muss genau eine Freigabe haben. releaseFailed und retryUp gesondert untersuchen. Für UI kein Weltziel voraussetzen. Bei hoher Abweichung zuerst prüfen, ob überhaupt Pixel ausgegeben wurden. Zeitfenster und Taste mit Frederics Bericht abgleichen.

Das neue Profil ist nur technisch geprüft. Für die Abnahme sind reale Wiederholungen der Menü- und Gestentests sowie ein Vergleich der Gaze-Messungen und der Kosten unter ähnlicher Last erforderlich. Kein Test durch absichtliches hartes Entladen einer DLL.

## Historischer Test NT3
 [NT2-Befund](NT2-BEFUND.md) mit objektbezogenem Nachweis.

NT3 hat Priorität. Prüfen, ob ein Klick im geschlossenen Baumenü den Bautyp wechselt. Vorherigen Typ, nächsten Typ und Zeit notieren. route-Datensätze mit impact, context und identity über die Welt-ID verknüpfen. queue ist eine Anforderung, worldDown und uiDown sind angenommene Eingabeausgaben. Keine Garantie für die Annahme durch Slate. button 0 links, 1 rechts, 2 Mitte. worldHit=-1 bedeutet keine zugeordnete Post-Tick-Antwort. pixel=-1 bedeutet unterdrückte Ausgabe. Bei fehlenden Klicks focus, pose, projected, raw, smooth, hud, shield, cursorMismatch und modeChanged vergleichen. panelState unterscheidet logisch aktives Panel und SteamVR-Sichtbarkeit, slate=-1 bedeutet unbekannt. guiPanel, panelMode und measured vergleichen. TestMetrics prüft Flanken, Blockierung, Tracking, Fokus, Zielverlust und Moduswechsel synthetisch. Echte Fensterwechsel und Controller müssen im Headset geprüft werden.

## Frühere Diagnosen
 [NT1-Befund](NT1-BEFUND.md) inklusive Fehlerklassen und Grenzen.

NT2 statisch geprüft mit Build.cmd, Test-SteamVR.ps1 -Rebuild und Testprofil.cmd, Lua 5.4 einschließlich Schemaabweichung und Weltwechsel. Vor Freigabe müssen identity und context zur selben impact-ID passen. flags 1 Stichprobe, 2 Druck, 4 Freigabe, kombinierbar. matches enthält drei Bits in der Reihenfolge Gebäude, Teil, Einheit. collision vergleicht Kanal 0 komplex und 1 einfach. Keine Nullwerte als Nachweis interpretieren, wenn die Referenz fehlt. Bei identityError, hideError, stuck, ungeklärten ownership-Wechseln oder widersprüchlichem Ziel keine Freigabe. Vollständige Fenster aus outcomes bevorzugen, das letzte Fenster kann fehlen. Prüfen, ob probeTime oder Tickspitzen mit Flanken zusammenfallen.
 Die nachfolgenden Schritte sind historisch.


Für Phase 2 gilt ausschließlich [Frederics SteamVR-Test](STEAMVR-TEST.md).

## Phase 1 · früherer Ablauf


Das Paket enthält eine ungetestete Recovery-DLL und die Begleitdateien des Referenzprofils. Das ZIP enthält keine PDB. Validation.json und Manifest.csv dokumentieren den Build. Diese Testvariante prüft 26 Property-Zugriffe auf fehlende Daten und deaktiviert die automatische Pak-Kopie. Noch kein Import in das aktive Profil.

1. Spiel und UEVR beenden. Im Projektstamm mit PowerShell 7 zunächst `./Scripts/Profile.ps1 Backup` ausführen und den Pfad aufbewahren. Originalprofil und Original-DLL unangetastet lassen.
2. Nur in einer isolierten Windows-Testumgebung mit separatem, leerem UEVR-Profilordner und separater Spielkopie testen. Das Plugin schreibt auch Brückendateien ins Spielverzeichnis. Keine produktiven Spielstände verwenden. Bei vorhandener DLL abbrechen. Referenz und Recovery jeweils getrennt testen.
3. Vor dem Start SHA-256 der DLL mit Validation.json vergleichen. Nur eine Plugin-DLL im Testprofil. Dieselbe UEVR-Version, Runtime, Auflösung und Controllerbelegung für beide Läufe verwenden.
4. Im Log die Anforderung 2.39.0, Initialisierung, GUI und World-Lua kontrollieren. Bei Absturz, festhängender Eingabe oder Profilmigration abbrechen. Menü, Cursorzentrierung, Panelwechsel, Hover, Linksklick und Loslassen prüfen.
5. In einer frischen Testsitzung ohne Speichern das Bodenrechteck mit Trigger und das Overlay mit Grip getrennt prüfen. Auswahl, Gebäudevorschau, Straßenanfang, Abbruch, Zoom und Kameradrehung vergleichen. Fokusverlust und erneutes Betreten prüfen. Mit hud_list=1 im Testprofil Widgetnamen erfassen, besonders playerLord, ArmyWindow_HB, BuildingSelection_Shadow und TimeControls_HB. Auf fehlende HUD-Elemente und blockierte Klicks achten. Keine Schreibaktionen über Reflection.
6. Ergebnis je Test als bestanden, fehlgeschlagen oder offen erfassen. UEVR-Commit, Steam-Build, Runtime, Modell, DLL-Hash und Logzeit ergänzen. `./Scripts/Profile.ps1 Logs -Profile <Testprofil>` sammelt die Logs lokal.
7. Bei Fehlern Testumgebung schließen. `./Scripts/Profile.ps1 Rollback -Backup <Backupordner>` rekonstruiert eine hashgeprüfte Kopie unter Artifacts. Nur in ein leeres Testprofil übernehmen. Das aktive Profil bleibt unverändert.

Stand bei Übergabe sind alle VR-Tests offen.

