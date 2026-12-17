param([ValidateSet('Teststart','Teststand','Logs','Check')][string]$Action='Check')
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Tree.ps1"
$name='ManorLords-Win64-Shipping'
$active="$env:APPDATA\UnrealVRMod\$name"
$saves="$env:LOCALAPPDATA\ManorLords\Saved\SaveGames"
$exe="D:\SteamLibrary\steamapps\common\Manor Lords\ManorLords\Binaries\Win64\$name.exe"
$stamp=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$proof=Get-Content "$PSScriptRoot\Build.json" -Raw|ConvertFrom-Json
if($Action -eq 'Logs'){
    if(Get-Process 'ManorLords*' -ErrorAction SilentlyContinue){throw 'Spiel zuerst beenden'}
    $out=(New-Item -ItemType Directory -Path "$PSScriptRoot\Logs-$stamp").FullName
    [IO.File]::Copy("$active\log.txt","$out\UEVR.txt")
    Get-TreeManifest $active | Export-Csv "$out\Profil.csv" -NoTypeInformation
    $steam="C:\Program Files (x86)\Steam\logs\vrclient_$name.txt"
    if(Test-Path $steam){[IO.File]::Copy($steam,"$out\SteamVR-Client.txt")}
    Select-String -LiteralPath "$out\UEVR.txt" -Pattern '\[M2M2\]|Exception|error|openvr|Motion2Mouse'|ForEach-Object Line|Set-Content "$out\Diagnose.txt"
    if((Get-FileHash "$active\plugins\m2m.dll").Hash -ne $proof.SHA256){Write-Warning 'Aktive DLL abweichend'}
    $last=Get-ChildItem $PSScriptRoot -Directory -Filter 'Run-*' |Sort-Object Name -Descending|Select-Object -First 1
    if($last -and (Test-Path "$($last.FullName)\SaveGames.csv")){
        $diff=Compare-Object @(Import-Csv "$($last.FullName)\SaveGames.csv") @(Get-TreeManifest $saves) -Property Path,SHA256
        if($diff){$diff|Export-Csv "$out\Save-Diff.csv";Write-Warning 'Spielstände abweichend. Keine automatische Rücksicherung.'}
        else{Write-Host 'Spielstände unverändert.'}
    }
    try{& "$PSScriptRoot\Measure-SteamVR.ps1" $out|Format-List|Out-File "$out\Messwerte.txt"}catch{Write-Warning $_}
    [IO.Compression.ZipFile]::CreateFromDirectory($out,"$out.zip")
    Write-Host "Lokal gesammelt in $out.zip"
    return
}
if((Get-FileHash "$PSScriptRoot\$name.zip").Hash -ne $proof.ZipSHA256){throw 'Profil-ZIP verändert'}
if(!(Test-Path $exe)){throw "Spiel nicht gefunden $exe"}
if($Action -eq 'Check'){return}
if(Get-Process 'ManorLords*' -ErrorAction SilentlyContinue){throw 'Spiel läuft bereits'}
if(!(Get-Process steam -ErrorAction SilentlyContinue) -or !(Get-Process vrserver -ErrorAction SilentlyContinue)){throw 'Steam und SteamVR zuerst starten'}
$run=(New-Item -ItemType Directory -Path "$PSScriptRoot\Run-$stamp").FullName
Copy-Snapshot $saves "$run\SaveGames"
Copy-Snapshot $active "$run\VorImport"
[IO.Compression.ZipFile]::CreateFromDirectory("$run\VorImport","$run\$name.zip")
$test=(New-Item -ItemType Directory -Path "$run\TestUser").FullName
$signal="$test\Saved"
if($Action -eq 'Teststand'){
    . "$PSScriptRoot\TestSlot.ps1"
    Copy-IsolatedSlot (Read-Host 'Vollständiger Pfad zur isolierten Hauptdatei .sav').Trim('"') $test
    $signal="$test\Saved\Config\Windows"
}
$proc=Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe) -ArgumentList ('-UserDir="'+$test+'"') -PassThru
for($i=0;$i -lt 120 -and !$proc.HasExited;$i++){
    Start-Sleep -Seconds 1
    if(Test-Path -LiteralPath $signal -PathType Container){break}
}
if($proc.HasExited -or !(Test-Path -LiteralPath $signal -PathType Container)){throw 'Testpfad nicht bestätigt. Ohne Speichern beenden und nicht injizieren.'}
Assert-Tree $saves (Import-Csv "$run\SaveGames.csv")
Write-Host "Test-Saved erkannt. Jetzt Profil manuell in UEVR importieren. Sicherung in $run"
if((Read-Host 'Nach dem Import vor der Injection mit JA prüfen') -cne 'JA'){return}
$expected=Import-Csv "$PSScriptRoot\Profil.csv"|Where-Object Path -match '^(plugins|scripts)\\|^data\\(motion2mouse_gui|interaction_config_dev)\.json$|^cvars_data.txt$'
$actual=Get-TreeManifest $active |Where-Object Path -match '^(plugins|scripts)\\|^data\\(motion2mouse_gui|interaction_config_dev)\.json$|^cvars_data.txt$'
if($actual | Where-Object Path -eq 'scripts\ML_Probe.lua'){
    $expected=@($expected)+[pscustomobject]@{Path='scripts\ML_Probe.lua';SHA256=$proof.DevSHA256}
    Write-Host 'Separates Lesewerkzeug erkannt. Nur im isolierten Test verwenden.'
}
if(Compare-Object $expected $actual -Property Path,SHA256){throw 'Import weicht ab. Nicht injizieren.'}
Write-Host 'Plugin, Skripte und GUI stimmen. In UEVR OpenVR verwenden und injizieren.'
