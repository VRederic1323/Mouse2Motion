# Manor Lords · Native Targeting 8 · SteamVR

**NT8 · SteamVR-Test** Zuerst die originalen gelben Zugehörigkeitsbögen untersuchen. Die beiden HUD-Schalter erfassen nur die Originale. Es werden noch keine neuen Bögen oder Symbole gezeichnet. Der sichtbare Versuch ist die erweiterte Einwohneranzeige. Bitte Uhrzeit, Objekt und beobachtete Reaktion notieren. Bei Durchklick oder hängender Eingabe sofort abbrechen.

## Start und manueller Import

1. Spiel und UEVR schließen. Headset verbinden, Steam und SteamVR öffnen. Den Testordner zusammenlassen. Zuerst **Teststart.cmd** doppelklicken. Das Skript sichert das aktuelle Profil und SaveGames im neuen Run-Ordner und startet Manor Lords mit leerem Benutzerpfad. Es wechselt kein Profil und injiziert nichts.
2. Auf „Test-Saved erkannt“ warten. Wenn der Start scheitert, alte Spielstände sichtbar sind oder eine Cloud-Rückfrage erscheint, ohne Speichern beenden. Ein separater Saved-Ordner garantiert keine vollständige Isolation von Steam Cloud.
3. UEVR öffnen, ManorLords-Win64-Shipping wählen und über die Profilimport-Funktion **ManorLords-Win64-Shipping.zip direkt im NativeTarget-8-Ordner** importieren. Die Datei im Run-Ordner ist die Sicherung. Kein Entpacken oder Zusammenführen nötig. Bei Änderung der Profilauswahl das Ziel vor dem Import prüfen.
4. Zum Starter zurückkehren. JA prüft die importierten Dateien. Nur bei erfolgreicher Prüfung in UEVR **OpenVR** wählen und **Inject** drücken. Neues Testspiel verwenden. Keine produktiven Spielstände öffnen.
5. Falls du die ZIP unabhängig vom Starter importierst, das bisherige Profil vorher manuell sichern. Für die Spielstandsprüfung den Starter vor dem Import bevorzugen.

## Im Headset

**Nach dem Injizieren das UEVR-Konfigurationsfenster schließen und Manor Lords in den Vordergrund holen.** Anschließend beide Hände kurz entspannen. Bei offenem UEVR-Menü sind Spielklicks gesperrt.

| Geste im NT2-Layout | Erwartung |
|---|---|
| Rechter Trigger | Linksklick, gehalten ziehen und Auswahlrahmen |
| Rechter Grip | Rechtsklick bzw. Abbruch, halten für das Info-Overlay |
| Linker Grip kurz allein | Mittelklick |
| Linker Grip gehalten plus rechter Trigger | Linke Ziehgeste ohne zweiten Klick |
| Linker Trigger | Umschalttaste |
| X | Panel öffnen und schließen |
| A, B oder Y | Leertaste, Escape bzw. Escape gemäß Profil, sofern kein UI-Vorrang |

Das Panel bleibt nach einem Klick im unteren Bereich grundsätzlich offen. Mit X schließen. Spiel-Popups dürfen es weiterhin selbst schließen. Bitte Uhrzeit, Taste, Panelmodus und sichtbare Reaktion bei jedem Fehler notieren. Bei einer klemmenden Taste beide Controller loslassen und UEVR-Menü öffnen. Bei anhaltendem Fehler abbrechen. Keine Plugins während einer gehaltenen Eingabe entladen.

### NT8 · Gelbe Bögen zuerst

1. Im neuen Testspiel mit laufender Spielzeit UEVR → Script UI → Motion2Mouse öffnen. **Assignment Arcs ON**, **Floating Icons OFF**, **Resident Tooltips OFF**, **Outside ON** wählen. UEVR-Menü schließen und kurz warten.
2. Zehn Sekunden ohne Auswahl beobachten. Dann ein Wohngebäude und einen Arbeitsplatz mit tatsächlich zugewiesener Familie auswählen. Je fünf bis zehn Sekunden halten. Den ursprünglichen Reiter öffnen, bei dem gelbe Bögen erscheinen. Uhrzeit des Erscheinens, sichtbare Endpunkte und Auslöser notieren. Falls nötig das gewohnte Info-Overlay nutzen.
3. Das Hauptpanel zur Seite bewegen und mit einem Auge nach dem anderen prüfen, ob der Bogen im Panel oder in der Welt bleibt. Kopf seitlich bewegen, Kamera drehen und zoomen. Gibt es Doppelbilder oder liegen beide Enden auf den richtigen Objekten?
4. Wenn gefahrlos möglich im neuen Testspiel eine Familie einmal umverteilen und zurückstellen. Auch einen Markt oder Stand getrennt beobachten. Zu jedem Wechsel kurz warten, dann Gebäude wechseln und über freien Boden abwählen. Auch ausbleibende oder stehenbleibende Bögen melden. Keine produktiven Spielstände verwenden.
5. Bei sichtbaren Bögen WorldScale 1.000, 2.000, 5.000 und 10.000 vergleichen, je fünf Sekunden warten und Ausgangswert wiederherstellen. Danach **Assignment Arcs OFF**.

