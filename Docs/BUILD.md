# Build, Prüfung und Betrieb

## NT8 · 15.12.2026

Build.cmd erzeugt die Release-x64-DLL mit API 2.39.0. Testprofil.cmd erzeugt den datierten Ordner NativeTarget-8-* für den manuellen Import. Für Soma Quelle-NT8-<Commit>.zip entpacken und im Stamm Build.cmd starten. NT8 prüft zusätzlich die SDK-Namen der beiden .inl-Adapter und weist einen D3D11-Import zurück. Die vollständigen Pakettests benötigen weiterhin den lokalen SDK-Dump, Lua-Quellen und die Referenzsicherung. Der NT7.3-Quellstand bleibt als experimenteller Git-Tag verfügbar.

## NT7.3 · 15.12.2026

Build.cmd und Testprofil.cmd im Projektstamm verwenden. Das manuell importierbare Profil liegt unter Artifacts/SteamVR-Phase2/NativeTarget-7.3-*. Der Quellstand für Soma liegt unter Artifacts/Quelle-NT7.3-<Commit>.zip. Die lokalen Voraussetzungen aus NT7.2 gelten weiter. Die Messung im Paket zählt akzeptierte Texturübergaben und gemeldete Micro Panels getrennt von Klicks. Eine Anzeige im Headset lässt sich mit diesen Werten allein nicht nachweisen.

## NT7.2 · 15.12.2026

Build.cmd erzeugt die SteamVR-DLL in Work/SteamVR/bin, Testprofil.cmd das datierte Paket NativeTarget-7.2-* für den manuellen Import. Für den Versuch mit IVROverlayView werden die Windows-SDK-Header und d3d11.lib benötigt. Nur der SteamVR-Build darf zusätzlich d3d11.dll aus Windows importieren. Tests mit PowerShell 7 über Scripts/Test-SteamVR.ps1 -Rebuild, Scripts/Build.ps1 -Clean und Scripts/Test.ps1 -Rebuild. Die Lua-Mocks verwenden Originalquelltext des Adapters mit simulierten Rückgabewerten. Sie testen keine echte GPU oder UMG.

Soma entpackt Artifacts/Quelle-NT7.2-<Commit>.zip und startet Build.cmd im Stamm. Das Archiv enthält die versionierten Quellen sowie den OpenVR-Header und die Lizenz. Vollständige Pakettests benötigen die lokalen Abhängigkeiten aus dem folgenden Abschnitt.

## NT7.1 · 15.12.2026

Build.cmd kompiliert die DLL, Testprofil.cmd erzeugt das manuell importierbare NT7.1-Profil. Der Quellstand für Soma liegt unter Artifacts/Quelle-NT7.1-<Commit>.zip mit OpenVR-Header und Lizenz. Im entpackten Stamm Build.cmd starten. Vollständige Pakettests benötigen weiter die lokalen UEVR-Lua-Quellen, SDK-Dump und Bestaetigt samt PDB.

Für das Zeichnen von Einwohnernamen verwendet der SteamVR-Build die Windows-Systembibliothek GDI32.dll. Validate.ps1 erlaubt diesen Import nur mit -SteamVR. Der Test erzeugt Schrift in einem Speicherbitmap ohne Spielfenster. Keine Zusatzinstallation.

## Historisch · NT5.1

Build.cmd und Testprofil.cmd im Stamm. Quelle-NT5.1-<Commit>.zip enthält Projektquellen, OpenVR-Header und Lizenz. Build.cmd erfordert die lokale MSVC-Umgebung. Für Testprofil und Regression gelten weiter die externen lokalen Voraussetzungen aus NT4. Scripts/Test-SteamVR.ps1 prüft auch die SRW-Importe. Keine Laufzeitdateien im Spiel austauschen.


## NT5 · Release x64

