. "$PSScriptRoot\Tree.ps1"
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$phase="$root\Artifacts\SteamVR-Phase2"
$src="$phase\Bestaetigt"
$ref=Import-Csv "$root\Docs\Data\SteamVR-Confirmed.csv" -Delimiter ';'
Assert-Tree $src $ref
$dll="$root\Work\SteamVR\bin\m2m.dll"
$proof=& "$PSScriptRoot\Validate.ps1" -SteamVR -Dll $dll
$out=(New-Item -ItemType Directory -Path "$phase\Test-$(Get-Date -Format yyyyMMdd-HHmmss-fff)").FullName
$p=(New-Item -ItemType Directory -Path "$out\Profil").FullName
foreach($entry in $ref){
    $rel=$entry.Path
    if($rel -eq 'log.txt'){continue}
    $dest=Join-Path $p $rel
    [void][IO.Directory]::CreateDirectory((Split-Path $dest))
    $source=Join-Path $src $rel
    switch($rel){
        'plugins\m2m.dll' {$source=$dll}
        'scripts\libs\interaction.lua' {$source="$root\Recovery\SteamVR\lua\interaction.lua"}
        'scripts\motion2mouse_world.lua' {$source="$root\Recovery\SteamVR\lua\motion2mouse_world.lua"}
        'plugins\motion2mouse_config.txt' {
            $config=[IO.File]::ReadAllText($source)
            $diag="[global]
diag_enabled=1
diag_ms=2000
diag_tracking=1
diag_projection=1
diag_input=1
diag_lua=1
diag_cpu=1
diag_explorer=1
diag_explore_ms=200
diag_detail=1"
            $config=$config -replace '(?m)^\[global\]\r?$',$diag -replace '(?m)^hud_list=1\r?$','hud_list=0'
            if($config -notmatch 'diag_enabled=1' -or $config -notmatch 'hud_list=0'){throw 'Config'}
            [IO.File]::WriteAllText($dest,$config)
        }
    }
    if($rel -ne 'plugins\motion2mouse_config.txt'){[IO.File]::Copy($source,$dest)}
}
if(!(Select-String -LiteralPath "$p\config.txt" -Pattern '^Frontend_RequestedRuntime=openvr_api\.dll$')){throw 'OpenVR'}
if((Get-ChildItem $p -File -Recurse -Filter *.dll).Count -ne 1){throw 'DLL-Anzahl'}
$manifest=@(Get-TreeManifest $p)
$changed=@(foreach($row in $manifest){
    $original=$ref | Where-Object Path -eq $row.Path
    if($row.SHA256 -ne $original.SHA256){$row.Path}
})
if(Compare-Object @('plugins\m2m.dll','plugins\motion2mouse_config.txt','scripts\libs\interaction.lua','scripts\motion2mouse_world.lua') $changed){throw 'Abweichung gegenüber Referenz'}
if($proof.SHA256 -ne (Get-FileHash "$p\plugins\m2m.dll").Hash){throw 'DLL abweichend'}
if($manifest.Count -ne 43){throw 'Dateianzahl'}
$manifest | Export-Csv "$out\Profil.csv" -NoTypeInformation
[IO.File]::Copy([IO.Path]::ChangeExtension($dll,'pdb'),"$out\m2m.pdb")
$proof=& "$PSScriptRoot\Validate.ps1" -SteamVR -Dll "$p\plugins\m2m.dll" -Pdb "$out\m2m.pdb"
$proof | ConvertTo-Json | Set-Content "$out\Build.json"
& "$PSScriptRoot\Test-SteamVR.ps1" -ScriptsPath "$p\scripts" | Out-Host
[IO.File]::Copy("$PSScriptRoot\Tree.ps1","$out\Tree.ps1")
$tool=[IO.File]::ReadAllText("$PSScriptRoot\SteamVR-Profile.ps1").Replace('__DLL__',$proof.SHA256).Replace('__MANIFEST__',(Get-FileHash "$out\Profil.csv").Hash)
[IO.File]::WriteAllText("$out\Test.ps1",$tool)
foreach($row in @('01-SteamVR-Start Start','02-Logs Logs','03-Rollback Rollback')){
    $name,$action=$row.Split(' ')
    $lines='@echo off',('"%ProgramFiles%\PowerShell\7\pwsh.exe" -NoProfile -File "%~dp0Test.ps1" '+$action),'if errorlevel 1 echo Vorgang abgebrochen. Meldung oben beachten.','pause'
    [IO.File]::WriteAllLines("$out\$name.cmd",$lines,[Text.Encoding]::ASCII)
}
[IO.File]::Copy("$root\Docs\STEAMVR-TEST.md","$out\LIESMICH.md")
& "$out\Test.ps1" Check
& "$out\Test.ps1" Probe
[IO.Compression.ZipFile]::CreateFromDirectory($out,"$out.zip")
$verify="$root\Work\Zip-$([guid]::NewGuid())"
[IO.Compression.ZipFile]::ExtractToDirectory("$out.zip",$verify)
Assert-Tree $verify (Get-TreeManifest $out)
Get-FileHash "$out.zip" | Format-List
Write-Host "Paket $out"