### NT8 · Originale Floating Icons

**Floating Icons ON** wählen. Ressourcen, Produktion, Warnung, Gebäude, Einwohner und gegebenenfalls Truppensymbole nacheinander beobachten. Jeweils fünf Sekunden im Blick behalten und das Hauptpanel bewegen. Pro Typ bitte notieren, ob korrekt räumlich, mit falscher Tiefe, am Bildschirm oder ausschließlich im Panel sichtbar. Floating Icon Size, Height und Face Player speichern Testwerte für spätere bestätigte Anker. Im aktuellen Test verändern sie keine Originalsymbole. Anschließend **Floating Icons OFF**.

### NT8 · Einwohner

1. **Resident Tooltips ON**. Show Name, Show Activity, Show Workplace und Show Status zunächst alle eingeschaltet lassen. **Save NT8** drücken, UEVR-Menü schließen. Eine gehende Person anvisieren. Weißer Name, etwas kleinere Zusatzzeilen, transparenter Hintergrund und dezenter Schatten sind vorgesehen.
2. Mit dem Original im geöffneten Panel vergleichen. Bitte festhalten, ob Name, Tätigkeit, Arbeitsplatz und Status korrekt sind oder nur der Name erscheint. Mit der Person mitgehen, einen Tätigkeitswechsel beobachten, A → B → Boden → A anvisieren. Laser und Klicks dürfen nie am Text hängen bleiben. Dasselbe bei den vier Skalen prüfen.
3. Schalter einzeln testen. Nicht eindeutig zugeordnete Originalzeilen entfallen bei Teilfiltern. Wenn eine Information fehlt, Originaltext und Uhrzeit notieren. Alle Details ausschalten, um nur den Namen zu testen.
4. Font Size beginnt bei 60 %, Font Color bei FFFFFF. Für einen Farbtest beispielsweise FFE0A0 ohne Raute eingeben. Text Shadow und Tooltip Height variieren, **Save NT8** drücken. Danach **Resident Tooltips OFF**. Das Original muss erhalten bleiben.

### NT8 · Outside

Die Spielzeit muss laufen. Einen unverfänglichen Dialog öffnen, wieder schließen und den Außenlaser prüfen. Manuell pausieren, bei offenem Panel die Sperre prüfen und die Zeit selbst wieder starten. Die bestehenden Fenster bleiben in Hand, Gaze oder Spatial.

### NT8 · Gebäudewechsel

1. Mindestens vier eigene Gebäude A bis D und freien Boden in Reichweite suchen. Spiel laufen lassen. In UEVR → Script UI → Motion2Mouse bei geschlossenem Spielpanel **NT8 Free + Save**, **Outside ON** und **Resident Tooltips OFF** wählen. UEVR-Menü schließen, eine Sekunde warten.
2. Mit zunächst geschlossenem Panel Gebäude A anklicken. Das automatisch geöffnete Fenster stehen lassen. Innen einen ungefährlichen Reiter anklicken. Keine Weltaktion durch die Fläche. Nach außen auf B zielen. Bleiben Strahl, Punkt und Welt-Hover sichtbar? Wird das Spiel ungefragt pausiert?
3. Ohne X, Escape oder Schließen des Fensters B anklicken. Zwei Sekunden warten. Im Fenster muss B erscheinen. Ohne Schließen über C, D und A mindestens zehnmal wechseln. Auf Pausen und verschwundenen Laser achten. Direkt auf freien Boden klicken und zwei Sekunden warten. Prüfen, ob die Auswahl verschwindet. Dieselbe Folge mit zuvor per X geöffnetem Panel und danach in Gaze, Hand Upright und mit fixiertem Spatial-Panel wiederholen. Keine Platzierungen bei unklarer Zuordnung.
4. Zum Gegencheck Outside OFF wählen. Bei offenem Panel muss der Außenklick gesperrt bleiben. Bei Outside ON manuell pausieren, einen echten Bestätigungsdialog nur gefahrlos öffnen oder ins Hauptmenü wechseln. An diesen Stellen darf die neue Ausnahme nicht greifen. Keine irreversible Option bestätigen.
5. Bei fehlender Außenreaktion Uhrzeit, Name des Gebäudes, Panelmodus und Pausenzustand merken. Bei Durchklick oder hängender Eingabe sofort abbrechen. Kurzzeitige Sperre während des Wechsels ist zulässig. Keine dauerhafte Sperre.