Build.cmd und Testprofil.cmd im Stamm. NT5-Paket NativeTarget-5-20261215-013615-558. Soma-Archiv Artifacts/Quelle-NT5-<Commit>.zip mit OpenVR-Header und Lizenz. Im entpackten Stamm Build.cmd starten. Für vollständige Regression und Testprofil dieselben lokalen Abhängigkeiten wie NT4. Frühere Anweisungen zur Auswahl von NT4-Paketen sind historisch.


## Aktueller Build · Native Targeting 4

NT4-Paket 005318 verwenden. Die Archive mit 50fac5b und Paket 005014 sind überholt. Die Archive mit fa93e74 und Paket 224035 sind Zwischenstände. Bei MSVC 19.52.37032 ergab /Brepro allein in verschiedenen Verzeichnissen unterschiedliche DLLs, auch mit identischen Eingabebytes. M2M.vcxproj verwendet deshalb zusätzlich /experimental:deterministic und /pathmap. NT3 ergab an drei Orten C5FDC36D…, NT4 nach Normalisierung der Quellwurzel über GetFullPath an drei Orten 34CEDCA5… . Bei anderem Toolset neu prüfen.

Build.cmd und Testprofil.cmd im Projektstamm. Zusätzlich zu den unten genannten Quellen nutzt Target.cpp den vorhandenen Header Original/UEVR_sourcecode/dependencies/openvr/headers/openvr.h. Keine neue Bibliothek oder Engine installieren. Das ZIP wird erst nach Rückvergleich und Prüfung der exportierten DLL veröffentlicht. Zielordner Artifacts/SteamVR-Phase2/NativeTarget-4-* . [Manueller Import und Rückkehr](TARGETING-TEST.md). Das Quellarchiv Quelle-NT4-<Commit>.zip enthält OpenVR-Header und Lizenz. Im entpackten Stamm Build.cmd verwenden. Für Testprofil.cmd und vollständige Tests die lokale Umgebung einschließlich Bestaetigt, Bestaetigt.pdb, SDK-Dump und UEVR-Lua-Quellen verwenden. Keine Profile oder Spielstände ins Quellarchiv übernehmen.


## Ohne Codex weiterarbeiten · Tabletop

1. Im Stamm D:\Motion2Mouse **Build.cmd** doppelklicken. Das Skript ruft PowerShell 7 auf, baut Release x64 neu und prüft DLL und Symbole. Ausgaben unter Work/SteamVR/bin. Die vorhandene VS-Community-2026-Umgebung und Recovery/include genügen dafür. Keine Engine-Installation nötig. Bei Fehler die erste Compiler- oder Linkermeldung samt Dateiname kopieren.
2. **Testprofil.cmd** erstellt für jeden Test einen neuen datierten Ordner unter Artifacts/SteamVR-Phase2. Es baut zuerst selbst, prüft die DLL und Lua und kontrolliert die entpackte ZIP erneut. Dazu die lokale Sicherung Bestaetigt samt Bestaetigt.pdb, Original/sdkdump_manorlords und Original/UEVR_sourcecode/dependencies/lua/src erhalten. Die Skripte ersetzen keine Referenzdateien. [Manueller Import und Tests](TABLETOP-TEST.md).
3. Für ChatGPT zuerst HANDOVER.md, PROGRESS.md, ARCHITECTURE.md, ROADMAP.md und die betroffenen Dateien aus Recovery/SteamVR bereitstellen. Keine vollständigen Logs mit Privatpfaden ungeprüft weitergeben. Vor Änderungen git status prüfen. Nur die geplanten Dateien ändern, Build.cmd ausführen und nach erfolgreichen Tests die Dokumentation samt offenen Risiken aktualisieren. Gezielte git add und git commit verwenden. Niemals Artefakte einchecken.
4. Eine Quellkopie ohne Profile und Binärdaten lässt sich aus einem sauberen Commit per PowerShell erzeugen.

~~~powershell
$rev=git rev-parse --short HEAD
git archive --format=zip --output="Artifacts/Quelle-$rev.zip" HEAD AGENTS.md Docs Build.cmd Testprofil.cmd Scripts Recovery/SteamVR Recovery/include
~~~

