# Manor Lords · Reflection-Referenz

## NT6 · 15.12.2026

[NT5.1-Befund](NT5.1-BEFUND.md) bestätigt sechs Pawn-Deklarationen. Für [NT6-A](NT6-A.md) fehlen noch vollständige Parameter- und Zustandsbelege. [NT6-B](NT6-B.md) prüft MainUICPP_C.floaterWidgets, BuildingFloater_C.building, SetBuilding und VAISMControllerAbstract.InstanceIndex. Keine belegte Identität zwischen Hover und Laser.

## NT5 · geprüfte Grenzen

[NT4-Laufzeit](NT4-BEFUND.md), [Pawn und Auswahl](NT5-A.md), [Originalwidgets und Actor-Ursprung](NT5-B.md). Die Objektarray-Prüfung verwendet API.hpp FArrayProperty::get_inner und ausschließlich geliehene TArray-Daten. Keine Rückgabe von getSelectedBuildings interpretiert. Keine verifizierte Squad- oder Spawnaktion.


## NT4 · Objektprüfung ohne Auswahlaktion

NT3 lieferte 38 Gebäudetreffer, davon elf mit lokalem Besitzer und 27 mit PawnCPP_AI. Nur drei lokale und 18 andere Treffer passten zum Hover. Die 32 Teile hatten eine BuildingMaster-Referenz. Keine sichere allgemeine Footprint- oder Abwahllogik.

_Script_ManorLords/PawnCPP.hpp enthält void setBuildingSelected(SMBuildingMaster* building, bool newSelected), void selectBuildingSilent(SMBuildingMaster* bld), void deselectBuilding(SMBuildingMaster* building), void deselect_buildings() und void* getSelectedBuildings(). Der Explorer prüft im nächsten Lauf Namen und Parameter rein lesend. selectedBld war als ArrayProperty sichtbar. Semantik, Nebenwirkungen, Gültigkeit der Elemente, Aktualisierung des HUD und Mehrfachauswahl bleiben ungeprüft. selectHoveredBuilding() bekommt kein explizites Ziel. Keine Manipulation der Hover-Felder.

95 VAMP-Hover lieferten eine InstancedStaticMeshComponent mit Custom-Profil, keine Übereinstimmung mit HitComponent. Weder direkte SkeletalMesh-Erfassung noch Eigentum oder Gültigkeit der Squad-Werte ist nachgewiesen. Keine Kollisionsänderung. NT3 ohne dev-Ausgabe. Für die vier Spawn-Kandidaten gibt es keine neuen Laufzeitbelege. F10 bleibt belegt. DeveloperTools-OFF weiterhin nur Metadaten und isolierte Slotkopie.


## NT3 · neue Laufzeitbelege und Grenzen

[NT2-Befund](NT2-BEFUND.md). MainUICPP_C.W_HUD_BuildingPanel wurde als W_HUD_BuildingPanel_C aufgelöst. Auch main_tabs_HB ist im Dump vorhanden. Die frühere popup_hide-Liste führt u. a. Buildings_HB und building_categories_overlay ohne bestätigten direkten Zugriff. Das Parken der Slate-Fläche ändert die native Mausverarbeitung nicht. NT3 prüft an beiden konkreten Teilbäumen den reflektierten EnumProperty-Vertrag von Widget.GetVisibility und SetVisibility vor Verwendung. 0 Visible, 1 Collapsed, 2 Hidden, 3 HitTestInvisible einschließlich Kinder, 4 SelfHitTestInvisible. Bei unbekanntem Zustand bleibt Weltklick gesperrt. Wiederholtes Überschreiben des Schutzes durch das Spiel kann ebenfalls Klicks sperren. Der konkrete Slate-Empfänger ist nicht aus SendInput ablesbar.

MyPawnCPP_BP3_C liefert placeBuilding als IntProperty (im Versuch 0, 4, 36, 86, 89), roadmode als BoolProperty. selectHoveredBuilding ist ohne Zielparameter vorhanden. Nur sieben von 18 physischen Gebäudetreffern hatten passende Gebäudereferenz im selben Post-Tick. Weder die Deckung mit der Auswahlfläche noch ein sicherer Übergang zwischen Druck und Freigabe ist bestätigt. Abwahl und Wechsel bleiben Mausaktionen.