### NT8 · Karte und Rückkehr ins Spiel

1. Im neuen Testspiel ohne aktive Platzierung auf normalen Boden zielen. Panel mit X schließen. Auf die Karte wechseln und Uhrzeit notieren. Mitte, vier Ecken und Kartenrand jeweils drei Sekunden anvisieren. Bei freier Sicht muss der cyanfarbene Strahl bleiben. Bei fehlendem Treffer darf nur der kurze Richtungsstrahl sichtbar sein, ohne Punkt. Bei keinem Punkt keine Weltaktion erwarten.
2. Auf ein eindeutig markiertes, gefahrloses Kartenziel zeigen und die sichtbare Reaktion auf einen einzelnen Klick beobachten. Keine Käufe, Ansprüche oder Bestätigungen. Mit X das Spielpanel öffnen, innerhalb auf eine Schaltfläche zeigen. Strahl und Punkt sollen auch ohne Welttreffer auf der Fläche stehen. Kein Durchklick.
3. Mit Outside ON von der Fläche zur Karte und zurück wechseln. Bei doppeltem Strahl, hängendem Punkt oder unerwartetem Klick abbrechen. Karte schließen. Normalen Laser, Gelände, Menü und freien Himmel erneut prüfen. Zweimal zwischen Karte und Welt wechseln.
4. Zum Vergleich der Leistung im selben Gebiet zehn Sekunden mit geschlossenem Panel, dann aufrecht, Free mit Outside und Spatial je zehn Sekunden ruhig zielen. Bitte Uhrzeiten und Ruckler angeben. Zwischen den Modi keine anderen Grafikeinstellungen ändern.

### Klickmatrix · im neuen Spiel

HUD mode und Clicks via PostMessage ausgeschaltet lassen. Vor dem Wechsel alle Tasten lösen und das Spielpanel mit X schließen. Die Ausnahme für Spatial steht in F. UEVR nach dem Wechsel schließen, eine Sekunde warten. Im Spiel X zum Öffnen drücken.

| Modus | Outside OFF | Outside ON |
|---|---|---|
| NT8 Hand + Save (aufrecht) | ☐ | ☐ |
| NT8 Free + Save (Hand neigen) | ☐ | ☐ |
| NT8 Gaze + Save | ☐ | ☐ |
| Spatial nach F (Hand wegbewegen) | ☐ | ☐ |

Pro Feld zunächst auf leeres Gelände außerhalb und dann zurück auf den Bauknopf zielen. Punkt in der Mitte ruhig halten. Mit rechtem Trigger einmal kurz klicken, dann beim nächsten Versuch eine halbe Sekunde halten und auf demselben Knopf lösen. Vor jedem Versuch zur gleichen Ausgangsansicht zurückkehren. Hover, gedrückten Zustand und sichtbares Öffnen des Baumenüs getrennt notieren. Auch nach Schließen und Wiederöffnen mit X prüfen. Eine Betätigung darf höchstens eine Aktion auslösen. Bei OFF darf außerhalb nichts passieren, bei ON nur ein eindeutiger Weltklick. Bei einem Durchklick oder einer hängenden Taste sofort abbrechen. Wenn nur der Knopf nicht reagiert, Uhrzeit und Modus notieren und ohne Platzierung die übrigen Felder prüfen.

Falls möglich zum Schluss den früher betroffenen View-Modus über NT8 View + Save prüfen. Im geschlossenen Zustand HUD mode einmal ein- und ausschalten, jeweils speichern und die Übernahme abwarten. Danach wieder Hand wählen und auf dem Bauknopf testen. Keine manuellen Änderungen der Belegung.

### A · Ausgangslage mit Hand aufrecht und Outside OFF

