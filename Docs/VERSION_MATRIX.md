# Versionsmatrix und Herkunft

## NT6 · 15.12.2026

Code 9dbaeb4, Release x64, API 2.39.0. NT6 unter Artifacts/SteamVR-Phase2/NativeTarget-6-20261215-121218-000. DLL 56684F5B921176DF0625CC0C39DDFE935BDA83F33BF0B932F7005DF080100465, ZIP 0932026DA87567BD94303E640CE2B13BE363DC285477394FD9C8DEE9BF263F97. NT5.1 4be3025 bestätigt. NT6-A Auswahlvergleich und NT6-B Hover-Proben lesend. Keine native Aktion, kein aktives World-Widget. Spatial im Headset offen. Rollback in Work/NT6-Verify-121218 geprüft.

## NT5.1 · 15.12.2026

Code b7168c0. NativeTarget-5.1-20261215-020656-670, x64, API 2.39.0. DLL SHA256 CA013D808CF4AE884FB522F46D1631133437767052FF1E59EDFFB8F225B8C2F7. ZIP SHA256 44D88E988653238B5BF21C64844407226FBCA81EEA7D1A550BD2B97322E2C3F6. NT5 59c2ee5 nicht bestanden, NT4 c36ee47 bleibt Referenz.


## NT5 · 15.12.2026

NT4 c36ee47 ist v2.0-native-target-4-confirmed. NT5-Code f2a2a06, NativeTarget-5-20261215-013615-558. Release x64 API 2.39.0. DLL SHA256 F1F4D3CA40B33A5FE25B1CFCF4CD0A5F0CDA11C5E5334CDF99CE01C3DB9F1CA1. Profil-ZIP 6F2D0781B0DEE17F5B76E2B7DAEA32C34D0ABE5AA3065DA61D6EC07FD14B4D84. NT5 noch ohne Laufzeittest.


## SteamVR-Teststände

| Stand | Kennung | Status |
|---|---|---|
| Guarded | v2.0-steamvr-confirmed.1 | bestätigt |
| Phase 2 | 913202F8… | Test 151307 |
| hand-ray-1 | v2.0-hand-ray-1-confirmed, C1537C48… | Test 202450 bestätigt |
| native-target-1 | 17D46337… | v2.0-native-target-1-confirmed |
| native-target-2 | 8E8B9936… | v2.0-native-target-2-confirmed auf efc37a7, Test 222714 |
| native-target-3 | C5FDC36D… | v2.0-nt3-hud-gaze-ok-input-regression, Test 232710. Keine Gesamtfreigabe |
| native-target-4 | 34CEDCA5… | 15.12.2026, Paket 005318, VR-Test ausstehend |


## Ergebnis der Rekonstruktion

**v45 ist der am besten belegte Kandidat.** Die gleiche Kombination aus vier CPP-Dateien und Motion2Mouse.h steckt in m2m_v45.zip, dessen entpacktem Ordner und m2m_v1.01.zip unter D:/deskjuli/m2m. Satz-SHA-256 fabf8819969a32eae3738e7b6121ff35862a099dc25bb04153ddead199c8c889. Die beiden Lua-Hauptskripte im entpackten v45-Ordner sind jeweils bytegleich mit den Referenzskripten. GUI beginnt mit v3.0, World meldet v2.6 Game Decal. config_version=42 ist die Schemafassung. Der alte v31-Header kommt in mehreren Ständen vor.

Die Referenz enthält im Maschinencode die Teile ground_r und ect_sour des Schlüssels ground_rect_source sowie panel_pa und popup_no. Die aktive Konfiguration verlangt ground_rect_source=trigger und overlay_source=grip. v44 fehlt die Quellenauswahl. Für v45 spricht zusätzlich der Text [game:TempestRising-Win64-Shipping] in der DLL. Ab v46 heißt er [game:Tempest-Win64-Shipping] und es gibt eine zusätzliche Fehlermeldung zu Panel-Toggle wieder frei. Diese fehlt in der Referenz. Das ist eine starke Eingrenzung, kein Beweis identischen Quellcodes.

| Stand | Befund | Zuordnung und Sicherheit |
|---|---|---|
| v42, v43, v432 | Frühere Overlay- und Popup-Varianten. v43 scheitert unter API 2.39.0 in M2M_Widgets.cpp an schmalen statt breiten Namen, v432 baut. | Mehrspiel, einzelne Manor-Vorlagen. Niedrig für den Referenzbuild |
| v44 | nohit, popup_nohit und panel_park. ZIP und entpackter Ordner haben verschiedene Satz-Hashes. | Manor-Vorläufer, mittel |
| v45 / v1.01 | Getrennte Quellen, zwei passende Lua-Hashes, passende ältere Tempest-Bezeichnung | Manor Lords, hoch |
| v1.02_toggle_debug | Einzelne Motion2Mouse.cpp, Diagnoseänderung | Unvollständige Ergänzung, niedrig |
| v46 bis v46e | Tempest-Profilname, Popup-Fallback, Diagnosezweige. v46d und v46e haben den gleichen C++-Satz. | Tempest, mittel bis hoch je nach Dateiname und Code |
| m2m.zip unter deskjuli | Mehrere eingebettete Verzeichnisse. In der inneren Projektkopie doppelte Definitionen von g_plugin und create_plugin, LNK2005. | Mischstand, niedrig |
| Original/M2M.zip | 206 erkannte Parser-Schlüssel, Kommentare bis v49.2, Tempest-Mini-Auswahl und Klickkorrektur | Mehrspiel mit Tempest-Anpassungen, mittel |
| M2M (2), M2M_pr, m2m3, Agent_Folder | Laser, Turn und teilweise Cable. M2M_pr enthält den gleichen betrachteten Quellensatz wie Motion2MouseProjekt/DLL_C++. | Mehrspiel, mittel. C++-Kommentare benennen Ancestors und Frostpunk |
| m2m_lite, laserplus, Fragmente auf D | Eigene Klassen oder unvollständige Modulgruppen, mehrere Input-Varianten | Kein gesicherter Bezug zur Referenz |