_Script_VertexAnimationManager/VAISMController.hpp deklariert InstancedComponent als InstancedStaticMeshComponent*. Beim Hover auf VAMP_DefaultUnit_C war RootComponent jeweils VAISMController_Body. NT3 liest die verknüpfte Komponente und ihr Kollisionsprofil nur in der Objektprobe. Keine Annahme über Instanzindex, Zuordnung einzelner Bewohner, Kollisionsänderungen oder militärische Identität. Keine zusätzlichen Strahlen. Der NT2-Lauf enthält keine dev-Metadaten. Die vier Kandidaten aus dem folgenden Abschnitt sind weiter unbelegt. Im NT2-Testpfad liegen Auto- und Einstellungsdateien, kein bestätigter militärischer Slot. Wiederverwendung über DeveloperTools-OFF/Teststand.cmd nach regulärem Erstellen eines isolierten Slots.


## NT2 · 14.12.2026 · Deklarationen, Laufzeit offen

Pfade relativ zu Original/sdkdump_manorlords. _Script_Engine/HitResult.hpp enthält bStartPenetrating, bBlockingHit, Distance, Location, HitObjectHandle und Component. Keine Interpretation schwacher Zeiger. GameplayStatics.hpp deklariert BreakHitResult mit Hit und 18 Ausgaben. m2m_identity.lua prüft Namen, Reihenfolge, Property-Typen und Flags vor Aufruf, vergleicht Blocking, Overlap und Distanz. UEVR ScriptUtility.cpp übergibt Ausgaben über Tabellen mit result. Fehlende oder abweichende Reflection beendet nur die Probe, nach drei Fehlern bis zum Weltwechsel. Geprüft mit Testdoubles. Keine Garantie für Shipping-Bindings.

| Frage | SDK-Beleg und Auswertung |
|---|---|
| Gelände, Gebäude oder Instanz | Actor und PrimitiveComponent, Outer, Actor.Owner, Kollisionsprofil und HitItem protokollieren. Item ist kein bestätigter Bewohnerindex. Simple und Complex sind Kollisionsabfragen, kein Nachweis sichtbarer Pixel. |
| Gebäudeteil | _Script_ManorLords/SMBuilding.hpp BuildingMaster, SMBuildingMaster.hpp ownerPawn, moduleMasterPtr und areaMasterBld. Mit PawnCPP.hitBuilding und hitBuildingPart desselben Post-Ticks vergleichen. Owner und ownerPawn getrennt. PawnCPP.selectHoveredBuilding() nimmt kein explizites Ziel an. Kein Aufruf. |
| Einwohner und Militär | VAMP_DefaultUnit_C bzw. SMUnit.assignedSquadID mit PawnCPP.hoverUnit, hoverSquadID und RootComponent vergleichen. SquadHandle.Value int32 ist allein kein Gültigkeitsnachweis. SquadComponent.IsValidSquad(SquadHandle) → bool, GetUnitSquad(SMUnit*) und GetSquad(SquadHandle) → Squad. Squad.ownerPawn gegen lokalen Pawn prüfen, erst nach bestätigter Laufzeitsignatur. Keine Ableitung von Feindstatus aus fehlendem Besitzer. |
| Straßen, Vorschau | PawnCPP.hoverRoad, hoverBlueprint, roadmode und placeBuilding sind Kontext. Abgleich gegen tatsächliche Actor-Klasse erforderlich. |

### Militärwerkzeug

Keine exakten Funktionsbelege für addMilitiaToRegionByName, AddRetinueSquad, SpawnSquad oder teleportSelectedSquadsToCursor. respawnSquadPathArrows ist kein Nachweis. PlayerController.hpp CheatClass und CheatManager können fehlen. Nur existierende Instanz mit Controller als Outer untersuchen. Keine Aktivierung.