NT4 war mit 41 bestandenen Aufgaben bestätigt. Der militärische Rahmen bleibt offen. NT8 startet mit derselben Bedienung. Auswahl und Abwahl erfolgen weiterhin per Maus. Keine neue native Aktion und kein Truppenspawn. Der Namenshinweis ist ab Werk aus. Die beiden Zusatzproben sind aktiv und lesen den Spielzustand.

1. Im Hauptmenü mit dem rechten Trigger klicken. Neues isoliertes Spiel beginnen. Handpanel mit X öffnen. Straßen, Gebäude und Karte jeweils dreimal direkt nach dem Öffnen und dreimal nach kurzer Pause anklicken. Auch am unteren Rand testen. Mitte und Ecken sollen funktionieren, außerhalb darf nichts passieren.
2. Bautyp wählen, X zum Schließen. Auf freier Fläche normal, steil und fast senkrecht platzieren. Mehrfach wiederholen. Kein Wechsel des Gebäudetyps im unsichtbaren Menü. Weltklicks im untersten 12-Prozent-Streifen des Monitorbilds oder außerhalb des Bilds dürfen gesperrt bleiben. Bei Bedarf Kamera neu ausrichten. Im sichtbaren Menü den Typ absichtlich wechseln. Mit rechtem Grip Vorschau abbrechen.
3. Straße beginnen, fortsetzen und abbrechen. Gebäude A und B nacheinander auswählen und auf freiem Boden abwählen. Rechten Grip halten und lösen. Overlay soll wieder verschwinden.
4. Über freiem Boden rechten Trigger halten, ziehen, loslassen. Linken Grip plus rechten Trigger testen, dann Loslassreihenfolge wechseln. Der Rahmen darf nicht hängen bleiben. Auswahl von Truppen ist für den Gestentest nicht erforderlich.
5. Beim Halten auf leerem Boden X drücken, dann lösen. Hand- und Weltmodus wechseln. Auf leerem Boden Tracking kurz unterbrechen, wiederherstellen und vollständig loslassen. Keine nachgeholten Klicks. Falls gefahrlos möglich kurz den Fensterfokus wechseln, ohne fremde Anwendungen anzuklicken. Kontrollieren, dass erst ein neuer Druck wieder klickt.
6. Bei geschlossenem Spielpanel unter UEVR → Script UI → Motion2Mouse im Panelabschnitt **NT8 Gaze + Save** drücken. UEVR-Fenster schließen, eine Sekunde warten, X drücken. Gaze mindestens zehn Sekunden geöffnet lassen, seitlich verschieben, Ecken und Menüknöpfe testen. Ebenso mit **NT8 Hand + Save** zurückwechseln.
7. Zoom und Drehung prüfen. Auf Himmel und über den Kartenrand zielen. Punkt und Strahl sollen ohne Treffer verschwinden. Danach Gelände anvisieren und ins Hauptmenü zurückkehren. DeveloperTools-OFF beim Haupttest weglassen.

### B · Laser zuerst

Nach dem Laden auf Boden, Gebäude, Himmel und wieder auf Boden zielen. Der blaue Strahl und der Punkt müssen am Treffer übereinstimmen und ohne Treffer verschwinden. X öffnen und dieselbe Prüfung im Menü wiederholen. Auf freier Fläche mit geschlossenem Panel links und rechts klicken. Nach einem Wechsel ins Hauptmenü erneut prüfen. Bei fehlendem Strahl oder komplett blockierten Weltklicks Test abbrechen und Logs sichern.
### C · Rotation und Außenklicks getrennt testen

Änderungen nur bei geschlossenem Spielpanel und losgelassenen Tasten unter UEVR → Script UI → Motion2Mouse im Panelabschnitt. Der Eintrag Overlay anchor betrifft den Auswahlrahmen. Nach jedem Speichern UEVR-Menü schließen und eine Sekunde warten.

