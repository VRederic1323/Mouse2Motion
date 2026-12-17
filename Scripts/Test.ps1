param([switch]$Rebuild)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
if($Rebuild){
    $first=& "$PSScriptRoot\Build.ps1" -Clean -Guarded | Where-Object SHA256
    $second=& "$PSScriptRoot\Build.ps1" -Clean -Guarded | Where-Object SHA256
    if(!$first -or !$second -or $first.SHA256 -ne $second.SHA256){throw 'Build nicht reproduzierbar'}
    "Clean x2: $($second.SHA256)"
}
$negative=$false
try{& "$PSScriptRoot\Validate.ps1" -Dll "$root\Work\Guarded\bin\m2m.dll" -Pdb "$root\Original\m2m3.pdb"}catch{
    if($_.Exception.Message -like 'PDB passt nicht*'){$negative=$true}else{throw}
}
if(!$negative){throw 'Fremde PDB akzeptiert'}
$stage=& "$PSScriptRoot\Profile.ps1" Stage
$z=[IO.Compression.ZipFile]::OpenRead("$stage\ManorLords-Win64-Shipping.zip")
$ref=[IO.Compression.ZipFile]::OpenRead("$root\Original\ManorLords-Win64-Shipping.zip")
function Get-EntryHash($e){
    $stream=$e.Open()
    try{[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($stream))}finally{$stream.Dispose()}
}
try{
    if(Compare-Object @($z.Entries.FullName) @($ref.Entries.FullName -replace '\\','/')){throw 'Paketstruktur weicht ab'}
    foreach($e in $ref.Entries){
        $actual=Get-EntryHash $z.GetEntry($e.FullName.Replace('\','/'))
        if($e.FullName -eq 'plugins/m2m.dll'){
            if($actual -ne (Get-FileHash "$root\Work\Guarded\bin\m2m.dll").Hash){throw 'Falsche Test-DLL'}
        }elseif($actual -ne (Get-EntryHash $e)){throw "Abweichung: $($e.FullName)"}
    }
    "Paket: $($z.Entries.Count) Einträge geprüft"
}finally{$ref.Dispose();$z.Dispose()}
& "$PSScriptRoot\Validate.ps1" -Dll "$stage\Profile\plugins\m2m.dll" -Pdb "$stage\m2m.pdb"
"Teststand: $stage"


