function Get-TreeManifest([string]$Path) {
    $items=Get-ChildItem -LiteralPath $Path -Recurse -Force
    if((Get-Item -LiteralPath $Path -Force).LinkType -or ($items | Where-Object LinkType)){throw "Verknüpfungen in $Path"}
    foreach($f in $items | Where-Object {!$_.PSIsContainer} | Sort-Object FullName){
        [pscustomobject]@{Path=[IO.Path]::GetRelativePath($Path,$f.FullName);SHA256=(Get-FileHash -LiteralPath $f.FullName).Hash;Bytes=$f.Length;UTC=$f.LastWriteTimeUtc.ToString('o')}
    }
}
function Assert-Tree([string]$Path,$Manifest) {
    $actual=@(Get-TreeManifest $Path)
    if(Compare-Object @($Manifest) $actual -Property Path,SHA256){throw "Prüfsumme oder Dateiliste abweichend: $Path"}
    Write-Host "Geprüft $Path ($($actual.Count) Dateien)"
}
function Copy-Snapshot([string]$From,[string]$To){
    if(Test-Path -LiteralPath $To){throw "Ziel existiert: $To"}
    $before=@(Get-TreeManifest $From)
    Copy-Item -LiteralPath $From -Destination $To -Recurse -Force
    Assert-Tree $To $before
    $before | Export-Csv -NoTypeInformation -Encoding utf8BOM -LiteralPath "$To.csv"
}