1. **Outside OFF**, dann **NT8 Free + Save**. Linke Hand bequem vor dem Körper ruhig halten und X drücken. Diese Lage bildet die Nullstellung. Nacheinander neigen, seitlich drehen und rollen. Mitte, vier Ecken, flache Winkel, Rückseite und knapp außerhalb testen. Vorderseite muss lesbar bleiben, der Punkt soll auf der Fläche liegen. Kein Durchklick. Bei Flackern, Spiegelung, blockierter Bedienung oder Versatz mit X schließen und **NT8 Hand + Save** wählen.
2. **NT8 Hand + Save**, dann **Outside ON**. X öffnen. Zunächst ohne Klick vom Panel auf freien Boden zielen. Nur wenn der Punkt eindeutig am Boden liegt, auf leere Fläche klicken. Panel muss bleiben. Kein HUD-Wechsel. Bei Fehler sofort **Outside OFF**. Mit geöffnetem Panel testweise Gebäude A und B auswählen.
3. Nur wenn beide Einzeltests funktionieren, **NT8 Free + Save** und **Outside ON** kombinieren. Gebäudetyp wählen, Hand zur Seite drehen, kurz ruhig halten, bei sichtbarem Bodenpunkt einmal platzieren. Hand zurückdrehen, zweiten Typ wählen. Normal, steil und fast senkrecht testen. Straße beginnen, fortsetzen und per Grip abbrechen. Panel soll offen bleiben. Bei unbeabsichtigter UI-Aktion abbrechen.
4. Über freiem Boden halten und Panel in den Strahl drehen. Danach umgekehrt von einem unkritischen Panelbereich nach außen bewegen. Ein Pfadwechsel darf freigeben, niemals erneut drücken. Nach Tracking- oder Fokusverlust vollständig lösen. Bei Bedarf mit Gaze und Outside ON wiederholen. Keine Garantie für beliebige HUD-Flächen oder Übereinstimmung von Maus und Laser.
5. Mit **Outside OFF** und **NT8 Hand + Save** zurückstellen. Ins Hauptmenü wechseln. Auf Hänger, verschwundene Anzeigen, unerwünschte Eingaben oder Ruckler achten. Kein erzwungenes Entladen der DLL, ein sicherer Abschalt-Callback fehlt.

### D · Auswahl und Abwahl messen

**Gezielter Gettertest.** Bei zwei eigenen Gebäuden A und B mit gut sichtbaren Wänden frei beginnen. A anklicken, direkt B wählen, dann auf freiem Boden abwählen. Kein manuelles Schließen dazwischen. Zwei Sekunden nach jedem Klick warten. Dieselbe Folge nochmals durchführen, danach A zweimal und erneut freien Boden anklicken. Gebäude, geöffnetes Fenster und Uhrzeit notieren. Ein weiteres Mal am Gebäudeteil testen. Der Getter liest vor und nach dem Mausklick. Native Schreibaktionen bleiben gesperrt.

1. Zwei eigene, fertig gebaute Gebäude A und B mit Abstand wählen. Bau- und Straßenmodus verlassen. Bei geschlossenem Panel mit dem Laser auf die Mitte von A zielen, kurz klicken und loslassen. Die Hand zwei Sekunden ruhig halten. Dasselbe mit B und dann leerem Boden wiederholen. Welches Gebäude zeigt das Infofenster jeweils an und wann verschwindet es?
2. Dasselbe mit Anbau, schrägem Winkel, steilem Winkel und möglichst einem fremden Gebäude prüfen. Jeweils zweimal testen. Falls der Cursor vom Laser abweicht, beide Ziele getrennt notieren. Noch keine native Auswahl erwarten.
3. Mit Outside ON bei geöffnetem Handpanel sowie mit Gaze und später Spatial wiederholen. Nur klicken, wenn der Punkt eindeutig außerhalb auf dem Ziel liegt. Bei versehentlicher Menübedienung abbrechen.

### E · Originalanzeigen identifizieren

Die lokale Diagnose enthält in diesem Test auch den Anzeigenamen der anvisierten Spielfigur. Zwei unterschiedliche Personen A → B → freier Boden → A anvisieren. Den sichtbaren Namen und die Tätigkeit zum Vergleich notieren. Wenn möglich dieselbe Person bei einer Tätigkeitsänderung beobachten. Mit Resident Tooltips OFF darf nur die Originalanzeige erscheinen.

Mit Outside ON und geöffnetem Panel zwei Einwohner mit verschiedenen Namen nacheinander anvisieren. Jeweils fünf Sekunden warten. Beim Wechsel auf leeren Boden notieren, welche Namens- und Statuszeilen verschwinden. Danach Outside OFF als Gegenprobe.

Nacheinander auf ein Gebäude mit Statussymbol, einen Einwohner und möglichst Arbeiter, Ochsen oder Soldaten zeigen. Jeweils fünf Sekunden warten, ohne zu klicken. Einer laufenden Person folgen. Dann auf freien Boden wechseln. Uhrzeit, Text oder Symbol und Zeitpunkt des Verschwindens notieren. Bei Resident Tooltips ON darf zusätzlich der Name am Einwohner erscheinen. Keine Testeinheiten erzeugen. Falls eigene Truppen verfügbar sind, den noch offenen Auswahlrahmen prüfen.

