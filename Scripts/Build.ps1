param([switch]$Clean,[switch]$Guarded)
. "$PSScriptRoot\Environment.ps1"
$target=if($Clean){'Rebuild'}else{'Build'}
$project="$root\Recovery\M2M.vcxproj"
$bin="$root\Work\bin"
if($Guarded){
    & "$PSScriptRoot\Guarded.ps1"
    $project="$root\Work\Guarded\M2M.vcxproj"
    $bin="$root\Work\Guarded\bin"
}
& $msbuild $project /m /nologo /v:minimal "/t:$target" /p:Platform=x64 /p:Configuration=Release
if($LASTEXITCODE){throw 'Build fehlgeschlagen'}
& "$PSScriptRoot\Validate.ps1" -Dll "$bin\m2m.dll"

