<!-- laufend -->
## Phase 2 · phase2/steamvr-native
NT8 · Artifacts/SteamVR-Phase2/NativeTarget-8-20261215-192935-868 statisch geprüft und zum manuellen Test bereit. Als Nächstes Neubau aus dem vollständigen Soma-Quellarchiv. VR-Prüfung steht aus. Siehe [Fortschritt](PROGRESS.md).
<!-- ende -->
# Übergabe an Frederic und Soma

## NT8 · aktueller Test für Frederic und Soma

- Paket Artifacts/SteamVR-Phase2/NativeTarget-8-20261215-192935-868. Code 3847cf2, SteamVR/OpenVR, Release x64, API 2.39.0. DLL SHA-256 9E5A1951A62FCE1F4A6A07FA75F4CE3864DE93F31AF9B46BFDD8365714A1DDAD. ZIP SHA-256 4AF2FF8395ABB8C7E340C78978563B4BD954C921C123963B115590516CBDF1EE. 46 Profildateien, Lua-Syntaxlauf mit 29 Dateien einschließlich Probe, NT2-Belegung und DLL/PDB geprüft. Alle 16 neuen Bedienelemente bzw. Beschriftungen im generierten GUI-Skript geprüft. Kein automatischer Import.
- [NT7.3-Befund](NT7.3-BEFUND.md), [HUD-Belege](NT8-HUD.md) und [Testanleitung](TARGETING-TEST.md). Die neue Reihenfolge hat Vorrang vor den historischen Freigabebedingungen. NT7.3 als v2.0-native-target-7.3-experimental gesichert. Die früheren Profilarchive NT5.1, NT6.1, NT7.1, NT7.2 und NT7.3 sowie 47 aktive Profildateien und 29 Spielstandsdateien sind nach Rückvergleich unverändert.
- Assignment Arcs und Floating Icons sind lesende Messschalter. arcFrame, arcData, arcSchema, familyLink und iconFrame/iconData zu den vom Tester markierten Zeitpunkten vergleichen. Controller- und Weltinteraktion im Test beibehalten. Keine Beziehungsannahmen und keine Ersatzgrafik vor Zuordnung und Tiefenprüfung. Resident Tooltips ist der sichtbare Versuch. residentInfo und namePlate zeigen Detailumfang und Texturwechsel. Namen und weitere Originalzeilen im Headset gegenprüfen. Typkonvertierung, einzelne Zuordnungen und praktische Performance offen.

## NT7.3 · historischer Test für Frederic und Soma

- Paket Artifacts/SteamVR-Phase2/NativeTarget-7.3-20261215-185237-036. Code 1878132, SteamVR/OpenVR, Release x64, API 2.39.0. DLL SHA-256 4D2C1419A40D479E04AC9DA16CFBE77C72AAFA24CF4DAB5FAC718F657DEED967. Profil-ZIP 5790ADDEE87D7C9F67613ACABDF7B885875FC2EA497B8D0A276F30EB79FF4DB0. 46 Profildateien, 29 Lua-Syntaxprüfungen einschließlich Probe, NT2-Belegung und DLL/PDB geprüft.
- [NT7.2-Befund](NT7.2-BEFUND.md) und [Testanleitung](TARGETING-TEST.md). Die gesicherten Profil- und Spielstandbäume in Artifacts/SteamVR-Phase2/Auswertung-182748 stimmen mit allen 47 bzw. 29 aktiven Dateien überein. Profilarchive NT5.1, NT6.1, NT7.1 und NT7.2 nach SHA-256 unverändert. Kein automatischer Import.
- Erst Outside bei laufender Spielzeit und nach einem Dialog prüfen. Dann Slate Texture Test ON und wieder OFF. Gebäude und Einwohner einzeln aktivieren. Für die Auswertung mit Logs.cmd die Zeitpunkte für popupCheck, panelOptions, textureTest, microCost, spatialUI, slowProbe und scaleSetting vergleichen. Sichtbarkeit, korrekte Isolation, Bedienung und dynamische Skalierung sind offen. Keine native Gebäudeauswahl und kein NT8.

## NT7.2 · historischer Test für Frederic und Soma

