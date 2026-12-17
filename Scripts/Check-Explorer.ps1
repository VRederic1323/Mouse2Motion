$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$dump="$root\Original\sdkdump_manorlords"
$source=Get-Content "$root\Recovery\SteamVR\src\Explorer.cpp" -Raw
foreach($extra in 'HudProbe.inl','ResidentRead.inl'){$source+=Get-Content "$root/Recovery/SteamVR/src/$extra" -Raw}
$names=[regex]::Matches($source,'L"([a-zA-Z0-9_]+)"') | ForEach-Object {$_.Groups[1].Value} | Sort-Object -Unique
$hud=Import-Csv "$root\Docs\Data\SteamVR-HUD.csv" -Delimiter ';'
$bindings=Import-Csv "$root\Docs\Data\Bindings.csv" -Delimiter ';'|Where-Object Ziel -eq MainUICPP_C
$headers='_Script_Engine/PlayerController','_Script_Engine/PlayerCameraManager','_Script_Engine/Actor','_Script_ManorLords/PawnCPP','_Script_ManorLords/RTSMultiEngineCPP','_Script_UMG/Widget','_Script_UMG/UserWidget','_Script_UMG/WidgetTree','_Script_EnhancedInput/EnhancedInputComponent','_Script_EnhancedInput/EnhancedPlayerInput','_Game_UI_HUD_MainUICPP/MainUICPP_C'
$headers+='_Game_UI_HUD_buildingFloater/BuildingFloater_C'
$headers+='_Script_UMG/PanelSlot','_Script_UMG/Button','_Script_ManorLords/SMUnit','_Game_UI_W_MaterialButton/W_MaterialButton_C'
$headers+='_Script_ManorLords/SMBuildingMaster','_Script_ManorLords/HudCPP','_Script_ManorLords/Region','_Script_ManorLords/WorkerFamily','_Script_Engine/HUD','_Script_Engine/KismetTextLibrary','_Script_UMG/RichTextBlock','_Script_CoreUObject/Vector','_Script_CoreUObject/Color'
if(!(Select-String "$dump/_Script_Engine/KismetTextLibrary.hpp" -Pattern 'Conv_TextToString\(void\*& InText\)')){throw 'FText-Signatur fehlt'}
$headers+='_Script_UMG/PanelWidget','_Script_ManorLords/MLInventoryScreen'
$defaultUnit='_Game_ManorLords_VAMP_UnitBlueprints_VAMP_DefaultUnit/VAMP_DefaultUnit_C.hpp'
if(!(Select-String "$dump/$defaultUnit" -Pattern '^struct VAMP_DefaultUnit_C : public _Script_ManorLords::SMUnit')){throw 'VAMP_DefaultUnit_C'}
$lookup=[hashtable]::new([StringComparer]::Ordinal)
foreach($h in $headers){
    $lines=Get-Content "$dump/$h.hpp"
    for($i=0;$i -lt $lines.Count;$i++){
        if($lines[$i] -cmatch '\b(?:get_)?([A-Za-z0-9_]+)\('){
            if($lookup.ContainsKey($Matches[1])){continue}
            $lookup[$Matches[1]]="$h.hpp#L$($i+1)"
        }
    }
}
$lookup['VAMP_DefaultUnit_C']=$defaultUnit
$inventoryHeader='_Game_ManorLords_UI_Widgets_Widgets_Inventory_Inventory/Inventory_C.hpp'
if(!(Select-String "$dump/$inventoryHeader" -Pattern '^struct Inventory_C : public _Script_ManorLords::MLInventoryScreen')){throw 'Inventory_C'}
$lookup['Inventory_C']=$inventoryHeader
$pawnHeader='_Game_CPP_BP_MyPawnCPP_BP3/MyPawnCPP_BP3_C.hpp'
$decl=Select-String -LiteralPath "$dump/$pawnHeader" -Pattern '^struct MyPawnCPP_BP3_C : public _Script_ManorLords::PawnCPP'
if(!$decl){throw 'Pawn-Klasse nicht belegt'}
$lookup['MyPawnCPP_BP3_C']="$pawnHeader#L$($decl.LineNumber)"
foreach($name in ($names+$bindings.Name|Sort-Object -Unique)){
    if($name -in 'ObjectProperty','ArrayProperty','EnumProperty','BoolProperty','IntProperty','StrProperty','StructProperty','InText','ReturnValue','ByteProperty','DoubleProperty','FloatProperty','NameProperty','TextProperty'){continue}
    $location=$lookup[$name]
    if(!$location -and $name -cnotin $bindings.Name){throw "Unbelegter Name $name"}
    $seen=$name -cin $hud.Name
    if(!$location -and $seen){throw "Neue Evidenz prüfen $name"}
    [pscustomobject]@{Name=$name;Header=$location;ImHUDLog=$seen;Explorer=$name -cin $names}
}
