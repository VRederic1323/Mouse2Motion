# NT7.3 · Abschluss 15.12.2026

Logs-20261215-191215-723.zip aus NativeTarget-7.3-20261215-185237-036. DLL 4D2C1419A40D479E04AC9DA16CFBE77C72AAFA24CF4DAB5FAC718F657DEED967 entspricht dem Paket. Extraktion, Profil, Saves und Ereignistabellen unter Artifacts/SteamVR-Phase2/Auswertung-191215. NT7.3 ist experimentell auf e1bce38 gesichert.

## Texturübertragung

Alle 60 Texturproben bei 1920 × 1080 meldeten Code −8, keine akzeptiert. SlateView.h setzt diesen Code nach erfolgreichem AcquireOverlayView bei passendem Overlay und vorhandenem Bild, wenn eType nicht TextureType_DirectX ist. Damit scheiterte die Typprüfung vor SetOverlayTexture. Welcher Typ geliefert wurde, ist nicht protokolliert. Die D3D12-Spielausgabe allein beweist keinen bestimmten Ansichtstyp. Auch die Bindung eines Gebäudes erreichte stage=texture mit −8. Weder Gebäude noch Einwohner wurden als Micro Panel gezeigt. Das rechtfertigt keine weiteren Eingriffe in diesen Pfad.

## Eingabe und Leistung

- 23 Outside-Queues und 23 Down-Meldungen. 57 Inventarfreigaben, alle 15 Außenproben mit Inventar geschützt. 92 Windows-Down/Up-Paare, 65 Welt- und 27 UI-Downs, 88 reguläre Releases und 4 sichere Stornierungen (3 HUD, 1 Panelwechsel). Keine offenen Paare. 14 Sperren, davon 12 HUD bei geschlossenem Panel und 2 Handpanel-Fehltreffer. Keine belegte neue Outside-Regression. 58 Pawn-Pausenproben. Spatial war nicht gemessen.
- 100 gleiche Gebäude-Getter, keine Abweichung. Keine Freigabe für native Auswahl. 71 sichtbare Namensproben, 30 Auslassungen, 64 Bindungen und Textproben. Der rohe Logtext unterscheidet getStatus mit ArrayProperty und getTaskLabel mit NameProperty. Die gleichnamigen ReturnValue-Felder dürfen nicht in einer gemeinsamen CSV-Spalte zusammenfallen.
- 41705 Ticks, Mittel 365,89 µs, Fenster-P95 1048,64 µs, Spitze 25367,6 µs um 19:03:33.416 bei Slate. Keine Lua-, Target-, Identitäts-, Release-, Present- oder PreTick-Fehler. 162 separate UEVR-Fehlerzeilen siehe Analyse/UEVR-Befunde.csv. Skalenmessungen nur bei Faktor 1.

## Konsequenz

NT8 entfernt den Texturversuch aus dem aktiven Build und der Script UI. Der frühere Code ist über den Tag v2.0-native-target-7.3-experimental verfügbar. Die bewährte Namensbindung bleibt in Betrieb. Originale Gebäudefenster bleiben auf den bisherigen Bedienflächen. Die NT8-Freigabe durch den Projektleiter hebt das frühere Abnahmekriterium auf.
