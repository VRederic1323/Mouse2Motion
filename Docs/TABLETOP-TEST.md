# Manor Lords · Handmenü und Tabletop-Strahl

## Start und manueller Import

1. Spiel und UEVR schließen. Headset verbinden, Steam und SteamVR öffnen. Den Testordner zusammenlassen. Zuerst **Teststart.cmd** doppelklicken. Das Skript sichert das aktuelle Profil und SaveGames im neuen Run-Ordner und startet Manor Lords mit leerem Benutzerpfad. Es wechselt kein Profil und injiziert nichts.
2. Auf „Test-Saved erkannt“ warten. Wenn der Start scheitert, alte Spielstände sichtbar sind oder eine Cloud-Rückfrage erscheint, ohne Speichern beenden. Ein separater Saved-Ordner garantiert keine vollständige Isolation von Steam Cloud.
3. UEVR öffnen, ManorLords-Win64-Shipping wählen und über die Profilimport-Funktion **ManorLords-Win64-Shipping.zip direkt im Tabletop-Ordner** importieren. Die Datei im Run-Ordner ist die Sicherung. Kein Entpacken oder Zusammenführen nötig. Bei Änderung der Profilauswahl das Ziel vor dem Import prüfen.
4. Zum Starter zurückkehren. JA prüft die importierten Dateien. Nur bei erfolgreicher Prüfung in UEVR **OpenVR** wählen und **Inject** drücken. Neues Testspiel verwenden. Keine produktiven Spielstände öffnen.
5. Falls du die ZIP unabhängig vom Starter importierst, das bisherige Profil vorher manuell sichern. Für die Spielstandsprüfung den Starter vor dem Import bevorzugen.

## Was prüfen?

- Handmenü öffnen. Die Gestenhand langsam 20 cm seitwärts, hoch und vor bewegen. Die Fläche soll mitgehen und aufrecht bleiben. Öffnen, schließen, Kamera drehen, erneut öffnen. Die gegenüberliegende Hand soll mittig und an den vier Ecken korrekt treffen. Bei Bedarf im GUI den Modus gaze für den bisherigen Blickanker wählen.
- Bei geschlossenem Menü und ohne Auswahlrahmen jeweils mindestens sechs Sekunden ruhig auf freien Boden, Gebäudemitte, Gebäudekante und eine sichtbare Einheit zeigen. Uhrzeiten merken. Zweimal bei verändertem Zoom wiederholen. Zeigehand seitlich versetzen. Sichtbaren Laser und Cursor vergleichen. Der Diagnosestrahl ist unsichtbar und löst keine Aktionen aus.
- Bisherige Maustasten, Auswahlrahmen, Overlay, Zoom, Drehung und Bewegung prüfen. Bau- und Straßenvorschau öffnen und abbrechen. Zum Hauptmenü zurückkehren. Bei Hängern, Doppeleingaben oder unerwarteten Aktionen abbrechen.
- Optional für einen Kostenvergleich in der **aktiven Testkopie** plugins/motion2mouse_config.txt diag_ray=0 setzen. Sonstige Diagnose eingeschaltet lassen. Dieselbe Szene mit gleichem Zoom wiederholen. Zeit des Wechsels notieren.

## Logs und Rückkehr

Spiel und UEVR beenden. **Logs.cmd** sammelt lokal eine Logs-ZIP mit UEVR-Log, verfügbaren SteamVR-Meldungen, Profilhashes und Messwerten. Kein Upload. Vor dem nächsten Import oder Spielstart sammeln. Bitte ZIP und Beobachtungen bereitstellen.

Zur Rückkehr die gesicherte ManorLords-Win64-Shipping.zip aus dem **ersten Run vor dem Wechsel** manuell in UEVR importieren. VorImport enthält die vollständige Kopie. Bei zusammenführendem Import verbleibende Zusatzdateien beachten. Für eine exakte Wiederherstellung bei geschlossenem Spiel und UEVR den Testprofilordner außerhalb von UnrealVRMod aufbewahren und VorImport als neuen Ordner %APPDATA%\UnrealVRMod\ManorLords-Win64-Shipping kopieren. Keine SaveGames oder Steam-Daten zurückschreiben.
