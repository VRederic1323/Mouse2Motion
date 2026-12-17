--Interaction component and laser pointer inspired by Gwizdek

local uevrUtils = require("libs/uevr_utils")
local configui = require("libs/configui")
local controllers = require("libs/controllers")
-- local ui = require("libs/ui")

local M = {}

M.InteractionType = {
    None = 1,
    Mesh = 2,
    Widget = 3,
    MeshAndWidget = 4
}

local interactionType = M.InteractionType.Mesh
local interactionAttachment = Handed.Right
local showInteractionLaser = true
local interactionLocationOffset = uevrUtils.vector(0,0,0)
local interactionRotationOffset = uevrUtils.rotator(0,0,0)

local meshTraceChannel = 0
local meshInteractionDistance = 8000
local meshEnableHitTesting = true

local widgetTraceChannel = 1
local widgetInteractionDistance = 300
local widgetEnableHitTesting = true
local interactionSource = EWidgetInteractionSource.World
local pointerIndex = 1
local virtualUserIndex = 99

local laserLengthOffset = 0
local interactionDepthOffset = 0
local interactionZOffset = 0
local laserColor = "#0000FFFF"

---@class widgetInteractionComponent
---@field [any] any
local widgetInteractionComponent = nil
local sampleRay, missing = false, {}
local function writeComponent(c, key, value) c[key] = value end
local function optional(c, key, value)
    if c ~= nil and not missing[key] and not pcall(writeComponent,c,key,value) then
        missing[key] = true
    end
end
local function xyz(v)
    return string.format("%.2f,%.2f,%.2f",v.X,v.Y,v.Z)
end
local function reportRay(source,from,to,hit,result)
    sampleRay = false
    uevr.params.functions.log_info("[M2M2] ray "..source.." from="..xyz(from).." to="..xyz(to).." location="..(hit and xyz(result.Location) or "miss"))