- Paket Artifacts/SteamVR-Phase2/NativeTarget-7.2-20261215-173928-980. [Manueller Import, Testmatrix und Rückkehr](TARGETING-TEST.md). ZIP SHA-256 3C51C4F2FA21C1A5E91EC34807DD7AC2BE22D68428140BD3706D2D5D17C3F3EC. DLL SHA-256 3052115874B0DD8D6EEBE96F6A15A50278589222C74264C73426FB4B22512F73. SteamVR/OpenVR, Release x64, API 2.39.0. Code dea2b9e. 46 Profildateien, 29 Lua-Dateien im Syntaxlauf einschließlich separatem Probe-Skript. Kein Import durch den Agenten.
- [NT7.1-Befund](NT7.1-BEFUND.md). NT7.1 experimentell auf 78a0574 gesichert. Prüfsummen der Importarchive NT5.1, NT6.1 und NT7.1 sowie aktive Profil- und Spielstandbäume (47 und 29 Dateien) geprüft. Das aktive Profil vor dem Test enthält NT7.
- Nächste Abnahme zuerst mit deaktivierter Originalausgabe im Raum. A → B → C → D wiederholen, dann Skala 1/2/5/10 dynamisch prüfen. Danach Spatial Tooltips und World Building Panels getrennt aktivieren. Bei Ausfall spatialUI, spatialScale, outsideImpact, popupCheck, overlayKey, route und windowEdge zeitlich abgleichen. Keine bestätigte GPU-Ausgabe oder Widget-Bedienung. Keine native Gebäudeauswahl und kein NT8.
- Die folgenden Einträge sind historisch. Die jeweiligen früheren Paketpfade gelten nur für diese Tests.

## Historischer Test · Native Targeting 1

- **[Testaufgaben und Rückkehr](TARGETING-TEST.md)**. Nur Artifacts/SteamVR-Phase2/NativeTarget-1-20261214-204948-693 verwenden. Manueller Import von ManorLords-Win64-Shipping.zip. ZIP SHA-256 42D5BEC1F2C13BCF221153F7237D8BF6B709B9CC2B4B0B6E4C0DC1367F2CC38B. DLL SHA-256 17D46337E3A26D555B416F6D55FE6BF6B77CCFB0623DFECA9D10F42CC30EC7F1. Paketstand 3ced9e1, API 2.39.0, x64. Keine echte Aktivierung durch den Agenten.
- Praktischer Rückkehrpunkt v2.0-hand-ray-1-confirmed auf ce9141d. Das zugehörige Import-ZIP liegt unter Artifacts/SteamVR-Phase2/Tabletop-20261214-194423-342. Eine vollständigere Kopie der späteren Benutzereinstellungen steht unter Artifacts/SteamVR-Phase2/Auswertung-202450/Profil. Vor der nächsten Installation speichert Teststart.cmd erneut das Profil und die Spielstände. Keine Spielstände zurückschreiben.
- [Log 202450](LAUFZEIT-202450.md) und CSVs unter Auswertung-202450/Analyse. Künftige Logs mit passender DLL, API- und Buildkennung abgleichen. Verifizieren, dass die Rückmeldungen der Lua-Post-Ticks eintreffen. Prüfen, ob das Gaze-Panel gemessen wurde und wie sich Winkel, Entfernung, Kopfbewegung und Randposition auf das Ergebnis auswirken. Nur in einer frischen Testwelt prüfen, ob der Client auch innerhalb transparenter UI-Bereiche Weltaktionen auslöst.
- Die Sichtbarkeit der beiden SteamVR-Overlays und deren Tiefeneindruck sind nicht praktisch bestätigt. Kein gemeinsamer Szenentiefenpuffer. Die Mausemulation bleibt der einzige Ausgabekanal. Native Auswahl aussetzen, bis echte Actor- und Besitzzuordnung und der SquadHandle eindeutig belegt sind. Keine Welttransformation implementieren.
- Weiterarbeit über [Build](BUILD.md), [Architektur](ARCHITECTURE.md), [Fortschritt](PROGRESS.md) und [Roadmap](ROADMAP.md).

## Bestätigter SteamVR-Stand · 14.12.2026