Die Quellkopie dient zur gemeinsamen Bearbeitung. Für ein vollständiges Testpaket bleiben die oben genannten lokalen Daten erforderlich. Die älteren Stage- und Profilwechsel-Skripte sind historisch.

## Frühere Schritte · bis Test 151307


## Aktueller SteamVR-Zweig

PowerShell 7 im Projektstamm. Für die vollständige Prüfung nacheinander ausführen.

~~~powershell
./Scripts/Build.ps1 -Clean
./Scripts/Test.ps1 -Rebuild
./Scripts/Test-SteamVR.ps1 -Rebuild
./Scripts/Stage-SteamVR.ps1
~~~

Build-SteamVR.ps1 baut Release x64 nach Work/SteamVR/bin. Der Test mit -Rebuild vergleicht zwei DLL-Hashes, prüft die Symbole samt Negativfall, kompiliert Metrics-Tests und einen reinen Lua-Parser aus der lokalen UEVR-Abhängigkeit. Check-Explorer.ps1 benötigt den vorhandenen SDK-Dump nur für den Namensabgleich. Stage benötigt die verifizierten Dateien Bestaetigt und Bestaetigt.pdb unter Artifacts/SteamVR-Phase2. Es prüft alle Skripte und erzeugt einen neuen datierten Ordner samt ZIP. Erst nach bestandener Probe und ZIP-Rückvergleich verwenden. Test.ps1 Check im Paket liest das Profilmanifest sowie Spiel- und Injector-Hash. Test.ps1 Probe verwendet Kopien unter Work. Start und Rollback sind ausschließlich für den bestätigten Profilwechsel durch Frederic gedacht.

## Phase 1 · historische Buildanleitung


PowerShell 7 im Verzeichnis D:\Motion2Mouse verwenden. Visual Studio Community 2026 18.13.0, MSBuild 18.13.1.56102, Toolset v145, MSVC 14.52.37025 mit cl 19.52.37032, C++20, Release x64 und Windows SDK 10.0.28000.0 auf G wurden geprüft. VS muss über vswhere auffindbar sein. Der Build braucht weder einen Netzzugriff noch UEVR-Submodule noch den Spiel-Dump.

```powershell
./Scripts/Build.ps1
./Scripts/Build.ps1 -Clean
./Scripts/Validate.ps1
./Scripts/Build.ps1 -Guarded -Clean
./Scripts/Test.ps1 -Rebuild
```

[Recovery/M2M.slnx](../Recovery/M2M.slnx) und das VCXPROJ funktionieren mit MSBuild. Environment.ps1 lädt die VS-Umgebung pro Prozess. Temporäre Builddateien gehen nach Work/tmp. Normale Outputs stehen in Work/bin, Testoutputs in Work/Guarded/bin. Clean verwendet das MSBuild-Ziel Rebuild. /Brepro, /Z7 und ein stabiler PDB-Name ermöglichen lokal identische DLLs. Die PDB muss zur jeweiligen DLL passen, ihre Bytefolge und das ZIP-Datum können variieren.

Der historische Quellsatz stammt aus D:/deskjuli/m2m/m2m_v45/m2m. pch.h und framework.h stammen aus D:/deskjuli/m2m/m2m/m2m. PCH-Erzeugung ist aus. API.h und API.hpp kommen aus Original/UEVR_sourcecode/include/uevr. Die historische Plugin.hpp aus dem alten VS-Projekt begrenzt DllMain und die zwei UEVR-Exporte mittels M2M_PLUGIN_BOOTSTRAP auf Motion2Mouse.cpp. Die ungeänderte UEVR-Fassung verursachte LNK2005 und LNK1169. Projektbezogene Includes lösen sowohl API.h als auch uevr/Plugin.hpp auf. Der absolute Altpfad C:/uevr/include entfällt.

