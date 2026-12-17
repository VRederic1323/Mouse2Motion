param([ValidateSet('Check','Start','Logs','Rollback','Probe')][string]$Action='Check')
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Tree.ps1"
$probe=$Action -eq 'Probe'
$homeDir=$PSScriptRoot
$base="$PSScriptRoot\Profil"
$manifest="$PSScriptRoot\Profil.csv"
$active=Join-Path $env:APPDATA 'UnrealVRMod\ManorLords-Win64-Shipping'
$game='D:\SteamLibrary\steamapps\common\Manor Lords\ManorLords\Binaries\Win64'
$exe="$game\ManorLords-Win64-Shipping.exe"
$injector='C:\Users\Fred1323\Downloads\uevr (2)\UEVRInjector.exe'
$saves=Join-Path $env:LOCALAPPDATA 'ManorLords\Saved\SaveGames'
$client='C:\Program Files (x86)\Steam\logs\vrclient_ManorLords-Win64-Shipping.txt'
$oldHash='7E1CF2E19F9873927D38B56D7AD6F8C23530B40959F0ADBA49B8B23BE005C0D5'
$newHash='__DLL__'
$stamp=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
if($probe){
    $homeDir=(New-Item -ItemType Directory -Path "D:\Motion2Mouse\Work\Probe-$stamp").FullName
    $active="$homeDir\ManorLords-Win64-Shipping"
    $saves="$homeDir\Leer"
    $client="$homeDir\KeinClient"
    Copy-Snapshot 'D:\Motion2Mouse\Artifacts\SteamVR-Phase2\Bestaetigt' $active
}
$backup="$active.M2M-Vorher"
function Assert-Hash($File,$Hash){
    if((Get-FileHash -LiteralPath $File).Hash -ne $Hash){throw "Unerwartete Datei $File"}
}
function Assert-Closed {
    if(!$probe -and (Get-Process -Name 'ManorLords*','UEVR*' -ErrorAction SilentlyContinue)){throw 'Manor Lords und UEVR zuerst schließen.'}
}
function Assert-Package {
    Assert-Hash $manifest '__MANIFEST__'
    Assert-Tree $base (Import-Csv $manifest)
    Assert-Hash "$base\plugins\m2m.dll" $newHash
    Assert-Hash $exe '560451DF38CD91134026C25B69539449C570F3163E33BC8C45B4DC20B6952CEE'
    Assert-Hash $injector 'F61A9C75F605FF097BE5FC60F574D832DEDCCF975C64BEE6465B9D86A12021F2'
}
function Switch-Profile($From,$To,$Park){
    $parent=[IO.Path]::GetDirectoryName($active)
    foreach($path in $From,$To,$Park){
        if([IO.Path]::GetDirectoryName([IO.Path]::GetFullPath($path)) -ne $parent){throw 'Profilpfad ungültig'}
    }
    if((Get-Item -LiteralPath $parent).LinkType -or (Test-Path -LiteralPath $Park)){throw 'Ziel belegt oder verknüpft'}
    Assert-Closed
    [IO.Directory]::Move($From,$Park)
    try{[IO.Directory]::Move($To,$From)}
    catch{if(!(Test-Path -LiteralPath $From)){[IO.Directory]::Move($Park,$From)};throw}
}
function Enable-Test {
    Assert-Closed
    if(Test-Path -LiteralPath $backup){
        Assert-Hash "$backup\plugins\m2m.dll" $oldHash
        Assert-Hash "$active\plugins\m2m.dll" $newHash
        $code=Import-Csv $manifest | Where-Object Path -Match '\.(lua|dll)$'
        $current=Get-TreeManifest $active | Where-Object Path -Match '\.(lua|dll)$'
        if(Compare-Object $code $current -Property Path,SHA256){throw 'Testcode verändert. Bitte Rollback.'}
        return
    }
    Assert-Hash "$active\plugins\m2m.dll" $oldHash
    if(!$probe -and (Read-Host 'Aktuelles UEVR-Profil sichern und das Phase-2-Profil aktivieren? JA eingeben') -cne 'JA'){throw 'Abgebrochen'}
    $snapshot="$homeDir\Vorher-$stamp"
    Copy-Snapshot $active $snapshot
    $pending="$active.Neu-$stamp"
    if(Test-Path -LiteralPath $pending){throw 'Temporäres Ziel belegt'}
    Copy-Item -LiteralPath $base -Destination $pending -Recurse
    Assert-Tree $pending (Import-Csv $manifest)
    Assert-Hash "$pending\plugins\m2m.dll" $newHash
    Assert-Tree $active (Import-Csv "$snapshot.csv")
    Switch-Profile $active $pending $backup
}
function Restore-Profile {
    Assert-Closed
    Assert-Hash "$backup\plugins\m2m.dll" $oldHash
    $before=@(Get-TreeManifest $backup)
    if(!$probe -and (Read-Host 'Vorheriges Profil wieder aktivieren, Testprofil behalten? JA eingeben') -cne 'JA'){throw 'Abgebrochen'}
    if(Test-Path -LiteralPath $active){
        Assert-Hash "$active\plugins\m2m.dll" $newHash
        Copy-Snapshot $active "$homeDir\Nachher-$stamp"
        Switch-Profile $active $backup "$active.Test-$stamp"
    }else{[IO.Directory]::Move($backup,$active)}
    Assert-Tree $active $before
    Write-Host 'Vorheriges Profil wieder aktiv.'
}
function Save-Logs {
    Assert-Closed
    Assert-Hash "$active\plugins\m2m.dll" $newHash
    $out=(New-Item -ItemType Directory -Path "$homeDir\Logs-$stamp").FullName
    if(Test-Path -LiteralPath $client){[IO.File]::Copy($client,"$out\SteamVR-Client.txt")}
    if(Test-Path -LiteralPath "$active\log.txt"){
        [IO.File]::Copy("$active\log.txt","$out\UEVR.txt")
        Select-String -LiteralPath "$out\UEVR.txt" -Pattern '\[M2M2\]|Exception|error|openvr|Motion2Mouse' |
            ForEach-Object Line | Set-Content "$out\Diagnose.txt"
    }else{Write-Warning 'Kein UEVR-Log gefunden'}
    Get-TreeManifest $active | Export-Csv "$out\Profil.csv" -NoTypeInformation
    if(!$probe -and (Test-Path "$homeDir\Runs")){
        $last=Get-ChildItem "$homeDir\Runs" -Directory | Sort-Object Name -Descending | Select-Object -First 1
        if($last -and (Test-Path "$($last.FullName)\Saves.csv")){
            $diff=Compare-Object @(Import-Csv "$($last.FullName)\Saves.csv") @(Get-TreeManifest $saves) -Property Path,SHA256
            if($diff){$diff | Export-Csv "$out\Save-Diff.csv";Write-Warning 'Originalspielstände abweichend. Keine automatische Rücksicherung.'}
            else{Write-Host 'Originalspielstände inhaltlich unverändert.'}
        }
    }
    Write-Host "Lokale Logs unter $out"
}
if($Action -eq 'Rollback'){Restore-Profile;return}
if($Action -eq 'Logs'){Save-Logs;return}
Assert-Package
if($Action -eq 'Check'){Write-Host 'Paket, Spiel-EXE und Injector geprüft.';return}
if($probe){
    Enable-Test
    Enable-Test
    Set-Content "$active\scripts\Probe.lua" '-- synthetic extra file'
    $rejected=$false
    try {Enable-Test} catch {if($_.Exception.Message -like 'Testcode verändert*'){$rejected=$true}else{throw}}
    if(!$rejected){throw 'Unerwartete Skripte wurden akzeptiert'}
    Set-Content "$active\log.txt" '[M2M2] TEST'
    Save-Logs
    if(!(Select-String -LiteralPath "$homeDir\Logs-$stamp\Diagnose.txt" -SimpleMatch '[M2M2] TEST')){throw 'Logtest'}
    Restore-Profile
    Assert-Tree $active (Import-Csv "$active.csv")
    return
}
Assert-Closed
if(!(Get-Process steam -ErrorAction SilentlyContinue) -or !(Get-Process vrserver -ErrorAction SilentlyContinue)){throw 'Steam und SteamVR zuerst starten.'}
$run=(New-Item -ItemType Directory -Path "$homeDir\Runs\$stamp").FullName
Copy-Snapshot $saves "$run\Saves"
Enable-Test
Assert-Tree $saves (Import-Csv "$run\Saves.csv")
$test=(New-Item -ItemType Directory -Path "$run\TestUser").FullName
$proc=Start-Process -FilePath $exe -WorkingDirectory $game -ArgumentList ('-UserDir="'+$test+'"') -PassThru
for($i=0;$i -lt 120 -and !$proc.HasExited;$i++){
    Start-Sleep -Seconds 1
    if(Test-Path -LiteralPath "$test\Saved" -PathType Container){break}
}
if($proc.HasExited -or !(Test-Path -LiteralPath "$test\Saved" -PathType Container)){throw 'Testpfad nicht bestätigt. Ohne Speichern beenden. Nicht injizieren.'}
Assert-Tree $saves (Import-Csv "$run\Saves.csv")
Write-Host 'Separates Saved erkannt. In UEVR ManorLords-Win64-Shipping und OpenVR auswählen. Nur ein neues Testspiel beginnen.'
Start-Process -FilePath $injector -WorkingDirectory (Split-Path $injector)
