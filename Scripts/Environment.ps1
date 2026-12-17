$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$vs=& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products Microsoft.VisualStudio.Product.Community -version '[18,19)' -property installationPath
if (!$vs) {throw 'VS Community 2026 fehlt'}
$dev=Join-Path $vs 'Common7\Tools\VsDevCmd.bat'
if (!$env:VSCMD_VER -or $env:VSCMD_ARG_TGT_ARCH -ne 'x64') {
    $lines=cmd.exe /d /c "call `"$dev`" -no_logo -arch=x64 -host_arch=x64 >nul && (set PATH & set INCLUDE & set LIB & set VSCMD_ & set VCINSTALLDIR & set VSINSTALLDIR & set WindowsSDK & set UniversalCRT & set UCRTVersion)"
    if ($LASTEXITCODE) {throw 'VsDevCmd fehlgeschlagen'}
    foreach($line in $lines) {
        if ($line -match '^([^=]+)=(.*)$' -and [Environment]::GetEnvironmentVariable($Matches[1]) -cne $Matches[2]) {
            [Environment]::SetEnvironmentVariable($Matches[1],$Matches[2],'Process')
        }
    }
}
$env:TEMP=$env:TMP=(New-Item -ItemType Directory -Force "$root\Work\tmp").FullName
$dumpbin=Join-Path $vs 'VC\Tools\MSVC\14.52.37025\bin\Hostx64\x64\dumpbin.exe'
$msbuild=Join-Path $vs 'MSBuild\Current\Bin\amd64\MSBuild.exe'

