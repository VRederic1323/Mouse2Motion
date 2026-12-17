# Motion2Mouse 2.0 · Projektkontext

## NT8 · 15.12.2026

Frederic hat NT8 unabhängig von den zurückgestellten Originalwidgets freigegeben. [NT7.3-Befund](NT7.3-BEFUND.md), [HUD-Belege](NT8-HUD.md) und [Testplan](TARGETING-TEST.md). Die Reihenfolge ist gelbe Zuordnungsbögen, Floating Icons und erweiterte Einwohneranzeige. Originale Fenster bleiben im Hauptpanel.

## NT7.3 · 15.12.2026

[NT7.2-Befund](NT7.2-BEFUND.md) und [Prüfplan](TARGETING-TEST.md). Die Einwohnernamen wurden praktisch beobachtet. Outside und die beiden Originalanzeigen sind nach dem fehlgeschlagenen NT7.2-Test erneut abzunehmen. Nur Manor Lords, SteamVR/OpenVR, manuelle Installation. Native Auswahl und NT8 bleiben gesperrt.

## NT7.1 · 15.12.2026

Praktische Referenz NT7 mit bestätigter Karte und bekannter Outside-Sperre im Gebäudefenster. NT6.1 bleibt verfügbar. Aktuell [Testanleitung](TARGETING-TEST.md) und [NT7-Befund](NT7-BEFUND.md). NT8 und räumliche interaktive Gebäudefenster sind ausschließlich geplant.

## NT7 · 15.12.2026

Praktische Referenz NT6.1 (Kartenlaser fehlt), zweite Rückfallversion NT5.1. Aktueller [Test](TARGETING-TEST.md) und [NT6.1-Befund](NT6.1-BEFUND.md). NT8 ist ausschließlich dokumentiert. Alle älteren Freigaben sind historisch.

## NT6 · 15.12.2026

NT5.1 ist die bestätigte Basis, NT4 bleibt Rückfallversion. [NT6-Test](TARGETING-TEST.md) und HANDOVER haben Vorrang. Frühere Anweisungen zu NT5 sind historisch.

## NT5.1

NT5 nicht bestanden. Nur NT4 als stabile Basis verwenden. [NT5-Befund](NT5-BEFUND.md) und [NT5.1-Test](TARGETING-TEST.md). Keine Funktionserweiterungen vor der VR-Abnahme.


## Aktuell · NT5

NT4 bestätigt. Maßgeblich sind HANDOVER, NT4-BEFUND, NT5-A/B/C und TARGETING-TEST. Nur SteamVR und manuelle Installation.


## Stand Native Targeting 4

NT2 ist Referenz für die Belegung, NT3 für Gaze, Tracking und Platzierung. NT3-Eingaberegression siehe NT3-BEFUND.md. [Visueller Test](TARGETING-TEST.md) vor jeder nativen Auswahl. Aktuelle Paketkennung in HANDOVER.md. Testprofil ausschließlich manuell importieren.


## Aktueller Auftrag

Manor Lords als natives Tabletop-Spiel unter SteamVR. Nur Recovery/SteamVR bearbeiten. Der [praktische Lauf](LAUFZEIT-151307.md) bestätigte den bisherigen Build. Weitere Entwicklung nach [ROADMAP.md](ROADMAP.md), [HANDOVER.md](HANDOVER.md) und [BUILD.md](BUILD.md). Frühere spielübergreifende Ideen und First Person sind keine aktuellen Aufgaben.


## Maßgeblicher Stand für Phase 2

Frederic hat den Guarded-Stand unter SteamVR bestätigt. Git-Tag v2.0-steamvr-confirmed.1, Hashliste in Data/SteamVR-Confirmed.csv. Weiterentwicklung ausschließlich unter Recovery/SteamVR auf phase2/steamvr-native. Arbeitsstand in [HANDOVER.md](HANDOVER.md) und [PROGRESS.md](PROGRESS.md). Die ältere Zuordnung zur historischen DLL bleibt als Quellhistorie erhalten. OpenXR und VDXR sind bis zur vollständigen Umsetzung zurückgestellt.

## Phase 1 · historische Einordnung


Frederic entwickelt ein UEVR-Plugin für VR-Interaktion in Unreal-Spielen. Manor Lords ist die erste Referenz. Phase 1 rekonstruiert eine vergleichbare Ausgangsbasis, macht sie lokal baubar und bereitet einen isolierten A/B-Test vor.

## Was als Referenz gilt

Maßgeblich ist plugins/m2m.dll aus Original/ManorLords-Win64-Shipping.zip. Das Archiv liefert auch die tatsächliche Konfiguration und die Lua-Umgebung. Original/M2M.zip ist ein anderer Entwicklungszweig. Das Alter eines Kommentars, die Größe einer DLL oder die Anzahl der Module entscheidet die Zuordnung nicht.

Die fünf Dateien in Recovery/src aus m2m_v45 sind inhaltlich unverändert. Zwei Hilfsheader stammen aus dem damaligen VS-Projekt. Die SDK-Dateien stehen unter Recovery/include/uevr. Der zweite Build Guarded sichert optionale Property-Zugriffe ab und schaltet die automatische Pak-Kopie ab. Nur diesen Stand für den ersten Test verwenden.

## Betrieb und Grenzen

Das Log vom 14.12.2026 zeigt OpenVR, UEVR-Commit 4ee5c6b6, Plugin-Initialisierung, neun angewandte GUI-Werte, Popup-Watch und die LMB-Dateibrücke. Diese Beobachtungen gehören zum alten Profil. Die neuen Builds wurden ausschließlich statisch geprüft. Der aktive Profilordner liegt unter %APPDATA%/UnrealVRMod/ManorLords-Win64-Shipping. Das Referenz-ZIP und ein Backup dieses Ordners sind unterschiedliche Bestände.

Die Steuerung besteht aus C++-Plugin, UEVR-Konfiguration, Plugin-Textkonfiguration, JSON und Lua. Die GUI kann Werte überschreiben. Im Referenz-JSON gilt rechts Grip = LMB, Trigger = RMB. Das Bodenrechteck verwendet den rohen Trigger, das Overlay den Grip. Ein Wechsel der Mausbelegung darf diese Trennung nicht unbemerkt aufheben.

## Einstieg

[Übergabe](HANDOVER.md) · [Build](BUILD.md) · [Test](TEST.md) · [Quellstände](VERSION_MATRIX.md) · [Funktionen](FEATURE_MATRIX.md) · [SDK](MANOR_LORDS_SDK.md) · [Architektur](ARCHITECTURE.md) · [Plan](ROADMAP.md)
