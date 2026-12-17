$ErrorActionPreference='Stop'
. "$PSScriptRoot\Tree.ps1"
$root=Split-Path $PSScriptRoot
$phase="$root\Artifacts\SteamVR-Phase2"
$ref=Import-Csv "$root\Docs\Data\SteamVR-Confirmed.csv" -Delimiter ';'
$source="$phase\Bestaetigt"
Assert-Tree $source $ref
$build=& "$PSScriptRoot\Build-SteamVR.ps1" | Where-Object SHA256
if(!$build){throw 'Kein Buildnachweis'}
$id=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$work=(New-Item -ItemType Directory -Path "$root\Work\NativeTarget-8-$id").FullName
$p=(New-Item -ItemType Directory -Path "$work\Profil").FullName
$bundle=(New-Item -ItemType Directory -Path "$work\Export").FullName
foreach($row in $ref){
    $rel=$row.Path
    if($rel -eq 'log.txt'){continue}
    $dest="$p\$rel"
    [void][IO.Directory]::CreateDirectory((Split-Path $dest))
    switch($rel){
        'cvars_data.txt' {
            $lines=Get-Content -LiteralPath "$source\$rel"
            $lines|Where-Object {$_ -notmatch '^Engine_r\.AllowOcclusionQueries='}|Set-Content -LiteralPath $dest -Encoding utf8NoBOM
        }
        'plugins\m2m.dll' {[IO.File]::Copy($build.DLL,$dest)}
        'scripts\libs\interaction.lua' {[IO.File]::Copy("$root\Recovery\SteamVR\lua\interaction.lua",$dest)}
        'scripts\motion2mouse_world.lua' {[IO.File]::Copy("$root\Recovery\SteamVR\lua\motion2mouse_world.lua",$dest)}
        'plugins\motion2mouse_config.txt' {
            $config=[IO.File]::ReadAllText("$source\$rel")
            $options="[global]
native_target=1
nt5_selection=probe
nt5_hover=probe
nt8_arcs=0
nt8_icons=0
nt8_face=1
nt8_size=1
nt8_height=100
nt8_name=1
nt8_activity=1
nt8_workplace=1
nt8_status=1
nt8_font=60
nt8_color=FFFFFF
nt8_shadow=1
nt71_names=0
nt71_size=1
nt71_lift=220
nt5_free=0
nt5_mixed=0
nt5_pitch=0
ml_guard=1
ml_swap_buttons=0
diag_enabled=1
diag_ray=1
diag_ms=2000
diag_tracking=1
diag_projection=1
diag_input=1
diag_lua=1
diag_cpu=1
diag_explorer=1
diag_explore_ms=200
diag_detail=1"
            $config=$config -replace '(?m)^\[global\]\r?$',$options -replace '(?m)^hud_list=1\r?$','hud_list=0' -replace '(?m)^ui_hand_mode=gaze\r?$','ui_hand_mode=hand'
            # Keep NT2's runtime default if the GUI later omits false keys.
            $config=$config.Replace('[game:ManorLords-Win64-Shipping]',"[game:ManorLords-Win64-Shipping]`nui_click_close=0")
            [IO.File]::WriteAllText($dest,$config)
        }
        'scripts\motion2mouse_gui.lua' {
            $ui=[IO.File]::ReadAllText("$source\$rel")
            $choice='    ui_combo("Mode", "ui_hand_mode", "gaze", { "gaze", "view", "hand" })'
            if(!$ui.Contains($choice)){throw 'Panel-GUI abweichend'}
            $buttons=@"
    local function spatial(op)
        cfg.spatial_action=op
        fire("cmd_spatial")
    end
    imgui.text("NT8 panel: "..tostring(cfg.ui_hand_mode or "hand").." - change while closed")
    if imgui.button("NT8 Gaze + Save") then cfg.ui_hand_mode="gaze" spatial("release") end
    imgui.same_line()
    if imgui.button("NT8 Hand + Save") then cfg.ui_hand_mode="hand" cfg.nt5_free=false spatial("release") end
    imgui.same_line()
    if imgui.button("NT8 Free + Save") then cfg.ui_hand_mode="hand" cfg.nt5_free=true spatial("release") end
    imgui.text("Free: "..tostring(cfg.nt5_free==true).." / Outside: "..tostring(cfg.nt5_mixed==true))
    imgui.text("NT8 - read-only HUD probes, no replacement graphics")
    local function probe(title,key)
        imgui.text(title..": "..tostring(cfg[key]==true))
        if imgui.button(title.." ON") then cfg[key]=true save_cfg() end
        imgui.same_line()
        if imgui.button(title.." OFF") then cfg[key]=false save_cfg() end
    end
    probe("Assignment Arcs","nt8_arcs")
    probe("Floating Icons","nt8_icons")
    imgui.text("Preview settings saved for future verified anchors")
    ui_sliderf("Floating Icon Size","nt8_size",1,0.25,3)
    ui_sliderf("Floating Icon Height","nt8_height",100,0,1500)
    ui_check("Floating Icon Face Player","nt8_face",true)
    imgui.text("Resident Tooltips: "..tostring(cfg.nt71_names==true))
    if imgui.button("Resident Tooltips ON") then cfg.nt71_names=true save_cfg() end
    imgui.same_line()
    if imgui.button("Resident Tooltips OFF") then cfg.nt71_names=false save_cfg() end
    ui_check("Show Name","nt8_name",true)
    ui_check("Show Activity","nt8_activity",true)
    ui_check("Show Workplace","nt8_workplace",true)
    ui_check("Show Status","nt8_status",true)
    ui_slideri("Font Size (%)","nt8_font",60,30,150)
    ui_input("Font Color (RRGGBB)","nt8_color","FFFFFF")
    ui_check("Text Shadow","nt8_shadow",true)
    ui_sliderf("Tooltip Height","nt71_lift",220,0,600)
    if imgui.button("Save NT8") then save_cfg() end
    if imgui.button("Outside ON") then cfg.nt5_mixed=true save_cfg() end
    imgui.same_line()
    if imgui.button("Outside OFF") then cfg.nt5_mixed=false save_cfg() end
    if imgui.button("NT8 View + Save") then cfg.ui_hand_mode="view" spatial("release") end
    if imgui.button("Spatial: Pin open panel") then spatial("pin") end
    imgui.same_line()
    if imgui.button("Face me") then cfg.ui_hand_mode="gaze" spatial("face") end
    if imgui.button("Release to Gaze") then cfg.ui_hand_mode="gaze" spatial("release") end
"@
            [IO.File]::WriteAllText($dest,$ui.Replace($choice,$buttons))
        }
        'data\interaction_config_dev.json' {
            $interaction=Get-Content "$source\$rel" -Raw | ConvertFrom-Json -AsHashtable
            # intToHexString reads the red byte first, #3CEBFFFF.
            $interaction.laserColor=4294961980L
            [IO.File]::WriteAllText($dest,($interaction|ConvertTo-Json -Depth 20))
        }
        'data\motion2mouse_gui.json' {
            $gui=Get-Content "$source\$rel" -Raw | ConvertFrom-Json -AsHashtable
            $gui.cmd_spatial=0
            $gui.ui_hand_mode='hand'
            $gui.bind_trigger_r='lmb'
            $gui.bind_grip_r='rmb'
            $gui.ui_click_close=$false
            $gui.popup_x_closes=$true
            $gui.slate_align='upright'
            $gui.ground_rect_source='trigger'
            $gui.overlay_source='grip'
            [IO.File]::WriteAllText($dest,($gui|ConvertTo-Json -Depth 20))
        }
        default{[IO.File]::Copy("$source\$rel",$dest)}
    }
}
[IO.File]::Copy("$root\Recovery\SteamVR\lua\m2m_ray.lua","$p\scripts\libs\m2m_ray.lua")
[IO.File]::Copy("$root\Recovery\SteamVR\lua\m2m_target.lua","$p\scripts\libs\m2m_target.lua")
[IO.File]::Copy("$root\Recovery\SteamVR\lua\m2m_identity.lua","$p\scripts\libs\m2m_identity.lua")
if((Get-Content "$p\data\interaction_config_dev.json" -Raw|ConvertFrom-Json).laserColor -ne 4294961980L){throw 'Laserfarbe'}
if(Select-String -LiteralPath "$p\cvars_data.txt" -SimpleMatch 'AllowOcclusionQueries'){throw 'CVar'}
$manifest=@(Get-TreeManifest $p)
$changed=@(foreach($row in $manifest){
    $original=$ref|Where-Object Path -eq $row.Path
    if($row.SHA256 -ne $original.SHA256){$row.Path}
})
if(Compare-Object @('scripts\motion2mouse_gui.lua','data\interaction_config_dev.json','scripts\libs\m2m_identity.lua','data\motion2mouse_gui.json','plugins\m2m.dll','plugins\motion2mouse_config.txt','scripts\libs\interaction.lua','scripts\motion2mouse_world.lua','scripts\libs\m2m_ray.lua','scripts\libs\m2m_target.lua','cvars_data.txt') $changed){throw 'Unerwartete Profilabweichung'}
if($manifest.Count -ne 46 -or ($manifest|Where-Object Path -match '\.dll$').Count -ne 1){throw 'Profilumfang'}
foreach($line in 'native_target=1','nt5_selection=probe','nt5_hover=probe','nt5_mixed=0','nt5_free=0','ml_guard=1','ml_swap_buttons=0','ui_hand_mode=hand','diag_enabled=1','diag_ray=1','hud_list=0','world_engine=1'){
    if(!(Select-String -LiteralPath "$p\plugins\motion2mouse_config.txt" -Pattern "^$line$")){throw $line}
}
if(!(Select-String -LiteralPath "$p\config.txt" -Pattern '^Frontend_RequestedRuntime=openvr_api\.dll$')){throw 'OpenVR fehlt'}
if((Get-Content "$p\data\motion2mouse_gui.json" -Raw|ConvertFrom-Json).ui_hand_mode -ne 'hand'){throw 'GUI'}
$layout=Get-Content "$p\data\motion2mouse_gui.json" -Raw|ConvertFrom-Json
if($layout.ui_click_close -ne $false -or $layout.bind_trigger_r -ne 'lmb' -or $layout.bind_grip_r -ne 'rmb' -or
   $layout.ground_rect_source -ne 'trigger' -or $layout.overlay_source -ne 'grip'){throw 'NT2-Belegung'}