end
pcall(function()
    uevr.sdk.callbacks.on_lua_event(function(name)
        if name ~= "m2m2.sample" then return end
        local absent = {}
        for k in pairs(missing) do absent[#absent+1]=k end
        uevr.params.functions.log_info("[M2M2] lua interaction previousRayPending="..tostring(sampleRay).." unavailable="..table.concat(absent,","))
        sampleRay=true
    end)
end)
local laserComponent = nil
local trackerComponent = nil

local currentLogLevel = LogLevel.Error
function M.setLogLevel(val)
	currentLogLevel = val
end
function M.print(text, logLevel)
	if logLevel == nil then logLevel = LogLevel.Debug end
	if logLevel <= currentLogLevel then
		uevrUtils.print("[interaction] " .. text, logLevel)
	end
end

local configWidgets = spliceableInlineArray{
}

local developerWidgets = spliceableInlineArray{
	{
		widgetType = "tree_node",
		id = "uevr_interaction",
		initialOpen = true,
		label = "Interaction Configuration"
	},
		{
			widgetType = "combo",
			id = "interactionType",
			label = "Interaction Type",
			selections = {"None", "Mesh", "Widget", "Mesh and Widget"},
			initialValue = interactionType,
		},
        { widgetType = "begin_group", id = "interaction_settings", isHidden = false },
            {
                widgetType = "combo",
                id = "interactionAttachment",
                label = "Attach To",
                selections = {"Left Hand", "Right Hand", "Head"},
                initialValue = interactionAttachment + 1,
            },
			{
				widgetType = "drag_float3",
				id = "interactionLocationOffset",
				label = "Location",
				speed = .1,
				range = {-50, 50},
				initialValue = {interactionLocationOffset.X, interactionLocationOffset.Y, interactionLocationOffset.Z}
			},
			{
				widgetType = "drag_float3",
				id = "interactionRotationOffset",
				label = "Rotation",
				speed = .1,
				range = {-180, 180},
				initialValue = {interactionRotationOffset.Pitch, interactionRotationOffset.Yaw, interactionRotationOffset.Roll}
			},
        { widgetType = "end_group", },
	    { widgetType = "begin_group", id = "mesh_interaction", isHidden = false }, { widgetType = "new_line" }, { widgetType = "indent", width = 5 }, { widgetType = "text", label = "Mesh Interaction" }, { widgetType = "begin_rect", },
            {
                widgetType = "slider_int",
                id = "meshInteractionDistance",
                label = "Interaction Distance",
                speed = 1.0,
                range = {1, 10000},
                initialValue = meshInteractionDistance
            },
            {
                widgetType = "checkbox",
                id = "meshEnableHitTesting",
                label = "Enable Hit Testing",
                initialValue = meshEnableHitTesting
            },
            {
                widgetType = "slider_int",
                id = "meshTraceChannel",
                label = "Trace Channel",
                speed = 1.0,
                range = {0, 100},
                initialValue = meshTraceChannel
            },
        { widgetType = "end_rect", additionalSize = 12, rounding = 5 }, { widgetType = "unindent", width = 5 }, { widgetType = "end_group", },	
	    { widgetType = "begin_group", id = "widget_interaction", isHidden = false }, { widgetType = "new_line" }, { widgetType = "indent", width = 5 }, { widgetType = "text", label = "Widget Interaction" }, { widgetType = "begin_rect", },
            {
                widgetType = "combo",
                id = "interactionSource",
                label = "Interaction Source",
                selections = {"World", "Mouse", "CenterScreen", "Custom"},
                initialValue = interactionSource + 1,
            },
            {
                widgetType = "slider_int",
                id = "pointerIndex",
                label = "Pointer Index",
                speed = 1.0,
                range = {1, 100},
                initialValue = pointerIndex
            },
            {
                widgetType = "slider_int",
                id = "widgetInteractionDistance",
                label = "Interaction Distance",
                speed = 1.0,
                range = {1, 10000},
                initialValue = widgetInteractionDistance
            },
            {
                widgetType = "checkbox",
                id = "widgetEnableHitTesting",
                label = "Enable Hit Testing",
                initialValue = widgetEnableHitTesting
            },
            {
                widgetType = "slider_int",
                id = "widgetTraceChannel",
                label = "Trace Channel",
                speed = 1.0,
                range = {0, 100},
                initialValue = widgetTraceChannel
            },
            {
                widgetType = "slider_float",
                id = "interactionDepthOffset",
                label = "Interaction Depth Offset",
                speed = 1.0,
                range = {-50, 50},
                initialValue = interactionDepthOffset
            },
            {
                widgetType = "slider_float",
                id = "interactionZOffset",
                label = "Interaction Z Offset",
                speed = 1.0,
                range = {-20, 20},
                initialValue = interactionZOffset
            },
		{ widgetType = "end_rect", additionalSize = 12, rounding = 5 }, { widgetType = "unindent", width = 5 }, { widgetType = "end_group", },	
	    { widgetType = "begin_group", id = "interaction_laser", isHidden = false }, { widgetType = "new_line" }, { widgetType = "indent", width = 5 }, { widgetType = "text", label = "Laser" }, { widgetType = "begin_rect", },
            {
                widgetType = "checkbox",
                id = "showInteractionLaser",
                label = "Show Laser",
                initialValue = showInteractionLaser
            },
            {
                widgetType = "slider_float",
                id = "laserLengthOffset",
                label = "Laser Length Offset",
                speed = 1.0,
                range = {-200, 200},
                initialValue = laserLengthOffset
            },
		    { widgetType = "new_line" },
            {
                widgetType = "color_picker",
                id = "laserColor",
                label = "Laser Color",
                initialValue = laserColor
            },
		{ widgetType = "end_rect", additionalSize = 12, rounding = 5 }, { widgetType = "unindent", width = 5 }, { widgetType = "end_group", },
	{
		widgetType = "tree_pop"
	},
}

local function createLaserComponent()
    if laserComponent == nil then
        laserComponent = uevrUtils.create_component_of_class("Class /Script/Engine.CapsuleComponent")
        if laserComponent ~= nil then
            laserComponent:SetCapsuleSize(0.1, 0, true)
            laserComponent:SetVisibility(true, true)
            laserComponent:SetHiddenInGame(false, false)
            laserComponent.bAutoActivate = true
            laserComponent:SetGenerateOverlapEvents(false)
            laserComponent:SetCollisionEnabled(ECollisionEnabled.NoCollision)
            laserComponent:SetRenderInMainPass(true)
            laserComponent.bRenderInDepthPass = true
            laserComponent.ShapeColor = uevrUtils.hexToColor(laserColor)

            laserComponent:SetRenderCustomDepth(true)
            laserComponent:SetCustomDepthStencilValue(100)
            laserComponent:SetCustomDepthStencilWriteMask(ERendererStencilMask.ERSM_255)
            --uevrUtils.set_component_relative_rotation(component, uevrUtils.rotator(0, 0, 90))
        end
    end
    return laserComponent
end

local function destroyLaserComponent()
    if laserComponent ~= nil then
        uevrUtils.destroyComponent(laserComponent, true, true)
        laserComponent = nil
    end
end

local function createWidgetInteractionComponent(useTerminator)
    local component = uevrUtils.create_component_of_class("Class /Script/UMG.WidgetInteractionComponent")
    if component == nil then return nil end
    missing = {}
    if useTerminator then
        trackerComponent = uevrUtils.createStaticMeshComponent("StaticMesh /Engine/EngineMeshes/Sphere.Sphere")
        uevrUtils.set_component_relative_transform(trackerComponent, nil, nil, {X=0.003, Y=0.003, Z=0.003})
    end

    widgetInteractionComponent = component
    return component
end

local function destroyWidgetInteractionComponent()
    if widgetInteractionComponent ~= nil then
        uevrUtils.destroyComponent(widgetInteractionComponent, true, true)
        widgetInteractionComponent = nil
    end
    if trackerComponent ~= nil then
        uevrUtils.destroyComponent(trackerComponent, true, true)
        trackerComponent = nil
    end
end

function M.exists()
    return widgetInteractionComponent ~= nil
end

function M.init(isDeveloperMode, logLevel)
    if logLevel ~= nil then
        M.setLogLevel(logLevel)
    end
    if isDeveloperMode == nil and uevrUtils.getDeveloperMode() ~= nil then
        isDeveloperMode = uevrUtils.getDeveloperMode()
    end

    if isDeveloperMode then
	    M.showDeveloperConfiguration("interaction_config_dev")
    else
        M.loadConfiguration("interaction_config_dev")
    end
end

function M.getConfigurationWidgets(options)
	return configui.applyOptionsToConfigWidgets(configWidgets, options)
end

function M.getDeveloperConfigurationWidgets(options)
	return configui.applyOptionsToConfigWidgets(developerWidgets, options)
end

function M.showConfiguration(saveFileName, options)
	configui.createConfigPanel("Interaction Config", saveFileName, spliceableInlineArray{expandArray(M.getConfigurationWidgets, options)})
end

function M.showDeveloperConfiguration(saveFileName, options)
	configui.createConfigPanel("Interaction Config Dev", saveFileName, spliceableInlineArray{expandArray(M.getDeveloperConfigurationWidgets, options)})
end

function M.loadConfiguration(fileName)
    configui.load(fileName, fileName)
end

function M.setInteractionSource(val)
    interactionSource = val
    if widgetInteractionComponent ~= nil then
        optional(widgetInteractionComponent,"InteractionSource",interactionSource)
    end
end

function M.setWidgetTraceChannel(val)
    widgetTraceChannel = val
    if widgetInteractionComponent ~= nil then
        widgetInteractionComponent.TraceChannel = widgetTraceChannel
    end
end

function M.setPointerIndex(val)
    pointerIndex = val
    if widgetInteractionComponent ~= nil then
        widgetInteractionComponent.PointerIndex = pointerIndex
    end
end

function M.setWidgetInteractionDistance(val)
    widgetInteractionDistance = val
    if widgetInteractionComponent ~= nil then
        optional(widgetInteractionComponent,"InteractionDistance",widgetInteractionDistance)
    end
end

function M.setWidgetEnableHitTesting(val)
    widgetEnableHitTesting = val
    if widgetInteractionComponent ~= nil then
        optional(widgetInteractionComponent,"bEnableHitTesting",widgetEnableHitTesting)
    end
end

function M.setInteractionDepthOffset(val)
    interactionDepthOffset = val
end

function M.setInteractionZOffset(val)
    interactionZOffset = val
end

function M.setLaserLengthOffset(val)
    laserLengthOffset = val
end


function M.setLaserColor(val)
    laserColor = uevrUtils.intToHexString(val)
    --print("LaserColor", laserColor)
    if laserComponent ~= nil then
        laserComponent.ShapeColor = uevrUtils.hexToColor(laserColor)
    end
end

function M.showInteractionLaser(val)
    showInteractionLaser = val
    configui.setValue("showInteractionLaser", val, true)
    if showInteractionLaser == false then
        destroyLaserComponent()
    else
        createLaserComponent()
    end
end

function M.setInteractionType(val)
    interactionType = val
    configui.setValue("interactionType", val, true)
    configui.setHidden("mesh_interaction", interactionType == M.InteractionType.Widget or interactionType == M.InteractionType.None)
    configui.setHidden("widget_interaction", interactionType == M.InteractionType.Mesh or interactionType == M.InteractionType.None)
    configui.setHidden("interaction_laser", interactionType == M.InteractionType.None)
    configui.setHidden("interaction_settings", interactionType == M.InteractionType.None)
    
    if interactionType == M.InteractionType.None then
        destroyWidgetInteractionComponent()
        destroyLaserComponent()
    end
end

function M.setMeshInteractionDistance(val)
    meshInteractionDistance = val
    configui.setValue("meshInteractionDistance", val, true)
end

function M.setMeshTraceChannel(val)
    meshTraceChannel = val
    configui.setValue("meshTraceChannel", val, true)
end

function M.setMeshEnableHitTesting(val)
    meshEnableHitTesting = val
    configui.setValue("meshEnableHitTesting", val, true)
end

function M.setInteractionLocationOffset(...)
	interactionLocationOffset = uevrUtils.vector(table.unpack({...}))
    if interactionLocationOffset ~= nil then
        uevrUtils.set_component_relative_transform(widgetInteractionComponent, interactionLocationOffset, interactionRotationOffset)
    end
end

function M.setInteractionRotationOffset(...)
	interactionRotationOffset = uevrUtils.rotator(table.unpack({...}))
    if interactionRotationOffset ~= nil then
        uevrUtils.set_component_relative_transform(widgetInteractionComponent, interactionLocationOffset, interactionRotationOffset)
    end
end

function M.setInteractionAttachment(val)
    interactionAttachment = val
    configui.setValue("interactionAttachment", val + 1, true)
    destroyWidgetInteractionComponent()
    destroyLaserComponent()

end

configui.onCreateOrUpdate("interactionLocationOffset", function(value)
	M.setInteractionLocationOffset(value)
end)

configui.onCreateOrUpdate("interactionAttachment", function(value)
    M.setInteractionAttachment(value - 1)
end)

configui.onCreateOrUpdate("interactionRotationOffset", function(value)
	M.setInteractionRotationOffset(value)
end)

configui.onCreateOrUpdate("meshEnableHitTesting", function(value)
	M.setMeshEnableHitTesting(value)
end)

configui.onCreateOrUpdate("meshTraceChannel", function(value)
	M.setMeshTraceChannel(value)
end)

configui.onCreateOrUpdate("meshInteractionDistance", function(value)
	M.setMeshInteractionDistance(value)
end)

configui.onCreateOrUpdate("showInteractionLaser", function(value)
	M.showInteractionLaser(value)
end)

configui.onCreateOrUpdate("interactionType", function(value)
	M.setInteractionType(value)
end)

configui.onCreateOrUpdate("interactionSource", function(value)
	M.setInteractionSource(value - 1)
end)

configui.onCreateOrUpdate("widgetTraceChannel", function(value)
	M.setWidgetTraceChannel(value)
end)

configui.onCreateOrUpdate("pointerIndex", function(value)
	M.setPointerIndex(value)
end)

configui.onCreateOrUpdate("widgetInteractionDistance", function(value)
	M.setWidgetInteractionDistance(value)
end)

configui.onCreateOrUpdate("widgetEnableHitTesting", function(value)
	M.setWidgetEnableHitTesting(value)
end)

configui.onCreateOrUpdate("interactionDepthOffset", function(value)
	M.setInteractionDepthOffset(value)
end)

configui.onCreateOrUpdate("interactionZOffset", function(value)
	M.setInteractionZOffset(value)
end)

configui.onCreateOrUpdate("laserLengthOffset", function(value)
	M.setLaserLengthOffset(value)
end)

configui.onCreateOrUpdate("laserColor", function(value)
	M.setLaserColor(value)
end)

function M.create()
    createWidgetInteractionComponent(false)
    if showInteractionLaser then
        createLaserComponent()
    end
    controllers.attachComponentToController(interactionAttachment, widgetInteractionComponent)
    uevrUtils.set_component_relative_transform(widgetInteractionComponent, interactionLocationOffset, interactionRotationOffset)
end


-- Projects the intersection of a vector (from origin to endpoint) onto a second plane offset toward the viewer
local function projectIntersectionOntoOffsetPlane(origin, endpoint, planePoint, planeNormal, offset)
    offset = offset or 0.1 -- default to 10cm

    -- Vector math utilities
    local function isValidVector(v)
        return v and type(v.X) == "number" and type(v.Y) == "number" and type(v.Z) == "number"
    end

    local function subtract(a, b)
        return { X = a.X - b.X, Y = a.Y - b.Y, Z = a.Z - b.Z }
    end

    local function add(a, b)
        return { X = a.X + b.X, Y = a.Y + b.Y, Z = a.Z + b.Z }
    end

    local function scale(v, s)
        return { X = v.X * s, Y = v.Y * s, Z = v.Z * s }
    end

    local function dot(a, b)
        return a.X * b.X + a.Y * b.Y + a.Z * b.Z
    end

    local function normalize(v)
        local mag = math.sqrt(v.X^2 + v.Y^2 + v.Z^2)
        if mag == 0 then return nil, "Cannot normalize zero-length vector" end
        return { X = v.X / mag, Y = v.Y / mag, Z = v.Z / mag }
    end

    -- Validate inputs
    if not (isValidVector(origin) and isValidVector(endpoint) and isValidVector(planePoint) and isValidVector(planeNormal)) then
        return nil, "Invalid input: all vectors must have .X, .Y, .Z components"
    end

    -- Step 1: Compute direction
    local direction = subtract(endpoint, origin)
    if direction.X == 0 and direction.Y == 0 and direction.Z == 0 then
        return nil, "Origin and endpoint are the same (zero-length vector)"
    end

    -- Step 2: Normalize plane normal
    local n, err = normalize(planeNormal)
    if not n then return nil, err end

    -- Step 3: Compute intersection
    local denom = dot(n, direction)
    if math.abs(denom) < 0.000001 then
        return nil, "Vector is parallel to plane (no intersection)"
    end

    local t = dot(n, subtract(planePoint, origin)) / denom
    local q = add(origin, scale(direction, t))

    -- Step 4: Project onto offset plane
    local qProjected = subtract(q, scale(n, offset))

    return qProjected
end

--local oldMouseCursor = 0
-- local function onHoverChanged(isHovering)
--     -- local playerController = uevr.api:get_player_controller(0)
--     -- if isHovering then
--     --     if playerController ~= nil then
--     --         oldMouseCursor = playerController.CurrentMouseCursor
--     --         playerController.CurrentMouseCursor = 0
--     --     end
--     -- else
--     --     playerController.CurrentMouseCursor = oldMouseCursor
--     -- end
--     if trackerComponent ~= nil then trackerComponent:SetVisibility(isHovering, false) end
--     if laserComponent ~= nil then laserComponent:SetVisibility(isHovering, false) end
-- end

-- local mouseMoveActive = true
-- local g_screenLocation = uevrUtils.vector_2(0,0)
-- local WidgetLayoutLibrary = nil
-- local UIUtils = nil

--local function moveMouseCursor()
--     local activeWidget = ui.getActiveViewportWidget()
--     jiggle = false
--     if mouseMoveActive and activeWidget ~= nil then
--         print("Active widget", activeWidget:get_full_name())

--         if WidgetLayoutLibrary == nil then WidgetLayoutLibrary = uevrUtils.find_default_instance("Class /Script/UMG.WidgetLayoutLibrary") end
--         --if UIUtils == nil then UIUtils = uevrUtils.find_default_instance("Class /Script/AtomicHeart.UIUtils") end
--         --local distance = 1000
--         local forwardVector = controllers.getControllerDirection(Handed.Right) 
--         local worldLocation = controllers.getControllerLocation(Handed.Right) + (forwardVector * 8192.0)

--         --local worldLocation = forwardVector * distance
--         print(worldLocation.X, worldLocation.Y, worldLocation.Z)
--         local playerController = uevr.api:get_player_controller(0)
--         if WidgetLayoutLibrary ~= nil and playerController ~= nil then
--             --UIUtils.SetCursorWidgetVisibility(playerController, true, 1)
--             playerController.bShowMouseCursor = true
--             playerController.bEnableMouseOverEvents = true
--             playerController.bEnableTouchOverEvents = true
--             playerController.bEnableClickEvents = true
            

--             local currentMousePosition = WidgetLayoutLibrary:GetMousePositionOnViewport(uevrUtils.get_world())
--             print("Current mouse", currentMousePosition.X, currentMousePosition.Y)
--             local bProjected = WidgetLayoutLibrary:ProjectWorldLocationToWidgetPosition(playerController, worldLocation, g_screenLocation, false)
--             if bProjected and g_screenLocation~= nil then
--                 playerController:SetMouseLocation(g_screenLocation.X, g_screenLocation.Y)
--                 print("Projected", bProjected, g_screenLocation.X, g_screenLocation.Y)
--             end
--             Statics:ProjectWorldToScreen(playerController, worldLocation, g_screenLocation, false)
--             if g_screenLocation~= nil and g_screenLocation.X ~= 0 and g_screenLocation.Y ~= 0 then
--                 --playerController:SetMouseLocation(g_screenLocation.X, g_screenLocation.Y)
--                  print("Projected 2", g_screenLocation.X, g_screenLocation.Y)
--             end
--             playerController:ProjectWorldLocationToScreen(worldLocation, g_screenLocation, false)
--             if g_screenLocation~= nil then
--                 --playerController:SetMouseLocation(g_screenLocation.X, g_screenLocation.Y)
--                 --playerController:SetMouseLocation(g_screenLocation.X, g_screenLocation.Y)
--                 print("Projected 3", g_screenLocation.X, g_screenLocation.Y)
--             end
--             jiggle = true
--             -- local reply = {}
--             -- WidgetBlueprintLibrary:SetMousePosition(reply, g_screenLocation);

--             -- g_screenLocation = UIUtils:ProjectWorldLocationToScreenNormalizedCoords(uevrUtils.get_world(), playerController, worldLocation);
--             -- if g_screenLocation~= nil then
--             --     --playerController:SetMouseLocation(g_screenLocation.X, g_screenLocation.Y)
--             --     print("Projected 4", g_screenLocation.X, g_screenLocation.Y)
--             -- end
--         -- local success, response = pcall(function()		
--         --     bProjected = UIUtils:ProjectWorldLocationToLocalCoordsFromCenterOriginWithContainer(uevrUtils.get_world(), activeWidget, playerController, worldLocation, g_screenLocation)
--         --     if bProjected and g_screenLocation~= nil then
--         --         --playerController:SetMouseLocation(g_screenLocation.X, g_screenLocation.Y)
--         --         print("Projected 5", bProjected, g_screenLocation.X, g_screenLocation.Y)
--         --     end
-- 		-- end)
-- 		-- if success == false then
-- 		-- 	print("mouse move error " .. response, LogLevel.Error)
-- 		-- end

         
-- --UWidgetBlueprintLibrary
-- 	--static void GetAllWidgetsOfClass(class UObject* WorldContextObject, TArray<class UUserWidget*>* FoundWidgets, TSubclassOf<class UUserWidget> WidgetClass, bool TopLevelOnly);
-- 	--static struct FEventReply SetMousePosition(struct FEventReply& Reply, const struct FVector2D& NewMousePosition);
-- -- // ScriptStruct UMG.EventReply
-- -- // 0x00B8 (0x00B8 - 0x0000)
-- -- struct alignas(0x08) FEventReply final
-- -- {
-- -- public:
-- -- 	uint8                                         Pad_0[0xB8];                                       // 0x0000(0x00B8)(Fixing Struct Size After Last Property [ Dumper-7 ])
-- -- };

--         end
--     end

    -- if mouseMoveActive and widgetInteractionComponent ~= nil then
    --     --local isHovering = widgetInteractionComponent.HoveredWidgetComponent ~= nil
    --     --if isHovering then
    --         local screenLocation = widgetInteractionComponent:Get2DHitLocation()
    --         local playerController = uevr.api:get_player_controller(0)
    --         if playerController ~= nil then
    --             local hitResult = widgetInteractionComponent:GetLastHitResult()
    --             if hitResult ~= nil then
    --                 local bProjected = WidgetLayoutLibrary:ProjectWorldLocationToWidgetPosition(playerController, uevrUtils.vector(hitResult.TraceEnd), screenLocation, false)
    --                 print("Projected", bProjected, screenLocation.X, screenLocation.Y)
    --             end
    --         end
    --         if playerController ~= nil and screenLocation.X ~= 0 and screenLocation.Y ~= 0 then
    --             playerController:SetMouseLocation(screenLocation.X, screenLocation.Y)
    --             --playerController.bShowMouseCursor = true
    --             print("Moving mouse to", screenLocation.X, screenLocation.Y)
    --         end
    --     --end
    -- end
--end

-- === Motion2Mouse: Haptik an der Strahlspitze =========================
-- Kurzer Ruckler im rechten Controller, wenn der Laser ein Objekt trifft,
-- und erneut, wenn die Spitze auf ein ANDERES Objekt springt.
local m2mHapticAmp      = 0.7    -- Staerke 0..1
local m2mHapticDuration = 0.06   -- Sekunden
local m2mHapticFreq     = 200.0  -- Hz
local m2mHapticJump     = 150.0  -- ab diesem Positionssprung (UE-Einheiten) neu pulsen
local m2mHapticCooldown = 0.10   -- Mindestabstand zwischen Pulsen (s)
local m2mWasHit = false
local m2mLastHit = {X = 0, Y = 0, Z = 0}
local m2mLastPulse = 0.0
-- ======================================================================

-- Each request runs once, before the next game tick. Never send input here.
local rayOK,compareRay=pcall(require,"libs/m2m_ray")
local rayErrors=0
local function compareSample(payload)
    return compareRay(payload,uevrUtils,widgetInteractionComponent,meshTraceChannel,meshInteractionDistance)
end
pcall(function()
    uevr.sdk.callbacks.on_lua_event(function(name,data)
        if name~="m2m2.ray" or rayErrors>=3 then return end
        local ok,message=pcall(compareSample,data)
        if not ok then
            rayErrors=rayErrors+1
            message="failed count="..rayErrors.." module="..tostring(rayOK).." reason="..tostring(message):sub(1,180):gsub("%%","_")
        end
        uevr.params.functions.log_info("[M2M2] compare "..message)
    end)
end)

local function componentPose(c)
    return c:K2_GetComponentLocation(),c:GetForwardVector()
end
local function lineTrace()
    if uevrUtils.getValid(widgetInteractionComponent) == nil then return nil, nil end

    local ok,originPosition,originDirection=pcall(componentPose,widgetInteractionComponent)
    if not ok or not originPosition or not originDirection then return nil,nil end
 	local endLocation = originPosition + (originDirection * meshInteractionDistance)
	
    if meshEnableHitTesting == true then
        local ignore_actors = {}
        local world = uevrUtils.get_world()
        if world ~= nil then
            local hit = kismet_system_library:LineTraceSingle(world, originPosition, endLocation, meshTraceChannel, false, ignore_actors, 0, reusable_hit_result, true, zero_color, zero_color, 1.0)
            if sampleRay then pcall(reportRay,"mesh",originPosition,endLocation,hit,reusable_hit_result) end
            if hit and reusable_hit_result.Distance > 10 then
                endLocation = {X=reusable_hit_result.Location.X, Y=reusable_hit_result.Location.Y, Z=reusable_hit_result.Location.Z}

                -- Motion2Mouse: Haptik ausloesen
                local now = os.clock()
                local dx = endLocation.X - m2mLastHit.X
                local dy = endLocation.Y - m2mLastHit.Y
                local dz = endLocation.Z - m2mLastHit.Z
                local jumped = (dx*dx + dy*dy + dz*dz) > (m2mHapticJump * m2mHapticJump)
                if ((not m2mWasHit) or jumped) and (now - m2mLastPulse) > m2mHapticCooldown then
                    uevrUtils.triggerHapticVibration(Handed.Right, 0, m2mHapticDuration, m2mHapticFreq, m2mHapticAmp)
                    m2mLastPulse = now
                end
                m2mWasHit = true
                m2mLastHit.X, m2mLastHit.Y, m2mLastHit.Z = endLocation.X, endLocation.Y, endLocation.Z
            else
                m2mWasHit = false
            end
        end
    end
	return originPosition, endLocation
end

local function updateLaserPointer(origin, target)
    if widgetInteractionComponent ~= nil and laserComponent ~= nil and origin ~= nil and target ~= nil then
        --local screenLocation = widgetInteractionComponent:Get2DHitLocation()
        --print(screenLocation.X,screenLocation.Y)
        --local playerController = uevr.api:get_player_controller(0)
        --playerController:SetMouseLocation(screenLocation.X, screenLocation.Y)

        --local hitDistance = widgetInteractionComponent:GetHoveredWidgetComponent() ~= nil and (widgetInteractionComponent:GetLastHitResult().Distance + laserLengthOffset) or defaultLength
        local hitDistance = kismet_math_library:Vector_Distance(origin, target) + laserLengthOffset
        laserComponent:SetCapsuleHalfHeight(hitDistance / 2, false);
        --laserComponent:K2_SetRelativeLocation( uevrUtils.vector((hitDistance / 2) + laserLocationOffset, 0, 0 ), false, reusable_hit_result, false)
        laserComponent:K2_SetWorldLocation( uevrUtils.vector(origin.X + ((target.X-origin.X)/2), origin.Y + ((target.Y-origin.Y)/2), origin.Z + ((target.Z-origin.Z)/2)), false, reusable_hit_result, false)
        local rotation = kismet_math_library:Conv_VectorToRotator(uevrUtils.vector(target.X-origin.X,target.Y-origin.Y,target.Z-origin.Z))
        rotation.Pitch = rotation.Pitch + 90
        laserComponent:K2_SetWorldRotation(rotation, false, reusable_hit_result, false)
        laserComponent:SetVisibility(true, false)
        -- laserComponent.bHiddenInGame = false
        -- laserComponent.bRenderInMainPass = true
        -- laserComponent.bRenderInDepthPass = true
        -- laserComponent.bVisible = true
        -- print("Visible")
    end
end

local wasHovering = false
local nativeOK,native=pcall(require,"libs/m2m_target")
-- Synchronous, game-thread only. Addresses are equality tokens, never dereferenced.
local cachedUI, retryAt
local function spatial(u,request)
    local seq,kind,token=request:match("^(%d+) (%d) (%d+)$")
    if not seq then return end
    local stage="context"
    local function read()
        local pawn=assert(u.getValid(uevr.api:get_local_pawn(0)))
        local ui=u.getValid(cachedUI)
        if not ui or ui:get_address()~=tonumber(token) then
            if retryAt and os.clock()<retryAt then return end
            retryAt=os.clock()+2
            cachedUI=nil
            for _,o in ipairs(u.find_all_instances("WidgetBlueprintGeneratedClass /Game/UI/HUD/MainUICPP.MainUICPP_C",false) or {}) do
                if u.getValid(o) and o:get_address()==tonumber(token) then cachedUI=o break end
            end
            ui=assert(cachedUI)
        end
        local function same(a,b) return u.getValid(a) and u.getValid(b) and a:get_address()==b:get_address() end
        local function struct(t) return assert(u.get_struct_object("ScriptStruct /Script/CoreUObject."..t)) end
        local function visible(o)
            local v=o:GetVisibility()
            return v==0 or v==3 or v==4
        end
        local widget,obj,pos
        local slot=-1
        local instance=0
        if kind=="2" then
            stage="inventory"
            local canvas=assert(u.getValid(ui.inventory_canvas))
            assert(canvas:GetChildrenCount()==1)
            widget=assert(u.getValid(canvas:GetChildAt(0)))
            assert(widget:get_class():get_fname():to_string()=="Inventory_C" and visible(widget))
            obj=assert(u.getValid(widget.building))
            stage="bounds"
            local origin,ext=struct("Vector"),struct("Vector")
            obj:GetActorBounds(false,origin,ext,true)
            assert(ext.Z>0 and ext.Z<1e6 and ext.X>0 and ext.Y>0)
            pos={X=origin.X,Y=origin.Y,Z=origin.Z+ext.Z}
            assert(same(widget.building,obj) and same(canvas:GetChildAt(0),widget))
        else
            stage="hover"
            obj=assert(u.getValid(pawn.hoverUnit))
            assert(obj:get_class():get_fname():to_string()=="VAMP_DefaultUnit_C" and not obj.dead)
            widget=assert(u.getValid(ui.whiteTooltipBorder))
            assert(widget:GetVisibility()==0)
            local text=assert(u.getValid(ui.WhiteTooltipRT))
            assert(visible(text) and same(text.Slot.Parent,ui.toltipBorder_ColoredRim))
            stage="instance"
            local root=assert(u.getValid(obj.RootComponent))
            local mesh=assert(u.getValid(root.InstancedComponent))
            instance=mesh:get_address()
            slot=root.InstanceIndex
            assert(slot>=0 and slot<mesh:GetInstanceCount())
            local world=struct("Transform")
            assert(mesh:GetInstanceTransform(slot,world,true))
            pos=world.Translation
            assert(same(pawn.hoverUnit,obj) and same(obj.RootComponent,root) and
                same(root.InstancedComponent,mesh) and slot==root.InstanceIndex and slot<mesh:GetInstanceCount())
            if kind=="1" then
                stage="ancestry"
                local node=text
                for i=1,16 do
                    if same(node,widget) then break end
                    node=assert(u.getValid(node.Slot.Parent))
                end
                assert(same(node,widget))
            end
        end
        local x,y,w,h=0,0,1,1
        local vw,vh,dpi,ax,ay=0,0,0,0,0
        if kind~="0" then
            stage="geometry"
            local lib=assert(u.find_default_instance("Class /Script/UMG.SlateBlueprintLibrary"))
            local layout=assert(u.find_default_instance("Class /Script/UMG.WidgetLayoutLibrary"))
            stage="cachedGeometry"
            local g=widget:GetCachedGeometry()
            local size=lib:GetLocalSize(g)
            local view=layout:GetViewportSize(pawn)
            vw,vh=view.X,view.Y
            -- LocalToViewport returns physical pixels. DPI is diagnostic only.
            local ok,scale=pcall(function() return layout:GetViewportScale(pawn) end)
            if ok and type(scale)=="number" then dpi=scale end
            local absolute,point=pcall(function()
                local zero=struct("Vector2D")
                zero.X,zero.Y=0,0
                return lib:LocalToAbsolute(g,zero)
            end)
            if absolute and point then ax,ay=point.X,point.Y end
            stage="viewport"
            assert(size.X>0 and size.Y>0 and view.X>0 and view.Y>0)
            local function pixel(a,b)
                local v,p,q=struct("Vector2D"),struct("Vector2D"),struct("Vector2D")
                v.X,v.Y=a,b
                lib:LocalToViewport(pawn,g,v,p,q)
                return p.X/view.X,p.Y/view.Y
            end
            x,y=pixel(0,0)
            local r,t=pixel(size.X,0)
            local l,b=pixel(0,size.Y)
            assert(math.abs(t-y)<.0005 and math.abs(l-x)<.0005)
            w,h=r-x,b-y
            stage="rectangle"
            assert(x>=0 and y>=0 and r<=1.00001 and b<=1.00001 and w>0 and h>0)
        end
        stage="sample"
        assert(same(pawn,uevr.api:get_local_pawn(0)))
        uevr.api:dispatch_custom_event("m2m2.bound",string.format("%s %d %d %d %d %.8f %.8f %.8f %.8f %.8f %.8f %.8f %d %.2f %.2f %.4f %.2f %.2f",
            seq,obj:get_address(),widget:get_address(),instance,slot,pos.X,pos.Y,pos.Z,x,y,w,h,kind=="2" and widget:IsHovered() and 1 or 0,vw,vh,dpi,ax,ay))
    end
    if not pcall(read) then uevr.api:dispatch_custom_event("m2m2.bound",seq.." "..stage) end
end
local targetFailures=0
if nativeOK then
    pcall(function()
        uevr.sdk.callbacks.on_lua_event(function(name,data)
            if name=="m2m2.target" then native.push(data) end
            if name=="m2m2.bind" and data:match("^%d+ 0 %d+$") then spatial(uevrUtils,data) end
        end)
    end)
end
local nativeFrame=false
local nextLaserRetry=0
local function worldPointer(start,p,map)
    if showInteractionLaser and not laserComponent and os.clock()>=nextLaserRetry then
        nextLaserRetry=os.clock()+1
        local ok,component=pcall(createLaserComponent)
        if not ok or not component then
            laserComponent=nil
        else
            uevr.params.functions.log_info("[M2M2] laserRecovered")
        end
    end
    if sampleRay then pcall(reportRay,"native",start,p,true,{Location=p}) end
    -- Rendering failures must never disable the ray reply on later ticks.
    if not map and laserComponent and not pcall(updateLaserPointer,start,p) then
        pcall(destroyLaserComponent)
        laserComponent=nil
        nextLaserRetry=os.clock()+1
        uevr.params.functions.log_info("[M2M2] laserReset drawFailed")
    end
    local dx,dy,dz=p.X-m2mLastHit.X,p.Y-m2mLastHit.Y,p.Z-m2mLastHit.Z
    local now=os.clock()
    local ax,ay,az=p.X-start.X,p.Y-start.Y,p.Z-start.Z
    local within=ax*ax+ay*ay+az*az<=meshInteractionDistance^2
    if within and (not m2mWasHit or dx*dx+dy*dy+dz*dz>m2mHapticJump^2) and now-m2mLastPulse>m2mHapticCooldown then
        uevrUtils.triggerHapticVibration(Handed.Right,0,m2mHapticDuration,m2mHapticFreq,m2mHapticAmp)
        m2mLastPulse=now
    end
    m2mWasHit=true
    m2mLastHit.X,m2mLastHit.Y,m2mLastHit.Z=p.X,p.Y,p.Z
end
local function processTarget(request)
    local kind,start,p,map=native.resolve(request,uevrUtils,meshTraceChannel)
    if kind=="world" then worldPointer(start,p,map)
    elseif kind=="miss" or kind=="invalid" then m2mWasHit=false end
    return kind
end
uevr.sdk.callbacks.on_post_engine_tick(function(engine, delta)
    local request=nativeOK and native.take()
    nativeFrame=request and request~="legacy"

    -- Motion2Mouse-Fix: laserComponent kann nach Levelwechsel/GC ungueltig
    -- werden. Ohne diese Pruefung wirft SetVisibility() eine Exception
    -- ('caught (...) exception' in on_post_engine_tick). Ungueltige
    -- Komponente verwerfen -> das Framework erzeugt sie neu.
    if laserComponent ~= nil and uevrUtils.getValid(laserComponent) == nil then
        laserComponent = nil
    end

    --if trackerComponent ~= nil then trackerComponent:SetVisibility(false, false) end
    if laserComponent ~= nil then
        local ok = pcall(function()
            assert(laserComponent.SetCapsuleHalfHeight)
            laserComponent:SetVisibility(false, false)
        end)
        if not ok then
            laserComponent=nil
            uevr.params.functions.log_info("[M2M2] laserReset invalidCapsule")
        end
    end
    if request=="ui" then return end
    if uevrUtils.getValid(widgetInteractionComponent) == nil then
        -- Allow the existing M.exists timer to rebuild the interaction pair.
        widgetInteractionComponent=nil
        return
    end
    if request and request~="legacy" and targetFailures<3 and meshEnableHitTesting
       and (interactionType==M.InteractionType.Mesh or interactionType==M.InteractionType.MeshAndWidget) then
        local ok,kind=pcall(processTarget,request)
        if ok and kind~="legacy" then return end
        if not ok then
            targetFailures=targetFailures+1
            uevr.params.functions.log_info("[M2M2] targetError "..targetFailures.." "..tostring(kind):sub(1,180):gsub("%%","_"))
            return
        end
    end

    -- if laserComponent ~= nil then 
    --     laserComponent.bHiddenInGame = true
    --     laserComponent.bRenderInMainPass = false
    --     laserComponent.bRenderInDepthPass = false
    --     laserComponent.bVisible = false
    --                 print("HIdden")

    --     end
    if interactionType == M.InteractionType.Mesh then
        local startLocation, endLocation = lineTrace()
        --print(startLocation.X, startLocation.Y, startLocation.Z, endLocation.X, endLocation.Y, endLocation.Z)
        updateLaserPointer(startLocation, endLocation)
    elseif interactionType == M.InteractionType.Widget or interactionType == M.InteractionType.MeshAndWidget then
        --if you dont do this repeatedly it doesnt stay set
        -- Motion2Mouse-Fix: in manchen Engine-Versionen/Zustaenden fehlen
        -- diese Properties -> pcall verhindert die Tick-Exception
        pcall(function()
            widgetInteractionComponent.VirtualUserIndex = virtualUserIndex
            widgetInteractionComponent.PointerIndex = pointerIndex
            widgetInteractionComponent.TraceChannel = widgetTraceChannel
        end)
        optional(widgetInteractionComponent,"InteractionDistance",widgetInteractionDistance)
        optional(widgetInteractionComponent,"InteractionSource",interactionSource)
        optional(widgetInteractionComponent,"bEnableHitTesting",interactionType == (M.InteractionType.Widget or interactionType == M.InteractionType.MeshAndWidget) and widgetEnableHitTesting)

        if not widgetInteractionComponent then return end
        local isHovering = widgetInteractionComponent.HoveredWidgetComponent ~= nil
        --print("isHovering", isHovering, widgetInteractionComponent.HoveredWidgetComponent)
        if isHovering then
                --playerController.bShowMouseCursor = false
                --widgetInteractionComponent.HoveredWidgetComponent.Widget["NeedClickSound?"] = false
            local hitResult = widgetInteractionComponent:GetLastHitResult()
            if hitResult ~= nil then
                if sampleRay then pcall(reportRay,"widget",hitResult.TraceStart,hitResult.TraceEnd,true,hitResult) end
                local projected = hitResult.Location
                if interactionDepthOffset ~= 0 then
                    projected = projectIntersectionOntoOffsetPlane(hitResult.TraceStart, hitResult.TraceEnd, hitResult.ImpactPoint, hitResult.ImpactNormal, interactionDepthOffset)
                end
                if projected ~= nil then
                    projected = uevrUtils.vector(projected)
                    if projected ~= nil then
                        projected.Z = projected.Z + interactionZOffset
                        if trackerComponent ~= nil then trackerComponent:K2_SetWorldLocation(uevrUtils.vector(projected), false, reusable_hit_result, false) end
                        M.updateLaserPointer(uevrUtils.vector(hitResult.TraceStart), projected)
                    end
                end
            end
        elseif interactionType == M.InteractionType.MeshAndWidget then
            local startLocation, endLocation = lineTrace()
            updateLaserPointer(startLocation, endLocation)
        end
        -- if isHovering ~= wasHovering then
        --     onHoverChanged(isHovering)
        --     wasHovering = isHovering
        -- end
    end
end)


-- local parameters = {
--     controllerToGame = {
--         {
--             standard = 
--             {
--                 {
--                     label = "XINPUT_GAMEPAD_A",
--                     id = "XINPUT_GAMEPAD_A",
--                     state = "up_toggle",
--                     actions = { {action="PressPointerKey", key="LeftMouseButton"}, {action="ReleasePointerKey", key="LeftMouseButton"} }
--                 },
--                 {
--                     label = "Right Trigger",
--                     id = "right_trigger",
--                     state = "down_continuous",
--                     actions = { {action="PressPointerKey", key="RightMouseButton"} }
--                 },
--             }
--         }
--     }
-- }
-- parameters[bindings][nora][mappings]

local keyStruct
local wasButtonPressed = false
uevr.sdk.callbacks.on_xinput_get_state(function(retval, user_index, state)
    if uevrUtils.getValid(widgetInteractionComponent) == nil then return end
    
    local isButtonPressed = uevrUtils.isButtonPressed(state, XINPUT_GAMEPAD_A)
	if isButtonPressed and isButtonPressed ~= wasButtonPressed then
		-- if keyStruct == nil then keyStruct = uevrUtils.get_reuseable_struct_object("ScriptStruct /Script/InputCore.Key") end
		-- keyStruct.KeyName = uevrUtils.fname_from_string("LeftMouseButton")
        -- -- if widgetInteractionComponent.PressPointerKey ~= nil then
		-- --     local result = widgetInteractionComponent:PressAndReleaseKey(keyStruct)
        -- -- end
        -- if widgetInteractionComponent.PressPointerKey ~= nil then
		--     local result = widgetInteractionComponent:PressPointerKey(keyStruct)
        -- end
        -- print("Pressing left")
    elseif (not isButtonPressed) and isButtonPressed ~= wasButtonPressed then
		if keyStruct == nil then keyStruct = uevrUtils.get_reuseable_struct_object("ScriptStruct /Script/InputCore.Key") end
		keyStruct.KeyName = uevrUtils.fname_from_string("LeftMouseButton")
		--local result = widgetInteractionComponent:PressAndReleaseKey(keyStruct)
        --press and release on button release works for Atomic Heart
        if widgetInteractionComponent.PressPointerKey ~= nil then
		    local result = widgetInteractionComponent:PressPointerKey(keyStruct)
        end
        if widgetInteractionComponent.ReleasePointerKey ~= nil then
		    local result = widgetInteractionComponent:ReleasePointerKey(keyStruct)
        end
        print("Releasing left")
	end
    wasButtonPressed = isButtonPressed
end)

-- uevrUtils.setInterval(100, function()
--     moveMouseCursor()
-- end)
uevrUtils.registerPreLevelChangeCallback(function(level)
	wasHovering = false
    widgetInteractionComponent = nil
    laserComponent = nil
    nextLaserRetry=0
    targetFailures=0
    trackerComponent = nil
end)

uevrUtils.setInterval(1000, function()
	if interactionType ~= M.InteractionType.None and not M.exists() then
		M.create()
	end
end)

uevr.params.sdk.callbacks.on_script_reset(function()
	destroyLaserComponent()
    destroyWidgetInteractionComponent()
end)


-- This will move the mouse on screen but hover and interaction wont work (unless you bump the mouse)
-- local mouseMoveActive = true
-- local g_screenLocation = uevrUtils.vector_2(0,0)
-- uevr.sdk.callbacks.on_post_engine_tick(function(engine, delta)
-- 	local forwardVector = controllers.getControllerDirection(Handed.Right)
-- 	local location = controllers.getControllerLocation(Handed.Right)
-- 	local worldLocation = location + (forwardVector * 8192.0)
-- 	local playerController = uevr.api:get_player_controller(0)
-- 	if mouseMoveActive and playerController ~= nil then
-- 		playerController.bShowMouseCursor = true
-- 		playerController.bEnableMouseOverEvents = true
-- 		playerController.bEnableTouchOverEvents = true
-- 		playerController.bEnableClickEvents = true
-- 		playerController:ProjectWorldLocationToScreen(worldLocation, g_screenLocation, false)
-- 		if g_screenLocation~= nil then
-- 			playerController:SetMouseLocation(g_screenLocation.X, g_screenLocation.Y)
-- 			playerController:SetMouseLocation(g_screenLocation.X+1, g_screenLocation.Y+1)
-- 			playerController:SetMouseLocation(g_screenLocation.X, g_screenLocation.Y)
-- 		end
-- 	end
-- end)

-- register_key_bind("F1", function()
-- 	mouseMoveActive = not mouseMoveActive
--     M.print("Mouse move active: " .. tostring(mouseMoveActive))
-- end)

-- === Motion2Mouse: late laser update ==================================
-- Re-run the beam transform right before stereo view calculation so the
-- laser uses the freshest camera pose. Removes the beam 'trailing away
-- from the hand' during fast camera pans (runs once per frame).
local m2mLateLaserUpdate = true
uevr.sdk.callbacks.on_pre_calculate_stereo_view_offset(function(device, view_index, world_to_meters, position, rotation, is_double)
    if nativeFrame or not m2mLateLaserUpdate then return end
    if view_index ~= 1 then return end
    if uevrUtils.getValid(widgetInteractionComponent) == nil then return end
    if laserComponent ~= nil and uevrUtils.getValid(laserComponent) == nil then laserComponent = nil end
    if interactionType == M.InteractionType.Mesh then
        pcall(function()
            local s, e = lineTrace()
            if s ~= nil and e ~= nil then updateLaserPointer(s, e) end
        end)
    end
end)
-- ======================================================================

return M




-- local uevrUtils = require('libs/uevr_utils')
-- local controllers = require('libs/controllers')

-- local mouseMoveActive = false
-- --callback from uevrUtils that fires whenever the level changes
-- function on_level_change(level, levelName)
-- 	print("Level changed to " .. levelName)
-- 	controllers.createController(0)
-- 	controllers.createController(1)
-- 	controllers.createController(2)
-- end

-- local g_screenLocation = uevrUtils.vector_2(0,0)
-- local WidgetLayoutLibrary = nil
-- uevrUtils.setInterval(200, function()
--     if WidgetLayoutLibrary == nil then WidgetLayoutLibrary = uevrUtils.find_default_instance("Class /Script/UMG.WidgetLayoutLibrary") end
-- 	local forwardVector = controllers.getControllerDirection(Handed.Right)
-- 	local location = controllers.getControllerLocation(Handed.Right)
-- 	local worldLocation = location + (forwardVector * 8192.0)
-- 	print("Location", location.X .. ", " .. location.Y .. ", " .. location.Z)
-- 	print("Target", worldLocation.X .. ", " .. worldLocation.Y .. ", " .. worldLocation.Z)
-- 	local playerController = uevr.api:get_player_controller(0)
-- 	local currentMousePosition = WidgetLayoutLibrary:GetMousePositionOnViewport(uevrUtils.get_world())
-- 	print("Before mouse", currentMousePosition.X, currentMousePosition.Y)
-- 	--Statics:SetViewportMouseCaptureMode(uevrUtils.get_world(), 1)
-- 	if mouseMoveActive and playerController ~= nil then
-- 		--print(playerController:get_full_name())
-- 		playerController.bShowMouseCursor = true
-- 		playerController.bEnableMouseOverEvents = true
-- 		playerController.bEnableTouchOverEvents = true
-- 		playerController.bEnableClickEvents = true
-- 		playerController:ProjectWorldLocationToScreen(worldLocation, g_screenLocation, false)
-- 		if g_screenLocation~= nil then
-- 			--playerController:SetMouseLocation(g_screenLocation.X, g_screenLocation.Y)
-- 			local reply = {}
--             WidgetBlueprintLibrary:SetMousePosition(reply, g_screenLocation)
-- 			print(reply)
-- 		end
-- 	end
-- 	currentMousePosition = WidgetLayoutLibrary:GetMousePositionOnViewport(uevrUtils.get_world())
-- 	print("After mouse", currentMousePosition.X, currentMousePosition.Y)
-- end)

-- register_key_bind("F1", function()
-- 	mouseMoveActive = not mouseMoveActive
--     print("Mouse move active: " .. tostring(mouseMoveActive))
-- end)