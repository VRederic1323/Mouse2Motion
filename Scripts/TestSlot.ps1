function Copy-IsolatedSlot([string]$Source,[string]$TestUser){
    $slot=Get-Item -LiteralPath $Source -Force
    if($slot.PSIsContainer -or $slot.FullName -notmatch '^D:\\Motion2Mouse\\Artifacts\\SteamVR-Phase2\\[^\\]+\\Run-\d{8}-\d{6}-\d{3}\\TestUser\\Saved\\SaveGames\\[^\\:]+\.sav$' -or
       $slot.BaseName -match '(_descr|^menu|^rtsSettings)$'){throw 'Nur Hauptdatei eines isolierten Testslots erlaubt'}
    for($dir=$slot.Directory;$dir;$dir=$dir.Parent){
        if($dir.Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Verknüpfung im Quellpfad'}
    }
    $base=$slot.BaseName
    $pair=Get-Item -LiteralPath (Join-Path $slot.DirectoryName ($base+'_descr.sav')) -Force
    $files=@($slot,$pair)+@(Get-ChildItem -LiteralPath $slot.DirectoryName -File -Force | Where-Object Name -Match ('^'+[regex]::Escape($base)+'(_coat_\d+)?\.png$'))
    if($files|Where-Object {$_.PSIsContainer -or $_.LinkType -or ($_.Attributes -band [IO.FileAttributes]::ReparsePoint)}){throw 'Ungültige Slotdatei'}
    if(Test-Path -LiteralPath "$TestUser\Saved"){throw 'Nur in neuen TestUser kopieren'}
    $dest=New-Item -ItemType Directory -Path "$TestUser\Saved\SaveGames"
    foreach($f in $files){
        $path=Join-Path $dest.FullName $f.Name
        [IO.File]::Copy($f.FullName,$path,$false)
        if((Get-FileHash -LiteralPath $f.FullName).Hash -ne (Get-FileHash -LiteralPath $path).Hash){throw 'Slotkopie fehlerhaft'}
    }
    Write-Host "Isolierte Slotkopie $base mit $($files.Count) Dateien"
}
