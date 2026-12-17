# NT5 · praktischer Test nicht bestanden

NT4 c36ee47 bleibt Referenz. NT5 59c2ee5, DLL F1F4D3CA40B33A5FE25B1CFCF4CD0A5F0CDA11C5E5334CDF99CE01C3DB9F1CA1 laut Profil.csv und gesicherter Datei. Init 01:43:23.034 API 2.39.0. Logs-20261215-015623-613.zip und aktives log.txt enthalten identische UEVR-Protokolle (B6E4D9421BC22EB44B4C1F02192D7F6BBEE650CE025D11B761A23DFBF06EBCBC). Sicherungen unter Artifacts/SteamVR-Phase2/Auswertung-015623.

## Befund

- 92685 Fehlerzeilen, davon 46345 on_present ab 01:43:23.063 und 46177 on_pre_engine_tick ab 01:43:25.169. Übrige 163 separat in Analyse/UEVR-Befunde.csv. Kein auswertbares Tickfenster, kein Ray-Vergleich, keine impact-Meldung. Messwerte.txt war leer. Die Auswertung liefert jetzt auch bei diesem Ausfall Eingabe- und Callback-Zähler.
- 27 UI-Down mit 27 Up, sieben Sperren. Alle 228 Weltanforderungen (76 outside, 152 geschlossen) endeten in missingReply. Kein worldDown. Der Cursor und die Vorschau laufen vor der Ray-Antwort. Die HUD-Prüfung wurde auf dem Weg zur Queue bereits bestanden. Sie zu entfernen würde das Problem nicht lösen.
- 31 Hand-Stichproben mit gemessener Außenfläche und Weltentscheidung. 21 Optionsmeldungen mit free=1, aber keine abgeschlossene geometry-Probe mit rotate=1. Das Handpanel blieb aufrecht. Ein laserReset beim Übergang um 01:43:55.310. showInteractionLaser=true, Farbe 4294961980 wie NT4.
- NT4 enthält keine _Mtx_lock/_Mtx_unlock-Importe. NT5 verwendet sie im Present-Einstieg, beim Schreiben der freien Pose und im Abschluss vor Laser, Lua-Versand und Tickstatistik. Das Fehlerbild passt exakt zu diesen drei Stellen. Die lokale MSVCP140.dll im Spiel hat Version 14.00.24210.0, Systemversion 14.52.37029.0. Eine Laufzeitinkompatibilität ist eine starke Hypothese. Geladener Modulpfad und Fehleradresse sind nicht im Log belegt. Keine Runtime-Datei austauschen.
- UEVR PluginLoader.cpp gibt Grip-Translation und Quaternion getrennt weiter. VR.cpp setzt beim Present die Slate-Pose über OverlayComponent.cpp mit eigener Ausrichtung. Mods.cpp ruft danach PluginLoader auf. Bei Ausfall des zweiten Schritts bleibt die UEVR-Ausrichtung. Keine Evidenz für einen Fehler des Controllers selbst.
