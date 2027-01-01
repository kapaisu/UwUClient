#include "offsets.h"

#include <mutex>
#include <unordered_map>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace lit::roblox::offsets {

namespace {
    std::mutex g_mtx;
    Status     g_status;
    std::unordered_map<std::string, std::unordered_map<std::string, uint32_t>> g_map;

    constexpr const char* kOffsetsVersion = "version-dad5a61e875c45b3";

    constexpr const char* kOffsetsJson = R"json({
    "Offsets": {
        "TaskScheduler": { "Pointer": 154794632, "JobStart": 200, "JobEnd": 208, "JobName": 24, "MaxFPS": 176 },
        "VisualEngine": { "Pointer": 149461240, "Dimensions": 2832, "ViewMatrix": 432, "RenderView": 3152, "FakeDataModel": 2800 },
        "FakeDataModel": { "Pointer": 155110896, "RealDataModel": 504 },
        "RenderView": { "LightingValid": 0, "SkyValid": 0, "VisualEngine": 0, "DeviceD3D11": 0 },
        "ScriptContext": { "RequireBypass": 0 },
        "ModuleScript": { "IsCoreScript": 0, "GUID": 184, "Hash": 0, "ByteCode": 0 },
        "MouseService": { "SensitivityPointer": 0, "InputObject": 232, "InputObject2": 248, "MousePosition": 188 },
        "PlayerConfigurer": { "Pointer": 0 },
        "Instance": { "This": 8, "NameContainer": 104, "Name": 0, "ChildrenStart": 112, "ChildrenEnd": 8, "Parent": 96, "ClassDescriptor": 24, "ClassName": 8, "ClassBase": 440 },
        "Misc": { "StringLength": 16, "Adornee": 216, "Value": 160, "AnimationId": 168 },
        "HandleAdornment": { "CFrame": 256 },
        "DataModel": { "PlaceId": 424, "GameId": 416, "CreatorId": 408, "GameLoaded": 1512, "JobId": 264, "Workspace": 360, "ScriptContext": 1104, "PlaceVersion": 61, "ServerIP": 1488, "ToRenderView1": 480, "ToRenderView2": 8, "ToRenderView3": 40, "PrimitiveCount": 1120 },
        "RunService": { "HeartbeatTask": 953304, "HeartbeatFPS": 180 },
        "RenderJob": { "RenderView": 480, "FakeDataModel": 56, "RealDataModel": 496 },
        "Workspace": { "World": 1072, "ReadOnlyGravity": 2600, "DistributedGameTime": 1264, "CurrentCamera": 1232 },
        "World": { "Gravity": 664, "worldStepsPerSec": 2296, "FallenPartsDestroyHeight": 652, "AirProperties": 0, "Primitives": 0 },
        "AirProperties": { "AirDensity": 0, "GlobalWind": 0 },
        "Terrain": { "GrassLength": 536, "WaterReflectance": 544, "WaterTransparency": 548, "WaterWaveSize": 552, "WaterWaveSpeed": 556, "WaterColor": 520, "MaterialColors": 1256 },
        "MaterialColors": { "Asphalt": 48, "Basalt": 39, "Brick": 15, "Cobblestone": 51, "Concrete": 12, "CrackedLava": 45, "Glacier": 27, "Grass": 6, "Ground": 42, "Ice": 54, "LeafyGrass": 57, "Limestone": 63, "Mud": 36, "Pavement": 66, "Rock": 24, "Salt": 60, "Sand": 18, "Sandstone": 33, "Slate": 9, "Snow": 30, "WoodPlanks": 21 },
        "Sound": { "SoundId": 176, "RollOffMaxDistance": 256, "RollOffMinDistance": 260, "PlaybackSpeed": 252, "Volume": 272, "SoundGroup": 208, "IsPlaying": 280, "Looped": 277 },
        "SpawnLocation": { "AllowTeamChangeOnTouch": 472, "Enabled": 372, "Neutral": 474, "ForcefieldDuration": 464, "TeamColor": 468 },
        "SurfaceAppearance": { "AlphaMode": 472, "Color": 448, "ColorMap": 176, "EmissiveMaskContent": 224, "EmissiveStrength": 476, "EmissiveTint": 460, "MetalnessMap": 272, "NormalMap": 320, "RoughnessMap": 368 },
        "ParticleEmitter": { "Brightness": 1348, "LightEmission": 1376, "LightInfluence": 1380, "Texture": 1176, "ZOffset": 1420, "Lifetime": 1292, "Rate": 1392, "Rotation": 1308, "RotSpeed": 1300, "Speed": 1316, "SpreadAngle": 1324, "Acceleration": 1256, "Drag": 1352, "TimeScale": 1412, "VelocityInheritance": 1416 },
        "Beam": { "Brightness": 360, "LightEmission": 372, "LightInfluence": 376, "Texture": 296, "TextureLength": 388, "TextureSpeed": 396, "ZOffset": 408, "Attachment0": 328, "Attachment1": 344, "CurveSize0": 364, "CurveSize1": 368, "Width0": 400, "Width1": 404 },
        "Player": { "LocalPlayer": 280, "UserId": 184, "DisplayName": 288, "HealthDisplayDistance": 976, "NameDisplayDistance": 992, "ModelInstance": 720, "Team": 784, "TeamColor": 1004, "LocaleId": 0, "AccountAge": 916, "MinZoomDistance": 932, "MaxZoomDistance": 928, "CameraMode": 936, "Mouse": 5008 },
        "Team": { "BrickColor": 160 },
        "Humanoid": { "Health": 388, "MaxHealth": 416, "Walkspeed": 456, "WalkspeedCheck": 924, "JumpPower": 412, "JumpHeight": 408, "HipHeight": 0, "MaxSlopeAngle": 420, "SeatPart": 240, "HumanoidRootPart": 1120, "CameraOffset": 272, "HealthDisplayDistance": 380, "NameDisplayDistance": 424, "DisplayDistanceType": 372, "HealthDisplayType": 384, "NameOcclusion": 428, "DisplayName": 160, "MoveDirection": 308, "RigType": 440, "Jump": 468, "Sit": 470, "PlatformStand": 469, "UseJumpPower": 473, "AutomaticScalingEnabled": 462, "BreakJointsOnDeath": 464, "EvaluateStateMachine": 465, "RequiresNeck": 470, "AutoJumpEnabled": 460, "AutoRotate": 461, "IsWalking": 2622, "MoveToPoint": 344, "MoveToPart": 256, "WalkTimer": 0, "HumanoidState": 2216, "HumanoidStateID": 32, "FloorMaterial": 376, "TargetPoint": 320 },
        "Seat": { "Occupant": 512 },
        "VehicleSeat": { "MaxSpeed": 520, "SteerFloat": 524, "ThrottleFloat": 528, "Torque": 532, "TurnSpeed": 536 },
        "StatsItem": { "Value": 4216 },
        "Tool": { "Tooltip": 1120, "TextureId": 856, "Grip": 1188, "Enabled": 1201, "CanBeDropped": 1200, "ManualActivationOnly": 1202, "RequiresHandle": 1203 },
        "Clothing": { "Template": 232, "Color3": 264 },
        "CharacterMesh": { "BaseTextureId": 176, "OverlayTextureId": 272, "MeshId": 224, "BodyPart": 304 },
        "Camera": { "Position": 228, "Rotation": 192, "CameraSubject": 176, "FieldOfView": 296, "ImagePlaneDepth": 724, "CameraType": 288, "Viewport": 644, "ViewportSize": 708 },
        "BasePart": { "Primitive": 376, "Transparency": 280, "Color3": 284, "Shape": 448, "Massless": 290, "CastShadow": 288, "Locked": 289, "Reflectance": 244 },
        "Primitive": { "Position": 212, "Validate": 6, "Owner": 544, "Size": 452, "Rotation": 176, "Flags": 694577, "Material": 598, "AssemblyLinearVelocity": 224, "AssemblyAngularVelocity": 236, "CollisionGroupId": 924 },
        "PrimitiveFlags": { "Anchored": 2, "CanCollide": 8, "CanTouch": 16, "CanQuery": 32 },
        "MeshPart": { "MeshId": 784, "Texture": 832, "MeshSize": 520 },
        "Model": { "PrimaryPart": 600, "Scale": 324 },
        "SpecialMesh": { "Scale": 172, "MeshId": 224 },
        "Attachment": { "Position": 172 },
        "JointInstance": { "Part0": 256, "Part1": 272 },
        "WeldConstraint": { "Part0": 160, "Part1": 176 },
        "UnionOperation": { "AssetId": 784 },
        "PlayerMouse": { "Workspace": 312, "Icon": 176, "Hit": 932 },
        "GuiObject": { "ScreenGui_Enabled": 0, "Position": 680, "Size": 712, "Visible": 3605, "Image": 1648, "Text": 2616, "RichText": 2000, "BackgroundColor3": 728, "BorderColor3": 740, "TextColor3": 2792, "LayoutOrder": 788, "ZIndex": 828, "BackgroundTransparency": 740, "Rotation": 208 },
        "GuiBase2D": { "AbsoluteSize": 252, "AbsolutePosition": 244, "AbsoluteRotation": 208 },
        "UserInputService": { "WindowInputState": 656 },
        "WindowInputState": { "CurrentTextBox": 72, "CapsLock": 64 },
        "Textures": { "Decal_Texture": 456, "Texture_Texture": 456 },
        "Lighting": { "ClockTime": 176, "Brightness": 260, "EnvironmentDiffuseScale": 264, "EnvironmentSpecularScale": 268, "FogStart": 284, "FogEnd": 280, "FogColor": 220, "Ambient": 184, "OutdoorAmbient": 232, "ColorShift_Bottom": 196, "ColorShift_Top": 208, "ExposureCompensation": 272, "GeographicLatitude": 288, "LightColor": 332, "GradientTop": 320, "LightDirection": 344, "GradientBottom": 384, "GlobalShadows": 308, "MoonPosition": 372, "SunPosition": 360, "Source": 356, "Sky": 440 },
        "Sky": { "SkyboxBk": 224, "SkyboxDn": 272, "SkyboxFt": 320, "SkyboxLf": 368, "SkyboxRt": 416, "SkyboxUp": 464, "SunAngularSize": 548, "MoonAngularSize": 556, "SunTextureId": 512, "MoonTextureId": 176, "SkyboxOrientation": 544, "StarCount": 560 },
        "Atmosphere": { "Density": 184, "Offset": 196, "Color": 160, "Decay": 172, "Glare": 188, "Haze": 192 },
        "BloomEffect": { "Intensity": 160, "Size": 164, "Threshold": 168, "Enabled": 152 },
        "DepthOfFieldEffect": { "FocusDistance": 164, "FarIntensity": 160, "NearIntensity": 172, "InFocusRadius": 168, "Enabled": 152 },
        "SunRaysEffect": { "Intensity": 160, "Spread": 164, "Enabled": 152 },
        "ColorCorrectionEffect": { "Brightness": 220, "Contrast": 127, "TintColor": 208, "Enabled": 152 },
        "ColorGradingEffect": { "TonemapperPreset": 160, "Enabled": 152 },
        "BlurEffect": { "Size": 160, "Enabled": 152 },
        "ProximityPrompt": { "ActionText": 152, "ObjectText": 216, "HoldDuration": 296, "MaxActivationDistance": 304, "KeyCode": 300, "GamepadKeyCode": 292, "Enabled": 318, "RequiresLineOfSight": 319 },
        "ClickDetector": { "MaxActivationDistance": 208, "MouseIcon": 176 },
        "DragDetector": { "ReferenceInstance": 440, "MaxActivationDistance": 208, "MaxDragAngle": 624, "MaxDragTranslation": 564, "MinDragAngle": 636, "MinDragTranslation": 576, "ActivatedCursorIcon": 392, "CursorIcon": 176, "MaxForce": 628, "MaxTorque": 632, "Responsiveness": 648 },
        "AnimationTrack": { "Animation": 160, "Animator": 248, "Speed": 188, "TimePosition": 192, "Looped": 205, "IsPlaying": 2664 },
        "Animator": { "ActiveAnimations": 2368 },
        "LocalScript": { "GUID": 184, "Hash": 392, "ByteCode": 0 },
        "ByteCode": { "Size": 40, "Pointer": 24 },
        "Script": { "GUID": 184, "Hash": 392, "ByteCode": 0 },
        "MeshContentProvider": { "LRUHolder": 192 },
        "LRUHolder": { "MemEnforcedLRUCache": 32 },
        "MemEnforcedLRUCache": { "Head": 8 },
        "LRUNode": { "Next": 0, "AssetID": 16, "CachedItem": 64 },
        "CachedItem": { "FileMeshData": 64 },
        "FileMeshData": { "AABBMin": 384, "AABBMax": 396, "Vertices": 0, "VerticesEnd": 8, "Faces": 48, "FacesEnd": 56 }
    }
})json";
}