& "$PSScriptRoot\Test-SteamVR.ps1" -ScriptsPath "$p\scripts" | Out-Host
$manifest|Export-Csv "$bundle\Profil.csv" -NoTypeInformation
[IO.File]::Copy([IO.Path]::ChangeExtension($build.DLL,'pdb'),"$bundle\m2m.pdb")
$zip="$bundle\ManorLords-Win64-Shipping.zip"
[IO.Compression.ZipFile]::CreateFromDirectory($p,$zip)
[IO.Compression.ZipFile]::ExtractToDirectory($zip,"$work\Check")
Assert-Tree "$work\Check" $manifest
$proof=& "$PSScriptRoot\Validate.ps1" -SteamVR -Dll "$work\Check\plugins\m2m.dll" -Pdb "$bundle\m2m.pdb"
if($proof.SHA256 -ne $build.SHA256){throw 'DLL stimmt nicht überein'}
$proof.DLL='plugins\m2m.dll'
$proof|Add-Member NoteProperty ZipSHA256 (Get-FileHash $zip).Hash
Copy-Item -LiteralPath "$PSScriptRoot\DeveloperTools-OFF" -Destination "$bundle\DeveloperTools-OFF" -Recurse
$proof|Add-Member NoteProperty DevSHA256 (Get-FileHash "$bundle\DeveloperTools-OFF\ML_Probe.lua").Hash
$proof|ConvertTo-Json|Set-Content "$bundle\Build.json"
foreach($file in 'Tree.ps1','TestSlot.ps1','Measure-SteamVR.ps1','Tabletop-Session.ps1'){
    [IO.File]::Copy("$PSScriptRoot\$file","$bundle\$file")
}
foreach($action in 'Teststart','Logs'){
    $lines='@echo off',('"%ProgramFiles%\PowerShell\7\pwsh.exe" -NoProfile -File "%~dp0Tabletop-Session.ps1" '+$action),'if errorlevel 1 echo Vorgang abgebrochen. Meldung oben beachten.','pause'
    [IO.File]::WriteAllLines("$bundle\$action.cmd",$lines,[Text.Encoding]::ASCII)
}
[IO.File]::Copy("$root\Docs\TARGETING-TEST.md","$bundle\LIESMICH.md")
$out="$phase\NativeTarget-8-$id"
Copy-Item -LiteralPath $bundle -Destination $out -Recurse
Assert-Tree $out (Get-TreeManifest $bundle)
& "$out\Tabletop-Session.ps1" Check
Write-Host "Fertig. In UEVR nur diese ZIP manuell importieren"
Write-Host "$out\ManorLords-Win64-Shipping.zip"
$proof|Format-List SHA256,ZipSHA256
