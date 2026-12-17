. "$PSScriptRoot\Environment.ps1"
& $msbuild "$root\Recovery\SteamVR\M2M.vcxproj" /m /nologo /v:minimal /t:Rebuild /p:Platform=x64 /p:Configuration=Release
if($LASTEXITCODE){throw 'SteamVR Rebuild fehlgeschlagen'}
& "$PSScriptRoot\Validate.ps1" -SteamVR -Dll "$root\Work\SteamVR\bin\m2m.dll"