void refresh(bool, std::string_view) {
    std::unordered_map<std::string, std::unordered_map<std::string, uint32_t>> next;
    uint32_t total = 0;

    auto j = json::parse(kOffsetsJson);
    for (auto it = j["Offsets"].begin(); it != j["Offsets"].end(); ++it) {
        auto& inner = next[it.key()];
        for (auto f = it->begin(); f != it->end(); ++f) {
            inner[f.key()] = f->get<uint32_t>();
            ++total;
        }
    }

    std::lock_guard lk(g_mtx);
    g_map = std::move(next);
    g_status.source  = Source::Embedded;
    g_status.version = kOffsetsVersion;
    g_status.count   = total;
    g_status.error.clear();
}

uint32_t get(std::string_view klass, std::string_view field) {
    std::lock_guard lk(g_mtx);
    auto it = g_map.find(std::string(klass));
    if (it == g_map.end()) return 0;
    auto jt = it->second.find(std::string(field));
    return jt == it->second.end() ? 0u : jt->second;
}

uint32_t get_or(std::string_view klass, std::string_view field, uint32_t fallback) {
    uint32_t v = get(klass, field);
    return v ? v : fallback;
}

const Status& status() {
    std::lock_guard lk(g_mtx);
    return g_status;
}

std::string detect_roblox_version() {
    return kOffsetsVersion;
}

}