- _Script_ManorLords/MLCheatManager.hpp erbt CheatManager. void SpawnBanditSquad(), void SpawnRaidersOfType(void* Types). _Game_CPP_BP_MLCheatManager/MLCheatManager_C.hpp deklariert void SpawnTestSquadByCount(int32_t count), testsquad(), spawnTestSquad(void* tempName), raidersElite(), bandits(), brigandSquad(), raiders(). Keine gesicherte eigene Partei, Vorlage oder Position.
- PawnCPP.hpp deklariert void InitializeEmptyRetinueSquad(Region*), bool canAddNewMilitiaSquad(), void addMilitiaSquad(Region*, void* unitType). Leerer Verband garantiert keine Figuren. Region, Besitz, Ausrüstung, Typ und Kosten offen. SMBuildingMaster.hpp bietet bool canHireRetinue(), void hireExtraRetinue(), void* getBoundRetinue().
- RTSMultiEngineCPP.hpp deklariert SquadHandle spawnCompleteUnit(void*& tempName, Vector& Location, Rotator& Rotation, PawnCPP* ownerPawn, int32_t companyID, int32_t arrivesInDays), void* spawnArmy(Vector& Pos, void*& unitTypes, PawnCPP* ownerPawn, int32_t& companyID, int32_t& arrivesInDays), void* hireMercs(MercenaryCompany company, PawnCPP* pawnRef). void* ist eine Dump-Lücke. Ohne echte Typen, gültige Company, kontrollierte Rückgabe und Folgewirkungen keine Ausführung.
- F10 kollidiert mit bind_back=key:F10. Keine F8/F9-Belegung in geprüften Textkonfigurationen gefunden, systemweit offen. Separate ML_Probe.lua verwendet nur zwei UI-Bestätigungen. Teststand.cmd kopiert ausschließlich isolierte Slots samt Beschreibungen und vorhandenen Vorschaubildern. NT1-Autosave lokal kopierbar, militärischer Inhalt und Laden unbestätigt.


## Befund 202450 und Native Targeting 1

[Logauswertung](LAUFZEIT-202450.md). Die Felder PawnCPP.hpp 152, 157–158 und 192–193 liefern Hinweise auf hoverUnit, selectedSquads, hoverSquadID, hitBuilding und hitBuildingPart. SMUnit.hpp 208 enthält assignedSquadID. Für die beobachtete Klasse MyPawnCPP_BP3_C ist die Ableitung in _Game_CPP_BP_MyPawnCPP_BP3/MyPawnCPP_BP3_C.hpp belegt. Zehn Stichproben zeigen gleichzeitig Einheiten- und Gebäudehinweise. Keine der 230 Stichproben weist hitBuildingPart nach. Weder ein gültiger SquadHandle noch der Trefferbesitzer sind damit bestätigt. Vor einer nativen Aktion müssen Actor, Teil, Besitzer und Auswahlberechtigung am echten Treffer aufgelöst sein.

OverlayComponent.cpp legt das SteamVR-Overlay mit dem Namen Slate an. Die Schnittstelle stammt aus Recovery/include/uevr/API.h und dem vorhandenen OpenVR-Header. Der neue Renderer liest die tatsächliche Matrix ausschließlich für den Gaze-Abgleich. Abgleich und Sichtbarkeit sind praktisch offen.


## Phase 2 · Befunde und Machbarkeit am 14.12.2026

Alle folgenden Wege sind Vorschläge. Der Explorer liest Metadaten und ausgewählte Zustände. Er löst keine Spielaktionen aus. Ein Eintrag im Dump beweist weder eine lebende Instanz noch eine aufrufbare Signatur. Vor jedem künftigen Aufruf sind Besitzerklasse, Funktion, Parameternamen, Reihenfolge, Typen, Größe, Ausrichtung, Referenz-, Out- und Rückgabeflags am aktuellen Build zu prüfen. Rückgabe und Seiteneffekte mit einer normalen Eingabe vergleichen. Bei Abweichung bleibt der bisherige Pfad aktiv. Keine Interpretation von void* als festes Layout.

[Explorer.csv](Data/Explorer.csv) führt die Fundstellen der Suchnamen und HUD-Bindungen auf. 51 Namen haben Headerbelege, 13 sind ausschließlich historische Suchbegriffe. ImHUDLog bezieht sich ausschließlich auf [106 Einträge im Guarded-Log](Data/SteamVR-HUD.csv), einschließlich Animationen und Container. Scripts/Check-Explorer.ps1 gleicht die Namen ab. Die Prüfung kontrolliert einzelne Namen, keine ABI.

### Objektpfade und offene Widgets