## Binärbelege

| Merkmal | Referenz | Recovery | Guarded |
|---|---|---|---|
| Byte | 274432 | 280576 | 271872 |
| SHA-256 | 881e76f620e917f17a43376d65d3be37cd080c1a18f8c31a225f8d5551d2ff2b | c55bd764eb87a8d236c6e84398a4fc6c21df76a00401c84bc438baf7003579f1 | 7e1cf2e19f9873927d38b56d7ad6f8c23530b40959f0adba49b8b23be005c0d5 |
| RSDS-GUID / Age | 844b9a94-5c12-4dde-9fc9-dfd91b1e851b / 1 | 0c4364fb-2492-afd8-d7b9-b6f8f907661e / 1 | b7ae6982-6cb7-d23d-b0c3-388ac4c53065 / 1 |
| PE-Linker | 14.51 | 14.52 | 14.52 |

Die Referenz trägt den PDB-Pfad d:/source/repos/M2M/x64/Release/M2M.pdb. Keine untersuchte PDB passt. Original/m2m3.pdb mit GUID 1160c4b1-5273-4167-b1bc-dcf1cf13d67d und Age 2 passt zur m2m3.dll unter D:/unreal55/m2m2/m2m3/x64/Release (4726034b…). Die PDB aus Motion2MouseProjekt/DLL_C++ mit GUID ab4419df-c9c8-4443-89de-30b05bb000f7 und Age 2 passt zum dortigen Build und zur DLL des The-Ascent-Profils. Die EXP-Dateien bestätigen COFF-Symbolnamen, sie identifizieren keinen vollständigen Build.

Alle drei Vergleichs-DLLs sind x64 und exportieren create_plugin, uevr_plugin_initialize und uevr_plugin_required_version. Disassembly der letzten Funktion liefert 2 und 0x27 mit Patch 0. Die Referenz und Recovery importieren dieselben 13 DLL-Namen. Recovery hat zwei weitere benannte Importe, IsProcessorFeaturePresent und einen MSVC-Streambuf-Initialisierer. Linker-, Optimierungs- und Symbolunterschiede verhindern Rückschlüsse auf exakte Compilerflags des Originals.

## Vollständige Tabellen

Die CSVs verwenden Semikolon und UTF-8. [Files](Data/Files.csv) verknüpft 3.863 Pfade und Archivobjekte mit 982 verschiedenen Inhalten im Analyselauf einschließlich Recovery. [Archives](Data/Archives.csv) enthält 86 ZIP-Fundorte einschließlich verschachtelter Einträge. [Errors](Data/Errors.csv) nennt den einzigen unlesbaren ZIP-Kandidaten ExportedConfigs/.zip. Grundlage ist Bericht/Dateien.csv plus ergänzende Profilskripte. Unbekannte oder nicht zugängliche Bestände außerhalb dieser Suche sind nicht abgedeckt.

[Versions](Data/Versions.csv) und [Features](Data/Features.csv) enthalten 59 Gruppen an 27 unterschiedlichen Satz-Hashes. Gruppiert wurde nach Ordner einschließlich Archivpfad. Der Hash erfasst Dateiname und SHA-256 von C++-Quellen und Headern ohne PCH, framework und SDK. Gleichheit betrifft nur diese Auswahl. Fehlt_ggü_v45 bewertet die v45-Dateiliste, keine generelle Baubarkeit. [Projects](Data/Projects.csv) dokumentiert Toolsets und Includes. [Binaries](Data/Binaries.csv) enthält PE- und COFF-Daten, Importe, Exporte und PDB-Identitäten pro Hash. [PdbNames](Data/PdbNames.csv) enthält erkennbare dekorierte Motion2Mouse-Namen je Symbolbestand. Nur GUID plus Age erlaubt deren Zuordnung. [Comparison](Data/Comparison.csv) zählt druckbare Zeichenfolgen aus .rdata, Unwind-Längen und gemeinsame ausgerichtete 16-Byte-Blöcke. Dabei entstehen auch Zufallstreffer. Die Zähler sind keine Ähnlichkeitsprozente. Guarded ist separat in Comparison und dem Testmanifest erfasst.