Guarded.ps1 generiert eine separate Projektkopie und ersetzt 24 Objekt- sowie zwei Space-Lesezugriffe durch read_optional. Es deaktiviert den Aufruf von install_paks_from_profile. Änderungen an der Zahl der Treffer führen zum Abbruch. Originales Verhalten kann beim Laden Dateien nach Content/Paks/~mods kopieren. Beide Varianten können beim Betrieb Brücken- und Konfigurationsdateien schreiben. Daher nur mit isolierten Kopien testen.

## Verifikation

Validate prüft ohne DLL-Ladevorgang AMD64, DLL-Flag, Exporte, Abhängigkeiten, lokales Vorhandensein der direkten Systembibliotheken, das konkrete MSVC-Instruktionsmuster der API-Funktion und MSF7-PDB-GUID plus Age. Bei anderem Compiler das Muster erneut prüfen. Importprüfung und Nullprüfungen sind keine vollständige Sicherheits- oder Laufzeitprüfung.

Test.ps1 -Rebuild führt zwei saubere Guarded-Builds aus, vergleicht SHA-256, verwirft die absichtlich unpassende Original/m2m3.pdb und prüft das neu erzeugte ZIP gegen alle 37 Dateien des Originals. Die gemischten Pfadtrenner des alten ZIPs werden für den Vergleich vereinheitlicht. 36 Nutzdateien bleiben bytegleich. Die eine ausgetauschte Datei wird gegen die Test-DLL geprüft. Es wird keine vorhandene DLL im Profil überschrieben.

## Profil und Versionsverwaltung

```powershell
$backup = ./Scripts/Profile.ps1 Backup
./Scripts/Profile.ps1 Stage
./Scripts/Profile.ps1 Rollback -Backup $backup
./Scripts/Profile.ps1 Logs
./Scripts/Version.ps1 Status
```

Stage benötigt den Guarded-Build. Jeder Vorgang bekommt ein eigenes Ziel in Artifacts. Backup kopiert Profilinhalte ohne cache, sdkdump, .dmp, .sav und .log. Das UEVR-Protokoll log.txt wird mitgesichert. Logs erfasst log.txt und .log lokal. Rollback stellt einen anhand des Manifests geprüften Baum in einem neuen Ordner bereit. Es gibt keinen automatischen Eingriff ins aktive Profil. [Testanleitung](TEST.md) beachten.

Version.ps1 Commit -Name 'Beschreibung' nimmt nur die freigegebenen Pfade auf. Version.ps1 Tag -Name v2.0-recovery.2 setzt einen lokalen annotierten Tag bei sauberem Stand. Keine Veröffentlichung.

## Analyse wiederholen

Die Analysen benötigen die lokalen Altbestände und Python 3.11 oder neuer. Hier lief die vorhandene Python-3.14-Laufzeit mit -I -S, ohne Paketinstallation. Start im Projektstamm.

```powershell
$py = 'C:\Users\Fred1323\AppData\Local\HookshotBuilder\versions\v2.1.0\HookshotBuilder\tools\python\python.exe'
if (!(Test-Path Work/ref)) { Expand-Archive Original/ManorLords-Win64-Shipping.zip Work/ref }
& $py -I -S Scripts/Audit.py
& $py -I -S Scripts/Backend.py
& $py -I -S Scripts/SDK.py
./Scripts/Candidates.ps1
& $py -I -S Scripts/Compare.py
```

Audit nutzt Bericht/Dateien.csv und den lokalen dumpbin-Pfad, gruppiert identische Inhalte und legt einen lokalen Analysecache in Work/audit an. Die CSVs sind Momentaufnahmen. Candidates kompiliert zusätzliche Vergleichskopien, darunter zwei bekannte fehlerhafte historische Stände v43 und July. Deren Logs liegen jeweils im Unterordner von Work. Diese Experimente sind unabhängig vom Recovery-Build. Keine fremde Plugin-DLL wird ausgeführt.