- Einstieg über get_player_controller(0) und get_local_pawn(0) aus Recovery/include/uevr/API.hpp. PlayerController.hpp Zeilen 96–111 nennt MyHUD, PlayerCameraManager und PlayerInput. Actor.hpp Zeile 131 liefert InputComponent. Die konkrete Pawn-Klasse muss nach Kartenstart erneut geprüft werden.
- EnhancedPlayerInput.hpp Zeilen 15–17 enthält AppliedInputContexts, EnhancedActionMappings und ActionInstanceData. EnhancedInputComponent.hpp Zeile 19 nennt GetBoundActionValue. Der Explorer erfragt Feldtypen beziehungsweise Funktionsmetadaten. Erst ein tatsächlich zugeordnetes InputAction-Objekt und die Reaktion bei Fokuswechsel würden eine native Bindung stützen.
- UserWidget.hpp Zeile 82 und WidgetTree.hpp Zeile 17 führen über WidgetTree zu RootWidget. Widget.hpp Zeilen 107 und 119 verbinden UMG mit Sichtbarkeit und SlateCore.Geometry. Die Zuordnung zu einem tatsächlichen Slate-Fenster, dessen DPI, Fokus und Trefferpfad bleibt offen. SWidget ist kein normaler UObject-Suchpfad.
- Der Abgleich von [Bindings.csv](Data/Bindings.csv) mit dem Log ergibt sechs direkte Treffer unter 19 Namen. Es sind DynamicBigPanels, TopCluster_VB, build_confirm_hb, inventory_canvas, main_tabs_HB und top_and_side_bars. Auch eine Suche nach gleichnamigen Gettern im gesamten HPP-Dump lieferte für die übrigen 13 keine Treffer. Diese Namen werden zur Laufzeit zusätzlich unter RootWidget, WidgetTree und fünf beobachteten Unterfenstern gesucht.
- _Game_UI_HUD_MainUICPP/MainUICPP_C.hpp Zeilen 247–290 und das Log belegen mainTabButton_8_Road, mainUI_canvas, PlayerLordV2_VisibilityBox und W_HUD_ArmyPanelV2, W_HUD_BuildingPanel, W_HUD_LordPanelV2, W_HUD_OverlayLegendV2, W_HUD_RegionPanelV2. Ein ähnlicher Name allein rechtfertigt keine Umbenennung. Bei der nächsten Aufnahme Öffnen und Schließen zeitlich zuordnen. legacyProperties none gilt nur für die gerade geprüfte Klasse und deren auffindbare Properties. Dynamisch erzeugte Kinder ohne Property bleiben offen.

### Zwölf Wege zur nativen Interaktion

Die angegebenen Header liegen unter Original/sdkdump_manorlords. PawnCPP, RTSMultiEngineCPP und SquadHandle gehören zu _Script_ManorLords, die Engine-Klassen zu _Script_Engine und Widget-Klassen zu _Script_UMG. API.h steht unter Recovery/include/uevr.

