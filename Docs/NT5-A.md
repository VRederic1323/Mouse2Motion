# NT5-A · Gebäudeauswahl

NT4 um 00:59:25.595. MyPawnCPP_BP3_C löst die folgenden PawnCPP.hpp-Kandidaten auf. Im Menü zuvor unresolved.

| Funktion | Reflection in NT4 | Grenze |
|---|---|---|
| setBuildingSelected | building ObjectProperty, newSelected BoolProperty | Master und bool laut SDK. A→B und HUD unbekannt |
| selectBuildingSilent | bld ObjectProperty | HUD nicht belegt |
| deselectBuilding | building ObjectProperty | gezielte Abwahl ungetestet |
| deselect_buildings | keine Felder | Mehrfachauswahl könnte verloren gehen |
| getSelectedBuildings | ReturnValue ArrayProperty | kein Aufruf oder Cast |
| selectHoveredBuilding | keine Felder | Hover ist kein eindeutiges Laserziel |

nt5_selection=probe prüft bei Pawn-Wechsel Outer, Flags, reflektierte Offsets, Parameterrollen, Bool-Größe, Array-Innentyp und Properties-Gesamtgröße. Letztere ist keine Zusicherung einzelner Parametergrößen. ObjectProperty allein beweist keine Zielklasse. Bei linkem Welt-Down vor Windows-Ausgabe und frühestens 120 ms später selectedBld nur als reflektiertes Objektarray lesen. -1 bedeutet unbekannt, maximal sechs Namen. Bei schneller Folge, Pawn-Wechsel oder über 500 ms verfällt der Vergleich. Reale Eingabedauer und HUD zusätzlich beobachten. us misst den Leseaufwand. Über Ray-ID mit identity, context und route verbinden. Part über BuildingMaster, Besitzer über ownerPawn. Keine Hover-Manipulation.

NT5 hat ausschließlich den NT4-Mauspfad. 0 deaktiviert die Zusatzdiagnose. Keine native Aktion auch bei anderen Werten. Zuerst Besitzer, Komponenten, Region, Modus, Auswahlregeln, Mehrfachauswahl und HUD-Reaktion im isolierten Spiel prüfen. Erst danach vor jeder Windows-Ausgabe eindeutig entscheiden. Nach Beginn einer nativen Aktion bis Release keine zweite Ausgabe, auch bei unbekanntem Ergebnis. Bau, Straße und Chord bleiben klassisch.