### F · Spatial im Spiel

Für die Fixierung bleibt das Spielpanel ausnahmsweise geöffnet. Die Schaltflächen liegen in UEVR → Script UI → Motion2Mouse.
1. Im Spiel in Script UI mit geschlossenem Panel NT8 Free + Save wählen. UEVR-Menü schließen, eine Sekunde warten, X drücken. Position und Orientierung mit der linken Hand einstellen.
2. Das Spielpanel geöffnet lassen. In Script UI Spatial: Pin open panel drücken und die Hand für die Übernahme etwa eine Sekunde ruhig halten. Erst dann UEVR-Menü schließen. Es gilt die bei Verarbeitung gemessene Slate-Pose. Bei fehlender gültiger Messung bleibt der bisherige Modus erhalten. spatial capture=1 bestätigt die Übernahme im Log.
3. Kopf und beide Hände bewegen. Die Fläche soll stehen bleiben. X parkt sie und öffnet sie erneut. Face me übernimmt einmalig Blickorientierung und Abstand. Bei geschlossenem Panel anschließend X. Outside ON ist unabhängig davon einstellbar.
4. Zum Verschieben oder Drehen NT8 Free + Save wählen, ggf. mit X neu öffnen und erneut fixieren. Release to Gaze, NT8 Gaze + Save und NT8 Hand + Save lösen die Fixierung. Beim Lösen einer offenen Fixierung kann das Panel schließen.
5. Zehn Sekunden lang Kopf drehen, neigen und seitlich bewegen. Danach Mitte, Ecken, Rand und Rückseite prüfen. Keine Weltaktion durch die Vorderseite. Bei Outside ON außerhalb auf Gelände zeigen, Gebäude wählen und platzieren, Straße beginnen und abbrechen. Keine Typwechsel und keine doppelten Klicks.
6. Bei gedrücktem Trigger über leerem Boden auf die Fläche wechseln und loslassen. Tracking und Fensterfokus kurz unterbrechen. Nach Rückkehr keine nachgeholte Aktion. Ins Hauptmenü wechseln. Bitte Ruckler mit Uhrzeit und Modus notieren.

### Einstellungen

Die GUI speichert ihre Werte vorrangig. In plugins/motion2mouse_config.txt sind nt5_free und nt5_mixed ab Werk 0. Die Schaltflächen setzen die jeweilige Option auf 1 oder 0. nt5_pitch ist der Neigungsversatz in Grad (−90 bis 90), ui_hand_side, ui_hand_lift und ui_hand_forward sind die Positionsversätze in Metern. nt5_selection und nt5_hover stehen auf probe. Mit 0 können die Messungen einzeln deaktiviert werden. diag_enabled=0 deaktiviert die Diagnostik, für diesen Test eingeschaltet lassen. Spatial gilt nur für die aktuelle Sitzung. nt71_names ist standardmäßig 0. Die optionalen Werte nt71_size (0,6 bis 1,6, Standard 1) und nt71_lift (0 bis 600 Unreal-Einheiten, Standard 220) beeinflussen nur die neue Anzeige. Änderungen am Quellprofil sind für den Test nicht nötig.

## Logs und Rückkehr

Spiel und UEVR beenden. **Logs.cmd** sammelt lokal eine Logs-ZIP mit UEVR-Log, verfügbaren SteamVR-Meldungen, Profilhashes und Messwerten. Kein Upload. Vor dem nächsten Import oder Spielstart sammeln. Bitte ZIP und Beobachtungen bereitstellen.

NT7 mit dem bekannten Gebäudefensterproblem liegt unter NativeTarget-7-20261215-132226-637. Zusätzliche Rückfallversion ist NativeTarget-6.1-20261215-124958-522 mit bekanntem Kartenfehler. Die jeweilige ZIP manuell importieren. Zur Rückkehr zum unmittelbar vorherigen Zustand die gesicherte ManorLords-Win64-Shipping.zip aus dem **ersten Run vor dem Wechsel** manuell in UEVR importieren. VorImport enthält die vollständige Kopie. Bei zusammenführendem Import verbleibende Zusatzdateien beachten. Für eine exakte Wiederherstellung bei geschlossenem Spiel und UEVR den Testprofilordner außerhalb von UnrealVRMod aufbewahren und VorImport als neuen Ordner %APPDATA%\UnrealVRMod\ManorLords-Win64-Shipping kopieren. Keine SaveGames oder Steam-Daten zurückschreiben.