| Funktion und Einschätzung | Beleg | Umsetzung und erforderlicher Nachweis |
|---|---|---|
| 1 · Controller-Ray in die Welt, gut untersuchbar | API.h 575 get_aim_pose, KismetSystemLibrary.hpp 164 LineTraceSingle, HitResult.hpp 16–21 | Aim-Ursprung samt Rotation in die Welt transformieren. Mit dem vorhandenen Lua-Trace vergleichen. TraceChannel, ignorierte Akteure, Nahbereich und verdeckende UI an drei festen Zielen prüfen. Die Kameraprojektion allein liefert keinen Handursprung. |
| 2 · Gebäude und Einheiten direkt auswählen, bedingt | PawnCPP.hpp 157, 192–194, 584–585 nennt hitBuilding, selectedBld, selectedSquads, selectHoveredBuilding und selectSquad. SquadHandle.hpp 13 nennt Value. | Trefferteil zum Gebäude oder zur Einheit auflösen. Erst die Hover-Bedingung und den echten SquadHandle beobachten. Einzel-, Mehrfach- und Leerauswahl mit normaler Eingabe vergleichen. Keine ID aus Objektadressen bilden. |
| 3 · Gebäude platzieren, Vorschau plausibel | PawnCPP.hpp 172, 316–318, 495, 588 mit placeBuilding, Snap-Zustand, updatePlacebuildingMesh und selectBuildingMode | Gültige Bau-ID und Stat-Referenz aus der Spielauswahl übernehmen. Vorschau, Rotation, Hangneigung, Kosten, Kollision, Einrasten und Abbruch getrennt prüfen. Der finale Bauauftrag ist durch die Mesh-Funktion nicht belegt. |
| 4 · Straßen, Modus belegt | PawnCPP.hpp 200–207, 555, 605, 784 mit roadPoints, setRoadMode, removeLastRoadPoint und findNearestRoadpoint. RTSMultiEngineCPP.hpp 184 nennt roads. | Geländepunkt und Region gegen nearest road point vergleichen. Erstmodus, Kurven, Einrasten, Rücknahme und Abbruch beobachten. Aufnahme einzelner Punkte und verbindlicher Abschluss müssen separat nachgewiesen werden. |
| 5 · Weltkoordinaten und Gelände, gut untersuchbar | PlayerController.hpp 219, 248, 256 für Projektion, Cursorhit und Deprojektion. RTSMultiEngineCPP.hpp 187 LandscapeProxy | Bildschirmposition zurückprojizieren, Ebenen- und Geländetreffer gegen HitResult.Location und ImpactPoint prüfen. Fehler in Pixeln über Höhe, Zoom und beide Augen erfassen. Cursorhit als unabhängige Kontrollmessung behalten. |
| 6 · Kamera direkt steuern, bedingt | PawnCPP.hpp 126–133 Boom, Camera und zoomLevel. PlayerCameraManager.hpp 107–108 GetCameraRotation und GetCameraLocation. Actor.hpp 215, 220 | Besitz des Kamera-Rigs verifizieren. Kurze reversible Bewegung am bestätigten Rig gegen den nächsten Tick vergleichen. Spielinterpolation, Kartenbegrenzung und UEVR-Kopfpose dürfen keine zweite Rotation erzeugen. |
| 7 · Welt greifen und verschieben, bedingt | API.h 574 get_grip_pose, Actor.hpp 237 K2_AddActorWorldOffset, PlayerController.hpp 256 | Bodenanker beim Greifen festhalten, Kameraversatz aus der Differenz des aktuellen und ursprünglichen Treffers ableiten. Vorzeichen, Höhenwechsel und Drift prüfen. Bei Trackingverlust sofort lösen. Spielobjekte bleiben ortsfest. |
| 8 · Zweihand-Skalierung, experimentell | WorldSettings.hpp 70 WorldToMeters, SpringArmComponent.hpp 16 TargetArmLength, PawnCPP.hpp 131–133 | Abstandsverhältnis beider Hände um einen festen Mittelpunkt begrenzen und zunächst auf den Spielzoom abbilden. Echter VR-Maßstab braucht getrennte Prüfung von UEVR-Skalierung, Augenabstand, Clipping, UI-Größe und Rücksetzung. Zoom ist kein Beleg für Weltmaßstab. |
| 9 · Räumliche UI, teilweise vorhanden | WidgetComponent.hpp 87 und 98 SetWidgetSpace und SetDrawSize. WidgetInteractionComponent.hpp 49–54 SetCustomHitResult, ReleasePointerKey, PressPointerKey | Einen bestätigten Panelpfad über eine räumliche Fläche treffen. Fokus, DPI, beide Augen, verdeckte Welt und vollständige Press/Release-Paare prüfen. Das Log zeigt eine fehlende InteractionDistance-Property. Canvas-HUD separat betrachten. |
| 10 · First Person, offen | PlayerController.hpp 173 SetViewTargetWithBlend, PlayerCameraManager.hpp 107–108, Actor.hpp 220 | Zulässiges Ziel und vorherige Kamera erfassen. Augenhöhe, Nahclip, Kollision, Richtungswechsel und sichere Rückkehr zuerst mit einem temporären Kameraanker testen. Ein steuerbarer Charakter ist damit nicht nachgewiesen. |
| 11 · Haptik, vorhandener Ausgang | API.h 592 trigger_haptic_vibration, PlayerController.hpp 178 SetHapticsByValue | Bestehende UEVR-Ausgabe bei Zustandswechseln nutzen. Handzuordnung, Intensitätsgrenzen, Abklingzeit und Stopp bei Fokusverlust prüfen. Keine doppelte Ausgabe über beide Systeme. |
| 12 · VR-Hände, Controllerbasis vorhanden | API.h 574–575 Grip und Aim. _Script_HeadMountedDisplay/MotionControllerComponent.hpp nennt MotionSource und CurrentTrackingStatus | Grip als Handanker, Aim zum Zeigen. Links und rechts kalibrieren, Latenz, Besitz und Verlust des Trackings prüfen. Fingertracking, passendes Skelett und Greifkollisionen sind offen. Keine automatische Asset-Installation. |