Frederic bestätigt den erfolgreichen praktischen Manor-Lords-Test und die Zuordnung zum aktuellen Entwicklungsstand. Tag v2.0-steamvr-confirmed.1. Der frühere offene Teststatus weiter unten ist historisch. OpenVR wird ab jetzt priorisiert. Der frühere VDXR-Starter ist für diesen Stand ungeeignet.

Die am Profilplatz geprüfte Guarded-DLL hat SHA-256 7e1cf2e19f9873927d38b56d7ad6f8c23530b40959f0adba49b8b23be005c0d5. PDB, x64, API 2.39.0 und Exporte stimmen. Unter Artifacts/SteamVR-Phase2 liegen Bestaetigt.zip (SHA-256 e231a51419c601fcfe280ef63f53cf48bc475e3d816578498fd08ce0e29cf8d6), die 44 einzeln geprüften Dateien samt UEVR-Log, PDB und SteamVR-Client.txt. Die Git-Fassung enthält das [Hashmanifest](Data/SteamVR-Confirmed.csv) und [106 Laufzeiteinträge](Data/SteamVR-HUD.csv).

Das UEVR-Log zeigt am 14.12. um 14:10:39 den Commit 4ee5c6b6, den Ladevorgang von m2m.dll, OpenVR, beide Lua-Skripte, acht GUI-Werte und später Panelwechsel und die LMB-Brücke. Eine Lua-Ausnahme beim Setzen von InteractionDistance in interaction.lua Zeile 788 bleibt als Diagnosebefund. Die Bestätigung gilt dem Gesamttest, nicht jeder Einzelfunktion.


**14.12.2026 · Phase 1 · lokaler Stand v2.0-recovery.1**

Die technische Recovery ist gebaut und statisch geprüft. Der erste VR-Test ist offen. Projektwurzel D:\Motion2Mouse. Lokaler Branch main. Der Tag bezeichnet den Quellstand. Binärdateien und Backups liegen außerhalb von Git.

## Phase 1 · historische Testvorbereitung vom 14.12.2026

Frederic hatte das frühere Profil gelöscht. Nach ausdrücklicher Freigabe wurde der freie aktive Profilplatz mit exakt 37 geprüften Dateien aus Stage-20261214-134512-914 belegt. Kein Spielstart, keine Änderung am Spielverzeichnis oder den Spielständen. Der frühere 44-Dateien-Stand ist ein Rückfallstand aus Phase 1. Er ist keine vollständige Kopie des gelöschten Ordners.

Für diesen Versuch hat Frederic die bestehende Installation ohne Spielkopie gewählt. Vorrang hat die [aktuelle Anleitung](../Artifacts/Guarded-Test-20261214/LIESMICH.md). Der Starter unter Artifacts/Guarded-Test-20261214 fordert VDXR/OpenXR pro Prozess und ein leeres Benutzerverzeichnis an. Bei sichtbaren alten Spielständen oder fehlender Bestätigung ohne Speichern beenden. 42 lokale Saved-Dateien, Steam-Metadaten und die Brücken wurden gesichert. Prüfliste über 114 Spieldateien, erste Prüfung ohne Inhaltsabweichung. Beide Rückkehrwege nur an Kopien getestet. Das Headset, die Speicherumleitung und der Guarded-Lauf sind noch zu prüfen. Phase 2 bleibt ausgesetzt.

## Historische Ausgangslage vor der Testvorbereitung

- [Testpaket](../Artifacts/Stage-20261214-134512-914/ManorLords-Win64-Shipping.zip) mit SHA-256 1eac3ac51e453b15065afd06cbed71736fea87712ab6d76873880ee97291e461. Der Ordner enthält die passende m2m.pdb, Validation.json, Manifest.csv und den ausgepackten Profilbaum. Frühere Stage-Ordner sind Vergleichsläufe. Ausschließlich diesen Guarded-Stand für den ersten Test verwenden.
- [Testanleitung](TEST.md) und [Build](BUILD.md). Das Paket ausschließlich in einem isolierten, leeren Testprofil mit separater Spielkopie verwenden. Keine funktionierende DLL überschreiben. Die Brücke kann beim Spielstart Dateien im Spielverzeichnis anlegen. Der historische Basisbuild kann zusätzlich Pak-Dateien kopieren.
- Aktives Profil unter %APPDATA%/UnrealVRMod/ManorLords-Win64-Shipping. [Backup-Manifest](../Artifacts/Backup-20261214-133833-143/Manifest.csv) mit 44 Dateien. Rollback-20261214-133833-390 ist die geprüfte Rücksicherung in einen neuen Ordner. Alle 44 aktiven Dateien stimmten beim Abschlussvergleich mit den Sicherungshashes überein. Das historische Log liegt in Artifacts/Logs-20261214-133914-626.

