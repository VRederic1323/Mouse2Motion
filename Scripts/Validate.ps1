param([string]$Dll="$PSScriptRoot\..\Work\bin\m2m.dll",[string]$Pdb,[switch]$SteamVR)
. "$PSScriptRoot\Environment.ps1"
$Dll=(Resolve-Path -LiteralPath $Dll).Path
if(!$Pdb){$Pdb=[IO.Path]::ChangeExtension($Dll,'pdb')}
$report=& $dumpbin /nologo /headers /exports /dependents $Dll
if($LASTEXITCODE -or !($report -match '8664 machine') -or !($report -match 'File Type: DLL')){throw 'Keine x64-DLL'}
$exports=@{}
foreach($line in $report){
    if($line -match '^\s+\d+\s+\w+\s+([0-9A-F]{8})\s+(\S+)'){$exports[$Matches[2]]=$Matches[1]}
}
if(($exports.Keys | Sort-Object) -join ',' -ne 'create_plugin,uevr_plugin_initialize,uevr_plugin_required_version'){throw "Exporte: $($exports.Keys)"}
$deps=@($report | Where-Object {$_ -match '^\s+[\w.-]+\.dll\s*$'} | ForEach-Object {$_.Trim()})
# SteamVR only: GDI resident text.
if(!$deps.Count -or ($deps | Where-Object {!($SteamVR -and $_ -ieq 'GDI32.dll') -and $_ -notmatch '^(KERNEL32|USER32|MSVCP140|VCRUNTIME140(_1)?|api-ms-win-crt-[a-z]+-l1-1-0)\.dll$'})){throw "Importprüfung: $deps"}
foreach($lib in $deps){if($lib -notlike 'api-*' -and !(Test-Path "$env:SystemRoot\System32\$lib")){throw "Fehlt in System32: $lib"}}
if(!(($report -join "\n") -match '([0-9a-f]+) image base')){throw 'Image base fehlt'}
$addr=[Convert]::ToInt64($Matches[1],16)+[Convert]::ToInt64($exports.uevr_plugin_required_version,16)
$asm=& $dumpbin /nologo /disasm ('/range:0x{0:X},0x{1:X}' -f $addr,($addr+14)) $Dll
if(!(($asm -join ' ') -match 'C7 01 02 00 00 00 .*48 C7 41 04 27 00 .*00 00 .*C3')){throw 'Versionsfunktion prüfen, erwartetes MSVC-Muster 2.39.0 fehlt'}
if(!(($report -join "\n") -match 'RSDS, \{([^}]+)\}, (\d+),')){throw 'RSDS fehlt'}
$guid=[guid]$Matches[1]; $age=[int]$Matches[2]
# MSF 7.0: Streamverzeichnis aus Blockliste, Stream 1 enthält GUID und Age.
$b=[IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $Pdb).Path)
function Read-U32($bytes,$pos){[BitConverter]::ToUInt32($bytes,$pos)}
$block=Read-U32 $b 32
$size=Read-U32 $b 44
$map=(Read-U32 $b 52)*$block
if($block -ne 4096 -or $size -gt 4MB){throw 'Unerwartetes PDB-Format'}
$dir=[byte[]]::new($size)
for($i=0;$i -lt $size;$i+=$block){
    $offset=(Read-U32 $b ($map+4*($i/$block)))*$block
    [array]::Copy($b,$offset,$dir,$i,[Math]::Min([int]$block,[int]($size-$i)))
}
$first=Read-U32 $dir 4
$skip=if($first -eq [uint32]::MaxValue){0}else{[math]::Ceiling($first/$block)}
$info=(Read-U32 $dir (4*(1+(Read-U32 $dir 0)+$skip)))*$block
if((Read-U32 $b ($info+8)) -ne $age -or [guid]::new([byte[]]$b[($info+12)..($info+27)]) -ne $guid){throw 'PDB passt nicht zur DLL'}
[pscustomobject]@{DLL=$Dll;SHA256=(Get-FileHash -LiteralPath $Dll).Hash;Arch='x64';API='2.39.0';GUID=$guid;Age=$age;Exports=($exports.Keys -join ',');Dependencies=($deps -join ',')}
