param([Parameter(Mandatory)][string]$Folder)
$ErrorActionPreference='Stop'
$lines=Get-Content -LiteralPath "$Folder\UEVR.txt"
$m=$lines -match '\[M2M2\]' -replace '^.*\[M2M2\] ',''
$stats=foreach($line in $m){
    if($line -match '^tick n=(\d+) wall_avg_us=([\d.]+) wall_max_us=([\d.]+) avg_thread_cycles=(\d+) exceptions=(\d+)'){
        if([int]$Matches[1]){[pscustomobject]@{N=[int]$Matches[1];Avg=[double]$Matches[2];Peak=[double]$Matches[3];Cycles=[double]$Matches[4];Errors=[int]$Matches[5]}}
    }
}
$presentErrors=@($lines -match 'Exception occurred in on_present callback').Count
$preErrors=@($lines -match 'Exception occurred in on_pre_engine_tick callback').Count
if(!$stats){
    [pscustomobject]@{
        Status='Keine Tickdaten. Callback- und Eingabefehler prüfen.'
        DLL=(Import-Csv "$Folder\Profil.csv"|Where-Object Path -eq 'plugins\m2m.dll').SHA256
        Events=$m.Count;PresentErrors=$presentErrors;PreTickErrors=$preErrors
        Queued=@($m -match '^route action=queue ').Count
        OutsideQueued=@($m -match '^route action=queue .*panel=outside ').Count
        CancelMissing=@($m -match '^route action=cancel .*reason=missingReply ').Count
        WorldDown=@($m -match '^route action=worldDown ').Count
        UiDown=@($m -match '^route action=uiDown ').Count
    }
    return
}
function Get-Sum($pattern){
    $sum=0
    foreach($line in $m){if($line -match $pattern){$sum+=[int]$Matches[1]}}
    $sum
}
$n=($stats|Measure-Object N -Sum).Sum
$sorted=@($stats.Avg|Sort-Object)
$weighted=($stats|ForEach-Object {$_.N*$_.Avg}|Measure-Object -Sum).Sum/$n
$cycles=($stats|ForEach-Object {$_.N*$_.Cycles}|Measure-Object -Sum).Sum/$n
[pscustomobject]@{
    DLL=(Import-Csv "$Folder\Profil.csv"|Where-Object Path -eq 'plugins\m2m.dll').SHA256
    PresentErrors=$presentErrors;PreTickErrors=$preErrors
    OutsideQueued=@($m -match '^route action=queue .*panel=outside ').Count
    ArcFrames=@($m -match '^arcFrame ').Count
    ArcRows=@($m -match '^arcData ').Count
    FamilyLinks=@($m -match '^familyLink ').Count
    IconFrames=@($m -match '^iconFrame ').Count
    IconRows=@($m -match '^iconData ').Count
    ResidentDetails=@($m -match '^residentInfo .*detailLines=[1-9]').Count
    ResidentUploads=@($m -match '^namePlate .*refresh=1 ').Count
    MicroBuildingShown=@($m -match '^spatialUI building=1 stage=shown ').Count
    MicroTooltipShown=@($m -match '^spatialUI building=0 stage=shown ').Count
    MicroBuildingDown=@($m -match '^route action=uiDown .*panel=building ').Count
    TextureAccepted=@($m -match '^textureTest code=0 ').Count
    TextureFailed=@($m -match '^textureTest code=(?!0 )').Count
    OutsideProjected=@($m -match '^outsideImpact ').Count
    PawnPausedSamples=@($m -match '^popupCheck .*pawnPause=1 ').Count
    ScaleSettings=(@($m -match '^scaleSetting ' -replace '^scaleSetting raw=([^ ]*).*','$1' |Sort-Object -Unique) -join ',')
    WindowLeftDown=@($m -match '^windowEdge msg=(513|515) ').Count
    WindowLeftUp=@($m -match '^windowEdge msg=514 ').Count
    ConstructionHoveredSamples=@($m -match '^construction .* (tabHover|buttonHover)=1 ').Count
    ConstructionPressedSamples=@($m -match '^construction .* pressed=1 ').Count
    BuildingPopupAllowed=@($m -match '^popupCheck .*allowed=1').Count
    BuildingOutsideSamples=@($m -match '^inventoryRoute outside=1 ').Count
    BuildingOutsideSafe=@($m -match '^inventoryRoute outside=1 .*safe=1').Count
    NameVisibleSamples=@($m -match '^namePlate visible=1 ').Count
    NameSkippedSamples=@($m -match '^nameSkip ').Count
    MapSamples=@($m -match '^mapView mode=1 ').Count
    MapHits=@($m -match '^mapRay .*valid=1').Count
    MapGuidance=@($m -match '^mapRay .*guide=1').Count
    MapFalseMarker=@($m -match '^mapRay .*marker=1 valid=0').Count
    BuildingEqual=@($m -match '^buildingCheck .*equal=1 ').Count
    BuildingMismatch=@($m -match '^buildingCheck .*equal=0 ').Count
    BuildingUnavailable=@($m -match '^buildingCheck .*equal=-').Count
    ResidentBindings=@($m -match '^residentBinding ').Count
    ResidentTextSamples=@($m -match '^residentText ').Count
    OutsideDown=@($m -match '^route action=worldDown .*panel=outside ').Count
    CancelMissing=@($m -match '^route action=cancel .*reason=missingReply ').Count
    FreeMeasured=@($m -match '^geometry mode=hand .*rotate=1 .*measured=1 ').Count
    SpatialMeasured=@($m -match '^geometry mode=spatial .*measured=1 ').Count
    SpatialDown=@($m -match '^route action=uiDown .*panel=spatial ').Count
    Events=$m.Count; UevrErrors=@($lines -match '\[error\]').Count
    Ticks=$n; Windows=$stats.Count; MeanUs=[math]::Round($weighted,2)
    WindowP95us=$sorted[[math]::Ceiling($sorted.Count*.95)-1]; MaxUs=($stats|Measure-Object Peak -Maximum).Maximum
    Cycles=[math]::Round($cycles); Faults=($stats|Measure-Object Errors -Sum).Sum
    Dropped=Get-Sum '^input .*dropped=(\d+)'; Edges=Get-Sum '^input edges=(\d+)'
    Writes=Get-Sum '^bridge writes=(\d+)'; WriteErrors=Get-Sum '^bridge .*errors=(\d+)'
    LuaWorld=@($m -match '^lua world').Count; LuaEvent=@($m -match '^lua world .*lastBridge=UEVR event').Count
    LuaInteraction=@($m -match '^lua interaction').Count
    Ray=@($m -match '^ray ').Count; Miss=@($m -match '^ray .*location=miss').Count
    AtOrigin=@($m -match '^ray .*from=(\S+).*location=\1$').Count
    InvalidPoses=@($m -match '^pose .*sane=0').Count
    PanelSamples=@($m -match '^target mode=').Count
    PanelDrawn=@($m -match '^target .*drawn=1').Count
    GazeMeasured=@($m -match '^target mode=gaze .*measured=1').Count
    WorldDown=@($m -match '^route action=worldDown ').Count
    UiDown=@($m -match '^route action=uiDown ').Count
    Blocked=@($m -match '^route action=(blocked|cursorMismatch|modeChanged|hudBlocked|rejected) ').Count
    ReleaseErrors=@($m -match '^route action=releaseFailed ').Count
    Identities=@($m -match '^identity ').Count
    IdentityErrors=@($m -match '^identityError ').Count
    CollisionProbes=@($m -match '^collision ').Count
    HideErrors=@($m -match '^hideError ').Count
    GazeSamples=@($m -match '^target mode=gaze ').Count
    WorldSamples=@($m -match '^impact id=').Count
    WorldDrawn=@($m -match '^impact .*drawn=1').Count
    WorldBright=@($m -match '^impact .*drawn=1 .*bright=1').Count
    MissingReply=@($m -match '^impact missing').Count
    TargetErrors=@($m -match '^targetError').Count
    LuaExceptions=@($lines -match 'Exception in on_').Count
    NewComparisons=@($m -match '^compare id=').Count
    CompareErrors=@($m -match '^compare failed').Count
    CompareSkipped=@($m -match '^compare (skipped|unavailable)').Count
}
if($m -match '^compare '){
    foreach($field in 'handCursor','handCamera','handLaser','angleDeg'){
        $values=@(foreach($row in $m){if($row -match (" "+$field+'=([0-9.]+)')){[double]$Matches[1]}})|Sort-Object
        if($null -ne $values){
            $values=@($values)
            $mid=($values[[math]::Floor(($values.Count-1)/2)]+$values[[math]::Floor($values.Count/2)])/2
            [pscustomobject]@{Field=$field;Count=$values.Count;Median=$mid;P95=$values[[math]::Ceiling($values.Count*.95)-1]}
        }
    }
}