## Entscheidungen und Belege

1. Referenz ist die 274.432 Byte große m2m.dll aus Original/ManorLords-Win64-Shipping.zip, SHA-256 beginnt mit 881e76f6. Original/m2m3.pdb gehört zu einer anderen DLL. Die passende M2M.pdb fehlt.
2. Die historische Basis entspricht dem Quellsatz von D:/deskjuli/m2m/m2m_v45/m2m. Beide Lua-Hauptskripte passen exakt zum Referenzprofil. Getrennte Trigger-/Grip-Quellen und die Tempest-Vorlage grenzen v45 gegenüber v44 und v46 ein. Für Original/M2M.zip sprechen spätere Tempest-Merkmale. Keine Behauptung einer exakten Binärrekonstruktion.
3. Lokales Log und der in Downloads/uevr (2) gefundene Backend-Kandidat stimmen beim vollständigen Commit 4ee5c6b6162dee2291fc75f9dfc57667f6d45a2d überein. Seine per GUID und Age verifizierte PDB weist g_plugin_version über zwei CodeView-Einträge derselben Stelle zu. Der ausgelesene Wert ist 2.39.0, ebenso die Anforderung beider Builds und der Referenz. [Backend-Beleg](Data/Backend.json). Kein Pfadbeweis für die damals geladene Datei. OpenVR ist historisch protokolliert, OpenXR noch offen.
4. Steam-Build 26185246 und Dump passen zeitlich zusammen. Alle sechs Lua-Materialnamen, aber nur sechs von 19 geprüften UI-Namen sind direkt als Getter im Dump belegt. Guarded verhindert das unmittelbare Dereferenzieren fehlender Slots und deaktiviert die Pak-Kopie. Ungeprüfte Typen, Objektlebensdauer, UI-Hierarchie und weitere Laufzeiteffekte bleiben Risiken.

## Testergebnisse und nächste Arbeit

| Test | Ergebnis |
|---|---|
| Recovery Clean x2 und SLNX | OK, DLL SHA-256 c55bd764eb87a8d236c6e84398a4fc6c21df76a00401c84bc438baf7003579f1 |
| Guarded Clean x2 | OK, DLL SHA-256 7e1cf2e19f9873927d38b56d7ad6f8c23530b40959f0adba49b8b23be005c0d5 |
| PE, Exporte, Importe, API, PDB | Beide x64-DLLs bestanden. Fremde PDB wie erwartet abgelehnt. PDB-Dateihashes können je Build variieren |
| Test-ZIP | Alle 37 Einträge geprüft, 36 unveränderte Begleitdateien plus Guarded-DLL |
| Vergleichsstände | v42, v432, v44, v45, v46, Original/M2M.zip gebaut. Historisches v43 hat einen String-Typfehler, July doppelte Definitionen |
| VR und Gameplay | Offen. Nur das alte Profil hat Laufzeitbelege |

Nächste Sitzung mit [Testprotokoll](TEST.md) beginnen. Zuerst Logs und HUD-Namen aus einem separaten Testlauf, danach Rechteck, Overlay, Gebäude- und Straßenvorschau prüfen. Kein Umbau der Kernarchitektur, bis der Vergleich dokumentiert ist. Nach jedem Lauf Datum, Runtime, Spielversion, Hash, Beobachtungen und offene Fehler ergänzen.

[Versionsmatrix](VERSION_MATRIX.md) · [Funktionsmatrix](FEATURE_MATRIX.md) · [SDK](MANOR_LORDS_SDK.md) · [Architektur](ARCHITECTURE.md) · [Roadmap](ROADMAP.md)
