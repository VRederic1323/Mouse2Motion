# Generate an isolated variant from the unmodified historical sources.
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$dst="$root\Work\Guarded"
New-Item -ItemType Directory -Force "$dst\src","$dst\include\uevr" | Out-Null
Copy-Item "$root\Recovery\include\uevr\*" "$dst\include\uevr"
Copy-Item "$root\Recovery\src\*.h","$root\Recovery\Guarded.hpp" "$dst\src"
$project=[IO.File]::ReadAllText("$root\Recovery\M2M.vcxproj").Replace('..\Work\','')
[IO.File]::WriteAllText("$dst\M2M.vcxproj",$project)
$count=0
foreach($file in Get-ChildItem "$root\Recovery\src\*.cpp"){
    $src=[IO.File]::ReadAllText($file.FullName)
    $pattern='(\w+)->get_property<(API::UObject\*|uint8_t)>\('
    $count+=[regex]::Matches($src,$pattern).Count
    $src=$src -creplace $pattern,'read_optional<$2>($1, '
    $src=$src.Replace('#include "Motion2Mouse.h"',('#include "Motion2Mouse.h"'+[Environment]::NewLine+'#include "Guarded.hpp"'))
    $src=$src.Replace('    install_paks_from_profile();','    // Automatic asset installation disabled for the isolated test.')
    if($src -match '->get_property<|^\s*install_paks_from_profile\(\);' -or $src.Contains([char]0xfffd)){throw "Quellstand prüfen: $file"}
    [IO.File]::WriteAllText("$dst\src\$($file.Name)",$src)
}
if($count -ne 26 -or (Select-String -Path "$dst\src\*.cpp" -Pattern '^\s*install_paks_from_profile\(\);')){throw 'Unerwarteter Recovery-Stand'}

