param([switch]$Rebuild,[string]$ScriptsPath)
. "$PSScriptRoot\Environment.ps1"
$src="$root\Recovery\SteamVR"
if(!$ScriptsPath){$ScriptsPath="$src\lua"}
if($Rebuild){
    $a=& "$PSScriptRoot\Build-SteamVR.ps1" | Where-Object SHA256
    $b=& "$PSScriptRoot\Build-SteamVR.ps1" | Where-Object SHA256
    if(!$a -or !$b -or $a.SHA256 -ne $b.SHA256){throw 'DLL nicht reproduzierbar'}
    "Zwei Rebuilds $($a.SHA256)"
}
$dll="$root\Work\SteamVR\bin\m2m.dll"
$proof=& "$PSScriptRoot\Validate.ps1" -SteamVR -Dll $dll
$imports=& $dumpbin /nologo /imports $dll
if($LASTEXITCODE -or $imports -match '_Mtx_(lock|unlock)'){throw 'NT5-Mutex im Callback-Build'}
if(!($imports -match 'AcquireSRWLockExclusive') -or !($imports -match 'AcquireSRWLockShared')){throw 'Panelübergabe fehlt'}
try{& "$PSScriptRoot\Validate.ps1" -SteamVR -Dll $dll -Pdb "$root\Artifacts\SteamVR-Phase2\Bestaetigt.pdb";throw 'Fremde PDB akzeptiert'}
catch{if($_.Exception.Message -notlike 'PDB passt nicht*'){throw}}
$lua="$root\Original\UEVR_sourcecode\dependencies\lua\src"
$test=(New-Item -ItemType Directory -Force "$root\Work\Phase2Tests").FullName
Push-Location $test
try{
    & cl.exe /nologo /EHsc /std:c++20 "$src\TestMetrics.cpp" /Fe:Metrics.exe
    if($LASTEXITCODE){throw 'Testbuild'}
    & .\Metrics.exe
    if($LASTEXITCODE){throw 'Metrics'}
    $c=(Get-ChildItem $lua -Filter *.c|Where-Object Name -notin 'lua.c','ltests.c','onelua.c','luac.c').FullName
    & cl.exe /nologo /O1 /I"$lua" "$src\CheckLua.c" @c /Fe:CheckLua.exe | Where-Object {$_ -notmatch '^\w+\.c$'}
    if($LASTEXITCODE){throw 'Parserbuild'}
    $scripts=(Get-ChildItem -LiteralPath $ScriptsPath -Filter *.lua -Recurse).FullName
    $scripts=@($scripts)+@("$root\Scripts\DeveloperTools-OFF\ML_Probe.lua")
    Push-Location $src
    try{& "$test\CheckLua.exe" @scripts}finally{Pop-Location}
    if($LASTEXITCODE){throw 'Lua-Syntax'}
    $targetSource=Get-Content "$src\lua\m2m_target.lua" -Raw
    $targetSource+=Get-Content "$src\lua\m2m_identity.lua" -Raw
    if($targetSource -match 'setBuildingSelected|selectBuildingSilent|deselectBuilding|deselect_buildings|selectSquad|selectHoveredBuilding|selectBuildingMode|setRoadMode|PressPointerKey|SendInput|io\.open'){throw 'Zielmodul darf keine Aktionen auslösen'}
    $null=& "$PSScriptRoot\Check-Explorer.ps1"
    $source=Get-Content "$src\src\Explorer.cpp" -Raw
    $unknown=Import-Csv "$root\Docs\Data\Bindings.csv" -Delimiter ';'|Where-Object {$_.Ziel -eq 'MainUICPP_C' -and $_.Direkt_im_Ziel -eq '0'}
    if($unknown.Count -ne 13){throw 'Bindings geaendert'}
    foreach($row in $unknown){if(!$source.Contains('L"'+$row.Name+'"')){throw $row.Name}}
    # Include the NT8 adapters in the read-only call allowlist.
    $source+=Get-Content "$src/src/HudProbe.inl" -Raw
    $source+=Get-Content "$src/src/ResidentRead.inl" -Raw
    if($imports -match 'd3d11.dll'){throw 'NT7.3 texture path still linked'}
    $readOnly=$source.Replace('actor->call_function(L"K2_GetActorLocation",pos.data());','').Replace('w->call_function(L"GetVisibility",&value);','').Replace('w->call_function(L"IsHovered",&value);','').Replace('w->call_function(L"IsPressed",&value);','').Replace('p->call_function(L"getSelectedBuildings",&result);','').Replace('o->call_function(name,&result);','').Replace('lib->call_function(L"Conv_TextToString",args);','').Replace('unit->call_function(L"getStatus",&statuses);','').Replace('unit->call_function(L"getWorkplace",&work);','')
    if($readOnly -match 'get_objects_matching|call_function|process_event|set_property|set_bool_property'){throw 'Explorer nicht nur lesend oder zu breit'}
    "Metrics, PDB-Negativtest und 13 Widget-Namen OK. DLL $($proof.SHA256)"
}finally{Pop-Location}
