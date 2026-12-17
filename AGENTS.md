# Motion2Mouse 2.0

Frederic ist Projektinhaber. Vor Änderungen Docs/HANDOVER.md, PROJECT_CONTEXT.md und BUILD.md lesen. Auf Deutsch dokumentieren. Belege, Hypothesen und neue Entwürfe trennen.

- Original, Bericht und fremde Quellbäume nur lesen. Keine funktionierende DLL ersetzen. Keine aktiven Profile oder Spielstände verändern. Keine unbekannten DLLs laden. Installationen und Änderungen am aktiven Profil benötigen ausdrückliche Zustimmung.
- Release x64 mit PowerShell 7 bauen. Recovery/src ist die historische v45-Basis. Änderungen für den Test isolieren. Work enthält generierte Dateien. Artifacts enthält unveränderliche Teststände, Logs und Sicherungen auf D. Keine dieser beiden Ablagen einchecken.
- Nach Änderungen an Build oder Plugin beide Varianten mit Clean Build prüfen, dann Scripts/Test.ps1 -Rebuild. Keine Laufzeitfreigabe aus einem statischen Test ableiten. Nur belegte Reflection-Namen nutzen. SDK-Dump außerhalb des Buildgraphen lassen.
- Git bleibt lokal. Keine Remotes, Uploads oder Zugangsdaten. Änderungen, Prüfsummen, Risiken und nächste Schritte in Docs/HANDOVER.md und Docs/CHANGELOG.md nachführen. Keine automatischen Einträge für ungeprüfte Ergebnisse.

## Fortsetzung und Zwischenstände

- Regelmäßig auf Datenträger sichern. Nach jedem erfolgreichen Entwicklungsschritt einen eigenen lokalen Git-Commit mit dem geprüften Stand erstellen.
- Docs/HANDOVER.md und Docs/PROGRESS.md bei jedem Schritt und vor Unterbrechungen aktualisieren. Branch, Prüfergebnis, offene Risiken, Artefaktpfade und konkreten nächsten Schritt festhalten. Angefangene Arbeit ausdrücklich als ungeprüft kennzeichnen.
- Nach Wiederaufnahme zusätzlich Docs/PROGRESS.md, git status und git log lesen. Phase 2 konzentriert sich auf SteamVR/OpenVR. OpenXR und VDXR bleiben zurückgestellt.

## Manor Lords Tabletop

Nur Manor Lords. Keine vorzeitigen spielübergreifenden Abstraktionen, kein zusätzlicher Unreal-Engine-Download ohne nachgewiesenen Bedarf. Reihenfolge in Docs/ROADMAP.md beachten. Für jeden VR-Test ein vollständiges ManorLords-Win64-Shipping.zip für den manuellen UEVR-Import liefern. Kein automatischer Profilwechsel. Build.cmd und die manuelle Weiterarbeit ohne Codex funktionsfähig halten. Native Schreibaktionen erst nach belegtem Trefferpfad und eindeutiger Umschaltung ohne doppelte Eingaben.
