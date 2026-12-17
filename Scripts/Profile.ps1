# PowerShell 7. Nur neue Zielordner, kein Schreibzugriff auf aktive Profile.
param(
    [Parameter(Mandatory)][ValidateSet('Backup','Stage','Rollback','Logs')][string]$Action,
    [string]$Backup,
    [string]$Profile="$env:APPDATA\UnrealVRMod\ManorLords-Win64-Shipping"
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$stamp=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$base=Join-Path $root 'Artifacts'
$dest=Join-Path $base "$Action-$stamp"
if((Test-Path $base) -and (Get-Item $base).LinkType){throw 'Kein verknüpfter Zielordner'}
New-Item -ItemType Directory -Path $dest | Out-Null
function Get-Manifest([string]$Dir){
    Get-ChildItem -LiteralPath $Dir -Force -Recurse -File | Sort-Object FullName | ForEach-Object {
        [pscustomobject]@{Path=[IO.Path]::GetRelativePath($Dir,$_.FullName);SHA256=(Get-FileHash -LiteralPath $_.FullName).Hash}
    }
}
function Copy-ProfileTree([string]$From,[string]$To,[bool]$Active){
    if((Get-Item -LiteralPath $From -Force).LinkType){throw "Verknüpfung: $From"}
    New-Item -ItemType Directory -Path $To | Out-Null
    foreach($item in Get-ChildItem -LiteralPath $From -Force){
        if($item.LinkType){throw "Verknüpfung: $item"}
        if($Active -and $item.PSIsContainer -and $item.Name -in 'sdkdump','cache'){continue}
        if($Active -and !$item.PSIsContainer -and $item.Extension -in '.dmp','.log','.sav'){continue}
        $target=Join-Path $To $item.Name
        if($item.PSIsContainer){Copy-ProfileTree $item.FullName $target $Active}
        else{
            [IO.File]::Copy($item.FullName,$target,$false)
            if((Get-FileHash -LiteralPath $item.FullName).Hash -ne (Get-FileHash -LiteralPath $target).Hash){throw "Kopie abweichend: $item"}
        }
    }
}
$tree=Join-Path $dest 'Profile'
switch($Action){
    'Backup' {
        if((Split-Path $Profile -Leaf) -ne 'ManorLords-Win64-Shipping'){throw 'Manor-Lords-Profil erwartet'}
        Copy-ProfileTree $Profile $tree $true
    }
    'Stage' {
        $zip="$root\Original\ManorLords-Win64-Shipping.zip"
        if((Get-FileHash $zip).Hash -ne 'B8743246D11FACD3D69A8E1FA1EFE5937E1CEF00EBF111EC19CD5CB4DD7B755B'){throw 'Referenzarchiv verändert'}
        $result=& "$PSScriptRoot\Validate.ps1" -Dll "$root\Work\Guarded\bin\m2m.dll"
        New-Item -ItemType Directory -Path $tree | Out-Null
        $z=[IO.Compression.ZipFile]::OpenRead($zip)
        try{
            foreach($e in $z.Entries){
                if(!$e.Name -or $e.FullName -eq 'plugins/m2m.dll'){continue}
                if($e.Name -match '\.(dll|exe|dllx|sav)$'){throw "Unerwartete Datei: $e"}
                $target=[IO.Path]::GetFullPath((Join-Path $tree $e.FullName))
                if(!$target.StartsWith($tree+'\')){throw 'Ungültiger ZIP-Pfad'}
                [IO.Directory]::CreateDirectory((Split-Path $target)) | Out-Null
                [IO.Compression.ZipFileExtensions]::ExtractToFile($e,$target,$false)
            }
        }finally{$z.Dispose()}
        [IO.File]::Copy($result.DLL,"$tree\plugins\m2m.dll",$false)
        [IO.File]::Copy("$root\Work\Guarded\bin\m2m.pdb","$dest\m2m.pdb",$false)
        if((Get-FileHash "$tree\plugins\m2m.dll").Hash -ne $result.SHA256){throw 'DLL beim Kopieren geändert'}
        $result | ConvertTo-Json | Set-Content "$dest\Validation.json"
        [IO.Compression.ZipFile]::CreateFromDirectory($tree,"$dest\ManorLords-Win64-Shipping.zip")
        Copy-Item "$root\Docs\TEST.md" $dest
    }
    'Rollback' {
        if(!$Backup){throw 'Backup-Verzeichnis angeben'}
        Copy-ProfileTree (Join-Path $Backup 'Profile') $tree $false
        $old=Import-Csv -LiteralPath (Join-Path $Backup 'Manifest.csv')
        if(Compare-Object $old @(Get-Manifest $tree) -Property Path,SHA256){throw 'Rollback-Prüfung fehlgeschlagen'}
    }
    'Logs' {
        foreach($file in Get-ChildItem -LiteralPath $Profile -File | Where-Object Name -Match '^(log\.txt|.*\.log)$'){
            if(!$file.LinkType){[IO.File]::Copy($file.FullName,(Join-Path $dest $file.Name),$false)}
        }
        if(!(Get-ChildItem $dest -File)){throw 'Keine Profil-Logs'}
        return $dest
    }
}
Get-Manifest $tree | Export-Csv "$dest\Manifest.csv" -NoTypeInformation -Encoding utf8BOM
$dest