## Historische SDK-Bestandsaufnahme


## Herkunft und Stand

Original/sdkdump_manorlords enthält 11.015 HPP, 11.013 CPP und file_list.txt. Alle 22.019 dort aufgeführten relativen Pfade wurden gefunden, neun weitere Quell- oder Headerdateien sind vorhanden. Die Liste nennt den UEVR-Profilpfad unter AppData. Aufbau und Namensschema passen zum UEVR-Dumper. Das lokale UEVR-Log nennt am 14.12.2026 um 12:59 die Manor-Lords-EXE. MainUICPP_C.hpp trägt 13:01:41 Uhr, file_list.txt 13:01:42 Uhr. Diese zeitliche Nähe stützt die Zuordnung.

Steam-App 1363080 meldete Build 26185246. EXE-SHA-256 560451df38cd91134026c25b69539449c570f3163e33bc8c45b4dc20b6952cee. Die EXE lag vor dem Dump vor. Keine im Dump belegte eindeutige Bindung an diesen EXE-Hash. Die Gleichheit zur installierten Version bleibt plausibel. Das Log enthält UE5-Hinweise. Eine konkrete Engine-Unterversion ist damit nicht gesichert.

[SDK.csv](Data/SDK.csv) enthält 4.061 Deklarationszeilen aus 45 ausgewählten Typnamen mit Themen, relativem Headerpfad und Zeilennummer. [Headers.csv](Data/Headers.csv) hält alle Headerprüfsummen fest. Für Reflection sind get_ und set_ häufig generierte Zugriffe auf Properties. Ein solcher C++-Accessor ist kein Nachweis einer gleichnamigen UFunction. Generische void*-Typen und Padding dürfen keine Grundlage für angenommene Layouts sein.

## Belegte Einstiegspunkte

| Thema | Dump-Typen und Beispiele | Prüfung am Spiel |
|---|---|---|
| PlayerController | MLPlayerController_C erbt PlayerController. get_PlayerCameraManager und get_bShowMouseCursor | Controller 0, gültige Welt, Fokus und Besitz prüfen |
| PlayerPawn | MyPawnCPP_BP3_C erbt PawnCPP. get_isMainPlayer, get_masterPtr, get_cursorMode | Tatsächlich kontrollierte Instanz von KI und MenuPawn unterscheiden |
| Kamera | PawnCPP mit get_Boom, get_Camera, get_cameraHeightMin/Max. PlayerCameraManager mit GetCameraLocation und GetCameraRotation | Kopfpose und Spielkamera getrennt messen |
| Enhanced Input | InputMappingContext mit get_Mappings, MapKey und UnmapKey. InputAction mit get_bConsumeInput | Aktive Kontexte offen. MyPawnCPP_BP3_C enthält auch klassische InpActEvt-Ereignisse für beide Maustasten |
| Maus | PlayerController mit GetMousePosition, SetMouseLocation, ProjectWorldLocationToScreen und GetHitResultUnderCursorByChannel | Fenster-, Viewport- und Stereo-Koordinaten gegeneinander messen |
| Gebäude | PawnCPP mit get_placeBuilding, get_hitBuilding, updatePlacebuildingMesh und selectBuildingMode | Zunächst nur die Vorschau beobachten |
| Straßen | PawnCPP mit setRoadMode, updatePreviewRoadDecalsPos und removeLastRoadPoint. Road mit get_isBlueprint | Start, Vorschau, Abbruch und Rückkehr zum Cursor erfassen |
| Gelände | RTSMultiEngineCPP mit get_LandscapeProxy. HitResult mit get_Location und get_ImpactPoint | Hit und fehlenden Hit unterscheiden. Konkrete Kanäle validieren |
| Einheiten | PawnCPP mit get_selectedSquads, get_hoverSquadID und selectSquad. SquadHandle und SMUnit | Änderungen der ausgewählten Gruppen beobachten |
| Auswahl | get_selectedArr, get_selectedBld, selectHoveredBuilding, updateSelectionDecals in PawnCPP | Klick und Rechteck getrennt vergleichen |
| HUD | HudCPP mit get_drawList und get_drawTextList, BP_HudCPP_C, MainUICPP_C | Canvas und UMG getrennt auf beiden Augen prüfen |
| UMG | UserWidget mit OnMouseMove, OnMouseButtonDown/Up, OnMouseWheel. MainUICPP_C mit get_inventory_canvas und get_DynamicBigPanels | Hit-Tests vor und nach Panelwechsel vergleichen |
| Slate | PointerEvent, Geometry, Anchors mit get_Minimum und get_Maximum | PointerEvent ist im Dump weitgehend opak. Keine vollständige Slate-Route ableitbar |
| Menüs | MenuPawn mit OnWindowFocusChanged, MLGameStartScreen mit get_OnBack und get_OnNext | Beim Fokusverlust gehaltene Eingaben freigeben |
| Ressourcen | Resource mit get_amt und get_resType. RTSMultiEngineCPP mit findResourceByPos und isResourceFood | Nur Anzeige und Trefferzuordnung untersuchen |

