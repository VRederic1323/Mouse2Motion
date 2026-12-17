# Optional historical comparison, isolated outputs. Uses the locally inventoried sources.
. "$PSScriptRoot\Environment.ps1"
$variants=[ordered]@{v42='v42';v43='m2m_v43';v432='m2m_v432';v44='m2m_v44\m2m';v45='m2m_v45\m2m';v46='m2m_v46_tempest_fix\m2m';v49='archiv';July='m2m\m2m'}
foreach($id in $variants.Keys){
    $path="$root\Work\$id"
    New-Item -ItemType Directory -Force "$path\src" | Out-Null
    Copy-Item "$root\Recovery\include" $path -Recurse -Force
    Copy-Item "$root\Recovery\src\pch.h","$root\Recovery\src\framework.h" "$path\src"
    $s=if($id -eq 'v49'){"$root\Bericht\Test\Archiv"}else{"D:\deskjuli\m2m\"+$variants[$id]}
    Copy-Item "$s\*.cpp","$s\Motion2Mouse.h" "$path\src"
    (Get-Content -Raw "$root\Recovery\M2M.vcxproj").Replace('..\Work\','') | Set-Content "$path\M2M.vcxproj"
    & $msbuild "$path\M2M.vcxproj" /t:Rebuild /p:Platform=x64 /p:Configuration=Release /v:minimal > "$path\build.log"
    Write-Output "$id $LASTEXITCODE"
}