Die vollständigen Signaturen stehen in der CSV. Beispiele aus den Headern sind `void SetMouseLocation(int32_t X, int32_t Y)`, `void setRoadMode(bool Mode, _Script_CoreUObject::Vector StartPos, bool Started)` und `void selectSquad(_Script_ManorLords::SquadHandle squadID, bool resetSelection, bool playSounds)`. Diese Namen beschreiben Fundstellen. Der Recovery-Build ruft keine zusätzlichen Spielaktionen auf.

## Abgleich der Referenz

[Bindings.csv](Data/Bindings.csv) prüft 19 explizite Widgetnamen aus hud_move, popup_hide, popup_containers und nohit gegen die Header. Sechs sind direkt auf MainUICPP_C belegt, nämlich inventory_canvas, DynamicBigPanels, TopCluster_VB, main_tabs_HB, top_and_side_bars und build_confirm_hb. Für 13 weitere, darunter playerLord, ArmyWindow_HB und Buildings_HB, fehlt ein gleichnamiger Getter. Andere Großschreibung, untergeordnete Widgets, dynamische Instanzen oder ein anderer Spielstand sind mögliche Ursachen. Die Laufzeitauflösung bleibt offen. Der alte Wrapper get_property dereferenziert den Slot unmittelbar. Guarded prüft ihn zuerst. Das prüft weder den Typ noch die Lebensdauer jedes Objekts.

Alle sechs Materialnamen des World-Skripts sind auf RTSMultiEngineCPP vorhanden. Das Skript fragt den Controller über GetHitResultUnderCursorByChannel ab und platziert ein Decal über SpawnDecalAtLocation. Der übergebene Kanalwert 0 stammt aus Lua. Seine konkrete Bedeutung muss im Spiel geprüft werden. Der Dump wird nicht kompiliert.

## NT7 · Belegstand 15.12.2026

- _Script_ManorLords/PawnCPP.hpp dokumentiert mapViewMode, mapLerp und die fünf Auswahlmethoden. Nur mapViewMode wird für die Reichweite ausgewertet. Das SDK allein beweist weder sein Umschalten im aktuellen Spiel noch die Kartengeometrie. Ein ungeprüfter Höhenwert aktiviert den Pfad nicht.
- _Game_UI_HUD_MainUICPP/MainUICPP_C.hpp enthält WhiteTooltipRT und toltipBorder_ColoredRim. NT6.1 meldet den zweiten Namen als direkten Parent des RichTextBlock. Der Nachweis der Instanz über Slot.Parent folgt in NT7.
- _Script_ManorLords/SMUnit.hpp deklariert DisplayName, dead, getStatus und getTaskLabel. In NT6.1 war DisplayName eine StrProperty. Der lesende Zugriff orientiert sich an Original/UEVR_sourcecode/lua-api/lib/src/ScriptUtility.cpp. TextProperty wird nicht als FString interpretiert.
- _Script_ManorLords/SMBuildingMaster.hpp belegt ownerPawn. Der Umfang des Gettervergleichs ist in ARCHITECTURE.md festgehalten. Kein SDK-Dump im Buildgraphen.

## NT7.1 · Inventar und Bewohner

- MainUICPP_C.hpp belegt inventory_canvas, DynamicBigPanels, game_paused_border und renameFullscreen. PanelWidget.hpp sowie PanelSlot.hpp belegen Slots und Content. Die Klasse Inventory_C unter _Game_ManorLords_UI_Widgets_Widgets_Inventory_Inventory erbt von MLInventoryScreen mit building. PawnCPP.hpp liefert bIsPlayerPaused, selectedBld und hoverUnit. Die konkrete Zuordnung zur Fensterinstanz ist erst nach der NT7.1-Probe belegt.
- VAMP_DefaultUnit_C erbt von SMUnit. DisplayName und dead wurden an sieben Instanzen gelesen. Die Position stammt aus Actor.K2_GetActorLocation am selben Objekt. NT7 bestätigt den Lua-Pfad. Der neue C++-Pfad kontrolliert Typ, Größe und Rückgabestruktur und verwirft ungültige Daten.

## NT7.2 · SDK-Abgleich

- _Script_ManorLords/PawnCPP.hpp enthält setBuildingSelected(SMBuildingMaster*, bool), selectBuildingSilent(SMBuildingMaster*), deselectBuilding(SMBuildingMaster*), deselect_buildings() und getSelectedBuildings(). Der Dump gibt beim Getter void* an. 41 erfolgreiche Vergleiche stützen nur die beobachtete Leseroute. Mehrfachauswahl, Besitz, Gebäudeteile und Auswirkungen auf das Inventar bleiben Schreibblocker.
- Inventory_C über inventory_canvas, MLInventoryScreen.building, TabWidgets, BuildingStatTable, UpdateVisibleCategories, UpdateInventory, UpdateActiveTabs, SetActiveCategory, OnUpdateRequested. Keine dieser Aktualisierungen wird dupliziert. Actor.GetActorBounds(false, Origin, BoxExtent, true) liefert die Oberkante der Komponenten-AABB einschließlich Kindaktoren. Eignung pro Gebäudetyp praktisch prüfen.
- MainUICPP_C.WhiteTooltipRT unter toltipBorder_ColoredRim ist ein RichTextBlock. Der Versuchsadapter verlangt zusätzlich die tatsächlich erreichbare whiteTooltipBorder über Slot.Parent. Sonst stage=ancestry und keine automatische Ersetzung durch einen Namen. RootComponent.InstancedComponent und InstanceIndex führen zu InstancedStaticMeshComponent.GetInstanceTransform mit bWorldSpace=true. Eine lokale Transformation darf nicht noch einmal auf diesen Weltwert angewandt werden. Keine Kollision geändert.
- Weitere SDK-Kandidaten sind MainUICPP_C.SquadTooltip (squadTooltip_C), BigTooltipUnit_C, BigBuildingTooltip_C, BuildingFloater_C, BunchedGoodsTooltip_C, costResource_C, BigTooltipMechanics_C und ControlTooltipPanel_C. Keine belegte eindeutige Bindung für Militär, Ressourcen oder andere Hover-Ziele. Der erste räumliche Tooltip verlangt VAMP_DefaultUnit_C. Bei einem gemischten Hover sind Originaltext und Objekt im Headset zu vergleichen. Die räumliche Projektion kann Inhalte anderer überlagerter Slate-Widgets enthalten.
- Widget.GetCachedGeometry, SlateBlueprintLibrary.GetLocalSize und LocalToViewport mit WidgetLayoutLibrary.GetViewportSize liefern das normalisierte Rechteck. Die aktuell gerenderte Textur kann dem Engine-Tick hinterherlaufen. Vor Freigabe sind Skalierung, Sichtbarkeit, Zeilenwechsel und tatsächliche Button-Reaktionen zu prüfen.

## NT8 · aktuelle Nachweise

Die SDK-Belege zu HudCPP, SMBuildingMaster, WorkerFamily, Icon und den UMG-Kandidaten stehen in [NT8-HUD.md](NT8-HUD.md). Die handgeschriebenen .inl-Adapter werden in Check-Explorer.ps1 und Test-SteamVR.ps1 mitgeprüft. Keine Aufrufe von drawPeopleArcs, drawMarketArcs, drawArc, DrawHUD oder clearDrawList. Die beiden Getter-Rückgaben im residentBinding-Rohlog getrennt auswerten. residentInfo zeigt die Zahl der gelesenen Zeichen und angezeigten Folgezeilen. Ein leerer Text ist noch kein Beleg für eine im Original fehlende Tätigkeit.
