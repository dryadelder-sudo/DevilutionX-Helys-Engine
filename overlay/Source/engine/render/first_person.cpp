#include "engine/render/first_person.hpp"
#include "engine/render/first_person_movement_policy.hpp"
#include "two_fronts/motion_watch.hpp"
#include "two_fronts/thruster_visual.hpp"
#include "engine/render/first_person_weapon_model.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <chrono>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <locale>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "automap.h"
#include "control/control.hpp"
#include "controls/control_mode.hpp"
#include "controls/game_controls.h"
#include "game_mode.hpp"
#ifdef __ANDROID__
#include <jni.h>
#include <android/native_window_jni.h>
#include <android/asset_manager_jni.h>
#ifdef USE_SDL3
#include <SDL3/SDL_system.h>
#else
#include <SDL_system.h>
#endif
#endif
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
#include "controls/touch/gamepad.h"
#include "controls/touch/renderers.h"
#include "controls/controller_motion.h"
#include "controls/padmapper.hpp"
#endif
#ifdef FP_WIN32_DIRECT
#include "engine/render/first_person_win32_window.hpp"
#endif
#include "controls/plrctrls.h"
#include "cursor.h"
#include "dead.h"
#include "diablo.h"
#include "doom.h"
#include "engine/palette.h"
#include "engine/assets.hpp"
#include "engine/dx.h"
#include "engine/backbuffer_state.hpp"
#include "engine/render/clx_render.hpp"
#include "engine/render/dun_render.hpp"
#include "engine/render/first_person_math.hpp"
#include "engine/render/first_person_architecture.hpp"
#include "engine/render/first_person_wall_materials.hpp"
#include "engine/render/first_person_free_motion.hpp"
#include "game_mode.hpp"
#include "engine/render/first_person_geometry.hpp"
#include "engine/render/first_person_world.hpp"
#include "engine/render/first_person_procedural_props.hpp"
#include "engine/render/first_person_geometry_recipe.hpp"
#include "engine/render/first_person_prop_layout.hpp"
#include "engine/render/first_person_auto_props.hpp"
#include "engine/render/first_person_douglas_identity.hpp"
#include "engine/render/first_person_douglas_vegetation.hpp"
#include "engine/render/first_person_prop_material.hpp"
#include "engine/render/first_person_architecture_catalog.hpp"
#include "engine/render/first_person_glb.hpp"
#include "engine/render/first_person_kayo_mesh.hpp"
#include "engine/render/first_person_kayo_world.hpp"
#include "engine/render/first_person_kayo_direct.hpp"
#include "engine/render/first_person_kayo_clean_geometry.hpp"
#include "engine/render/first_person_kayo_surfaces.hpp"
#include "fp/fp_helys_bridge.hpp"
#include "fp/fp_controls.hpp"
#include "fp/fp_doors.hpp"
#include "fp/fp_view.hpp"
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
#include "utils/png.h"
#include "utils/sdl_wrap.h"
#endif
#ifdef FP_WIN32_DIRECT
#include <shlobj.h>
#endif
#include "engine/render/first_person_architecture_editor.hpp"
#include "engine/render/first_person_architecture_collision.hpp"
#include "engine/render/first_person_surface.hpp"
#include "engine/render/first_person_view_controls.hpp"
#include "engine/render/first_person_iso_projection.hpp"
#include "engine/render/first_person_scene.hpp"
#include "engine/render/first_person_scene_world.hpp"
#include "engine/render/first_person_vulkan_probe.hpp"
#include "engine/render/first_person_direct_contract.hpp"
#include "two_fronts/material_combat.hpp"
#include "engine/render/first_person_visual_hull.hpp"
#include "engine/render/first_person_actor_workshop.hpp"
#include "engine/render/first_person_workshop_cache.hpp"
#include "engine/render/first_person_workshop_texture.hpp"
#include "engine/render/first_person_native_ui.hpp"
#include "engine/render/indexed_video_frame.hpp"
#include "engine/render/first_person_geometry_lab.hpp"
#include <future>
#include "engine/render/first_person_auto_diagnostics.hpp"
#include "utils/palette_blending.hpp"
#include "engine/render/first_person_capture_material.hpp"
#include "engine/render/first_person_qa_grid.hpp"
#include "engine/render/first_person_software_mesh.hpp"
#include "engine/render/first_person_modules.hpp"
#include "utils/endian_swap.hpp"
#include "engine/render/primitive_render.hpp"
#include "engine/render/scrollrt.h"
#include "engine/render/text_render.hpp"
#include "gmenu.h"
#include "gamemenu.h"
#include "help.h"
#include "hwcursor.hpp"
#include "inv.h"
#include "init.hpp"
#include "items.h"
#include "levels/dun_tile_data.hpp"
#include "levels/tile_properties.hpp"
#include "levels/trigs.h"
#include "lighting.h"
#include "loadsave.h"
#include "minitext.h"
#include "missiles.h"
#include "msg.h"
#include "monster.h"
#include "objects.h"
#include "options.h"
#include "panels/quest_log.hpp"
#include "player.h"
#include "qol/chatlog.h"
#include "qol/stash.h"
#include "qol/visual_store.h"
#include "quests.h"
#include "stores.h"
#include "spells.h"
#include "towners.h"
#include "utils/display.h"
#include "utils/file_util.h"
#include "utils/paths.h"
#include "utils/format.hpp"
#include "utils/log.hpp"
#include "utils/ui_fwd.h"

namespace devilution {
extern int pcurstrig;
extern Missile *pcursmissile;
extern quest_id pcursquest;
namespace {
using namespace first_person;
constexpr double EyeHeight = 1.15;
constexpr double RoomHeight = 2.6;
constexpr int WallArtHeight = 90;

#ifdef __ANDROID__
bool Enabled = false; // Start in known-good 2D; use the on-screen toggle.
#endif
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
bool TouchCaptured = false, GamepadCaptured = false;
bool LookFingerActive = false;
SDL_FingerID LookFinger = 0;
bool ToggleFingerActive = false;
SDL_FingerID ToggleFinger = 0;
constexpr int ToggleX = 8, ToggleY = 36, ToggleW = 72, ToggleH = 32;
constexpr int FovX = ToggleX + ToggleW + 4, FovW = 92;
constexpr int CaptureX = FovX + FovW + 4, CaptureW = 64;
constexpr int QaX = CaptureX + CaptureW + 4, QaW = 100;
constexpr int AutoQaX = QaX + QaW + 4, AutoQaW = 108;
constexpr int ReportX=AutoQaX+AutoQaW+4,ReportW=132;
// One compact strip in the left half, above the virtual gamepad.
constexpr int VkProbeX=8, DiagnosticY=150, VkProbeW=112;
constexpr int VkWorldX=VkProbeX+VkProbeW+4, VkWorldW=112;
constexpr int ShotX=VkWorldX+VkWorldW+4, ShotW=76;
std::string VkProbeLabel = "VK TEST", VkProbeDetail;
bool VkWorldPending=false;
VulkanWorldResult VkWorldPreview;
std::string VkWorldLabel="VK WORLD";
SceneView VkWorldView{};
// The backend switch occupies the original, device-proven VK TEST slot.
constexpr int BackendX=VkProbeX,BackendY=DiagnosticY,BackendW=VkProbeW,BackendH=ToggleH;
constexpr int ExtraProbeX=ShotX+ShotW+4;
bool LiveGpuShown=false,LiveGpuCapture=false;
GraphicsRenderer LastRendererRequest=GraphicsRenderer::Vulkan;
std::string LiveGpuError;
VulkanWorldResult LiveGpuFrame;
VulkanDirectInput DirectInput;
bool DirectPrepared=false,DirectShown=false,DirectSurfaceRequested=false;
uint32_t DirectSurfaceLastRequest=0, DirectRetryAt=0;
bool CrashRecoveryChecked=false;
std::string LastLoggedVulkanError;
uint32_t LastVulkanErrorTick=0, VulkanTroubleSince=0, ManualChoicePoll=0;
bool VulkanTroubleActive=false, VulkanChoiceOffered=false, ManualChoicePending=false;
RendererFrameState RenderState;
bool DirectUnportedReported=false;
enum class IndexedPresentation { None, Video, Menu, Loading };
IndexedPresentation ActiveIndexedPresentation=IndexedPresentation::None;
NativeUiFrame VideoCommands;
SceneFrame VideoScene;
SceneFrame IsometricScene;
bool IsometricDirectPrepared=false;

#ifdef __ANDROID__
JNIEnv *DirectEnv()
{
#ifdef USE_SDL3
    return static_cast<JNIEnv *>(SDL_GetAndroidJNIEnv());
#else
    return static_cast<JNIEnv *>(SDL_AndroidGetJNIEnv());
#endif
}
jobject DirectActivity()
{
#ifdef USE_SDL3
    return static_cast<jobject>(SDL_GetAndroidActivity());
#else
    return static_cast<jobject>(SDL_AndroidGetActivity());
#endif
}
#endif
bool GeometryLabMenu=false, GeometryLabRunning=false, GeometryLabCull=true;
bool GeometryLabPending=false, GeometryLabSustained=false;

bool LiveGpuRequested()
{
    return GeometryLabRunning || GeometryLabPending
        || *GetOptions().Graphics.renderer != GraphicsRenderer::Cpu;
}
unsigned GeometryLabModeIndex=2, GeometryLabCountIndex=0, GeometryLabCapIndex=0;
uint32_t GeometryLabStart=0, GeometryLabLastPressure=0;
int GeometryLabThermal=-1;
std::shared_ptr<const LabGeometry> GeometryLabMesh;
std::future<std::shared_ptr<const LabGeometry>> GeometryLabLoad;
#ifdef __ANDROID__
template<class Invoke> void GeometryLabActivity(const char *methodName,const char *signature,Invoke invoke)
{
    auto *env=DirectEnv();
    if (!env) return;
    auto activity=DirectActivity();
    if (!activity) return;
    auto cls=env->GetObjectClass(activity);
    auto method=cls ? env->GetMethodID(cls,methodName,signature) : nullptr;
    if (method && !env->ExceptionCheck()) invoke(env,activity,method);
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (cls) env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
}
void ReadGeometryLabPressure()
{
    GeometryLabThermal=-1;
    GeometryLabActivity("geometryLabPressure","()I",[](JNIEnv *env,jobject activity,jmethodID method){
        const auto pressure=env->CallIntMethod(activity,method);
        if (!env->ExceptionCheck()) GeometryLabThermal=pressure;
    });
}

bool RequestDirectSurface(bool wanted)
{
    auto *env=DirectEnv();
    if(!env)return false;
    auto activity=DirectActivity();
    if(!activity)return false;
    auto cls=env->GetObjectClass(activity);
    auto method=cls?env->GetMethodID(cls,"requestVulkanSurface","(Z)V"):nullptr;
    if(method&&!env->ExceptionCheck())env->CallVoidMethod(activity,method,jboolean(wanted));
    const bool success=method&&!env->ExceptionCheck();
    if(env->ExceptionCheck())env->ExceptionClear();
    if(cls)env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
    return success;
}
ANativeWindow *GetDirectWindow()
{
    auto *env=DirectEnv();
    if(!env)return nullptr;
    auto activity=DirectActivity();
    if(!activity)return nullptr;
    auto cls=env->GetObjectClass(activity);
    auto method=cls?env->GetMethodID(cls,"getVulkanSurface","()Landroid/view/Surface;"):nullptr;
    jobject surface=nullptr;
    if(method&&!env->ExceptionCheck())surface=env->CallObjectMethod(activity,method);
    ANativeWindow *window=nullptr;
    if(surface&&!env->ExceptionCheck())window=ANativeWindow_fromSurface(env,surface);
    if(env->ExceptionCheck()) {env->ExceptionClear();if(window)ANativeWindow_release(window);window=nullptr;}
    if(surface)env->DeleteLocalRef(surface);
    if(cls)env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
    return window;
}
void ReleaseNativeDirectWindow(void *window)
{
    if(window)ANativeWindow_release(static_cast<ANativeWindow *>(window));
}
#else
Win32DirectWindow WindowsDirectWindow;
void ReleaseNativeDirectWindow(void *) {} // HWND remains owned by the adapter.
bool RequestDirectSurface(bool wanted)
{
    if (!wanted) WindowsDirectWindow.Destroy();
    return !wanted || ghMainWnd != nullptr;
}
void ReadGeometryLabPressure() {}
#endif
void ReleaseDirectInput()
{
    NativeUiCapture.Reset();
    ReleaseNativeDirectWindow(DirectInput.window);
    DirectInput.window=nullptr;DirectInput.nativeUi=nullptr;DirectInput.blendLut=nullptr;DirectInput.uiQuads.clear();DirectInput.weapons.clear();DirectInput.weaponTriangles.clear();DirectPrepared=false;IsometricDirectPrepared=false;
}
void StopDirectPresentation()
{
    ReleaseDirectInput();
    ResetVulkanDirectFrame();
    DirectShown=false;
#ifdef FP_WIN32_DIRECT
    RequestDirectSurface(false);
#else
    if(DirectSurfaceRequested)RequestDirectSurface(false);
#endif
    DirectSurfaceRequested=false;
    RenderState.ResetSurface();
}
void *PrepareDirectWindow()
{
#ifdef FP_WIN32_DIRECT
    if (WindowsDirectWindow.HostLost(ghMainWnd)) {
        ResetVulkanDirectFrame();
        WindowsDirectWindow.Destroy();
        DirectShown=LiveGpuShown=false;
        DirectSurfaceRequested=false;
    }
    auto window=WindowsDirectWindow.Get(ghMainWnd);
    if (window) DirectSurfaceRequested=true;
    return window;
#else
    const uint32_t now=SDL_GetTicks();
    if (!DirectSurfaceRequested) {
        if (!RequestDirectSurface(true)) return nullptr;
        DirectSurfaceRequested=true;
        DirectSurfaceLastRequest=now;
    }
    auto *window=GetDirectWindow();
    if (window && (ANativeWindow_getWidth(window)<=0 || ANativeWindow_getHeight(window)<=0)) {
        ANativeWindow_release(window);
        window=nullptr;
    }
    if (!window && uint32_t(now-DirectSurfaceLastRequest)>=250) {
        // Never time out into CPU. Re-request only on a bounded cadence.
        RequestDirectSurface(true);
        DirectSurfaceLastRequest=now;
    }
    return window;
#endif
}
using LiveProfileClock=std::chrono::steady_clock;
double LiveElapsed(LiveProfileClock::time_point start)
{
    return std::chrono::duration<double,std::milli>(LiveProfileClock::now()-start).count();
}
struct LiveFrameProfile {
    bool valid=false;
    uint64_t sequence=0;
    int level=0;
    double setup=0,objects=0,terrain=0,scene=0,copy=0,world=0,surfaceMs=0;
    double draw=0,view=0,blit=0,present=0,interval=0;
    VulkanFrameTiming gpu{};
};
LiveFrameProfile LiveProfileCurrent{},LiveProfileLast{};
LiveProfileClock::time_point LiveProfileLastEnd{};
uint32_t LiveProfileLogTick=0;
AutoDiagnostics PassiveDiagnostics;
bool PassiveGpuObserved = false;
DiagBackend PassiveGpuBackend = DiagBackend::Cpu2D;
int PassiveGpuLevel = -1;
LiveProfileClock::time_point PassiveLevelChangeStart {};
LiveProfileClock::time_point PassiveLevelResetDone {};
LiveProfileClock::time_point PassiveLevelLoadDone {};
LiveProfileClock::time_point PassiveLevelSurfaceRequested {}, PassiveLevelSurfaceReady {};
uint64_t PassiveLevelSurfaceMisses = 0;
DiagFrame PassiveFrame{};
ReadbackTotals PassiveReadbackStart{};
bool PassiveFrameActive=false,PassiveFrameDropped=false,PassivePathReady=false;
uint32_t PassiveLastFlush=0;
LiveProfileClock::time_point PassiveLastFrameEnd{};
std::string PassiveRoot;
std::future<bool> PassiveWrite;
bool PassiveExportQueued=false, PassiveExportWriting=false, PassiveRotatePending=true;
uint32_t MinimalOverlayTick=0;
DiagBackend MinimalOverlayBackend=DiagBackend::Cpu2D;
std::array<char,96> MinimalOverlayText{};

bool GeometryLabShowOverlay=false;
uint32_t GeometryLabWarmupMs=1000, GeometryLabDurationMs=12000;
bool GeometryLabClockStarted=false;
uint32_t GeometryLabRequestedAt=0;

DiagnosticsOverlay EffectiveDiagnosticsOverlay()
{
    if (GeometryLabRunning && GeometryLabClockStarted && !GeometryLabShowOverlay && uint32_t(SDL_GetTicks()-GeometryLabStart)>=GeometryLabWarmupMs)
        return DiagnosticsOverlay::Off;
    return *GetOptions().Graphics.diagnosticsOverlay;
}
const char *PassiveBridgeReason=nullptr,*PassiveLastBridgeReason=nullptr;


void ClearLiveProfile()
{
    LiveProfileCurrent={};LiveProfileLast={};LiveProfileLastEnd={};LiveProfileLogTick=0;
}
#endif
constexpr std::array<int, 6> TouchFovPresets { 60, 81, 95, 110, 125, 140 };
size_t TouchFovIndex = 3;
#ifndef __ANDROID__
bool Enabled = true;
#endif
// Render camera only; native isometric controls and simulation stay active in ISO3D.
bool IsoWorldRequested=false;
[[maybe_unused]] bool PreferredIso3D=false;
bool IsoCapture=false;
double IsoScreenOriginX=0;
bool Captured = false;
bool AttackHeld = false;
bool SniperZoom = false;
bool SpellHeld = false;
bool CursorReleased = false;
bool CameraReady = false;
std::optional<Direction> PendingIsoFacing;
void ApplyPendingIsoFacing();
bool VerticalLook = true;
bool PickingInteraction = false;
double Yaw = Pi / 4;
double Pitch = 0;
Vec2 Camera { 0, 0 };
double CameraFeetHeight = 0.;
ArchitectureHeightPresentation PlayerHeightPresentation;
bool PlayerHeightReady=false,PlayerHeightAnimating=false;
uint32_t PlayerHeightTick=0;
Vec2 PlayerHeightPosition{};
double ArchitectureFootHeight(Vec2 p);
void ResetPresentedFootHeight()
{
    PlayerHeightPresentation.Reset();
    PlayerHeightReady=false;PlayerHeightAnimating=false;
    CameraFeetHeight=0.;
}
void UpdatePresentedFootHeight(Vec2 p);
double ViewEyeHeight() { return EyeHeight+(IsoCapture?0.:CameraFeetHeight); }
bool FreeValid = false;
Vec2 FreePosition { 0, 0 };
Vec2 FreePrevious { 0, 0 };
uint32_t FreeTickTime = 0;

bool AuthoredFreeFits(Vec2 p);
bool ArchitectureSceneTileBlocked(Point position);
bool FreeBlocked(int x, int y)
{
    const Point tile { x, y };
    if(FirstPersonArchitectureMovementActive())return ArchitectureSceneTileBlocked(tile);
    return !InDungeonBounds(tile) || dPiece[x][y] == 0
        || !IsTileWalkable(tile)
        || (leveltype == DTYPE_TOWN && !PosOkPlayer(*MyPlayer, tile));
}

bool FreeMatchesPlayer()
{
    return FreeValid && !gbIsMultiplayer && MyPlayer != nullptr
        && !MyPlayer->isWalking() && !MyPlayer->_pLvlChanging
        && !MyPlayer->hasNoLife()
        && Tile(FreePosition.x) == MyPlayer->position.tile.x
        && Tile(FreePosition.y) == MyPlayer->position.tile.y;
}
uint32_t FrameTime = 0;
uint32_t HitTime = 0;
int TargetHP = 0;
int PreviousTarget = -1;
std::array<bool, 6> Keys {}; // forward, backward, left, right, turn left/right
std::array<bool, 4> PendingSteps {};
Vec2 MovementError { 0, 0 };
Vec2 PreviousMovement { 0, 0 };
int DiagnosticLevel = -1;
int DiagnosticEndLevel = 16;
int DiagnosticFirstLevel = 0;
int DiagnosticTownView = -1;
int DiagnosticObjectMap = -1;
int DiagnosticQuest = 0;
bool DiagnosticGameplay = false;
bool GameplayTownDone = false;
bool GameplayDungeonDone = false;
int GameplayStage = 0;
int GameplayObject = -1;
int GameplayMonster = -1;
int GameplayValue = 0;
int GameplayItem = -1;
uint32_t GameplayTime = 0;
uint32_t GameplayActionTime = 0;
std::string GameplayShot;
uint32_t DiagnosticTourDwell = 4000;
double DiagnosticEntryYaw = Pi / 4;
int DiagnosticFrame = 0;
bool DiagnosticAdvance = false;
bool DiagnosticTour = false;
uint32_t DiagnosticStart = 0;
uint32_t DiagnosticStageTime = 0;
std::string DiagnosticDirectory;
bool DiagnosticMovementStarted = false;
bool DiagnosticMovementChecked = false;
Point DiagnosticMovementDestination;

struct Texture {
	std::array<uint8_t, 64 * 64> floor {};
	std::array<std::array<uint8_t, 64 * 128>, 2> wall {};
	std::array<uint8_t, 64 * 256> iso {};
    std::array<uint8_t, 64 * 224> upperCoverage {}; // explicit painted texels, including index zero
	std::array<uint8_t, 64 * 32> foliage {};
	std::array<double, 2> wallCoverage {};
	std::array<double, 2> panelThickness { 0.12, 0.12 };
	std::array<PanelBounds, 2> panelBounds {};
	std::array<bool, 2> completeWallFace {};
	bool hasUpperArt = false;
};
std::map<int, Texture> TileTextures;
std::array<Texture *, MAXTILES> TileTextureLookup {};
std::map<int, Texture> ArchTextures;
int FloorPiece = 0;
int WallPiece = 0;
std::array<int, 2> WallMaterialPiece {};
std::array<uint8_t, 64 * 64> CeilingMaterial {};
KayoSurfaceTiles KayoSurfaceMaterials;
PropMaterialAtlas KayoHellSky;
std::array<uint8_t, 64 * 128> PlainWallMaterial {};
int PlainWallPiece = 0;
int PlainWallFace = 0;
std::array<std::array<int8_t, MAXDUNY>, MAXDUNX> StairTiles {};

struct Stairway {
	int minX, minY, maxX, maxY;
	bool up;
	bool alongY;
	bool reverse;
	bool spiral = false;
};
std::vector<Stairway> Stairways;
std::vector<Point> StairRails;
uint16_t WallFrame = 0;

struct SpritePixels {
	int width;
	int height;
	std::vector<uint8_t> pixels;
	int bottomPadding = 0;
    mutable bool reliefAnalyzed = false;
    mutable std::shared_ptr<const ActorReliefGrid> actorRelief {};
    mutable bool warpAnalyzed=false;
    mutable std::optional<ActorWarpProfile> warpProfile {};
};
struct StaticProp {
    Vec2 position;
    SpritePixels art;
    double elevation;
    PropVolume procedural {};
    uint64_t architectureOwner=0;
    std::vector<size_t> sourceCells{}; // all successfully replaced runtime source cells
    bool suppressed=false; // computed from current transformed scene ownership
    int nativeGroup=0,nativeX=0,nativeY=0;
    std::vector<uint8_t> nativeUpper{}; // native fallback contributors (parallel to sourceCells)
    std::vector<size_t> nativeActive{}; // current visible subset
};
std::vector<StaticProp> TerrainProps;
bool KayoWholeWorld=false, KayoSourceTerrain=false, KayoSourceStructures=false, KayoSourceAttempted=false, KayoTownTerrain=false;
SourceLightField FrameSourceLighting;
std::vector<KayoWorldInstance> KayoTownGroundBatches;
ArchitectureCatalog KayoRuntimeKit;
std::shared_ptr<const ArchitectureMaterials> KayoRuntimeKitMaterials;
struct KayoObjectMeshCache { Point position{}; int type=-1; unsigned pose=0; std::vector<PropVolume> meshes; };
std::map<unsigned,KayoObjectMeshCache> KayoObjectMeshes;
std::map<size_t,std::vector<PropVolume>> KayoStairMeshes;
std::array<std::byte,sizeof(dPiece)> KayoSourcePieces{};
std::array<std::byte,sizeof(dSpecial)> KayoSourceSpecials{};
std::array<std::byte,sizeof(dObject)> KayoSourceObjects{};
std::array<std::byte,sizeof(StairTiles)> KayoTerrainStairs{};
std::array<uint8_t, size_t(MAXDUNX)*MAXDUNY> KayoStructureCoverage{};
KayoSceneProvider KayoProvider=nullptr;
KayoCleanGridProvider KayoGridProvider=nullptr;
uint64_t KayoCurrentLayoutSignature=0;
ArchitectureCatalog ActiveArchitectureCatalog;
std::shared_ptr<const ArchitectureMaterials> ActiveArchitectureMaterials;
std::vector<ArchitectureEdit> ArchitectureEdits;
std::vector<PropVolume> ArchitectureEditedMeshes;
ArchitectureCollisionGrid ArchitectureNavigation;
SurfaceGrid TownSurfaces;
bool TownSurfacesLoaded=false,TownSurfacesWritable=false;
std::string TownSurfaceFile;
void LoadTownSurfaces()
{
    if(TownSurfacesLoaded)return;
    TownSurfacesLoaded=true;
    TownSurfaces.Reset(MAXDUNX,MAXDUNY);
    const auto root=paths::ConfigPath();
    if(root.empty())return;
    TownSurfaceFile=root;
    if(TownSurfaceFile.back()!='/'&&TownSurfaceFile.back()!='\\')TownSurfaceFile+='/';
    TownSurfaceFile+="world-surfaces-v1.txt";
    std::ifstream in(TownSurfaceFile);
    if(in) {
        if(!TownSurfaces.Read(in)) {
            LogError("Invalid world surfaces; original file preserved");
            return;
        }
    } else if(FileExists(TownSurfaceFile))return;
    TownSurfacesWritable=true;
}
bool SaveTownSurfaces(const SurfaceGrid &candidate)
{
    return TownSurfacesWritable && WriteDiagnosticReportAtomically(TownSurfaceFile,
        [&](std::ostream &out){candidate.Write(out);});
}
uint64_t ArchitectureNavigationRevision=0;
std::vector<ArchitectureDeletion> ArchitectureDeletedOrigins;
std::vector<uint8_t> ArchitectureDeletedCells;
bool ArchitectureDeletionsLoaded=false,ArchitectureDeletionStoreReady=false;
std::string ArchitectureDeletionFile;
bool ArchitectureEditorOpen=false,ArchitectureEditsLoaded=false,ArchitectureDirty=false;
uint32_t ArchitectureSelectedId=0;
uint64_t ArchitectureSelectedOwner=0;
size_t ArchitectureNextModel=0;
unsigned ArchitectureScaleAxis=0;
unsigned ArchitecturePrecision=0;
bool ArchitectureBlankMode=false,ArchitectureBlankCameraReady=false;
bool RecipePreviewActive=false;
// Legacy source retained for developer builds only; no runtime unlock.
constexpr bool HelysLegacyWorldUnlocked=false;
bool RuntimeRecipeGenerator=false;
RecipePrimitive RecipePreviewPrimitive=RecipePrimitive::Ring;
PropVolume RecipePreviewMesh;
ArchitectureCollisionGrid RecipePreviewCollision;
Vec2 RecipePreviewRoot{};
double RecipePreviewYaw=0,RecipePreviewPitch=0;
std::shared_ptr<const PropSharedMaterials> RecipePreviewMaterials;
// Dormant until a dedicated shadow-only renderer is designed.
constexpr bool ActorMakerEnabled=false;
bool ActorWorkshopMode=false,ActorWorkshopGrid=false;
Vec2 ActorWorkshopRoot{};
double ActorWorkshopOriginalYaw=0,ActorWorkshopOriginalPitch=0;
const std::array<uint8_t,64*64> ActorWorkshopFloor=[] {
    std::array<uint8_t,64*64> pixels{};
    for(int y=0;y<64;++y)for(int x=0;x<64;++x)pixels[y*64+x]=uint8_t(PAL16_GRAY+(x==0||y==0?8:3));
    return pixels;
}();
VisualHull ActorWorkshopHull;
std::optional<WorkshopIndexedViews> ActorWorkshopTexture;
#ifdef __ANDROID__
std::optional<WorkshopHistory> ActorWorkshopHistory;
WorkshopOp ActorWorkshopTool=WorkshopOp::Carve;
unsigned ActorWorkshopSize=1,ActorWorkshopStrength=2;
std::string ActorWorkshopStatus;
bool ActorWorkshopDirty=false;
bool ActorWorkshopCatalogOpen=false;
size_t ActorWorkshopSelected=0;
int ActorWorkshopProfile=0;
struct WorkshopCatalogEntry {std::string name;WorkshopSeed seed;std::optional<WorkshopColorViews> colors{};};
std::string ActorWorkshopTextureSeed;
std::vector<WorkshopCatalogEntry> ActorWorkshopCatalog;
#endif
Vec2 ArchitectureBlankCamera{};
// Experimental, opt-in; regular sprites and native simulation remain unchanged.
ActorReliefMode ReliefMode=ActorReliefMode::Off;
bool ActorWarpEnabled=false;
ActorReliefEvidence ReliefEvidence {};
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
bool CompactDevOpen=false;
bool HelysItemPickerOpen=false;
size_t HelysItemPage=0;
std::string HelysItemPickerStatus;
constexpr size_t HelysItemsPerPage=6;
#ifdef __ANDROID__
bool CompactMenuOpen=false,CompactHud=false;
#endif
Vec2 ArchitectureMapCenter{},ArchitecturePin{};
bool ArchitectureMapReady=false,ArchitecturePinValid=false,ArchitectureMapCollision=false;
ArchitectureCategory ArchitectureBrowseCategory=ArchitectureCategory::All;
unsigned ArchitecturePickScope=0; // 0 all, 1 automatic, 2 new, 3 hidden
bool ArchitectureMapGround=true;
double ArchitectureMapZoom=4.;
#ifdef __ANDROID__
bool ArchitectureMapFingerActive=false,ArchitectureMapDragged=false;
SDL_FingerID ArchitectureMapFinger=0;
Point ArchitectureMapStart{};
Vec2 ArchitectureMapDragOrigin{};
#endif
#endif
std::string ArchitectureEditorStatus;
std::string ArchitectureEditFile;

// Separate config-path transaction: loading an older native save (or a
// stale transform record) never reinstates a deleted automatic origin.
void LoadArchitectureDeletions()
{
    if(ArchitectureDeletionsLoaded)return;
    ArchitectureDeletionsLoaded=true;
    ArchitectureDeletionFile=paths::ConfigPath();
    if(ArchitectureDeletionFile.empty())return;
    if(ArchitectureDeletionFile.back()!='/'&&ArchitectureDeletionFile.back()!='\\')ArchitectureDeletionFile+='/';
    ArchitectureDeletionFile+="architecture-deleted-origins-v1.txt";
    std::ifstream in(ArchitectureDeletionFile);
    if(in) {
        if(!ReadArchitectureDeletions(in,ArchitectureDeletedOrigins,size_t(MAXDUNX)*MAXDUNY)) {
            LogError("Invalid architecture deletion file, preserving it");return;
        }
    } else if(FileExists(ArchitectureDeletionFile)) {
        LogError("Cannot read architecture deletion file");return;
    }
    ArchitectureDeletedCells=ArchitectureDeletionMask(ArchitectureDeletedOrigins,size_t(MAXDUNX)*MAXDUNY);
    ArchitectureDeletionStoreReady=true;
}
bool SaveArchitectureDeletions(const std::vector<ArchitectureDeletion> &candidate)
{
    if(!ArchitectureDeletionStoreReady||ArchitectureDeletionFile.empty())return false;
    return WriteDiagnosticReportAtomically(ArchitectureDeletionFile,[&](std::ostream &out){WriteArchitectureDeletions(out,candidate);});
}

// Construct only on load or user interaction, not on each frame.
bool BuildArchitectureEditMeshes(const std::vector<ArchitectureEdit> &edits,std::vector<PropVolume> &meshes)
{
    size_t triangles=0;
    std::vector<PropVolume> result;
    for(const auto &e:edits) {
        if(!ArchitectureEditValid(e,ActiveArchitectureCatalog.size(),MAXDUNX,MAXDUNY))return false;
        if(e.hidden||!ActiveArchitectureCatalog[e.model].available){result.emplace_back();continue;}
        auto mesh=InstantiateArchitectureTransform(ActiveArchitectureCatalog,e.model,e.root,e.z,e.yaw,e.scale,
            PropPrimitive::Authored,ActiveArchitectureMaterials);
        if(mesh.faces.empty()||mesh.faces.size()>ArchitectureEditTriangleLimit-triangles)return false;
        triangles+=mesh.faces.size();result.push_back(std::move(mesh));
    }
    meshes=std::move(result);return true;
}
void LoadArchitectureEdits()
{
    if(ArchitectureEditsLoaded||ActiveArchitectureCatalog.empty())return;
    ArchitectureEditsLoaded=true;
    ArchitectureEditFile=paths::ConfigPath();
    if(ArchitectureEditFile.empty()){ArchitectureEditorStatus="No storage path";return;}
    if(ArchitectureEditFile.back()!='/'&&ArchitectureEditFile.back()!='\\')ArchitectureEditFile+='/';
    ArchitectureEditFile+=ArchitectureBlankMode?"architecture-blank-v1.txt":"architecture-edits-v1.txt";
    std::ifstream in(ArchitectureEditFile);
    if(!in)return;
    std::vector<ArchitectureEdit> edits;
    if(!ReadArchitectureEdits(in,edits,ActiveArchitectureCatalog.size(),MAXDUNX,MAXDUNY)
        ||(ArchitectureBlankMode&&std::any_of(edits.begin(),edits.end(),[](const auto &e){return e.owner!=0;}))) {
        ArchitectureEditorStatus="Invalid saved edits; ignored";return;
    }
    if(!ArchitectureBlankMode)edits.erase(std::remove_if(edits.begin(),edits.end(),[](const auto &e){
        return ArchitectureOriginDeleted(ArchitectureDeletedOrigins,e.owner);
    }),edits.end());
    if(!BuildArchitectureEditMeshes(edits,ArchitectureEditedMeshes)) {
        ArchitectureEditorStatus="Invalid saved meshes; ignored";return;
    }
    ArchitectureEdits=std::move(edits);
    ArchitectureEditorStatus="Saved edits loaded";
}
bool SaveArchitectureEdits()
{
    if(ArchitectureEditFile.empty())return false;
    const bool saved=WriteDiagnosticReportAtomically(ArchitectureEditFile,[&](std::ostream &out){WriteArchitectureEdits(out,ArchitectureEdits);});
    if(saved)ArchitectureDirty=false;
    ArchitectureEditorStatus=saved?"Saved locally":"Save failed; edits still in memory";
    return saved;
}
bool ArchitectureOwnerPresent(uint64_t owner)
{
    if(!owner)return true;
    if(ArchitectureOriginDeleted(ArchitectureDeletedOrigins,owner))return false;
    return std::any_of(TerrainProps.begin(),TerrainProps.end(),[&](const auto &p){return p.architectureOwner==owner;});
}
std::optional<size_t> ArchitectureOverrideIndex(uint64_t owner)
{
    if(!owner)return std::nullopt;
    for(size_t i=0;i<ArchitectureEdits.size();++i)
        if(ArchitectureEdits[i].owner==owner&&i<ArchitectureEditedMeshes.size())return i;
    return std::nullopt;
}
std::array<unsigned,static_cast<size_t>(PropPrimitive::Count)> PropGeneratorCounts {};
unsigned PropGeneratorCandidates = 0;
std::array<unsigned,5> PropGeneratorRejects {}; // no anchor, connected, special, elevation, shape
// CPU play must not depend on diagnostic scene capture. Capture is opt-in;
// only already-decoded terrain is inspected, after a successful CPU frame.
std::shared_ptr<SceneFrame> CapturingScene;
std::shared_ptr<const SceneFrame> LastScene;
bool CaptureEveryFrame=false, CaptureNextFrame=false;
// Collection-only traversal uses existing builders, never rasterizes pixels.
bool CollectOnly=false;
bool CaptureFailed=false;
// Temporary, opt-in single-player QA aid. Never serialized.
bool QaMode = false;
// Once an automatic QA session starts, all save IO stays in its own directory
// until process exit. Never switch back to the original live-save directory.
bool AutoQaSession = false;
// Interactive lab uses the same process-lifetime save isolation.
bool QaSandboxSession=false, QaSandboxGod=true;
QaPauseState QaSandboxPause {};
bool QaSandboxMenuOpen=false;
// Presentation-only native actor bench. Native gameplay and save isolation
// remain owned by the existing QA sandbox; never generate or export game assets.
bool NativeBenchMode=false, NativeBenchPending=false;
struct NativeBenchActor {size_t index;uint32_t itemSeed;size_t type;};
std::vector<NativeBenchActor> NativeBenchActors;
bool NativeBenchActive()
{
    return NativeBenchMode&&QaSandboxSession&&!AutoQaSession&&!gbIsMultiplayer&&leveltype!=DTYPE_TOWN;
}
bool NativeBenchContains(size_t index)
{
    if(index>=MaxMonsters)return false;
    const auto &monster=Monsters[index];
    return !monster.isInvalid&&std::any_of(NativeBenchActors.begin(),NativeBenchActors.end(),[&](const auto &actor){
        return actor.index==index&&actor.itemSeed==monster.rndItemSeed&&actor.type==monster.levelType;
    })&&std::find(ActiveMonsters,ActiveMonsters+ActiveMonsterCount,index)!=ActiveMonsters+ActiveMonsterCount;
}
bool ActorCanvasGridActive(){return ActorWorkshopMode||NativeBenchActive()||RecipePreviewActive;}

bool ArchitectureDeletionScope()
{
    return leveltype==DTYPE_TOWN&&!gbIsMultiplayer&&!QaSandboxSession&&!AutoQaSession;
}
bool ArchitectureBlankActive()
{
    return NativeBenchActive()||((ArchitectureBlankMode||ActorWorkshopMode||RecipePreviewActive)&&leveltype==DTYPE_TOWN&&!gbIsMultiplayer&&!QaSandboxSession&&!AutoQaSession);
}
bool KayoWholeWorldActive(){return KayoWholeWorld&&!ArchitectureBlankActive()&&!gbIsMultiplayer&&!QaSandboxSession&&!AutoQaSession;}
bool KayoTerrainOwnedActive(){return (KayoWholeWorld||KayoSourceTerrain||KayoTownTerrain)&&!ArchitectureBlankActive()&&!gbIsMultiplayer&&!QaSandboxSession&&!AutoQaSession;}

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
int QaSandboxLevel=1, QaSandboxSpellLevel=5, QaSandboxItem=0;
size_t QaSandboxMonster=0;
std::string QaSandboxMessage;

void FinishGeometryLab(const char *reason)
{
    if (!GeometryLabRunning && !GeometryLabPending) return;
    const uint32_t now=SDL_GetTicks();
    const uint32_t elapsed=GeometryLabClockStarted ? now-GeometryLabStart : 0;
    QaSandboxMessage=reason;
    PassiveDiagnostics.Event(now,currlevel,uint64_t(1)<<19,
        std::string(reason)+"; stage_elapsed_ms="+std::to_string(elapsed));
    GeometryLabMesh.reset();
    GeometryLabPending=GeometryLabRunning=GeometryLabClockStarted=false;
    QaSandboxMenuOpen=QaSandboxSession;
}

void StartGeometryLabClock()
{
    if (!GeometryLabRunning || GeometryLabClockStarted) return;
    GeometryLabClockStarted=true;
    GeometryLabStart=SDL_GetTicks();
    PassiveDiagnostics.Event(GeometryLabStart,currlevel,uint64_t(1)<<19,
        "Geometry Lab started; warmup_ms="+std::to_string(GeometryLabWarmupMs)+
        " measurement_ms="+std::to_string(GeometryLabDurationMs)+
        " timed_overlay="+(GeometryLabShowOverlay?"configured":"off"));
}
#endif
std::array<char, 96> CaptureError {};
uint64_t SceneSequence=0;

// CAP diagnostics are independent of mouse capture and weapon/UI drawing.
void DrawSceneCaptureStatus(const Surface &out)
{
    if ((!CaptureFailed && !LastScene) || out.w() <= 16 || out.h() < 108)
        return;
    const int reportWidth = std::min(out.w(), 560);
    const int reportX = (out.w() - reportWidth) / 2;
    std::string first, second;
    if (CaptureFailed) {
        const std::string error(CaptureError.data());
        const auto separator = error.find(": ");
        first = error.substr(0, separator);
        if (separator != std::string::npos)
            second = error.substr(separator + 2);
    } else {
        const auto &scene = *LastScene;
        first = std::string(scene.Complete() ? "CAP OK" : "CAP PARTIAL")
            + " M " + std::to_string(scene.materials.Images().size())
            + " T " + std::to_string(scene.triangles.size())
            + " B " + std::to_string(scene.billboards.size());
        second = "P " + std::to_string(scene.panels.size())
            + " Missing " + std::to_string(scene.missingTerrainMaterials + scene.missingPanelMaterials + scene.invalidTiles)
            + " Mesh skipped " + std::to_string(scene.invalidMeshTriangles);
    }
    DrawHalfTransparentRectTo(out, reportX, 70, reportWidth, 36);
    DrawString(out, first, Rectangle { { reportX + 4, 71 }, { reportWidth - 8, 17 } },
        { .flags = UiFlags::ColorWhite | UiFlags::AlignCenter });
    if (!second.empty())
        DrawString(out, second, Rectangle { { reportX + 4, 88 }, { reportWidth - 8, 17 } },
            { .flags = UiFlags::ColorWhite | UiFlags::AlignCenter });
}

void AbortSceneCapture(const char *stage, const char *reason)
{
    CapturingScene.reset();
    LastScene.reset();
    CaptureEveryFrame=false;
    CaptureNextFrame=false;
    CaptureFailed=true;
    std::snprintf(CaptureError.data(), CaptureError.size(), "CAP ERR %s: %s", stage, reason);
    LogError("Core2 scene capture disabled at {}: {}", stage, reason);
}

template<class Fn>
void RecordScene(const char *stage, Fn &&record)
{
    if(!CapturingScene)return;
    try {
        record(*CapturingScene);
    } catch(const std::exception &error) {
        AbortSceneCapture(stage, error.what());
    } catch(...) {
        AbortSceneCapture(stage, "unknown error");
    }
}
bool TerrainPropsReady = false,TownPropsDeletionApplied=false;
std::map<const uint8_t *, SpritePixels> SpriteCache;
// Cache the live native town tile IDs, including quest-driven updates.
std::array<uint16_t, MAXDUNX * MAXDUNY> TownPropPieces {};
std::array<uint8_t, MAXDUNX * MAXDUNY> TownPropSpecials {}, TownVegetationSpecialClaimed {};

struct Billboard {
	Vec2 position;
	ClxSprite sprite;
	const uint8_t *translation;
	int light;
	double scale;
	double elevation;
	bool floorContact = false;
	SceneEntityId entity {};
    bool warpRequested=false;
    std::optional<ClxSprite> warpNeighbor {};
    double warpWeight=0;
    bool energyField=false;
    std::optional<ClxSprite> thrusterBack{},thrusterFront{};
};

bool Modal()
{
	return InGameMenu() || invflag || CharFlag || SpellbookFlag || QuestLogIsOpen
	    || SpellSelectFlag || IsStashOpen || IsVisualStoreOpen || DoomFlag || DropGoldFlag
	    || IsWithdrawGoldOpen || !MyPlayer->HoldItem.isEmpty() || !gbActive
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
	    || IsPlayerInStore() || qtextflag || HelpFlag || ChatLogFlag || PauseMode != 0
#endif
	    ;
}

int WorldHeight()
{
	return std::max(64, std::min(static_cast<int>(GetViewportHeight()), GetMainPanel().position.y));
}

Vec2 ActorLocation(Point tile, const AnimationInfo &anim, Direction direction, bool walking,bool interpolate=true)
{
	Vec2 position { tile.x + 0.5, tile.y + 0.5 };
	if (walking) {
		// Avoid converting the fractional walking animation to integer
		// isometric pixel offsets and then converting those pixels back.
		const Displacement step(direction);
		const double progress = std::clamp(static_cast<double>(anim.getAnimationProgress(interpolate)) / AnimationInfo::baseValueFraction, 0.0, 1.0);
		position = position + Vec2 { static_cast<double>(step.deltaX), static_cast<double>(step.deltaY) } * progress;
	}
	return position;
}

bool WallAt(int x, int y)
{
	const Point tile { x, y };
	if (!InDungeonBounds(tile) || dPiece[x][y] == 0)
		return true;
	// Closed doors have their own sprites. Their native SOL/collision data remains authoritative.
	const Object *object = FindObjectAtPosition(tile);
	if (object != nullptr && object->_oDoorFlag)
		return false;
	return IsTileSolid(tile);
}

bool KayoStructureCovered(int x,int y)
{
    return InDungeonBounds({x,y}) && KayoStructureCoverage[size_t(x)*MAXDUNY+y]!=0
        && !ArchitectureBlankActive() && !gbIsMultiplayer && !QaSandboxSession && !AutoQaSession;
}
bool VisualWallAt(int x, int y)
{
    if(KayoStructureCovered(x,y))return false;
	if (leveltype == DTYPE_TOWN)
		return false;
	if (InDungeonBounds({ x, y }) && StairTiles[x][y] != 0)
		return false;
	// Lava, pools, gravestones and other small obstacles stop walking but
	// do not block light or missiles. They are not room-height walls.
	if (InDungeonBounds({ x, y }) && TileHasAny({ x, y }, TileProperties::Solid)
	    && !TileHasAny({ x, y }, TileProperties::BlockLight | TileProperties::BlockMissile))
		return false;
	return WallAt(x, y);
}

int StairKind(int piece)
{
	switch (leveltype) {
	case DTYPE_CATHEDRAL:
		if (piece >= 126 && piece <= 139) return 1;
		if (piece >= 105 && piece <= 117) return -1;
		break;
	case DTYPE_CATACOMBS:
		if ((piece >= 265 && piece <= 267) || (piece >= 557 && piece <= 559)) return 1;
		if (piece >= 268 && piece <= 271) return -1;
		break;
	case DTYPE_CAVES:
		if ((piece >= 169 && piece <= 182) || (piece >= 547 && piece <= 559)) return 1;
		if (piece >= 161 && piece <= 168) return -1;
		break;
	case DTYPE_HELL:
		if (piece == 81 || piece == 82 || piece == 89 || (piece >= 420 && piece <= 428)) return 1;
		if (piece == 119 || (piece >= 129 && piece <= 132)) return -1;
		break;
	default: break;
	}
	return 0;
}

void BuildStairways()
{
	for (int i = 0; i < numtrigs; ++i) {
		const Point trigger = trigs[i].position;
		if(!InDungeonBounds(trigger)||StairTiles[trigger.x][trigger.y]!=0)continue;
		const int kind = StairKind(dPiece[trigger.x][trigger.y]);
		if (kind == 0) continue;
		// Connected stair pieces belong to this entrance. A rectangular
		// neighbourhood can accidentally merge a nearby town-warp staircase.
		std::vector<Point> pieces { trigger };
		std::array<std::array<bool, MAXDUNY>, MAXDUNX> visited {};
		visited[trigger.x][trigger.y] = true;
		for (size_t index = 0; index < pieces.size(); ++index)
			for (int dx = -1; dx <= 1; ++dx)
				for (int dy = -1; dy <= 1; ++dy) {
					const Point next = pieces[index] + Displacement { dx, dy };
					if (!InDungeonBounds(next) || visited[next.x][next.y]
					    || std::abs(next.x - trigger.x) > 5 || std::abs(next.y - trigger.y) > 5
					    || StairKind(dPiece[next.x][next.y]) != kind) continue;
					visited[next.x][next.y] = true;
					pieces.push_back(next);
				}
		Stairway stairs { MAXDUNX, MAXDUNY, -1, -1, kind > 0, true, true };
		for (const Point piece : pieces) {
				const int x = piece.x, y = piece.y;
				// Preserve the original side columns. The upward flight replaces
				// only its blocked step cells; its landing/trigger stays at floor level.
				if (kind > 0 && (!IsTileSolid({ x, y }) || TileHasAny({ x, y }, TileProperties::TransparentLeft | TileProperties::TransparentRight))) continue;
				stairs.minX = std::min(stairs.minX, x);
				stairs.maxX = std::max(stairs.maxX, x + 1);
				stairs.minY = std::min(stairs.minY, y);
				stairs.maxY = std::max(stairs.maxY, y + 1);
			}
		if (stairs.maxX < 0 && kind > 0) {
			// Catacombs stair backs are solid transparent-face pieces. They
			// still need a flight when no opaque stair-back cell exists.
			for (const Point piece : pieces) {
					const int x = piece.x, y = piece.y;
					if (!IsTileSolid({ x, y })) continue;
					stairs.minX = std::min(stairs.minX, x); stairs.maxX = std::max(stairs.maxX, x + 1);
					stairs.minY = std::min(stairs.minY, y); stairs.maxY = std::max(stairs.maxY, y + 1);
				}
		}
		if (stairs.maxX < 0) continue;
        // Only a validated flight may suppress native stair presentation.
        for(const auto p:pieces)StairTiles[p.x][p.y]=static_cast<int8_t>(kind);
		if (kind > 0)
			for (const Point piece : pieces) {
					const int x = piece.x, y = piece.y;
					if (IsTileSolid({ x, y }) && TileHasAny({ x, y }, TileProperties::TransparentLeft | TileProperties::TransparentRight)
					    && (x < stairs.minX || x >= stairs.maxX || y < stairs.minY || y >= stairs.maxY)) {
						StairTiles[x][y] = 1;
						StairRails.push_back({ x, y });
					}
			}
		double best = -1e9;
		for (int edge = 0; edge < 4; ++edge) {
			int score = 0;
			const bool alongY = edge >= 2;
			const bool reverse = (edge & 1) != 0;
			const int coordinate = alongY ? (reverse ? stairs.maxY : stairs.minY - 1) : (reverse ? stairs.maxX : stairs.minX - 1);
			for (int side = alongY ? stairs.minX : stairs.minY; side < (alongY ? stairs.maxX : stairs.maxY); ++side) {
				const Point tile = alongY ? Point { side, coordinate } : Point { coordinate, side };
				if (InDungeonBounds(tile) && !TileHasAny(tile, TileProperties::Solid | TileProperties::BlockMissile)) ++score;
			}
			// The landing's native trigger identifies the front of the flight.
			// Counting open neighbours alone can choose a side corridor and
			// present a tall slab to the player arriving at the actual entrance.
			const double side = alongY
			    ? std::clamp(trigger.x + 0.5, static_cast<double>(stairs.minX), static_cast<double>(stairs.maxX))
			    : std::clamp(trigger.y + 0.5, static_cast<double>(stairs.minY), static_cast<double>(stairs.maxY));
			const double front = alongY ? (reverse ? stairs.maxY : stairs.minY) : (reverse ? stairs.maxX : stairs.minX);
			const Vec2 entrance = alongY ? Vec2 { side, front } : Vec2 { front, side };
			const double distance = std::hypot(entrance.x - trigger.x - 0.5, entrance.y - trigger.y - 0.5);
			const double quality = (score > 0 ? 100.0 : 0.0) - distance * 10 + score * 0.1;
			if (quality > best) { best = quality; stairs.alongY = alongY; stairs.reverse = reverse; }
		}
		// The native isometric art can put an entire flight into one cell.
		// Give it a usable visual run inside the solid backing, keeping the
		// landing and every walkable cell unchanged.
		// Catacombs up entrances use the native round stair tower, not a
		// straight flight compressed into its single blocked cell.
		stairs.spiral = stairs.up && leveltype == DTYPE_CATACOMBS && stairs.maxX - stairs.minX == 1 && stairs.maxY - stairs.minY == 1;
		if (stairs.up && !stairs.spiral)
			while ((stairs.alongY ? stairs.maxY - stairs.minY : stairs.maxX - stairs.minX) < 3) {
				const int back = stairs.alongY ? (stairs.reverse ? stairs.minY - 1 : stairs.maxY) : (stairs.reverse ? stairs.minX - 1 : stairs.maxX);
				const int sideLow = stairs.alongY ? stairs.minX : stairs.minY;
				const int sideHigh = stairs.alongY ? stairs.maxX : stairs.maxY;
				bool solid = true;
				for (int side = sideLow; side < sideHigh; ++side) {
					const Point tile = stairs.alongY ? Point { side, back } : Point { back, side };
					if (!InDungeonBounds(tile) || !IsTileSolid(tile)) { solid = false; break; }
				}
				if (!solid) break;
				for (int side = sideLow; side < sideHigh; ++side)
					if (stairs.alongY) StairTiles[side][back] = 1; else StairTiles[back][side] = 1;
				if (stairs.alongY) {
					if (stairs.reverse) --stairs.minY; else ++stairs.maxY;
				} else {
					if (stairs.reverse) --stairs.minX; else ++stairs.maxX;
				}
			}
		Stairways.push_back(stairs);
		LogVerbose("First person: stairs {} trigger {},{}, bounds {},{} to {},{}, alongY={}, reverse={}", kind, trigger.x, trigger.y, stairs.minX, stairs.minY, stairs.maxX, stairs.maxY, stairs.alongY, stairs.reverse);
	}
}

bool TargetBlocked(int x, int y)
{
	if (!InDungeonBounds({ x, y }) || dPiece[x][y] == 0
	    || TileHasAny({ x, y }, TileProperties::BlockLight | TileProperties::BlockMissile))
		return true;
	const Object *object = FindObjectAtPosition({ x, y });
	return object != nullptr && object->_oDoorFlag && object->_oSolidFlag;
}

void UpdateCamera()
{
	if (MyPlayer == nullptr)
		return;
	Camera = ActorLocation(MyPlayer->position.tile, MyPlayer->AnimInfo, MyPlayer->_pdir, MyPlayer->isWalking());
    if (FreeMatchesPlayer()) {
        const double alpha = std::min(1.0, double(SDL_GetTicks() - FreeTickTime) / std::max(1, int(gnTickDelay)));
        const Vec2 interpolated = FreePrevious + (FreePosition - FreePrevious) * alpha;
        Camera = (FreeCircleFits(interpolated, FreeBlocked)&&AuthoredFreeFits(interpolated)) ? interpolated : FreePosition;
    } else {
        FreeValid = false;
    }
    if(ArchitectureBlankActive()) {
        if(!ArchitectureBlankCameraReady) {
            ArchitectureBlankCamera=Camera;ArchitectureBlankCameraReady=true;
        }
        Camera=ArchitectureBlankCamera;
    }
	if (!CameraReady) {
		const Displacement dir(MyPlayer->_pdir);
		Yaw = std::atan2(static_cast<double>(dir.deltaY), static_cast<double>(dir.deltaX));
		Pitch = 0;
		CameraReady = true;
	}
}

double ViewDirectionAngle(Direction direction, Vec2 position)
{
	const Displacement facing(direction);
	const double angle = std::atan2(static_cast<double>(facing.deltaY), static_cast<double>(facing.deltaX))
	    - std::atan2(Camera.y - position.y, Camera.x - position.x);
	return angle;
}

Direction ViewDirection(Direction direction,Vec2 position)
{
	const int sector = static_cast<int>(std::lround(ViewDirectionAngle(direction,position) / (Pi / 4)));
	return static_cast<Direction>((sector % 8 + 8) % 8);
}

ClxSprite MonsterSprite(const Monster &monster, Vec2 position,bool warp=false,std::optional<ClxSprite> *neighbor=nullptr,double *weight=nullptr)
{
	MonsterGraphic graphic = MonsterGraphic::Stand;
	switch (monster.getVisualMonsterMode()) {
	case MonsterMode::MoveNorthwards: case MonsterMode::MoveSouthwards: case MonsterMode::MoveSideways:
		graphic = MonsterGraphic::Walk; break;
	case MonsterMode::MeleeAttack: case MonsterMode::RangedAttack: case MonsterMode::Charge:
		graphic = MonsterGraphic::Attack; break;
	case MonsterMode::HitRecovery: graphic = MonsterGraphic::GotHit; break;
	case MonsterMode::Death: graphic = MonsterGraphic::Death; break;
	case MonsterMode::SpecialMeleeAttack: case MonsterMode::FadeIn: case MonsterMode::FadeOut:
	case MonsterMode::SpecialStand: case MonsterMode::SpecialRangedAttack: case MonsterMode::Heal:
		graphic = MonsterGraphic::Special; break;
	default: break;
	}
    const auto &anim=monster.type().getAnimData(graphic);
    const int frame=monster.animInfo.getFrameToUseForRendering(!FirstPersonQaSandboxActorsFrozen());
    if(warp&&neighbor&&weight&&anim.sprites&&anim.sprites->isSheet()&&anim.sprites->sheet().numLists()==8) {
        const auto pair=ActorNearestDirectionPair(ViewDirectionAngle(monster.direction,position));
        const auto first=anim.spritesForDirection(static_cast<Direction>(pair.source));
        const auto second=anim.spritesForDirection(static_cast<Direction>(pair.neighbor));
        if(first&&second&&first->numSprites()==second->numSprites()&&frame>=0&&frame<int(first->numSprites())) {
            const auto source=(*first)[frame],other=(*second)[frame];
            if(source!=other&&pair.weight>0&&source.width()==other.width()&&source.height()==other.height()
                &&source.width()<=512&&source.height()<=512) {*neighbor=other;*weight=pair.weight;}
            return source;
        }
    }
    const auto sprites=anim.spritesForDirection(ViewDirection(monster.direction, position));
    if(!sprites||sprites->numSprites()==0)return (*monster.animInfo.sprites)[frame];
    return (*sprites)[std::clamp(frame,0,int(sprites->numSprites())-1)];
}

int LightAt(int x, int y, double distance, bool side = false)
{
	if (leveltype == DTYPE_TOWN)
		return SceneLight(true,0,distance,side,NumLightingLevels);
	if (!InDungeonBounds({ x, y }))
		return NumLightingLevels - 1;
	return SceneLight(false,dLight[x][y],distance,side,NumLightingLevels);
}

uint8_t Shade(uint8_t color, int light)
{
	// Tristram's first 128 colors are not arranged as dungeon lighting ramps.
	// Its native artwork already includes shadows; dungeon tables corrupt them.
	if (leveltype == DTYPE_TOWN) return color;
	return LightTables[std::clamp(light, 0, static_cast<int>(NumLightingLevels) - 1)][color];
}

Texture &GetTexture(int piece)
{
	if (piece <= 0 || piece >= MAXTILES)
		piece = FloorPiece;
	if (TileTextureLookup[piece] != nullptr)
		return *TileTextureLookup[piece];
	auto [entry, inserted] = TileTextures.try_emplace(piece);
	Texture &texture = entry->second;
	TileTextureLookup[piece] = &texture;
	if (!inserted || pDungeonCels == nullptr)
		return texture;

	auto &iso = texture.iso;
	auto pixel = [&](int x, int y) -> uint8_t & { return iso[std::clamp(y, 0, 255) * 64 + std::clamp(x, 0, 63)]; };
    const auto writePixel=[&](int x,int y,uint8_t c) {
        pixel(x,y)=c;
        if(y>=0&&y<224&&x>=0&&x<64)texture.upperCoverage[size_t(y)*64+x]=1;
    };
	for (int i = 0; i < static_cast<int>(MicroTileLen); ++i) {
		const LevelCelBlock block = DPieceMicros[piece].mt[i];
		if (!block.hasValue())
			continue;
		if (i >= 2) texture.hasUpperArt = true;
		const uint8_t *src = GetDunFrame(pDungeonCels.get(), block.frame());
		// The native loader extracts floor foliage and writes triangle pixels at the
		// start of these frames while retaining the original TransparentSquare tag.
		const bool floorBlock = i < 2 && !HasAnyOf(SOLData[piece], TileProperties::Solid | TileProperties::BlockMissile);
		const TileType type = floorBlock ? (i == 0 ? TileType::LeftTriangle : TileType::RightTriangle) : block.type();
		const bool triangle = type == TileType::LeftTriangle || type == TileType::RightTriangle;
		const bool trapezoid = type == TileType::LeftTrapezoid || type == TileType::RightTrapezoid;
		const bool left = type == TileType::LeftTriangle || type == TileType::LeftTrapezoid;
		for (int row = 0; row < (triangle ? 31 : 32); ++row) {
			const int y = 255 - (i / 2) * 32 - row;
			const int base = (i % 2) * 32;
			if (type == TileType::TransparentSquare) {
				for (int x = 0, runs = 0; x < 32 && runs < 64; ++runs) {
					const int run = static_cast<int8_t>(*src++);
					if (run <= 0) {
						x -= run;
					} else {
						for (int n = 0; n < run; ++n, ++x)
							if (x < 32) writePixel(base + x, y, *src++);
					}
				}
			} else {
				const int count = triangle ? (row < 16 ? 2 * (row + 1) : 2 * (31 - row))
				    : trapezoid && row < 16 ? 2 * (row + 1) : 32;
				const int start = left ? 32 - count : 0;
				for (int x = 0; x < count; ++x)
					writePixel(base + start + x, y, *src++);
			}
		}
		if (floorBlock && block.type() == TileType::TransparentSquare) {
			const uint8_t *foliage = GetDunFrameFoliage(pDungeonCels.get(), block.frame());
			for (int row = 0; row < 16; ++row) {
				for (int x = 0, runs = 0; x < 32 && runs < 64; ++runs) {
					const int run = static_cast<int8_t>(*foliage++);
					if (run <= 0) x -= run;
					else for (int n = 0; n < run; ++n, ++x) {
						const uint8_t color = *foliage++;
						if (x < 32) texture.foliage[(15 - row) * 64 + (i % 2) * 32 + x] = color;
					}
				}
			}
		}
	}
	// Invert the isometric diamond to recover a square floor texture from the original art.
	for (int y = 0; y < 64; ++y) {
		for (int x = 0; x < 64; ++x) {
			const double u = (x + 0.5) / 64;
			const double v = (y + 0.5) / 64;
			const int sx = std::clamp(static_cast<int>(32 + (u - v) * 31), 0, 63);
			const int sy = std::clamp(static_cast<int>(225 + (u + v) * 15), 225, 255);
			texture.floor[y * 64 + x] = pixel(sx, sy);
		}
	}
	// Rectify the two complete isometric wall faces, retaining mortar, baseboards,
	// carvings and vertical continuity instead of repeating one 32-pixel fragment.
	for (int face = 0; face < 2; ++face) {
		for (int y = 0; y < 128; ++y)
			for (int x = 0; x < 64; ++x) {
				const int localX = x / 2;
				// Walls rise from the far edges of the floor diamond. Its near
				// edges slope the other way and leave diagonal mortar after rectification.
				const int ground = face == 0 ? 240 - localX / 2 : 225 + localX / 2;
				const int sy = ground - (127 - y) * WallArtHeight / 128;
				texture.wall[face][y * 64 + x] = pixel(face * 32 + localX, sy);
			}
		texture.wallCoverage[face] = static_cast<double>(std::count_if(texture.wall[face].begin(), texture.wall[face].end(), [](uint8_t color) { return color != 0; })) / texture.wall[face].size();
		texture.panelThickness[face] = PanelThickness(texture.wall[face]);
		texture.panelBounds[face] = FindPanelBounds(texture.wall[face]);
		texture.completeWallFace[face] = IsCompleteWallFace(texture.wall[face]);
	}
	return texture;
}

bool ReadKayoBundledAsset(const std::string& path,std::vector<uint8_t>& bytes)
{
    bytes.clear();size_t size=0;auto file=OpenAsset(path,size);
    if(!file.ok()||size<8||size>KayoPackLimit)return false;
    bytes.resize(size);if(file.read(bytes.data(),bytes.size()))return true;bytes.clear();return false;
}
void PrepareKayoBundledSurfaces()
{
    KayoSurfaceMaterials={};KayoHellSky={};
    if(leveltype==DTYPE_HELL) {
        std::vector<uint8_t> sky;
        if(!ReadKayoBundledAsset("kayo/hellsky.bin",sky)||!ParseKayoSky(sky,KayoHellSky))
            if(ReadKayoBundledAsset("kayo/hellsky.khs",sky))ParseKayoSky(sky,KayoHellSky);
    }
    const char* theme=(leveltype==DTYPE_CATHEDRAL||leveltype==DTYPE_CATACOMBS)?"cathedral":leveltype==DTYPE_CRYPT?"crypt":leveltype==DTYPE_CAVES?"caves":leveltype==DTYPE_HELL?"hell":nullptr;
    if(!theme)return;
    const int parts=(leveltype==DTYPE_CATHEDRAL||leveltype==DTYPE_CATACOMBS)?3:leveltype==DTYPE_CRYPT?2:leveltype==DTYPE_HELL?1:4;
    TownVolumePalette palette{};
    for(size_t i=0;i<palette.size();++i)palette[i]={logical_palette[i].r,logical_palette[i].g,logical_palette[i].b};
    KayoFptMaterials materials;
    std::vector<uint8_t> pack;
    const bool nativeBin=ReadKayoBundledAsset("kayo/dungeontex.bin",pack)&&ParseKayoFpt(pack,palette,materials,theme);
    if(!nativeBin)for(int part=0;part<parts;++part) {
        std::vector<uint8_t> bytes;
        if(!ReadKayoBundledAsset(std::string("kayo/")+theme+"-"+std::to_string(part)+".fpt",bytes)
            ||!ParseKayoFpt(bytes,palette,materials))return;
    }
    // The credited Hell pack contains generic structural materials only.
    // Reuse them as a neutral surface fallback rather than derive art.
    if(leveltype==DTYPE_HELL) {
        const auto stone=materials.find("hell/stone"),pillar=materials.find("hell/pillar");
        if(stone!=materials.end()&&pillar!=materials.end()) {
            const auto floor=stone->second,wall=pillar->second;
            materials.try_emplace("hell/floor",floor);
            materials.try_emplace("hell/wall",wall);
        }
    }
    KayoSurfaceMaterials=BakeKayoSurfaceTiles(materials,theme,RoomHeight);
    FilterKayoSurfaceTiles(KayoSurfaceMaterials,palette);
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"WORLD KAYO bundled materials="+std::to_string(materials.size())+(nativeBin?" FPT1 BIN":" legacy FPT")+(KayoSurfaceMaterials.valid?" active":" fallback"));
#endif
}
void FindTerrainDefaults()
{
	if (FloorPiece != 0)
		return;
	std::map<uint16_t, int> wallFrames;
	std::map<int, int> floorFrequency;
	std::map<int, int> wallFrequency;
	for (int x = 0; x < MAXDUNX; ++x) {
		for (int y = 0; y < MAXDUNY; ++y) {
			const int piece = dPiece[x][y];
			if (piece == 0)
				continue;
			if (!TileHasAny({ x, y }, TileProperties::Solid | TileProperties::BlockMissile))
				++floorFrequency[piece];
			if (IsTileSolid({ x, y }))
				++wallFrequency[piece];
			if (IsTileSolid({ x, y })) {
				for (int i = 2; i < std::min(6, static_cast<int>(MicroTileLen)); ++i) {
					const LevelCelBlock block = DPieceMicros[piece].mt[i];
					if (block.hasValue() && block.type() == TileType::Square)
						++wallFrames[block.frame()];
				}
			}
		}
	}
	int most = 0;
	for (const auto &[piece, count] : floorFrequency)
		if (count > most) { most = count; FloorPiece = piece; }
	most = 0;
	for (const auto &[piece, count] : wallFrequency)
		if (count > most) { most = count; WallPiece = piece; }
	most = 0;
	for (const auto &[frame, count] : wallFrames)
		if (count > most) { most = count; WallFrame = frame; }
	for (int face = 0; face < 2; ++face) {
		double bestScore = 0;
		for (const auto &[piece, count] : wallFrequency) {
			if (leveltype != DTYPE_TOWN && !HasAnyOf(SOLData[piece], face == 0 ? TileProperties::TransparentLeft : TileProperties::TransparentRight))
				continue;
			const double coverage = GetTexture(piece).wallCoverage[face];
			if (coverage < 0.55)
				continue;
			const double score = count * coverage * coverage;
			if (score > bestScore) { bestScore = score; WallMaterialPiece[face] = piece; }
		}
		if (WallMaterialPiece[face] == 0) WallMaterialPiece[face] = WallPiece;
	}
	double plainCoverage = 0;
	for (int face = 0; face < 2; ++face) {
		const Texture &texture = GetTexture(WallMaterialPiece[face]);
		if (texture.wallCoverage[face] > plainCoverage) {
			plainCoverage = texture.wallCoverage[face];
			PlainWallPiece = WallMaterialPiece[face];
			PlainWallFace = face;
		}
	}
	// The original art has no top-down ceiling. Rectify its stone masonry
	// into a matching overhead material, independently from the floor.
	const Texture &masonry = GetTexture(PlainWallPiece);
	PlainWallMaterial = masonry.wall[PlainWallFace];
	// Seal transparent padding at the top/bottom of a solid wall's material.
	// Actual open arches keep their separate alpha mask.
	for (int pass = 0; pass < 16; ++pass) {
		const auto previous = PlainWallMaterial;
		for (int y = 0; y < 128; ++y)
			for (int x = 0; x < 64; ++x) {
				const int index = y * 64 + x;
				if (previous[index] != 0) continue;
				for (const int neighbor : { index - 64, index + 64, index - 1, index + 1 })
					if (neighbor >= 0 && neighbor < 64 * 128 && previous[neighbor] != 0) { PlainWallMaterial[index] = previous[neighbor]; break; }
			}
	}
	for (int y = 0; y < 64; ++y)
		for (int x = 0; x < 64; ++x) {
			uint8_t color = leveltype == DTYPE_HELL ? GetTexture(FloorPiece).floor[y * 64 + x] : PlainWallMaterial[(24 + y) * 64 + x];
			if (color == 0) color = GetTexture(FloorPiece).floor[y * 64 + x];
			CeilingMaterial[y * 64 + x] = color;
		}
    PrepareKayoBundledSurfaces();
	LogVerbose("First person: materials floor={}, walls={}/{}", FloorPiece, WallMaterialPiece[0], WallMaterialPiece[1]);
	BuildStairways();
}

void ExportDungeonModules()
{
    if (leveltype == DTYPE_TOWN || DiagnosticDirectory.empty()) return;
    std::ofstream csv(DiagnosticDirectory + "/modules-" + std::to_string(currlevel) + ".csv");
    csv << "leveltype,mx,my,x,y,id,p0,p1,p2,p3,s0,s1,s2,s3,solidMask,specialMask,doorMask\n";
    for (int mx = 0; mx < DMAXX; ++mx) for (int my = 0; my < DMAXY; ++my) {
        const auto m = ReadDungeonModule(mx, my, dungeon[mx][my], [](int x, int y) {
            const Point tile { x, y };
            const Object *object = FindObjectAtPosition(tile);
            return ModuleCell { dPiece[x][y], dSpecial[x][y], IsTileSolid(tile),
                object != nullptr && object->_oDoorFlag };
        });
        csv << static_cast<int>(leveltype) << ',' << mx << ',' << my << ',' << m.x << ',' << m.y << ',' << m.id;
        for (const auto &c : m.cells) csv << ',' << c.piece;
        for (const auto &c : m.cells) csv << ',' << c.special;
        csv << ',' << m.solidMask << ',' << m.specialMask << ',' << m.doorMask << '\n';
    }
}

void ExportTerrainAtlas()
{
    ExportDungeonModules();
	std::map<int, int> frequencies;
	for (int x = 0; x < MAXDUNX; ++x)
		for (int y = 0; y < MAXDUNY; ++y)
			if (dPiece[x][y] != 0) ++frequencies[dPiece[x][y]];
	std::vector<std::pair<int, int>> pieces(frequencies.begin(), frequencies.end());
	std::sort(pieces.begin(), pieces.end(), [](const auto &a, const auto &b) { return a.second > b.second; });
	const int count = std::min(64, static_cast<int>(pieces.size()));
	OwnedSurface atlas(8 * 192, ((count + 7) / 8) * 280);
	std::memset(atlas.begin(), 0, static_cast<size_t>(atlas.pitch()) * atlas.h());
	SDLC_SetSurfacePalette(atlas.surface, Palette.get());
	std::ofstream metadata(DiagnosticDirectory + "/terrain-" + std::to_string(currlevel) + ".csv");
	metadata << "piece,count,properties,frames\n";
	std::ofstream map(DiagnosticDirectory + "/map-" + std::to_string(currlevel) + ".csv");
	map << "x,y,piece,properties,light,special,object,monster\n";
	for (int x = 0; x < MAXDUNX; ++x)
		for (int y = 0; y < MAXDUNY; ++y)
			map << x << ',' << y << ',' << dPiece[x][y] << ',' << static_cast<int>(SOLData[dPiece[x][y]]) << ',' << static_cast<int>(dLight[x][y]) << ',' << static_cast<int>(dSpecial[x][y]) << ',' << static_cast<int>(dObject[x][y]) << ',' << static_cast<int>(dMonster[x][y]) << '\n';
	for (const auto &[piece, frequency] : pieces) {
		metadata << piece << ',' << frequency << ',' << static_cast<int>(SOLData[piece]) << ',';
		for (int block = 0; block < static_cast<int>(MicroTileLen); ++block) metadata << DPieceMicros[piece].mt[block].data << ';';
		metadata << '\n';
	}
	for (int n = 0; n < count; ++n) {
		const auto [piece, frequency] = pieces[n];
		const Texture &texture = GetTexture(piece);
		const int ox = (n % 8) * 192;
		const int oy = (n / 8) * 280;
		for (int y = 0; y < 256; ++y)
			for (int x = 0; x < 64; ++x) atlas[{ ox + x, oy + y }] = texture.iso[y * 64 + x];
		for (int y = 0; y < 128; ++y)
			for (int x = 0; x < 64; ++x) {
				atlas[{ ox + 64 + x, oy + y }] = texture.wall[0][y * 64 + x];
				atlas[{ ox + 128 + x, oy + y }] = texture.wall[1][y * 64 + x];
			}
		for (int y = 0; y < 64; ++y)
			for (int x = 0; x < 64; ++x) atlas[{ ox + 64 + x, oy + 160 + y }] = texture.floor[y * 64 + x];
		DrawString(atlas, std::to_string(piece) + ": " + std::to_string(frequency), Point { ox + 4, oy + 260 });
	}
	const std::string name = DiagnosticDirectory + "/terrain-" + std::to_string(currlevel) + ".bmp";
	SDL_SaveBMP(atlas.surface, name.c_str());
	if (pSpecialCels) {
		OwnedSurface specialAtlas(static_cast<int>(pSpecialCels->numSprites()) * 128, 256);
		std::memset(specialAtlas.begin(), 0, static_cast<size_t>(specialAtlas.pitch()) * specialAtlas.h());
		SDLC_SetSurfacePalette(specialAtlas.surface, Palette.get());
		for (size_t i = 0; i < pSpecialCels->numSprites(); ++i)
			RenderClxSprite(specialAtlas, (*pSpecialCels)[i], { static_cast<int>(i) * 128, 0 });
		SDL_SaveBMP(specialAtlas.surface, (DiagnosticDirectory + "/special-" + std::to_string(currlevel) + ".bmp").c_str());
	}
	if (leveltype == DTYPE_TOWN) {
		OwnedSurface townAtlas(6144, 3328);
		std::memset(townAtlas.begin(), 0, static_cast<size_t>(townAtlas.pitch()) * townAtlas.h());
		SDLC_SetSurfacePalette(townAtlas.surface, Palette.get());
		for (int diagonal = 0; diagonal < 192; ++diagonal)
			for (int tx = 0; tx < 96; ++tx) {
				const int ty = diagonal - tx;
				if (ty < 0 || ty >= 96 || dPiece[tx][ty] == 0) continue;
				const Texture &texture = GetTexture(dPiece[tx][ty]);
				const int ox = (tx - ty + 96) * 32;
				const int oy = diagonal * 16;
				for (int y = 0; y < 256 && oy + y < townAtlas.h(); ++y)
					for (int x = 0; x < 64 && ox + x < townAtlas.w(); ++x)
						if (texture.iso[y * 64 + x] != 0) townAtlas[{ ox + x, oy + y }] = texture.iso[y * 64 + x];
			}
		SDL_SaveBMP(townAtlas.surface, (DiagnosticDirectory + "/town-native-art.bmp").c_str());
	}
}

const SpritePixels &DecodeSprite(ClxSprite sprite)
{
	if (SpriteCache.size() > 2048)
		SpriteCache.clear();
	auto it = SpriteCache.find(sprite.pixelData());
	if (it != SpriteCache.end())
		return it->second;
	OwnedSurface buffer(sprite.width(), sprite.height());
	std::memset(buffer.begin(), 0, static_cast<size_t>(buffer.pitch()) * buffer.h());
	RenderClxSprite(buffer, sprite, { 0, 0 });
	SpritePixels pixels { buffer.w(), buffer.h(), std::vector<uint8_t>(static_cast<size_t>(buffer.w()) * buffer.h()) };
	for (int y = 0; y < buffer.h(); ++y)
		std::memcpy(pixels.pixels.data() + y * buffer.w(), buffer.at(0, y), buffer.w());
	for (int y = pixels.height - 1; y >= 0; --y) {
		const auto row = pixels.pixels.begin() + y * pixels.width;
		if (std::any_of(row, row + pixels.width, [](uint8_t color) { return color != 0; })) break;
		++pixels.bottomPadding;
	}
	return SpriteCache.emplace(sprite.pixelData(), std::move(pixels)).first->second;
}

void SubmitSceneTriangle(const Surface &out,std::vector<float> &depths,const SoftwareMeshView &view,const WorldTriangle &triangle,uint32_t visualKey=0)
{
    RecordScene("mesh", [&](SceneFrame &scene){scene.AddTriangle(triangle,visualKey);});
    if(CollectOnly)return;
    RasterizeWorldTriangle(out,depths,view,triangle,
        [](uint8_t color,int shadeLevel){return Shade(color,shadeLevel);});
}

void DrawMeshQuad(const Surface &out, std::vector<float> &depths, const std::array<MeshVertex, 4> &vertices, const uint8_t *texture, int textureWidth, int textureHeight, double horizon, double focal, int height, int light)
{
    const WorldQuad quad{vertices,{texture,textureWidth,textureHeight,light}};
    const SoftwareMeshView view{Camera,Yaw,ViewEyeHeight(),horizon,focal,height};
    EmitWorldQuad(quad,[&](const WorldTriangle &triangle){
        SubmitSceneTriangle(out,depths,view,triangle);
    });
}

bool GeometryReview()
{
	return !DiagnosticDirectory.empty() && std::getenv("DEVILUTIONX_FP_OBJECT_VIEW") != nullptr;
}

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
const std::vector<uint32_t> &HorizonRgba(bool gold)
{
    static std::array<std::vector<uint32_t>,2> cached;
    auto &dst=cached[gold?1:0];
    if(!dst.empty())return dst;
    size_t size=0;
    auto file=OpenAsset("two_fronts/event_horizon/field.png",size);
    if(!file.ok()||size<33||size>1024*1024)return dst;
    std::vector<uint8_t> bytes(size);
    if(!file.read(bytes.data(),size))return dst;
#ifdef USE_SDL3
    auto *io=SDL_IOFromConstMem(bytes.data(),size);if(!io)return dst;
    SDLSurfaceUniquePtr image(IMG_LoadPNG_IO(io));SDL_CloseIO(io);
    if(!image)return dst;
    SDLSurfaceUniquePtr converted(SDL_ConvertSurface(image.get(),SDL_PIXELFORMAT_RGBA32));
    if(!converted||!SDL_LockSurface(converted.get()))return dst;
#else
    auto *io=SDL_RWFromConstMem(bytes.data(),int(size));if(!io)return dst;
    SDLSurfaceUniquePtr image(IMG_LoadPNG_RW(io));SDL_RWclose(io);
    if(!image)return dst;
    SDLSurfaceUniquePtr converted(SDL_ConvertSurfaceFormat(image.get(),SDL_PIXELFORMAT_RGBA32,0));
    if(!converted||SDL_LockSurface(converted.get())<0)return dst;
#endif
    if(converted->w==128&&converted->h==192) {
        dst.resize(128*192);
        for(int y=0;y<192;++y)for(int x=0;x<128;++x) {
            const auto *p=static_cast<const uint8_t *>(converted->pixels)+y*converted->pitch+x*4;
            const auto c=two_fronts::EnergyMaterial({p[0],p[1],p[2],p[3]},gold);
            dst[y*128+x]=DirectPremultiply(c[0],c[1],c[2],c[3]);
        }
    }
    SDL_UnlockSurface(converted.get());
    return dst;
}
#endif

// Render the original equipped item's inventory artwork in a screen-space
// overlay. It deliberately does not alter native weapon or blocking logic.
void DrawViewItem(const Surface &out, const Item &item, double centerX, double bottomY,
    double maxWidth, double maxHeight, double angle, int light, bool shieldPose = false)
{
	const int firearm = two_fronts::SonoArtIndex(item._iCurs);
    const bool horizonShield=two_fronts::IsHorizonItem(item.IDidx);
    const SpritePixels &art = DecodeSprite(horizonShield?GetHorizonPoseSprite(two_fronts::HorizonBlockPose(MyPlayer->_pmode==PM_BLOCK,double(MyPlayer->AnimInfo.getAnimationProgress())/AnimationInfo::baseValueFraction),0,MyPlayer->EquippedHorizonVariant()==two_fronts::HorizonVariant::Event):firearm >= 0 ? GetSonoViewModel(firearm) : GetInvItemSprite(item._iCurs + CURSOR_FIRSTITEM));
	if (art.width <= 0 || art.height <= 0 || maxWidth <= 0 || maxHeight <= 0)
		return;
	// Inventory frames may contain transparent padding. Fit the actual item,
	// not its inventory cell rectangle. For shields use a center pivot.
	int x0 = art.width, y0 = art.height, x1 = 0, y1 = 0;
	for (int y = 0; y < art.height; ++y)
		for (int x = 0; x < art.width; ++x)
			if (art.pixels[y * art.width + x] != 0) {
				x0 = std::min(x0, x); x1 = std::max(x1, x + 1);
				y0 = std::min(y0, y); y1 = std::max(y1, y + 1);
			}
	if (x0 >= x1 || y0 >= y1) return;
    // The full-size viewport envelope is constant. Do not normalize the
    // nine Horizon frames independently; that cancels their expansion.
    if(horizonShield){x0=0;y0=0;x1=art.width;y1=art.height;}
    const int itemWidth = x1 - x0, itemHeight = y1 - y0;
    const double scale = horizonShield?two_fronts::HorizonViewScale(maxWidth,maxHeight):std::min(maxWidth / itemWidth, maxHeight / itemHeight);
	const double cs = std::cos(angle), sn = std::sin(angle);
	const double half = itemWidth * scale * 0.5;
	const double tall = itemHeight * scale;
	const double pivotY = shieldPose ? bottomY - tall * 0.5 : bottomY;
	const double sourcePivotY = shieldPose ? itemHeight * 0.5 : itemHeight;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    // Only the source-sized artwork is prepared here. The GPU rasterizes
    // the animated item quad; the native CPU renderer below remains intact.
    if(DirectPrepared) {
        if(horizonShield) {
            const auto &pixels=HorizonRgba(MyPlayer->EquippedHorizonVariant()==two_fronts::HorizonVariant::Event);
            if(!pixels.empty()) {
                VulkanDirectWeapon q;
                // Geometry is identical to the indexed nine-frame sprite;
                // only the source texture uses the higher-resolution RGBA.
                q.corners=DirectItemCorners(centerX,pivotY,itemWidth,itemHeight,scale,angle,sourcePivotY);
                q.texWidth=128;q.texHeight=192;q.clipBottom=unsigned(out.h());
                q.rgba=pixels;
                DirectInput.weapons.push_back(std::move(q));
                return;
            }
        }
        VulkanDirectWeapon q;
        q.corners=DirectItemCorners(centerX,pivotY,itemWidth,itemHeight,scale,angle,sourcePivotY);
        q.texWidth=unsigned(itemWidth);q.texHeight=unsigned(itemHeight);
        q.clipBottom=unsigned(out.h());
        q.rgba.resize(size_t(itemWidth)*itemHeight);
        for(int y=0;y<itemHeight;++y)for(int x=0;x<itemWidth;++x) {
            const uint8_t c=art.pixels[(y0+y)*art.width+x0+x];
            if(c==0)continue;
            const uint8_t shaded=Shade(c,light);
            const auto color=system_palette[shieldPose&&shaded==0?c:shaded];
            q.rgba[size_t(y)*itemWidth+x]=DirectPremultiply(color.r,color.g,color.b,horizonShield?85:255);
        }
        DirectInput.weapons.push_back(std::move(q));
        return;
    }
#endif
	const double radius = std::hypot(half, shieldPose ? tall * 0.5 : tall);
	const int left = std::max(0, static_cast<int>(std::floor(centerX - radius)));
	const int right = std::min(out.w(), static_cast<int>(std::ceil(centerX + radius)));
	const int top = std::max(0, static_cast<int>(std::floor(pivotY - radius)));
	const int bottom = std::min(out.h(), static_cast<int>(std::ceil(pivotY + radius)));
	for (int y = top; y < bottom; ++y) {
		for (int x = left; x < right; ++x) {
			const double dx = x + 0.5 - centerX, dy = y + 0.5 - pivotY;
			const double u = (dx * cs + dy * sn) / scale + itemWidth * 0.5;
			const double v = (-dx * sn + dy * cs) / scale + sourcePivotY;
			if (u < 0 || v < 0 || u >= itemWidth || v >= itemHeight)
				continue;
			const uint8_t c = art.pixels[(y0 + static_cast<int>(v)) * art.width + x0 + static_cast<int>(u)];
			if (c != 0) {
				// Alpha test only: no blending with the dungeon behind the item.
				const uint8_t shaded = Shade(c, light);
				const uint8_t drawColor=shieldPose && shaded == 0 ? c : shaded;
                out[{x,y}]=horizonShield?paletteTransparencyLookup[drawColor][out[{x,y}]]:drawColor;
			}
		}
	}
}

// Foreground model uses the same native ordered GPU triangle overlay as the
// procedural weapon path; CPU fallback projects the very same faces.
bool DrawFirearmModel(const Surface &out,two_fronts::StarterItem id,double bob,bool zoom,inv_body_loc hand=INVLOC_HAND_LEFT,bool dual=false)
{
    const unsigned family=two_fronts::Family(id);
    static std::array<WeaponModel,3> models;
    static std::array<bool,3> tried{};
    static const char *paths[]={"two_fronts/models/pistol.hwm","two_fronts/models/sniper.hwm","two_fronts/models/minigun.hwm"};
    if(!tried[family]){
        tried[family]=true;
        size_t size=0;
        auto file=OpenAsset(paths[family],size);
        if(file.ok()&&size>=12&&size<=50000){
            std::vector<uint8_t> data(size);
            if(file.read(data.data(),size))ParseWeaponModel(data.data(),data.size(),models[family]);
        }
    }
    if(models[family].faces.empty())return false;
    static double rotorAngles[2]={};
    static uint32_t lastTicks[2]={};
    const unsigned handIndex=hand==INVLOC_HAND_RIGHT?1:0;
    auto &rotorAngle=rotorAngles[handIndex];
    auto &last=lastTicks[handIndex];
    const uint32_t now=SDL_GetTicks();
    const double dt=std::min(.10,double(now-last)/1000.0);
    last=now;
    if(family==2)rotorAngle=std::remainder(rotorAngle+dt*26.0*MyPlayer->SonoHandClock(hand).SpinFor(id)/500.0,2*Pi);
    const double elapsed=two_fronts::HasPistolHandShot[handIndex]?double(now-two_fronts::LastPistolHandShotTick[handIndex]):1000.;
    const double recoil=family==0&&elapsed<180?.19*std::sin(Pi*std::pow(elapsed/180.,.45)):0.;
    auto faces=ProjectWeaponModel(models[family],family,out.w(),out.h(),bob,rotorAngle,zoom,recoil,dual&&handIndex==0);
    if(faces.empty())return false;
    if(dual) for(auto &face:faces) for(auto &point:face.points) {
        point[0]=float(point[0]*.70+out.w()*.15);
        point[1]=float(point[1]*.70+out.h()*.30);
    }
    // Placeholder high-contrast palette. Final Two Fronts textures are a later art pass.
    const std::array<std::array<int,3>,5> base{{{{92,135,150}},{{124,128,134}},{{91,163,116}},{{162,120,183}},{{84,102,183}}}};
    const auto &tint=base[static_cast<unsigned>(id)/3];
    std::array<std::array<uint8_t,8>,3> palette{};
    for(unsigned role=0;role<3;++role)for(unsigned shade=0;shade<8;++shade){
        const double k=.44+.10*shade;
        const int r=int(tint[0]*k),g=int(tint[1]*k),b=int(tint[2]*k);
        int best=std::numeric_limits<int>::max();
        for(unsigned i=1;i<256;++i){
            const auto v=logical_palette[i];
            const int dr=int(v.r)-r,dg=int(v.g)-g,db=int(v.b)-b;
            const int d=dr*dr+dg*dg+db*db;
            if(d<best){best=d;palette[role][shade]=uint8_t(i);}
        }
    }
    for(const auto &face:faces){
        const auto color=palette[face.role][face.shade];
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        if(DirectPrepared){
            const double k=.44+.10*face.shade;
            const auto rgba=DirectRgba(uint8_t(tint[0]*k),uint8_t(tint[1]*k),uint8_t(tint[2]*k));
            DirectInput.weaponTriangles.push_back({face.points,{rgba,rgba,rgba},unsigned(out.h())});
            continue;
        }
#endif
        RasterWeaponFace(out,face,color);
    }
    ++two_fronts::WeaponModelFrames[family];
    return true;
}

void DrawViewWeapon(const Surface &output, int viewHeight, bool horizonOnly)
{
	if (Modal() || MyPlayer == nullptr || MyPlayer->hasNoLife()) return;
	horizonOnly = horizonOnly || leveltype == DTYPE_TOWN;
	const Surface out = output.subregionY(0, std::min(viewHeight, output.h()));
	const Item *weapon = &MyPlayer->InvBody[INVLOC_HAND_LEFT];
	if (weapon->isEmpty() || weapon->_itype == ItemType::Shield) weapon = &MyPlayer->InvBody[INVLOC_HAND_RIGHT];
	const ItemType type = weapon->isEmpty() ? ItemType::None : weapon->_itype;
	const bool attacking = MyPlayer->_pmode == PM_ATTACK || MyPlayer->_pmode == PM_RATTACK;
	const double progress = MyPlayer->AnimInfo.getAnimationProgress() / static_cast<double>(AnimationInfo::baseValueFraction);
	const double swing = attacking ? std::sin(progress * Pi) : 0;
	const double angle = -0.20 - (type == ItemType::Bow ? 0.12 : 1.15) * swing;
	const double bob = MyPlayer->isWalking() ? std::sin(progress * 2 * Pi) * viewHeight * 0.008 : 0;
	const int weaponLight = std::clamp(LightAt(MyPlayer->position.tile.x, MyPlayer->position.tile.y, 0), 2, 6);
	const Item *shield = nullptr;
	for (const auto slot : { INVLOC_HAND_LEFT, INVLOC_HAND_RIGHT }) {
		const Item &item = MyPlayer->InvBody[slot];
		if (!item.isEmpty() && item._itype == ItemType::Shield)
			shield = &item;
	}
	// Keep the equipped shield low on the left at rest and raise it smoothly
	// towards the center during the native block animation. It is an opaque
	// foreground item, independent of world geometry/depth and gameplay rolls.
	static double shieldRaise = 0.0;
	static uint32_t shieldLastTick = 0;
	const uint32_t shieldNow = SDL_GetTicks();
	const double dt = std::min(0.10, double(shieldNow - shieldLastTick) / 1000.0);
	shieldLastTick = shieldNow;
	const double goal = shield != nullptr && MyPlayer->_pmode == PM_BLOCK ? 1.0 : 0.0;
	shieldRaise += std::clamp(goal - shieldRaise, -dt * 9.0, dt * 13.0);
	if (shield != nullptr && (!horizonOnly || two_fronts::IsHorizonItem(shield->IDidx))) {
		const bool horizon = two_fronts::IsHorizonItem(shield->IDidx);
        const double pose = horizon ? two_fronts::HorizonGuardPhase(two_fronts::HorizonBlockPose(MyPlayer->_pmode==PM_BLOCK,progress)) : shieldRaise * shieldRaise * (3.0 - 2.0 * shieldRaise);
		DrawViewItem(out, *shield, out.w() * (0.18 + 0.27 * pose),
		    out.h() * (horizon ? 0.94 - 0.09 * pose : 1.02 - 0.14 * pose) + bob * (1.0 - pose),
		    out.w() * (horizon ? 0.33 : 0.27 + 0.11 * pose), out.h() * (horizon ? 0.60 : 0.48 + 0.17 * pose),
		    0.14 - 0.14 * pose, std::min(1, weaponLight), true);
	} else {
		shieldRaise = 0.0;
	}
	if(horizonOnly)return;
	if(MyPlayer->HelysDualFirearms()) {
        for (auto hand : {INVLOC_HAND_LEFT,INVLOC_HAND_RIGHT}) {
            const auto id=MyPlayer->EquippedSonoHand(hand);
            if (!DrawFirearmModel(out,id,bob,false,hand,true))
                DrawViewItem(out,MyPlayer->InvBody[hand],out.w()*(hand==INVLOC_HAND_RIGHT?.78:.25),out.h()*1.02+bob,out.w()*.31,out.h()*.48,0,weaponLight);
        }
        return;
    }
    if (!weapon->isEmpty() && type != ItemType::Shield) {
        if (two_fronts::IsSonoItem(weapon->IDidx)) {
            const auto id=MyPlayer->EquippedSonoWeapon();
            if(two_fronts::FindFirearm(id)!=nullptr&&DrawFirearmModel(out,id,bob,SniperZoom,weapon==&MyPlayer->InvBody[INVLOC_HAND_RIGHT]?INVLOC_HAND_RIGHT:INVLOC_HAND_LEFT))return;
            ++two_fronts::WeaponModelFallbacks;
            const bool spinning = two_fronts::IsGatling(id) && MyPlayer->SonoHandClock(weapon==&MyPlayer->InvBody[INVLOC_HAND_RIGHT]?INVLOC_HAND_RIGHT:INVLOC_HAND_LEFT).SpinFor(id) > 0;
            const double shake = spinning ? std::sin(SDL_GetTicks() * 0.09) * 0.015 : 0;
            DrawViewItem(out, *weapon, out.w() * (SniperZoom ? 0.50 : 0.66), out.h() * 1.02 + bob,
                out.w() * 0.26, out.h() * (SniperZoom ? 0.43 : 0.56), shake, std::min(1, weaponLight));
            return;
        }
        DrawViewItem(out, *weapon, out.w() * (0.80 - swing * 0.12),
		    out.h() * (1.04 - swing * 0.08) + bob,
		    out.w() * 0.30, out.h() * 0.65, angle, weaponLight);
		return;
	}
}

// Read decoded native inputs at runtime; no game art is included in our
// source or APK. Use separate coverage for the special sprites as well,
// so an opaque zero is distinguished from untouched background.
PropSourceImage DecodePropSpecial(int frame)
{
    if(!pSpecialCels||frame<0||frame>=int(pSpecialCels->numSprites()))return {};
    const auto sprite=(*pSpecialCels)[frame];
    const int w=sprite.width(),h=sprite.height();
    if(w<=0||h<=0||w>512||h>512)return {};
    OwnedSurface paint(w,h),mask(w,h);
    std::memset(paint.begin(),0,size_t(paint.pitch())*paint.h());
    std::memset(mask.begin(),255,size_t(mask.pitch())*mask.h());
    RenderClxSprite(paint,sprite,{0,0});RenderClxSprite(mask,sprite,{0,0});
    PropSourceImage out{0,0,w,h,{},{}};
    out.pixels.resize(size_t(w)*h);out.coverage.resize(out.pixels.size());
    for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
        const auto i=size_t(y)*w+x;
        const auto a=paint[{x,y}],b=mask[{x,y}];
        out.pixels[i]=a;out.coverage[i]=a==b;
    }
    return out;
}

PropSourceImage ComposeOwnedPropMaterial(const std::vector<size_t> &owned,Vec2 root,
    bool special,std::map<int,PropSourceImage> &specialCache)
{
    if(owned.empty()||owned.size()>128||!DouglasRoot(root))return {};
    std::vector<size_t> sorted=owned;
    std::sort(sorted.begin(),sorted.end(),[](size_t a,size_t b) {
        const size_t ax=a/MAXDUNY,ay=a%MAXDUNY,bx=b/MAXDUNY,by=b%MAXDUNY;
        return ax+ay!=bx+by?ax+ay<bx+by:ax<bx;
    });
    std::vector<PropSourceLayer> layers,specials;
    for(auto idx:sorted) {
        const int x=int(idx/MAXDUNY),y=int(idx%MAXDUNY);
        if(!InDungeonBounds({x,y})||dPiece[x][y]==0)continue;
        const auto &texture=GetTexture(dPiece[x][y]);
        const double dx=x+.5-root.x,dy=y+.5-root.y;
        const int left=int(std::lround(32*(dx-dy)))-32;
        const int foot=int(std::lround(16*(dx+dy)));
        // Exactly the upper-art band already owned by the generated prop.
        // Ground floor and independent foliage stay in their native pass.
        layers.push_back({left,foot-240,64,224,texture.iso.data(),texture.upperCoverage.data(),64});
        if(special&&dSpecial[x][y]>0&&VegetationSpecial(unsigned(dPiece[x][y]))==unsigned(dSpecial[x][y])) {
            const int frame=dSpecial[x][y]-1;
            auto [it,inserted]=specialCache.try_emplace(frame);
            if(inserted)it->second=DecodePropSpecial(frame);
            const auto &art=it->second;
            if(!art.Valid())return {}; // never report a partial special input as a complete material
            specials.push_back({left,foot-art.height+1,art.width,art.height,art.pixels.data(),art.coverage.data(),art.width});
        }
    }
    // Decorations are painted after all their base contributions, exactly
    // once, and only the already verified special association is admitted.
    layers.insert(layers.end(),specials.begin(),specials.end());
    return ComposePropSource(layers);
}

uint8_t OpaquePropZero()
{
    // Geometry's existing indexed sampler reserves zero for transparency.
    // Preserve opaque zero as closely as possible in the active native palette.
    const auto zero=logical_palette[0];
    unsigned best=32;int distance=std::numeric_limits<int>::max();
    for(unsigned i=32;i<256;++i) {
        const auto c=logical_palette[i];
        const int r=int(c.r)-zero.r,g=int(c.g)-zero.g,b=int(c.b)-zero.b;
        const int d=r*r+g*g+b*b;
        if(d<distance){distance=d;best=i;}
    }
    return uint8_t(best);
}

// Android's packaged catalog deliberately bypasses override paths and MPQ
// search. Do not remove any user files or replace authored scene records.
bool ReadBuiltinArchitecture(std::vector<uint8_t> &data)
{
#ifdef __ANDROID__
    auto *env=DirectEnv();
    if(!env)return false;
    auto activity=DirectActivity();
    if(!activity)return false;
    const auto cls=env->GetObjectClass(activity);
    const auto method=cls?env->GetMethodID(cls,"getAssets","()Landroid/content/res/AssetManager;"):nullptr;
    jobject javaManager=method?env->CallObjectMethod(activity,method):nullptr;
    if(env->ExceptionCheck()){env->ExceptionClear();javaManager=nullptr;}
    bool ok=false;
    if(javaManager) {
        auto *manager=AAssetManager_fromJava(env,javaManager);
        auto *asset=manager?AAssetManager_open(manager,"architecture/local-models.arc",AASSET_MODE_STREAMING):nullptr;
        if(asset) {
            const auto length=AAsset_getLength(asset);
            if(length>0&&size_t(length)==BuiltinArchitectureBytes) {
                data.resize(size_t(length));size_t read=0;
                while(read<data.size()) {
                    const int n=AAsset_read(asset,data.data()+read,data.size()-read);
                    if(n<=0)break;
                    read+=size_t(n);
                }
                ok=read==data.size();
            }
            AAsset_close(asset);
        }
        env->DeleteLocalRef(javaManager);
    }
    if(cls)env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
    return ok;
#else
    size_t bytes=0;
    auto file=OpenAsset("architecture\\local-models.arc",bytes);
    if(!file.ok()||bytes!=BuiltinArchitectureBytes)return false;
    data.resize(bytes);
    return file.read(data.data(),data.size());
#endif
}
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
bool DecodeModelPng(const uint8_t *bytes,size_t size,std::vector<uint8_t> &rgb)
{
    // Reject oversized images before decompression. The decoder only sees
    // embedded PNG data, not a path or URI.
    const std::array<uint8_t,8> sig{137,80,78,71,13,10,26,10};
    if(size<33||!std::equal(sig.begin(),sig.end(),bytes)||std::memcmp(bytes+12,"IHDR",4)!=0)return false;
    auto be=[](const uint8_t *p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|uint32_t(p[3]);};
    auto w=be(bytes+16),h=be(bytes+20);
    if(!w||!h||w>1024||h>1024)return false;
#ifdef USE_SDL3
    auto *io=SDL_IOFromConstMem(bytes,size);if(!io)return false;
    SDLSurfaceUniquePtr image(IMG_LoadPNG_IO(io));SDL_CloseIO(io);
    if(!image)return false;
    SDLSurfaceUniquePtr converted(SDL_ConvertSurface(image.get(),SDL_PIXELFORMAT_RGBA32));
    if(!converted||!SDL_LockSurface(converted.get()))return false;
#else
    auto *io=SDL_RWFromConstMem(bytes,int(size));if(!io)return false;
    SDLSurfaceUniquePtr image(IMG_LoadPNG_RW(io));SDL_RWclose(io);
    if(!image)return false;
    SDLSurfaceUniquePtr converted(SDL_ConvertSurfaceFormat(image.get(),SDL_PIXELFORMAT_RGBA32,0));
    if(!converted||SDL_LockSurface(converted.get())<0)return false;
#endif
    rgb.resize(128*128*3);
    for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x){
        const auto *pixel=static_cast<const uint8_t *>(converted->pixels)+(y*unsigned(converted->h)/128)*converted->pitch+(x*unsigned(converted->w)/128)*4;
        std::copy_n(pixel,3,rgb.data()+(y*128+x)*3);
    }
    SDL_UnlockSurface(converted.get());
    return true;
}
namespace fs=std::filesystem;
fs::path CustomModelSourceDirectory()
{
#ifdef __ANDROID__
    std::string path;
    GeometryLabActivity("worldEditorModelDirectory","()Ljava/lang/String;",[&](JNIEnv *env,jobject activity,jmethodID method){
        auto value=static_cast<jstring>(env->CallObjectMethod(activity,method));
        if(value&&!env->ExceptionCheck()) {
            const char *chars=env->GetStringUTFChars(value,nullptr);
            if(chars){path=chars;env->ReleaseStringUTFChars(value,chars);}
            env->DeleteLocalRef(value);
        }
    });
    return fs::u8path(path);
#else
    wchar_t path[MAX_PATH]{};
    if(SUCCEEDED(SHGetFolderPathW(nullptr,CSIDL_PERSONAL,nullptr,SHGFP_TYPE_CURRENT,path)))
        return fs::path(path)/"DevX-Helys-Engine"/"Models";
    return {};
#endif
}
bool ReadGlbFile(const fs::path &path,std::vector<uint8_t> &data)
{
    std::error_code ec;
    if(!fs::is_regular_file(path,ec)||fs::is_symlink(path,ec))return false;
    auto size=fs::file_size(path,ec);
    if(ec||size>GlbMaxBytes||size<20)return false;
    std::ifstream in(path,std::ios::binary);
    if(!in)return false;
    data.resize(size_t(size));
    return bool(in.read(reinterpret_cast<char *>(data.data()),std::streamsize(size)));
}
std::string ModelDisplayName(const fs::path &path)
{
    const auto utf8=path.stem().u8string();
    std::string name(utf8.begin(),utf8.end());
#ifdef __ANDROID__
    // Android stages immutable hash-prefixed names.
    if(name.size()>65&&name[64]=='_')name.erase(0,65);
#endif
    for(auto &c:name)if(uint8_t(c)<32||uint8_t(c)>126)c='?';
    return name.substr(0,40);
}
bool ParseLocalArchitectureModel(const std::vector<uint8_t>& data,const TownVolumePalette& palette,
    ArchitectureModel& model,std::string& error)
{
    if(IsKayoMesh(data))return ParseKayoMesh(data,palette,model,error);
    return ParseGlbModel(data,palette,DecodeModelPng,model,error);
}
size_t RefreshCustomModels(ArchitectureCatalog &catalog,bool scan)
{
    if(catalog.size()<BuiltinArchitectureModels)return 0;
    // Fixed reserved slot numbers prevent missing/renamed files from shifting
    // saved IDs. Never reuse a slot whose immutable cache file exists.
    catalog.resize(BuiltinArchitectureModels);
    ArchitectureModel missing{ArchitectureKind::Prop,1,1,1,{},{}};
    missing.custom=true;missing.available=false;missing.name="Missing custom model";
    catalog.resize(BuiltinArchitectureModels+CustomModelSlots,missing);
    size_t count=0,rejected=0;std::string lastError;
    try {
        TownVolumePalette palette{};
        for(size_t i=0;i<palette.size();++i)palette[i]={logical_palette[i].r,logical_palette[i].g,logical_palette[i].b};
        if(paths::ConfigPath().empty())return 0;
        const auto cache=fs::u8path(paths::ConfigPath())/"custom-models-v1";
        std::error_code ec;fs::create_directories(cache,ec);
        if(ec){ArchitectureEditorStatus="Model cache unavailable";return 0;}
        auto slotPath=[&](size_t i){return cache/("slot-"+std::to_string(i)+".glb");};
        auto namePath=[](fs::path p){p+=".name";return p;};
        std::array<bool,CustomModelSlots> used{};
        std::map<uint64_t,std::vector<size_t>> fingerprints;
        for(size_t i=0;i<CustomModelSlots;++i) {
            const auto path=slotPath(i);
            used[i]=fs::exists(path,ec)||fs::exists(namePath(path),ec);
            if(!used[i])continue;
            std::vector<uint8_t> data;ArchitectureModel model=missing;
            if(!ReadGlbFile(path,data)||!ParseLocalArchitectureModel(data,palette,model,lastError)){++rejected;continue;}
            std::ifstream name(namePath(path));std::getline(name,model.name);
            if(model.name.empty())model.name="Custom "+std::to_string(i+1);
            catalog[BuiltinArchitectureModels+i]=std::move(model);++count;
            fingerprints[ArchitectureCatalogFingerprint(data)].push_back(i);
        }
        const auto source=CustomModelSourceDirectory();
        if(scan&&!source.empty()) {
            fs::create_directories(source,ec);
            std::vector<fs::path> inputs;
            if(!ec)for(fs::directory_iterator it(source,ec),end;!ec&&it!=end&&inputs.size()<128;it.increment(ec)){
                auto ext=it->path().extension().string();std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return char(std::tolower(c));});
                if(ext==".glb"||ext==".fpl"||ext==".bin")inputs.push_back(it->path());
            }
            std::sort(inputs.begin(),inputs.end());
            // Optional independent packs may be packaged through the engine
            // asset layer; keep editor slots deterministic by scanning them first.
            const std::array<const char*,4> bundled{{"kayo/houses.bin","kayo/housemesh.bin","kayo/landmarks.bin","kayo/dungeonkit.bin"}};
            for(size_t inputIndex=0;inputIndex<bundled.size()+inputs.size();++inputIndex){
                const bool packaged=inputIndex<bundled.size();
                const fs::path input=packaged?fs::path(bundled[inputIndex]):inputs[inputIndex-bundled.size()];
                std::vector<uint8_t> data;
                if(packaged) {
                    if(!ReadKayoBundledAsset(bundled[inputIndex],data))continue;
                } else if(!ReadGlbFile(input,data)){++rejected;lastError="Invalid model size";continue;}
                if(data.size()>=4&&(std::memcmp(data.data(),"KWP1",4)==0||std::memcmp(data.data(),"KWP2",4)==0||std::memcmp(data.data(),"KWK1",4)==0))continue; // world package, not an editor model
                std::vector<std::vector<uint8_t>> models;
                if(IsKayoMesh(data)||IsKayoHousePack(data)) {
                    if(!SplitKayoModelPacks(data,models)){++rejected;lastError="Invalid Kayo model pack";continue;}
                } else models.push_back(std::move(data));
                unsigned meshIndex=0;
                for(const auto& data:models) {
                ++meshIndex;
                const auto hash=ArchitectureCatalogFingerprint(data);
                bool duplicate=false;
                for(auto index:fingerprints[hash]){std::vector<uint8_t> cached;if(ReadGlbFile(slotPath(index),cached)&&cached==data){duplicate=true;break;}}
                if(duplicate)continue;
                const auto free=std::find(used.begin(),used.end(),false);
                if(free==used.end()){++rejected;lastError="Custom catalog full";break;}
                ArchitectureModel model=missing;
                if(!ParseLocalArchitectureModel(data,palette,model,lastError)){++rejected;continue;}
                const auto slot=size_t(free-used.begin());const auto dest=slotPath(slot);
                // Rename new binary and retain a marker/name even if the user
                // deletes the binary later. Do not overwrite any old slot.
                auto temp=dest;temp+=".tmp";
                {std::ofstream out(temp,std::ios::binary|std::ios::trunc);out.write(reinterpret_cast<const char*>(data.data()),std::streamsize(data.size()));out.close();if(!out){++rejected;continue;}}
                if(!packaged||model.name.empty()){model.name=ModelDisplayName(input);if(models.size()>1)model.name=model.name.substr(0,32)+" #"+std::to_string(meshIndex);}
                if(model.name.empty())model.name="Custom "+std::to_string(slot+1);
                {std::ofstream name(namePath(dest),std::ios::trunc);name<<model.name<<'\n';name.close();if(!name){++rejected;continue;}}
                fs::rename(temp,dest,ec);if(ec){++rejected;continue;}
                used[slot]=true;fingerprints[hash].push_back(slot);
                catalog[BuiltinArchitectureModels+slot]=std::move(model);++count;
                }
            }
        }
        ArchitectureEditorStatus="Custom "+std::to_string(count)+" / "+std::to_string(CustomModelSlots)+"; rejected "+std::to_string(rejected);
        if(rejected&&!lastError.empty())ArchitectureEditorStatus+=": "+lastError.substr(0,38);
        // Diagnostics omit local filenames and full paths.
        Log("ARCH CUSTOM loaded={} rejected={}",count,rejected);
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"ARCH CUSTOM loaded="+std::to_string(count)+" rejected="+std::to_string(rejected));
    } catch(const std::exception &e) {
        LogError("ARCH CUSTOM import failed: {}",e.what());ArchitectureEditorStatus="Custom catalog read error";
    }
    return count;
}
#endif
// Keep visual masking and collision arbitration on the same protected cells.
// Vegetation specials consumed by an accepted generated tree are not unknown
// interactive specials; all other original special/actor/trigger rules remain.
bool ArchitectureTransitionCell(Point position)
{
    if(!InDungeonBounds(position))return false;
    if(StairTiles[position.x][position.y]!=0)return true;
    for(int i=0;i<numtrigs;++i)if(trigs[i].position==position)return true;
    return false;
}
bool ArchitectureGameplayProtectedCell(Point position)
{
    if(!InDungeonBounds(position)||dPiece[position.x][position.y]==0)return true;
    if(dObject[position.x][position.y]!=0||ArchitectureTransitionCell(position))return true;
    for(const auto &t:Towners)if(t.anim&&t.position==position)return true;
    return false;
}
bool ArchitectureProtectedCell(Point position)
{
    if(ArchitectureGameplayProtectedCell(position))return true;
    const auto idx=size_t(position.x)*MAXDUNY+position.y;
    return dSpecial[position.x][position.y]!=0&&TownVegetationSpecialClaimed[idx]!=uint8_t(dSpecial[position.x][position.y]);
}
// Recompose only native fallback groups affected by a footprint edit, keeping
// unrelated contributors in mixed groups. No source pixels are changed.
void RecomposeNativeProp(StaticProp &prop,const std::vector<size_t> &active)
{
    if(prop.nativeActive==active)return;
    prop.nativeActive=active;
    prop.suppressed=active.empty();
    if(prop.suppressed)return;
    const int grouping=prop.nativeGroup,width=grouping*64,height=256+(grouping-1)*32;
    SpritePixels art{width,height,std::vector<uint8_t>(size_t(width)*height)};
    int minX=width,minY=height,maxX=-1,maxY=-1;
    for(auto idx:active) {
        const auto it=std::find(prop.sourceCells.begin(),prop.sourceCells.end(),idx);
        if(it==prop.sourceCells.end())continue;
        const int x=int(idx/MAXDUNY),y=int(idx%MAXDUNY);
        const int dx=x-prop.nativeX,dy=y-prop.nativeY;
        const Texture &texture=GetTexture(dPiece[x][y]);
        const int ox=(grouping-1+dx-dy)*32,oy=(dx+dy)*16;
        const bool upper=prop.nativeUpper[size_t(it-prop.sourceCells.begin())]!=0;
        for(int py=0;py<240;++py)for(int px=0;px<64;++px) {
            const uint8_t c=py>=224?texture.foliage[(py-224)*64+px]:upper?texture.iso[py*64+px]:0;
            if(!c)continue;
            const int xx=ox+px,yy=oy+py;
            art.pixels[size_t(yy)*width+xx]=c;
            minX=std::min(minX,xx);minY=std::min(minY,yy);
            maxX=std::max(maxX,xx);maxY=std::max(maxY,yy);
        }
    }
    if(maxX<0){prop.suppressed=true;return;}
    SpritePixels cropped{maxX-minX+1,maxY-minY+1,{}};
    cropped.pixels.resize(size_t(cropped.width)*cropped.height);
    for(int y=0;y<cropped.height;++y)
        std::memcpy(cropped.pixels.data()+size_t(y)*cropped.width,art.pixels.data()+size_t(y+minY)*width+minX,cropped.width);
    const double centerX=(minX+maxX+1)*.5-grouping*32;
    prop.position={prop.nativeX+grouping*.5+centerX/64,prop.nativeY+grouping*.5-centerX/64};
    prop.elevation=(grouping*16+225-maxY-1)/32.;
    prop.art=std::move(cropped);
}
SurfaceType TownSurfaceAt(int x,int y)
{
    if(KayoWholeWorldActive()||!ArchitectureDeletionScope()||ArchitectureBlankActive()||!TownSurfacesLoaded)return SurfaceType::Native;
    // Painting validates protected cells. Dynamic actors never change a
    // persisted surface or its visual appearance when entering that tile.
    return TownSurfaces.At(x,y);
}
SurfaceDecision ArchitectureSurfaceDecision(Point position,bool freeMotion)
{
    if(KayoWholeWorldActive()||!ArchitectureDeletionScope()||ArchitectureBlankActive())return {-1,SurfaceBlockReason::Clear};
    const bool valid=InDungeonBounds(position)&&dPiece[position.x][position.y]!=0;
    if(!valid)return {1,SurfaceBlockReason::Invalid};
    const auto state=ArchitectureNavigation.GameplayAt(position.x,position.y,freeMotion);
    const auto kind=TownSurfaceAt(position.x,position.y);
    const bool transition=ArchitectureTransitionCell(position);
    return ResolveSurfaceCollision(kind,valid,transition,
        int(state),transition&&TileHasAny(position,TileProperties::Solid));
}
bool ArchitectureSceneTileBlocked(Point position)
{
    // Geometry base (not ISO center occupancy) plus actual gameplay actors.
    if(ArchitectureSurfaceDecision(position,true).collision!=0)return true;
    const Object *object=FindObjectAtPosition(position);
    if(object!=nullptr&&object->_oSolidFlag)return true;
    const Player *other=PlayerAtPosition(position);
    if(other!=nullptr&&other!=MyPlayer&&!other->hasNoLife())return true;
    return dMonster[position.x][position.y]!=0;
}
int ArchitectureGeneratedCollision(Point position)
{
    return ArchitectureSurfaceDecision(position,Enabled).collision;
}
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
void ReportCollisionReason(Point p,const char *reason)
{
    // Pathfinding issues many speculative queries. Keep this bounded and
    // describe a query, not a confirmed attempted movement.
    static uint32_t previous=0;
    if(MyPlayer==nullptr||!InDungeonBounds(p)||MyPlayer->position.tile.WalkingDistance(p)>2)return;
    const auto now=SDL_GetTicks();
    if(now-previous<750)return;
    previous=now;
    char event[160];
    std::snprintf(event,sizeof(event),"ARCH BLOCK QUERY x=%d y=%d reason=%s mode=%s",p.x,p.y,reason,Enabled?"FPS":"ISO3D");
    PassiveDiagnostics.Event(now,currlevel,0,event);
}
#endif
const std::array<uint8_t,4096> &SurfaceMaterial(SurfaceType kind)
{
    // Original procedural indexed materials, no image or asset dependency.
    static const auto water=[] {
        std::array<uint8_t,4096> pixels{};
        for(int y=0;y<64;++y)for(int x=0;x<64;++x)
            pixels[y*64+x]=uint8_t(PAL16_BLUE+5+((x/8+y/15+(x*y/91))%4));
        return pixels;
    }();
    static const auto bridge=[] {
        std::array<uint8_t,4096> pixels{};
        for(int y=0;y<64;++y)for(int x=0;x<64;++x)
            pixels[y*64+x]=uint8_t(PAL16_BEIGE+(y%16==0?12:5+((x/7+y/16)%4)));
        return pixels;
    }();
    return kind==SurfaceType::Water?water:bridge;
}
double ArchitectureFootHeight(Vec2 p)
{
    return FirstPersonArchitectureMovementActive()?ArchitectureNavigation.FootHeight(p):0.;
}

void UpdatePresentedFootHeight(Vec2 p)
{
    if(!FirstPersonArchitectureMovementActive()||MyPlayer==nullptr) {
        ResetPresentedFootHeight();
        return;
    }
    const auto now=uint32_t(SDL_GetTicks());
    const uint32_t elapsed=now-PlayerHeightTick;
    const auto delta=p-PlayerHeightPosition;
    const double target=ArchitectureFootHeight(p);
    // Initial draw, resumed view or teleport: snap rather than replaying
    // obsolete interpolation. Keep state across FPS/ISO camera switches.
    if(!PlayerHeightReady||elapsed>250||std::hypot(delta.x,delta.y)>2.) {
        PlayerHeightPresentation.Reset(target);
        CameraFeetHeight=target;
    } else {
        CameraFeetHeight=PlayerHeightPresentation.Advance(target,double(elapsed));
    }
    PlayerHeightTick=now;PlayerHeightPosition=p;PlayerHeightReady=true;
    PlayerHeightAnimating=std::abs(CameraFeetHeight-target)>1e-8;
}

bool AuthoredFreeFits(Vec2 p)
{
    const bool fits=KayoWholeWorldActive()||!ArchitectureDeletionScope()||ArchitectureBlankActive()||ArchitectureNavigation.Fits(p);
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if(!fits)ReportCollisionReason({Tile(p.x),Tile(p.y)},"mesh-circle");
#endif
    return fits;
}
int ResolveFloorArt(int x,int y);

PropMaterialAtlas ResolveKayoRuntimeMaterial(int key)
{
    PropMaterialAtlas material;material.width=64;material.height=64;
    if(key<0) {
        const auto& pix=SurfaceMaterial(key==-1?SurfaceType::Water:SurfaceType::Bridge);
        material.pixels.assign(pix.begin(),pix.end());
    } else {
        const auto& pix=GetTexture(key).floor;
        material.pixels.assign(pix.begin(),pix.end());
        const auto& fallback=GetTexture(FloorPiece).floor;
        // Preserve the live indexed surface and its palette cycle. Fill tiny
        // opaque surface-edge gaps from nearby texels before generic backing.
        for(int y=0;y<64;++y)for(int x=0;x<64;++x) {
            const size_t i=size_t(y)*64+x;
            if(material.pixels[i])continue;
            for(int r=1;r<=2&&!material.pixels[i];++r)
                for(int dy=-r;dy<=r&&!material.pixels[i];++dy)
                    for(int dx=-r;dx<=r&&!material.pixels[i];++dx) {
                        if(std::max(std::abs(dx),std::abs(dy))!=r
                            ||x+dx<0||x+dx>=64||y+dy<0||y+dy>=64)continue;
                        material.pixels[i]=pix[size_t(y+dy)*64+x+dx];
                    }
            if(!material.pixels[i])material.pixels[i]=fallback[i];
        }
    }
    return material;
}

// Source open-air ground geometry is separate from physical prop volumes:
// editor collision and origin deletion must never treat floor batches as buildings.
bool BuildKayoTownGround(std::vector<KayoWorldInstance>& output)
{
    std::vector<fp::HelysGroundCell> grid(size_t(MAXDUNX)*MAXDUNY);
    for(int y=0;y<MAXDUNY;++y)for(int x=0;x<MAXDUNX;++x) {
        auto& c=grid[size_t(y)*MAXDUNX+x];c.present=dPiece[x][y]!=0;
        c.z=float(SurfaceHeight(TownSurfaceAt(x,y)));
        c.floorHole=StairTiles[x][y]<0;
    }
    std::vector<fp::HelysGroundQuad> quads;
    if(!fp::BuildHelysGroundGeometry(MAXDUNX,MAXDUNY,grid,quads))return false;
    // Keep the existing renderer's runtime material ownership, not a new
    // asset export. Group by material once, with bounded direct batches.
    std::map<int,std::vector<fp::CleanQuad>> groups;
    for(const auto& q:quads) {
        const auto surface=TownSurfaceAt(q.owner.x,q.owner.y);
        const int key=surface==SurfaceType::Water?-1:surface==SurfaceType::Bridge?-2:
            ResolveFloorArt(q.owner.x,q.owner.y);
        auto quad=q.quad;quad.sourceLiquid=surface==SurfaceType::Water&&quad.normal[2]>.9f;
        groups[key].push_back(quad);
    }
    return BuildKayoRuntimeBatches(groups,ResolveKayoRuntimeMaterial,output);
}

void RebuildArchitectureNavigation();
void BuildTerrainProps()
{
    if(ArchitectureDeletionScope()){LoadArchitectureDeletions();LoadTownSurfaces();}
    const bool deleteOrigins=ArchitectureDeletionScope()&&ArchitectureDeletionStoreReady&&!ArchitectureDeletedOrigins.empty();
    if (leveltype == DTYPE_TOWN) {
        static_assert(sizeof(TownPropPieces) == sizeof(dPiece));
        static_assert(sizeof(TownPropSpecials) == sizeof(dSpecial));
        if (TerrainPropsReady && (TownPropsDeletionApplied!=deleteOrigins
            ||std::memcmp(TownPropPieces.data(), dPiece, sizeof(dPiece)) != 0
            || std::memcmp(TownPropSpecials.data(), dSpecial, sizeof(dSpecial)) != 0
            || std::memcmp(KayoTerrainStairs.data(),StairTiles.data(),sizeof(StairTiles))!=0)) {
            TerrainProps.clear();
            TerrainPropsReady = false;
        }
        if (!TerrainPropsReady) {
            std::memcpy(TownPropPieces.data(), dPiece, sizeof(dPiece));
            std::memcpy(TownPropSpecials.data(), dSpecial, sizeof(dSpecial));
        }
    }
    // Source geometry is a snapshot, not an immutable level mesh. Door
    // edits and quest/map changes must invalidate both successful and rejected
    // source attempts before the next shared scene is captured.
    if(leveltype!=DTYPE_TOWN&&TerrainPropsReady&&KayoSourceAttempted
        &&(std::memcmp(KayoSourcePieces.data(),dPiece,sizeof(dPiece))!=0
            ||std::memcmp(KayoSourceSpecials.data(),dSpecial,sizeof(dSpecial))!=0
            ||std::memcmp(KayoSourceObjects.data(),dObject,sizeof(dObject))!=0
            ||std::memcmp(KayoTerrainStairs.data(),StairTiles.data(),sizeof(StairTiles))!=0)) {
        TerrainProps.clear();TerrainPropsReady=false;
    }
    if (TerrainPropsReady) return;
    ArchitectureNavigation.Reset(MAXDUNX,MAXDUNY);
    TerrainPropsReady = true;
    std::memcpy(KayoTerrainStairs.data(),StairTiles.data(),sizeof(StairTiles));
    KayoCurrentLayoutSignature=0; // previous map's provider signature must not survive invalidation
    KayoWholeWorld=false;KayoSourceTerrain=false;KayoSourceStructures=false;KayoSourceAttempted=false;KayoTownTerrain=false;KayoTownGroundBatches.clear();KayoStructureCoverage.fill(0);
    KayoRuntimeKit.clear();KayoRuntimeKitMaterials.reset();KayoObjectMeshes.clear();KayoStairMeshes.clear();
    TownPropsDeletionApplied=deleteOrigins;
    TownVegetationSpecialClaimed.fill(0);
    // Select generic props independently of the fixed native render groups.
    // Only claim upper-art contributors after a complete volume succeeds;
    // keep the exact old fallback grouping for every unclaimed contributor,
    // including the independent native foliage layer.
    PropGeneratorCounts.fill(0);
    PropGeneratorCandidates = 0;
    PropGeneratorRejects.fill(0);
    const bool town=leveltype==DTYPE_TOWN;
    const auto cellIndex=[](int x,int y){return size_t(x)*MAXDUNY+y;};
    std::vector<PropOwnershipCell> ownership(size_t(MAXDUNX)*MAXDUNY);
    std::vector<uint8_t> claimed(ownership.size());
    std::map<int,bool> upperArtCache;
    [[maybe_unused]] unsigned artCells=0,artAnchors=0,solidAnchors=0,claimedCells=0;
    [[maybe_unused]] unsigned presentCells=0,blockerCells=0,nonSolidCells=0,stairCells=0,noArtCells=0;
    [[maybe_unused]] unsigned objectCells=0,specialCells=0,structureRejects=0,oversizedRejects=0;
    [[maybe_unused]] std::array<unsigned,static_cast<size_t>(PropShapeReason::Count)> shapeReasons {};
    for(int x=0;x<MAXDUNX;++x) for(int y=0;y<MAXDUNY;++y) {
        const Point tile{x,y};
        const auto idx=cellIndex(x,y);
        const bool deleted=deleteOrigins&&ArchitectureDeletedCells[idx]!=0;
        if(deleted)claimed[idx]=1;
        const int piece=dPiece[x][y];
        if(piece==0)continue;
        ++presentCells;
        auto &cell=ownership[cellIndex(x,y)];
        cell.solid=TileHasAny(tile,TileProperties::Solid);
        cell.special=dObject[x][y]!=0 || dSpecial[x][y]!=0 || StairTiles[x][y]!=0;
        objectCells += dObject[x][y]!=0;
        specialCells += dSpecial[x][y]!=0;
        const bool blocker=TileHasAny(tile,TileProperties::BlockLight|TileProperties::BlockMissile);
        if(!town && blocker) {++blockerCells;cell.structural=true;continue;}
        if(!town && !cell.solid) {++nonSolidCells;continue;}
        if(!town && StairTiles[x][y]!=0) {++stairCells;continue;}
        const Texture &texture=GetTexture(piece);
        if(town && cell.solid && (texture.completeWallFace[0] || texture.completeWallFace[1]))cell.structural=true;
        // Same upper-art range as the native fallback, not floor/foliage.
        const auto [it,inserted]=upperArtCache.try_emplace(piece,false);
        if(inserted)it->second=std::any_of(texture.iso.begin(),texture.iso.begin()+224*64,[](uint8_t c){return c!=0;});
        cell.contributes=it->second;
        if(town) {
            if(const auto *tag=FindPropIdentity(unsigned(piece))) {
                cell.semantic=tag->family;
                cell.token=tag->token;
            }
        }
        artCells+=cell.contributes;
        noArtCells+=!cell.contributes;
        if(deleted) {
            claimedCells+=cell.contributes;
            cell.contributes=false;cell.semantic=0;
        }
    }
    // One immutable generated atlas per successful volume, built once in
    // this existing static cache. Keep explicit old material fallback if
    // pixels are absent or a bounded level budget cannot admit a new atlas.
    constexpr size_t PropMaterialBudget=4U*1024U*1024U;
    size_t propMaterialBytes=0;
    [[maybe_unused]] unsigned materialTried=0,materialBuilt=0,materialEmpty=0,materialBudget=0,
        materialMulticolor=0,materialProjected=0,materialSurface=0,materialRejected=0;
    [[maybe_unused]] std::array<unsigned,size_t(PropPrimitive::Count)> materialKinds{};
    [[maybe_unused]] uint64_t materialInput=0,materialCovered=0;
    std::map<int,PropSourceImage> propSpecialCache;
    // Standalone licensed geometry is packed in mesh-local coordinates only.
    // The existing active scene still chooses every anchor and owns collisions.
    ArchitectureCatalog architectureCatalog;
    std::shared_ptr<const ArchitectureMaterials> architectureMaterials;
    [[maybe_unused]] unsigned archState=0,archBuildings=0,archHalls=0,archWalls=0,archRejected=0,archWallFallback=0,archCandidates=0;
    [[maybe_unused]] size_t archTriangles=0;
    constexpr size_t ArchitectureTriangleBudget=65000;
    if(town && HelysLegacyWorldUnlocked) {
        std::vector<uint8_t> data;
        const bool read=ReadBuiltinArchitecture(data);
        archState=read?2:0;
        if(read&&IsBuiltinArchitectureCatalog(data)&&ParseArchitectureCatalog(data,architectureCatalog)
            &&architectureCatalog.size()==BuiltinArchitectureModels) {
            archState=1;
            TownVolumePalette palette{};
            for(size_t i=0;i<palette.size();++i)palette[i]={logical_palette[i].r,logical_palette[i].g,logical_palette[i].b};
            architectureMaterials=MakeArchitectureMaterials(palette);
        } else architectureCatalog.clear();
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        char catalogEvent[160];
        std::snprintf(catalogEvent,sizeof(catalogEvent),"ARCH BUILTIN source=%s bytes=%zu fingerprint=%016llx expected=%016llx state=%u",
#ifdef __ANDROID__
            "apk",
#else
            "asset-path",
#endif
            data.size(),static_cast<unsigned long long>(ArchitectureCatalogFingerprint(data)),
            static_cast<unsigned long long>(BuiltinArchitectureFingerprint),archState);
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,catalogEvent);
#endif
    }
    // Keep old IDs reserved but unavailable. Local imports must not depend
    // on the retired built-in catalog for their material palette.
    if(town && architectureCatalog.empty()) {
        ArchitectureModel retired{ArchitectureKind::Prop,1,1,1,{},{}};
        retired.available=false;retired.name="Retired built-in model";
        architectureCatalog.resize(BuiltinArchitectureModels,retired);
        TownVolumePalette palette{};
        for(size_t i=0;i<palette.size();++i)palette[i]={logical_palette[i].r,logical_palette[i].g,logical_palette[i].b};
        architectureMaterials=MakeArchitectureMaterials(palette);
    }
    // Shared original fallback palette; actual owned runtime material is
    // rectified by GeneratePropMaterial below when a usable patch exists.
    auto recipeMaterials=std::make_shared<PropSharedMaterials>();
    const std::array<uint8_t,5> recipeColors{PAL16_GRAY+9,PAL16_GRAY+7,PAL16_GRAY+5,PAL16_BEIGE+6,PAL16_GRAY+10};
    for(size_t i=0;i<recipeColors.size();++i)(*recipeMaterials)[i].fill(recipeColors[i]);
    [[maybe_unused]] unsigned runtimeRecipes=0;
    const auto recipeProxy=[&](PropVolume &mesh) {
        if(!town||!RuntimeRecipeGenerator)return false;
        auto replacement=GenerateRuntimePropRecipe(mesh,recipeMaterials);
        if(replacement.faces.empty())return false;
        mesh=std::move(replacement);++runtimeRecipes;return true;
    };
    const auto materializeWall=[&](PropVolume &mesh) {
        if(RuntimeRecipeGenerator&&town)return false;
        if(mesh.kind!=PropPrimitive::Linear||!architectureMaterials)return false;
        auto model=ReplaceLinearArchitecture(architectureCatalog,mesh,architectureMaterials);
        if(model.kind==PropPrimitive::Native||model.faces.size()>ArchitectureTriangleBudget-archTriangles){++archWallFallback;return false;}
        archTriangles+=model.faces.size();++archWalls;
        mesh=std::move(model);return true;
    };
    const auto zero=OpaquePropZero();
    const auto materialize=[&](PropVolume &mesh,const std::vector<size_t>& indices,bool special) {
        ++materialTried;
        const size_t bytes=mesh.kind==PropPrimitive::Tree?96U*96U:64U*64U;
        if(bytes>PropMaterialBudget-propMaterialBytes){++materialBudget;return;}
        const auto source=ComposeOwnedPropMaterial(indices,mesh.center,special,propSpecialCache);
        if(!source.Valid()){++materialEmpty;return;}
        PropMaterialStats stats;
        if(!GeneratePropMaterial(mesh,source,zero,&stats)){++materialRejected;return;}
        mesh.sharedMaterials.reset();
        ++materialBuilt;++materialKinds[size_t(mesh.kind)];materialMulticolor+=stats.colors>1;
        materialProjected+=stats.projected;materialSurface+=stats.surface;
        materialInput+=stats.sourcePixels;materialCovered+=stats.coveredPixels;
        propMaterialBytes+=stats.bytes;
    };
    // Author-provided exact layout semantics take precedence over heuristic
    // art grouping. The complete bounded catalog is optional and loaded once
    // per level cache generation; no stock game-specific layout is bundled.
    [[maybe_unused]] unsigned layoutState=0,layoutMatches=0,layoutBuilt=0;
    std::vector<LayoutRecipe> catalog;
    if(HelysLegacyWorldUnlocked) {
        std::ifstream input(paths::PrefPath()+"prop-layouts-v1.txt",std::ios::binary);
        if(input) {
            std::string bytes(65537,'\0');
            input.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
            bytes.resize(static_cast<size_t>(input.gcount()));
            layoutState=(!input.bad()&&ParseLayoutCatalog(bytes,catalog))?1:2;
            if(layoutState==1&&!catalog.empty()) {
                std::vector<LayoutSceneCell> cells(ownership.size());
                for(int x=0;x<MAXDUNX;++x)for(int y=0;y<MAXDUNY;++y) {
                    const auto idx=cellIndex(x,y);
                    cells[idx]={dPiece[x][y],ownership[idx].contributes,ownership[idx].special,ownership[idx].structural};
                }
                const auto matches=MatchLayoutCatalog(catalog,cells,MAXDUNX,MAXDUNY,int(leveltype),int(currlevel));
                layoutMatches=static_cast<unsigned>(matches.size());
                for(const auto &m:matches) {
                    const Vec2 root{m.x+.5,m.y+.5};
                    auto volume=GenerateLayoutVolume(catalog[m.recipe],root,uint32_t(cellIndex(m.x,m.y)));
                    if(volume.kind==PropPrimitive::Native)continue;
                    // Authored recipes explicitly supply their own palette;
                    // only automatically generated scenery takes this new material path.
                    TerrainProps.push_back({root,{},0,std::move(volume),0,m.owned});
                    // Commit ownership only after a complete mesh exists.
                    for(auto idx:m.owned) {
                        claimed[idx]=1;
                        ownership[idx].contributes=false;
                        ownership[idx].semantic=0;
                        ++claimedCells;
                    }
                    ++layoutBuilt;
                    ++PropGeneratorCounts[size_t(PropPrimitive::Authored)];
                }
            }
        }
    }
    [[maybe_unused]] unsigned treesTagged=0,treesAnchors=0,treesBuilt=0,treesClaimed=0;
    [[maybe_unused]] unsigned treesSpecials=0,treesAmbiguous=0,treesUnowned=0,treesGround=0,treesMesh=0,treesOrphan=0,treesAttached=0,treesFragments=0,treesProtected=0;
    if(town && HelysLegacyWorldUnlocked) {
        std::vector<VegetationCell> cells(ownership.size());
        for(int x=0;x<MAXDUNX;++x)for(int y=0;y<MAXDUNY;++y) {
            const auto idx=cellIndex(x,y);
            // Verified vegetation identity supersedes the visual wall heuristic,
            // but never owns interactive objects, stairs or unknown special art.
            cells[idx]={unsigned(dPiece[x][y]),unsigned(uint8_t(dSpecial[x][y])),
                ownership[idx].solid,claimed[idx]!=0||dObject[x][y]!=0||StairTiles[x][y]!=0};
        }
        const auto vegetation=IdentifyVegetation(cells,MAXDUNX,MAXDUNY);
        treesTagged=vegetation.tagged;treesAnchors=unsigned(vegetation.groups.size());
        treesAmbiguous=vegetation.ambiguous;treesUnowned=vegetation.unowned;treesOrphan=vegetation.orphanRecovered;
        treesAttached=vegetation.attached;treesFragments=vegetation.fragmentGroups;treesProtected=vegetation.unownedProtected;
        for(const auto &group:vegetation.groups) {
            if(!group.grounded){++treesGround;continue;}
            std::array<unsigned,256> trunk{},leaves{};
            for(auto idx:group.cells) {
                const auto &texture=GetTexture(cells[idx].token);
                auto &hist=cells[idx].solid?trunk:leaves;
                for(auto it=texture.iso.begin();it!=texture.iso.begin()+224*64;++it)if(*it>=32)++hist[*it];
            }
            const auto peak=[](const auto &hist,unsigned fallback) {
                const auto it=std::max_element(hist.begin()+32,hist.end());
                return *it?unsigned(it-hist.begin()):fallback;
            };
            auto volume=GenerateVegetationVolume(group,peak(trunk,68),peak(leaves,peak(trunk,68)));
            if(volume.kind==PropPrimitive::Native){++treesMesh;continue;}
            materialize(volume,group.cells,true);
            ++treesBuilt;++PropGeneratorCandidates;++PropGeneratorCounts[size_t(PropPrimitive::Tree)];
            TerrainProps.push_back({volume.center,{},0,std::move(volume),0,group.cells});
            for(auto idx:group.cells) {
                claimed[idx]=1;
                claimedCells+=ownership[idx].contributes;
                ownership[idx].contributes=false;
                ownership[idx].semantic=0;
                ++treesClaimed;
                if(cells[idx].special&&VegetationSpecial(cells[idx].token)==cells[idx].special) {
                    TownVegetationSpecialClaimed[idx]=uint8_t(cells[idx].special);++treesSpecials;
                }
            }
        }
    }
    // Direct input identity, before all silhouette heuristics. The original
    // scene supplies position, flags and IDs; no fixed map placements.
    [[maybe_unused]] unsigned identityGroups=0,identityBuilt=0,identityCells=0,identityInstances=0,identitySplit=0,identityPartial=0;
    [[maybe_unused]] std::array<unsigned,static_cast<size_t>(IdentityReason::Count)> identityReasons {};
    [[maybe_unused]] std::array<unsigned,static_cast<size_t>(PropPrimitive::Count)> identityFamilies {};
    if(town && HelysLegacyWorldUnlocked) {
        const auto known=FindPropOwnership(ownership,MAXDUNX,MAXDUNY,true);
        identityGroups=static_cast<unsigned>(known.size());
        for(const auto &component:known) {
            std::array<unsigned,256> histogram{};
            for(auto idx:component.cells) {
                ++identityCells;
                const int x=int(idx/MAXDUNY),y=int(idx%MAXDUNY);
                const auto &texture=GetTexture(dPiece[x][y]);
                for(auto it=texture.iso.begin();it!=texture.iso.begin()+224*64;++it)
                    if(*it>=32)++histogram[*it];
            }
            const auto peak=std::max_element(histogram.begin()+32,histogram.end());
            const unsigned palette=*peak?unsigned(peak-histogram.begin()):68;
            IdentityReason reason;
            auto volume=GenerateIdentifiedProp(component,ownership,MAXDUNY,palette,reason);
            struct PreparedProp { PropVolume mesh;std::vector<size_t> owned; };
            std::vector<PreparedProp> meshes;
            if(volume.kind!=PropPrimitive::Native)meshes.push_back({std::move(volume),component.cells});
            else if(reason==IdentityReason::Incomplete) {
                const auto groups=PartitionPropIdentity(component,ownership,MAXDUNY);
                if(groups.size()>1) {
                    for(const auto &group:groups) {
                        auto mesh=GenerateIdentifiedProp(group,ownership,MAXDUNY,palette,reason);
                        if(mesh.kind==PropPrimitive::Native){meshes.clear();break;}
                        meshes.push_back({std::move(mesh),group.cells});
                    }
                    if(!meshes.empty())++identitySplit;
                }
                // A clipped subset with distinct, known IDs may represent an
                // original generic proxy of the remaining art. Do not recover
                // ambiguous duplicate or large disconnected/merged groups.
                if(meshes.empty()&&reason==IdentityReason::Incomplete) {
                    auto partial=GenerateIdentifiedProp(component,ownership,MAXDUNY,palette,reason,true);
                    if(partial.kind!=PropPrimitive::Native) {
                        ++identityPartial;meshes.push_back({std::move(partial),component.cells});
                    }
                }
            }
            ++identityReasons[size_t(reason)];
            if(meshes.empty())continue;
            ++identityBuilt;
            for(auto &prepared:meshes) {
                auto &mesh=prepared.mesh;
                recipeProxy(mesh);
                if(!materializeWall(mesh))materialize(mesh,prepared.owned,false);
                ++PropGeneratorCandidates;++identityInstances;
                ++identityFamilies[size_t(mesh.kind)];
                ++PropGeneratorCounts[size_t(mesh.kind)];
                const auto owner=mesh.architectureModel>=0?ArchitectureOwner(prepared.owned):0;
                TerrainProps.push_back({mesh.center,{},0,std::move(mesh),owner,prepared.owned});
            }
            for(auto idx:component.cells) {
                claimed[idx]=1;
                claimedCells+=ownership[idx].contributes;
                ownership[idx].contributes=false;
            }
        }
    }
    [[maybe_unused]] unsigned autoTried=0,autoBuilt=0,autoLong=0;
    [[maybe_unused]] unsigned autoNoSolid=0,autoSingle=0,autoPair=0,autoMulti=0;
    [[maybe_unused]] unsigned autoNarrow=0,autoShort=0,autoTall=0,autoWide=0;
    [[maybe_unused]] std::array<unsigned,static_cast<size_t>(AutoPropReason::Count)> autoReasons {};
    [[maybe_unused]] std::array<unsigned,static_cast<size_t>(PropPrimitive::Count)> autoFamilies {};
    const auto components=FindPropOwnership(ownership,MAXDUNX,MAXDUNY);
    for(const auto &component:components) {
        if(!HelysLegacyWorldUnlocked)break;
        // The entire unclaimed native art group must support a bounded
        // structural footprint. Never stamp a source scene or claim a door,
        // known prop or unrelated foliage. Only suppress after a complete fit.
        if(town&&RuntimeRecipeGenerator&&component.structural) {
            const auto footprint=FindArchitectureFootprint(component,ownership,MAXDUNX,MAXDUNY,&claimed);
            if(footprint.valid) {
                auto mesh=GenerateRuntimeBuildingRecipe(footprint.center,footprint.width,footprint.depth,footprint.height,recipeMaterials);
                if(!mesh.faces.empty()) {
                    materialize(mesh,component.cells,false);
                    TerrainProps.push_back({mesh.center,{},0,std::move(mesh),0,component.cells});
                    for(auto idx:component.cells){claimed[idx]=1;++claimedCells;}
                    ++runtimeRecipes;
                    continue;
                }
            }
        }
        if(town&&architectureMaterials&&component.structural) {
            ++archCandidates;
            const auto footprint=FindArchitectureFootprint(component,ownership,MAXDUNX,MAXDUNY,&claimed);
            if(footprint.valid) {
                const auto fit=SelectArchitectureModel(architectureCatalog,footprint.kind,footprint.width,footprint.depth,footprint.height);
                // Use the supplied model's natural height, scaled uniformly by
                // horizontal fit, rather than flattening every roof to the sprite.
                if(fit.valid) {
                    const auto &model=architectureCatalog[fit.model];
                    const double ratio=std::min(footprint.width/(fit.rotate?model.depth:model.width),footprint.depth/(fit.rotate?model.width:model.depth));
                    const double h=model.height*std::clamp(ratio,.65,1.35);
                    auto mesh=InstantiateArchitecture(architectureCatalog,fit,footprint.center,footprint.width,footprint.depth,h,PropPrimitive::Authored,architectureMaterials);
                    if(mesh.kind!=PropPrimitive::Native&&mesh.faces.size()<=ArchitectureTriangleBudget-archTriangles) {
                        archTriangles+=mesh.faces.size();
                        if(footprint.kind==ArchitectureKind::Hall)++archHalls;else ++archBuildings;
                        TerrainProps.push_back({mesh.center,{},0,std::move(mesh),ArchitectureOwner(component.cells),component.cells});
                        for(auto idx:component.cells){claimed[idx]=1;++claimedCells;}
                        continue;
                    }
                }
            }
            ++archRejected;
        }
        const auto gate=EvaluatePropOwnership(component,town);
        if(gate==PropOwnershipGate::Special) {++PropGeneratorRejects[2];continue;}
        if(gate==PropOwnershipGate::Structural) {++structureRejects;++PropGeneratorRejects[1];continue;}
        AutoPropLine line;
        if(gate==PropOwnershipGate::Oversized) {
            line=FindAutoPropLine(component,ownership,MAXDUNY);
            if(!line.length) {
                ++oversizedRejects;++PropGeneratorRejects[1];continue;
            }
        }
        if(gate==PropOwnershipGate::NoAnchor) {++PropGeneratorRejects[0];continue;}
        const bool visualAnchor=town && component.ArtAnchor();
        if(visualAnchor)++artAnchors;else ++solidAnchors;
        const int span=1+std::max(component.maxX-component.minX,component.maxY-component.minY);
        const int width=span*64,height=256+(span-1)*32;
        SpritePixels art{width,height,std::vector<uint8_t>(size_t(width)*height)};
        int minX=width,minY=height,maxX=-1,maxY=-1;
        Vec2 root{0,0};
        unsigned roots=0;
        for(auto idx:component.cells) {
            const int x=int(idx/MAXDUNY),y=int(idx%MAXDUNY);
            const int dx=x-component.minX,dy=y-component.minY;
            if(ownership[idx].solid || visualAnchor) {root=root+Vec2{x+.5,y+.5};++roots;}
            const Texture &texture=GetTexture(dPiece[x][y]);
            const int ox=(span-1+dx-dy)*32,oy=(dx+dy)*16;
            for(int py=0;py<224;++py)for(int px=0;px<64;++px) {
                const uint8_t c=texture.iso[py*64+px];
                if(!c)continue;
                const int ax=ox+px,ay=oy+py;
                art.pixels[ay*width+ax]=c;
                minX=std::min(minX,ax);maxX=std::max(maxX,ax);
                minY=std::min(minY,ay);maxY=std::max(maxY,ay);
            }
        }
        if(!roots || maxX<0) {++PropGeneratorRejects[0];continue;}
        root=root*(1.0/roots);
        SpritePixels crop{maxX-minX+1,maxY-minY+1,{}};
        crop.pixels.resize(size_t(crop.width)*crop.height);
        for(int y=0;y<crop.height;++y)
            std::memcpy(crop.pixels.data()+y*crop.width,art.pixels.data()+(y+minY)*width+minX,crop.width);
        // Ground projection is relative to the actual anchor, not the center
        // of a render block (which could shift a rooted object by half a tile).
        const double elevation=PropAnchorElevation(root,component.minX,component.minY,maxY);
        const bool dynamicOrSpecial=component.special;
        const PropCandidate candidate{crop.pixels.data(),crop.width,crop.height,component.solidMask,
            component.structural,dynamicOrSpecial,town,elevation,visualAnchor};
        if(elevation<-.75 || elevation>.75) {++PropGeneratorRejects[3];continue;}
        PropVolume volume;
        PropPlan plan;
        if(!line.length) {
            PropShapeReason shapeReason;
            plan=PlanProceduralProp(candidate,&shapeReason);
            ++shapeReasons[static_cast<size_t>(shapeReason)];
        }
        const auto seed=uint32_t(component.cells.front());
        if(plan.kind!=PropPrimitive::Native) {
            ++PropGeneratorCandidates;
            volume=GeneratePropVolume(candidate,root,seed);
        } else {
            ++autoTried;
            const auto solidCount=line.length?line.length:PropPopcount(candidate.solidMask);
            autoNoSolid+=solidCount==0;autoSingle+=solidCount==1;autoPair+=solidCount==2;autoMulti+=solidCount>2;
            autoNarrow+=crop.width<8;autoShort+=crop.height<8;
            autoTall+=crop.height>128;autoWide+=crop.width>(line.length?192:128);
            AutoPropReason reason;
            volume=GenerateAutoProp(candidate,line,root,seed,reason);
            ++autoReasons[static_cast<size_t>(reason)];
            if(reason==AutoPropReason::Accepted||reason==AutoPropReason::Mesh)++PropGeneratorCandidates;
            else {++PropGeneratorRejects[4];continue;}
            if(volume.kind!=PropPrimitive::Native) {
                ++autoBuilt;
                ++autoFamilies[size_t(volume.kind)];
                autoLong+=line.length==3;
            }
        }
        if(volume.kind==PropPrimitive::Native)continue;
        recipeProxy(volume);
        if(!materializeWall(volume))materialize(volume,component.cells,false);
        ++PropGeneratorCounts[size_t(volume.kind)];
        for(auto idx:component.cells) {claimed[idx]=1;++claimedCells;}
        const auto owner=volume.architectureModel>=0?ArchitectureOwner(component.cells):0;
        TerrainProps.push_back({root,std::move(crop),elevation,std::move(volume),owner,component.cells});
    }
    // A linked local Kayo-compatible producer takes priority. The provider
    // returns already produced, authorized quads, not a reconstruction recipe.
    if(const auto provider=ResolveKayoSceneProvider(KayoProvider);(provider||KayoGridProvider)&&!gbIsMultiplayer&&!QaSandboxSession&&!AutoQaSession) {
        TownVolumePalette palette{};
        for(size_t i=0;i<palette.size();++i)palette[i]={logical_palette[i].r,logical_palette[i].g,logical_palette[i].b};
        if(!KayoCurrentLayoutSignature)KayoCurrentLayoutSignature=KayoLayoutSignature(MAXDUNX,MAXDUNY,[](int x,int y){return dPiece[x][y];});
        KayoDirectScene direct;std::vector<KayoWorldInstance> world;
        try {
            const auto type=int(leveltype),level=int(currlevel);
            bool ready=provider&&provider(type,level,KayoCurrentLayoutSignature,palette,direct)&&BuildKayoDirectScene(direct,world);
            bool clean=false;
            if(!ready&&KayoGridProvider) {
                KayoCleanGrid grid;
                direct={};
                ready=KayoGridProvider(type,level,KayoCurrentLayoutSignature,palette,grid)
                    &&BuildKayoCleanGrid(grid,direct)&&BuildKayoDirectScene(direct,world);
                clean=ready;
            }
            if(ready) {
                TerrainProps.clear(); // complete scenes replace, never overlay, legacy props
                for(auto& entry:world)TerrainProps.push_back({entry.mesh.center,{},0,std::move(entry.mesh),0,{}});
                KayoWholeWorld=true;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
                PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,std::string("WORLD KAYO ")+(clean?"clean-grid":KayoProvider?"registered":"linked")+" direct batches="+std::to_string(world.size()));
#else
                (void)clean;
#endif
            }
        } catch(const std::exception& e){LogError("Kayo direct provider rejected: {}",e.what());}
    }
    // Authorized local Kayo scene packages are the fallback authored geometry.
    // They are atomically validated and render through the existing shared
    // scene, not through the locked procedural reconstruction.
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if(!KayoWholeWorld&&!HelysLegacyWorldUnlocked&&!gbIsMultiplayer&&!QaSandboxSession&&!AutoQaSession) {
        const auto directory=CustomModelSourceDirectory();
        std::error_code ec;
        std::vector<fs::path> inputs;
        if(!directory.empty()&&fs::is_directory(directory,ec))
            for(fs::directory_iterator it(directory,ec),end;!ec&&it!=end&&inputs.size()<128;it.increment(ec))
                if(it->path().extension()==".bin")inputs.push_back(it->path());
        std::sort(inputs.begin(),inputs.end());
        TownVolumePalette palette{};
        for(size_t i=0;i<palette.size();++i)palette[i]={logical_palette[i].r,logical_palette[i].g,logical_palette[i].b};
        size_t loaded=0;
        if(!KayoCurrentLayoutSignature)KayoCurrentLayoutSignature=KayoLayoutSignature(MAXDUNX,MAXDUNY,[](int x,int y){return dPiece[x][y];});
        const auto signature=KayoCurrentLayoutSignature;
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"WORLD KAYO layout="+std::to_string(signature));
        std::vector<KayoWorldInstance> selected;int selectedPriority=0;
        const auto consider=[&](const std::vector<uint8_t>& bytes) {
            std::vector<KayoWorldInstance> world;
            bool full=false;
            if(bytes.size()<4)return;
            const int priority=std::memcmp(bytes.data(),"KWP2",4)==0?3:std::memcmp(bytes.data(),"KWK1",4)==0?2:std::memcmp(bytes.data(),"KWP1",4)==0?1:0;
            if(priority<=selectedPriority)return;
            if(priority==2) {
                if(!ParseKayoTileKit(bytes,int(leveltype),MAXDUNX,MAXDUNY,palette,
                    [](int x,int y){return dPiece[x][y];},world))return;
                full=true;
            } else if(!ParseKayoWorld(bytes,int(leveltype),int(currlevel),MAXDUNX,MAXDUNY,palette,world,signature,&full))return;
            // Do not suppress native actors, doors, stairs or transitions in
            // partial worlds. Full worlds have no native cell claims at all.
            bool valid=true;
            for(const auto& entry:world)for(auto cell:entry.cells)
                if(ArchitectureProtectedCell({int(cell/MAXDUNY),int(cell%MAXDUNY)})||claimed[cell])valid=false;
            if(!valid)return;
            selected=std::move(world);selectedPriority=priority;KayoWholeWorld=full;
        };
        for(const auto& file:inputs) {
            std::vector<uint8_t> bytes;
            if(ReadGlbFile(file,bytes))consider(bytes);
            if(selectedPriority==3)break;
        }
        if(selectedPriority<3) {
            // Optional independently authored scene package: automatic per
            // level-type loading, still subject to full layout and claim validation.
            std::vector<uint8_t> bytes;
            if(ReadKayoBundledAsset("kayo/world-"+std::to_string(int(leveltype))+".bin",bytes))consider(bytes);
        }
        for(auto& entry:selected) {
            for(auto cell:entry.cells)claimed[cell]=1;
            TerrainProps.push_back({entry.mesh.center,{},0,std::move(entry.mesh),0,std::move(entry.cells)});
            ++loaded;
        }
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"WORLD KAYO local instances="+std::to_string(loaded)+(loaded?(KayoWholeWorld?" full":" partial"):" native fallback"));
    }
#endif
    // A validated whole-world provider takes precedence. Otherwise publish
    // the source semantic terrain and source architecture as one transaction.
    // Native gameplay, actors and transitions remain independent.
    if(!town&&!KayoWholeWorld&&!gbIsMultiplayer&&!QaSandboxSession&&!AutoQaSession
        && std::none_of(claimed.begin(),claimed.end(),[](auto n){return n!=0;})) {
        const auto start=SDL_GetTicks();
        KayoSourceAttempted=true;
        std::memcpy(KayoSourcePieces.data(),dPiece,sizeof(dPiece));
        std::memcpy(KayoSourceSpecials.data(),dSpecial,sizeof(dSpecial));
        std::memcpy(KayoSourceObjects.data(),dObject,sizeof(dObject));
        std::vector<KayoWorldInstance> generated;
        std::vector<Point> structures;
        KayoSourceAdmission report;
        try {
            std::vector<uint8_t> transitions(size_t(MAXDUNX)*MAXDUNY);
            for(int y=0;y<MAXDUNY;++y)for(int x=0;x<MAXDUNX;++x) {
                auto& flags=transitions[size_t(y)*MAXDUNX+x];
                flags=StairTiles[x][y]<0?2:StairTiles[x][y]!=0?1:0;
                if(ArchitectureGameplayProtectedCell({x,y}))flags|=4;
            }
            std::vector<uint8_t> kitData;
            ArchitectureCatalog dungeonKit;
            TownVolumePalette kitPalette{};
            for(size_t i=0;i<kitPalette.size();++i)kitPalette[i]={logical_palette[i].r,logical_palette[i].g,logical_palette[i].b};
            std::string kitError;
            const bool kitReady=ReadKayoBundledAsset("kayo/dungeonkit.bin",kitData)&&ParseKayoPack(kitData,kitPalette,dungeonKit,kitError,false);
            if(!kitReady&&!kitError.empty())LogError("Kayo dungeon kit: {}",kitError);
            if(BuildUpstreamKayoTerrain(transitions,ResolveKayoRuntimeMaterial,generated,structures,report,
                    kitReady?&dungeonKit:nullptr,kitReady?&kitPalette:nullptr)) {
                bool valid=true;
                for(const auto& p:structures)
                    if(!InDungeonBounds(p)||ArchitectureGameplayProtectedCell(p)||claimed[cellIndex(p.x,p.y)]) {valid=false;report.reason="source ownership conflict";break;}
                if(valid) {
                    TerrainProps.reserve(TerrainProps.size()+generated.size());
                    for(const auto& p:structures) {
                        auto idx=cellIndex(p.x,p.y);claimed[idx]=1;KayoStructureCoverage[idx]=1;
                    }
                    for(auto& entry:generated)TerrainProps.push_back({entry.mesh.center,{},0,std::move(entry.mesh),0,{}});
                    KayoSourceTerrain=true;
                    KayoSourceStructures=report.structuresAccepted;
                    if(!KayoSourceStructures)LogError("Kayo source structures rejected ({}); primary terrain retained",report.structureReason);
                    if(kitReady){KayoRuntimeKit=std::move(dungeonKit);KayoRuntimeKitMaterials=MakeArchitectureMaterials(kitPalette);}
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
                    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"WORLD KAYO source terrain batches="+std::to_string(generated.size())
                        +" claimed="+std::to_string(structures.size())+" terrain="+std::to_string(report.terrain)
                        +" structures="+std::to_string(report.structures)+" structure_status="+report.structureReason
                        +" source_stair_status="+report.stairReason+" runtime_fallback="+std::to_string(report.runtimeFallback)
                        +" primary_batches="+std::to_string(report.terrainBatches)+" runtime="+std::to_string(report.runtime)
                        +" stairs="+std::to_string(report.stairs)+" kit="+std::to_string(KayoRuntimeKit.size())+" ms="+std::to_string(SDL_GetTicks()-start));
#endif
                }
            }
        } catch(const std::exception& e){report.reason="exception";LogError("Kayo source terrain rejected: {}",e.what());}
        if(!KayoSourceTerrain) {
            LogError("Kayo source terrain rejected ({}); native fallback",report.reason);
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
            PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,std::string("WORLD KAYO source terrain rejected: ")+report.reason
                +" terrain="+std::to_string(report.terrain)+" structures="+std::to_string(report.structures));
#endif
        }
        (void)start;
    }
    // Kayo town composition: authored ownership, imported landmarks/decorations,
    // model houses and remaining procedural foundations, in that order.
    // Never claim gameplay cells or replace native collision.
    if(town&&!KayoWholeWorld&&!gbIsMultiplayer&&!QaSandboxSession&&!AutoQaSession
        &&(!HelysLegacyWorldUnlocked||TerrainProps.empty())) {
        const auto signature=KayoLayoutSignature(MAXDUNX,MAXDUNY,[](int x,int y){return dPiece[x][y];});
        KayoCurrentLayoutSignature=signature;
        const auto start=SDL_GetTicks();
        std::vector<KayoWorldInstance> generated;
        std::vector<Point> cells;
        bool valid=false,authored=false;
        KayoTownReport townReport;
        try {
            const auto root=paths::ConfigPath();
            if(!root.empty()) {
                auto path=root;
                if(path.back()!='/'&&path.back()!='\\')path+='/';
                path+="kayo-town-geometry-v1.txt";
                std::ifstream input(path,std::ios::binary|std::ios::ate);
                if(input&&input.tellg()>0&&input.tellg()<=65536) {
                    input.seekg(0);input.imbue(std::locale::classic());
                    authored=ReadKayoAuthoredTown(input,signature,MAXDUNX,MAXDUNY,generated,cells);
                    if(authored)for(auto p:cells)
                        if(!InDungeonBounds(p)||ArchitectureProtectedCell(p)||!IsTileSolid(p)||claimed[cellIndex(p.x,p.y)]) {authored=false;break;}
                    if(!authored)LogError("Kayo authored town recipe rejected; trying semantic source");
                }
            }
            valid=authored;
            {
                if(!authored){generated.clear();cells.clear();}
                auto townClaims=claimed;
                for(auto p:cells)townClaims[cellIndex(p.x,p.y)]=1;
                std::vector<fp::BuildingFootprintCell> grid(ownership.size());
                for(int x=0;x<MAXDUNX;++x)for(int y=0;y<MAXDUNY;++y) {
                    const Point p{x,y};const auto idx=cellIndex(x,y);
                    const auto &native=ownership[idx];
                    auto &c=grid[idx];
                    c.solid=native.solid;
                    const auto surface=TownSurfaceAt(x,y);
                    c.excluded=townClaims[idx]||ArchitectureProtectedCell(p)||native.semantic!=0
                        ||surface==SurfaceType::Water||surface==SurfaceType::Bridge;
                    if(c.excluded||!dPiece[x][y])continue;
                    const auto &tex=GetTexture(dPiece[x][y]);
                    // Reuse only the renderer's structural classification,
                    // not the sprite pixels for shape or texture generation.
                    if(std::any_of(tex.foliage.begin(),tex.foliage.end(),[](uint8_t v){return v!=0;})) {c.excluded=true;continue;}
                    c.structureHint=native.structural||tex.completeWallFace[0]||tex.completeWallFace[1];
                }
                bool materialsPrepared=false;
                const auto sampler=[&](fp::CleanSampler &s,fp::CleanSurface surface,float footprint) {
                    if(!materialsPrepared){fp::PrepareHelysTownMaterials();materialsPrepared=true;}
                    fp::PrepareCleanSampler(s,surface,footprint);
                };
                // Optional independent model catalog. Only the binary geometry
                // is used; no source art-projection or fixed placement tables.
                std::vector<uint8_t> voxels,triangles;
                ReadKayoBundledAsset("kayo/houses.bin",voxels);
                ReadKayoBundledAsset("kayo/housemesh.bin",triangles);
                TownVolumePalette palette{};
                for(size_t i=0;i<palette.size();++i)palette[i]={logical_palette[i].r,logical_palette[i].g,logical_palette[i].b};
                ArchitectureCatalog houseModels;std::string modelError;
                const bool housesReady=MergeKayoHouseCatalogs(voxels,triangles,palette,houseModels,modelError);
                std::vector<uint8_t> landmarkData;
                ArchitectureCatalog landmarks;
                std::string landmarkError;
                const bool landmarksReady=ReadKayoBundledAsset("kayo/landmarks.bin",landmarkData)
                    &&ParseKayoPack(landmarkData,palette,landmarks,landmarkError);
                // Actual upstream replacement landmarks first, only on the
                // live native map; retain native occupancy and fallback cells.
                std::vector<KayoWorldInstance> landmarkInstances;std::vector<Point> landmarkCells;
                const bool placedLandmarks=landmarksReady&&BuildKayoTownLandmarks(grid,MAXDUNX,MAXDUNY,
                    landmarks,palette,landmarkInstances,landmarkCells,&townClaims,&townReport);
                if(placedLandmarks) {
                    for(auto p:landmarkCells)grid[cellIndex(p.x,p.y)].excluded=true;
                    for(auto& entry:landmarkInstances)generated.push_back(std::move(entry));
                    cells.insert(cells.end(),landmarkCells.begin(),landmarkCells.end());
                }
                if(!housesReady)houseModels.clear();
                const bool placedHouses=ComposeKayoTownHouses(grid,MAXDUNX,MAXDUNY,houseModels,palette,
                    sampler,generated,cells,townReport);
                valid=authored||placedLandmarks||placedHouses;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
                if(!voxels.empty()||!triangles.empty())
                    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"WORLD KAYO house catalog entries="+std::to_string(houseModels.size())+" landmarks="+std::to_string(landmarksReady?landmarks.size():0));
#endif
                auto validatedClaims=claimed;
                if(valid)for(auto p:cells) {
                    if(!InDungeonBounds(p)||!IsTileSolid(p)
                        ||ArchitectureProtectedCell(p)||validatedClaims[cellIndex(p.x,p.y)]) {valid=false;break;}
                    validatedClaims[cellIndex(p.x,p.y)]=1;
                }
            }
            if(valid) {
                TerrainProps.reserve(TerrainProps.size()+generated.size());
                for(auto p:cells){auto idx=cellIndex(p.x,p.y);claimed[idx]=1;KayoStructureCoverage[idx]=1;}
                for(auto &entry:generated)TerrainProps.push_back({entry.mesh.center,{},0,std::move(entry.mesh),0,{}});
            }
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
            PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"WORLD KAYO town layout="+std::to_string(signature)
                +(valid?(authored?" authored+automatic":" automatic"):" native fallback")
                +" landmark_models="+std::to_string(townReport.landmarkModels)
                +" decorations="+std::to_string(townReport.decorations)
                +" model_houses="+std::to_string(townReport.houseModels)
                +" generated_houses="+std::to_string(townReport.generatedHouses)
                +" uncovered_houses="+std::to_string(townReport.uncoveredHouses)
                +" batches="+std::to_string(valid?generated.size():0)+" cells="+std::to_string(valid?cells.size():0)
                +" ms="+std::to_string(SDL_GetTicks()-start));
#endif
        } catch(const std::exception& e){LogError("Kayo town source rejected: {}",e.what());}
        (void)start;
    }
    // Ground is an independent producer. A rejected or empty building
    // catalog, editor deletions, or a partial authored scene must not
    // force the old floor renderer back on. Complete worlds own their
    // own terrain and deliberately bypass this producer.
    if(town&&!KayoWholeWorld&&!gbIsMultiplayer&&!QaSandboxSession&&!AutoQaSession) {
        const auto start=SDL_GetTicks();
        try {KayoTownTerrain=BuildKayoTownGround(KayoTownGroundBatches);}
        catch(const std::exception& e){LogError("Kayo town ground rejected: {}",e.what());}
        if(!KayoTownTerrain)LogError("Kayo town ground rejected; native surface fallback");
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"WORLD KAYO town ground batches="
            +std::to_string(KayoTownGroundBatches.size())+(KayoTownTerrain?" accepted":" rejected")
            +" ms="+std::to_string(SDL_GetTicks()-start));
#endif
        (void)start;
    }
    const int grouping=town?2:1;
    const auto* sourceKinds=KayoSourceTerrain?fp::CleanKindMap():nullptr;
    if(!KayoWholeWorld)for(int tx=0;tx<MAXDUNX;tx+=grouping)for(int ty=0;ty<MAXDUNY;ty+=grouping) {
        StaticProp prop{};prop.nativeGroup=grouping;prop.nativeX=tx;prop.nativeY=ty;
        for(int dx=0;dx<grouping&&tx+dx<MAXDUNX;++dx)for(int dy=0;dy<grouping&&ty+dy<MAXDUNY;++dy) {
            const Point tile{tx+dx,ty+dy};const int piece=dPiece[tile.x][tile.y];
            if(!piece)continue;
            const auto idx=cellIndex(tile.x,tile.y);
            const auto &texture=GetTexture(piece);
            const bool lowObstacle=TileHasAny(tile,TileProperties::Solid)&&!TileHasAny(tile,TileProperties::BlockLight|TileProperties::BlockMissile)&&StairTiles[tile.x][tile.y]==0;
            const auto sourceKind=sourceKinds?sourceKinds[size_t(tile.y)*MAXDUNX+tile.x]:fp::CleanKind::Open;
            const bool uncoveredStructure=KayoSourceTerrain&&!KayoSourceStructures
                &&(sourceKind==fp::CleanKind::Pillar||sourceKind==fp::CleanKind::Fence
                    ||sourceKind==fp::CleanKind::Stand||sourceKind==fp::CleanKind::Prop);
            const bool upper=!claimed[idx]&&(town||uncoveredStructure||(lowObstacle&&(!KayoSourceTerrain||ArchitectureGameplayProtectedCell(tile)||sourceKind==fp::CleanKind::Stand||sourceKind==fp::CleanKind::Prop)))
                &&std::any_of(texture.iso.begin(),texture.iso.begin()+224*64,[](uint8_t c){return c!=0;});
            const bool foliage=std::any_of(texture.foliage.begin(),texture.foliage.begin()+16*64,[](uint8_t c){return c!=0;});
            if(!upper&&!foliage)continue;
            prop.sourceCells.push_back(idx);prop.nativeUpper.push_back(uint8_t(upper));
        }
        if(prop.sourceCells.empty())continue;
        RecomposeNativeProp(prop,prop.sourceCells);
        if(prop.suppressed)continue;
        ++PropGeneratorCounts[0];TerrainProps.push_back(std::move(prop));
    }
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    char generatorEvent[200];
    std::snprintf(generatorEvent,sizeof(generatorEvent),"WORLD LEGACY LOCKED recipe=%u generated=%u",unsigned(RuntimeRecipeGenerator),runtimeRecipes);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    if(deleteOrigins) {
        std::snprintf(generatorEvent,sizeof(generatorEvent),"ARCH DELETE origins=%zu excludedSourceCells=%zu",
            ArchitectureDeletedOrigins.size(),size_t(std::count(ArchitectureDeletedCells.begin(),ArchitectureDeletedCells.end(),uint8_t(1))));
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    }
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "ARCH CATALOG state=%u models=%zu candidates=%u buildings=%u halls=%u walls=%u rejected=%u wallFallback=%u triangles=%zu",
        archState,architectureCatalog.size(),archCandidates,archBuildings,archHalls,archWalls,archRejected,archWallFallback,archTriangles);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP GENERATORS tree=%u rock=%u linear=%u native=%u candidates=%u rejected=%u post=%u block=%u",
        PropGeneratorCounts[1],PropGeneratorCounts[2],PropGeneratorCounts[3],PropGeneratorCounts[0],
        PropGeneratorCandidates,PropGeneratorCandidates-PropGeneratorCounts[1]-PropGeneratorCounts[2]-PropGeneratorCounts[3]-PropGeneratorCounts[4]-PropGeneratorCounts[5],
        PropGeneratorCounts[4],PropGeneratorCounts[5]);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP REJECTS noAnchor=%u connected=%u special=%u elevation=%u shape=%u",
        PropGeneratorRejects[0],PropGeneratorRejects[1],PropGeneratorRejects[2],PropGeneratorRejects[3],PropGeneratorRejects[4]);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP OWNERSHIP artCells=%u components=%zu solidRoots=%u visualRoots=%u claimedCells=%u",
        artCells,components.size(),solidAnchors,artAnchors,claimedCells);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP PREFILTER present=%u blocker=%u nonSolid=%u stairs=%u noUpperArt=%u art=%u",
        presentCells,blockerCells,nonSolidCells,stairCells,noArtCells,artCells);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP GATES structural=%u oversized=%u objectCells=%u specialCells=%u",
        structureRejects,oversizedRejects,objectCells,specialCells);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP SHAPE accepted=%u bounds=%u grounding=%u ownership=%u sparse=%u unsupported=%u",
        shapeReasons[0],shapeReasons[1],shapeReasons[2],shapeReasons[3],shapeReasons[4],shapeReasons[5]);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP AUTO tried=%u built=%u long=%u owner=%u bounds=%u ground=%u sparse=%u profile=%u material=%u mesh=%u",
        autoTried,autoBuilt,autoLong,autoReasons[1],autoReasons[2],autoReasons[3],autoReasons[4],autoReasons[5],autoReasons[6],autoReasons[7]);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP AUTO INPUT noSolid=%u single=%u pair=%u multi=%u narrow=%u short=%u tall=%u wide=%u",
        autoNoSolid,autoSingle,autoPair,autoMulti,autoNarrow,autoShort,autoTall,autoWide);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP AUTO BUILT rock=%u linear=%u post=%u block=%u",
        autoFamilies[size_t(PropPrimitive::Rock)],autoFamilies[size_t(PropPrimitive::Linear)],
        autoFamilies[size_t(PropPrimitive::Post)],autoFamilies[size_t(PropPrimitive::Block)]);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP IDENTITY groups=%u cells=%u built=%u incomplete=%u protected=%u mesh=%u rock=%u marker=%u barrier=%u",
        identityGroups,identityCells,identityBuilt,identityReasons[1],identityReasons[2],identityReasons[3],
        identityFamilies[size_t(PropPrimitive::Rock)],identityFamilies[size_t(PropPrimitive::Block)],identityFamilies[size_t(PropPrimitive::Linear)]);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP SPLIT groups=%u instances=%u recovered=%u partial=%u",identityBuilt,identityInstances,identitySplit,identityPartial);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP VEGETATION anchors=%u built=%u tagged=%u claimed=%u specials=%u ambiguous=%u unowned=%u ground=%u mesh=%u orphan=%u",
        treesAnchors,treesBuilt,treesTagged,treesClaimed,treesSpecials,treesAmbiguous,treesUnowned,treesGround,treesMesh,treesOrphan);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP VEGETATION REMAINDER attached=%u fragments=%u protected=%u eligibleUnowned=%u",
        treesAttached,treesFragments,treesProtected,treesUnowned-treesProtected);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP MATERIAL tried=%u built=%u multicolor=%u empty=%u rejected=%u budget=%u bytes=%zu front=%u surface=%u",
        materialTried,materialBuilt,materialMulticolor,materialEmpty,materialRejected,materialBudget,propMaterialBytes,materialProjected,materialSurface);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP MATERIAL KINDS tree=%u rock=%u linear=%u post=%u block=%u",
        materialKinds[size_t(PropPrimitive::Tree)],materialKinds[size_t(PropPrimitive::Rock)],
        materialKinds[size_t(PropPrimitive::Linear)],materialKinds[size_t(PropPrimitive::Post)],
        materialKinds[size_t(PropPrimitive::Block)]);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP MATERIAL INPUT pixels=%llu covered=%llu",
        static_cast<unsigned long long>(materialInput),static_cast<unsigned long long>(materialCovered));
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
    std::snprintf(generatorEvent,sizeof(generatorEvent),
        "PROP LAYOUTS state=%u recipes=%zu matches=%u built=%u failed=%u",
        layoutState,catalog.size(),layoutMatches,layoutBuilt,layoutMatches-layoutBuilt);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,generatorEvent);
#endif
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if(town&&!gbIsMultiplayer&&!QaSandboxSession&&!AutoQaSession)
        RefreshCustomModels(architectureCatalog,true);
#endif
    ActiveArchitectureCatalog=std::move(architectureCatalog);
    ActiveArchitectureMaterials=std::move(architectureMaterials);
    if(town&&!gbIsMultiplayer&&!QaSandboxSession&&!AutoQaSession) {
        LoadArchitectureEdits();
        if(!ArchitectureEdits.empty()) {
            ArchitectureEditedMeshes.clear();
            BuildArchitectureEditMeshes(ArchitectureEdits,ArchitectureEditedMeshes);
        }
    }
    RebuildArchitectureNavigation();
}

void RebuildArchitectureNavigation()
{
    ++ArchitectureNavigationRevision;
    ArchitectureNavigation.Reset(MAXDUNX,MAXDUNY);
    if(KayoWholeWorldActive())return;
    // Reset suppression when leaving generated authoring scope. Blank Canvas
    // remains detached and never mutates the native grid.
    if(!ArchitectureDeletionScope()||ArchitectureBlankActive()) {
        for(auto &prop:TerrainProps) {
            if(prop.nativeGroup)RecomposeNativeProp(prop,prop.sourceCells);
            else prop.suppressed=false;
        }
        return;
    }
    std::vector<SceneFootprint> authored;
    std::vector<uint8_t> occupied(size_t(MAXDUNX)*MAXDUNY),nativeVisible(occupied.size());
    const auto addAuthored=[&](const PropVolume &mesh) {
        auto f=MeshFootprint(mesh);
        if(!f.Valid())return;
        double x0=f.hull[0].x,x1=x0,y0=f.hull[0].y,y1=y0;
        for(auto v:f.hull){x0=std::min(x0,v.x);x1=std::max(x1,v.x);y0=std::min(y0,v.y);y1=std::max(y1,v.y);}
        for(int x=std::max(0,Tile(x0-.22));x<=std::min(int(MAXDUNX)-1,Tile(x1+.22));++x)
            for(int y=std::max(0,Tile(y0-.22));y<=std::min(int(MAXDUNY)-1,Tile(y1+.22));++y)
                if(FootprintOwnsTile(f,x,y)&&!ArchitectureProtectedCell({x,y}))occupied[size_t(x)*MAXDUNY+y]=1;
        authored.push_back(std::move(f));
    };
    for(const auto &d:ArchitectureDeletedOrigins)for(auto cell:d.cells)ArchitectureNavigation.Open(cell);
    for(const auto &prop:TerrainProps)
        if(prop.architectureOwner&&!ArchitectureOverrideIndex(prop.architectureOwner))addAuthored(prop.procedural);
    for(size_t i=0;i<ArchitectureEdits.size()&&i<ArchitectureEditedMeshes.size();++i)
        if(ArchitectureEditVisible(ArchitectureEdits[i],false)&&ArchitectureOwnerPresent(ArchitectureEdits[i].owner))addAuthored(ArchitectureEditedMeshes[i]);
    [[maybe_unused]] unsigned suppressed=0,clipped=0,generated=0;
    for(auto &prop:TerrainProps) {
        if(prop.nativeGroup) {
            std::vector<size_t> visible;
            for(auto cell:prop.sourceCells)if(!occupied[cell])visible.push_back(cell);
            if(visible.size()!=prop.sourceCells.size())++clipped;
            RecomposeNativeProp(prop,visible);
            if(!prop.suppressed)for(auto cell:visible)nativeVisible[cell]=1;
            continue;
        }
        // Every successful generated model owns its source, even if a new
        // authored building suppresses it, or an architecture override moves it.
        for(auto cell:prop.sourceCells)ArchitectureNavigation.Open(cell);
        prop.suppressed=false;
        if(!prop.architectureOwner&&prop.procedural.kind!=PropPrimitive::Native) {
            const auto f=MeshFootprint(prop.procedural);
            prop.suppressed=std::any_of(authored.begin(),authored.end(),[&](const auto &a){return FootprintsOverlap(a,f);});
            if(prop.suppressed)++suppressed;
        }
        if(prop.suppressed||ArchitectureOverrideIndex(prop.architectureOwner))continue;
        ArchitectureNavigation.Add(prop.procedural,prop.architectureOwner!=0);++generated;
    }
    // This ownership map still controls visual masking/diagnostics.
    // Native ownership is reference art, not a static blocker in 3D.
    // Scene surface resolution independently handles real gameplay guards.
    for(int x=0;x<MAXDUNX;++x)for(int y=0;y<MAXDUNY;++y) {
        const size_t idx=size_t(x)*MAXDUNY+y;
        if((occupied[idx]||!nativeVisible[idx]||TownSurfaceAt(x,y)!=SurfaceType::Native)
            &&!ArchitectureGameplayProtectedCell({x,y}))ArchitectureNavigation.Open(idx);
    }
    for(size_t i=0;i<ArchitectureEdits.size()&&i<ArchitectureEditedMeshes.size();++i)
        if(ArchitectureEditVisible(ArchitectureEdits[i],false)&&ArchitectureOwnerPresent(ArchitectureEdits[i].owner))
            ArchitectureNavigation.Add(ArchitectureEditedMeshes[i],true);
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    char event[240];
    std::snprintf(event,sizeof(event),"ARCH SCENE COLLISION open=%zu blocked=%zu native=%zu model=%u authored=%zu hiddenProps=%u clippedNative=%u wallExtra=%zu",
        ArchitectureNavigation.Count(ArchitectureCollision::Open),ArchitectureNavigation.Count(ArchitectureCollision::Blocked),
        ArchitectureNavigation.Count(ArchitectureCollision::Native),generated,authored.size(),suppressed,clipped,ArchitectureNavigation.ExtraWallCells());
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,event);
#endif
}

bool IsoCaptureNear(Vec2 point,double radius=0)
{
    const auto d=point-Camera;
    return std::abs(d.x)<=FarPlane+radius&&std::abs(d.y)<=FarPlane+radius;
}

// Renderer-only replacements. Native object state, collision, selection and
// loot remain authoritative; a failed/unsupported mesh leaves the sprite.
const std::vector<PropVolume>* KayoObjectGeometry(const Object& object,unsigned id)
{
    if(!KayoSourceTerrain||!KayoRuntimeKitMaterials||KayoRuntimeKit.empty()
        ||ArchitectureBlankActive()||gbIsMultiplayer||QaSandboxSession||AutoQaSession)return nullptr;
    const bool sarc=object._otype==OBJ_SARC||object._otype==OBJ_L5SARC;
    const bool door=object.isDoor();
    if(!sarc&&!door)return nullptr;
    const auto find=[&](std::string_view name){for(size_t i=0;i<KayoRuntimeKit.size();++i)if(KayoRuntimeKit[i].name==name)return i;return KayoRuntimeKit.size();};
    const Vec2 root{object.position.x+.5,object.position.y+.5};
    int swingSide=1; double swing=0;bool alongX=false;
    if(door){const auto span=fp::DoorwaySpanAt(object.position);if(!span.door||span.offset!=0)return nullptr;alongX=span.door->alongX;swing=fp::DoorSwing(*span.door,swingSide);}
    const unsigned pose=sarc?object._oAnimFrame:unsigned(std::clamp(std::lround(swing*64),0L,256L))*2u+unsigned(swingSide>0);
    auto& cached=KayoObjectMeshes[id];
    if(cached.type==int(object._otype)&&cached.position==object.position&&cached.pose==pose&&!cached.meshes.empty())return &cached.meshes;
    std::vector<PropVolume> staged;
    const auto add=[&](size_t index,Vec2 pos,double z,double yaw,double width,double depth,double h){
        if(index>=KayoRuntimeKit.size())return false;
        const auto& m=KayoRuntimeKit[index];if(m.width<=0||m.depth<=0||m.height<=0)return false;
        auto mesh=InstantiateArchitectureTransform(KayoRuntimeKit,index,pos,z,yaw,{width/m.width,depth/m.depth,h/m.height},PropPrimitive::Authored,KayoRuntimeKitMaterials);
        if(mesh.faces.empty())return false;mesh.architectureModel=-1;staged.push_back(std::move(mesh));return true;
    };
    if(sarc){
        const auto body=find("sarcophagus_body"),lid=find("sarcophagus_lid"),whole=find("sarcophagus");
        if(body>=KayoRuntimeKit.size()||lid>=KayoRuntimeKit.size()||whole>=KayoRuntimeKit.size())return nullptr;
        const auto& reference=KayoRuntimeKit[whole];const auto ext=reference.sourceMax-reference.sourceMin;
        if(ext.x<=0||ext.y<=0||ext.z<=0)return nullptr;
        constexpr double w=.88,d=1.72,h=.91;
        const Vec2 center{root.x,root.y-.5};
        const double open=std::clamp((double(object._oAnimFrame)-1)/std::max(1.,double(object._oAnimLen)-1),0.,1.);
        for(auto index:{body,lid}){
            const auto& m=KayoRuntimeKit[index];const auto e=m.sourceMax-m.sourceMin;
            const double x=((m.sourceMin.x+m.sourceMax.x-reference.sourceMin.x-reference.sourceMax.x)*.5)*w/ext.x;
            const double y=((m.sourceMin.y+m.sourceMax.y-reference.sourceMin.y-reference.sourceMax.y)*.5)*d/ext.y;
            const double z=(m.sourceMin.z-reference.sourceMin.z)*h/ext.z;
            if(!add(index,{center.x+x+(index==lid?open*.72:0),center.y+y},z,0,w*e.x/ext.x,d*e.y/ext.y,h*e.z/ext.z))return nullptr;
        }
    } else {
        const auto index=find("door");const auto opening=fp::CleanDoorOpening();
        const double w=opening.halfWidth*2,h=fp::CleanOpeningTop(opening,.5f);
        const double yaw=(alongX?0.:90.)+swing*180/Pi*swingSide*(alongX?1:-1);
        const double a=yaw*Pi/180;
        const Vec2 hinge=alongX?Vec2{root.x-w*.5,root.y}:Vec2{root.x,root.y-w*.5};
        if(fp::CleanDoorwaysAreGates()) {
            // Original generic wood lattice: preserve visibility through the
            // native cave gate and rotate the whole leaf around its hinge.
            PropVolume gate;gate.center=root;gate.kind=PropPrimitive::Authored;
            gate.sharedMaterials=KayoRuntimeKitMaterials;gate.radius=w+1;
            const auto box=[&](double u0,double u1,double z0,double z1) {
                const auto point=[&](double u,double v,double z) {
                    return MeshVertex{hinge+Vec2{std::cos(a)*u-std::sin(a)*v,std::sin(a)*u+std::cos(a)*v},z,u,z};
                };
                const auto quad=[&](MeshVertex p,MeshVertex q,MeshVertex r,MeshVertex t) {
                    gate.faces.push_back({{p,q,r},2,false});
                    gate.faces.push_back({{p,r,t},2,false});
                };
                const double t=.045;
                auto p=point(u0,-t,z0),q=point(u1,-t,z0),r=point(u1,t,z0),v=point(u0,t,z0);
                auto P=point(u0,-t,z1),Q=point(u1,-t,z1),R=point(u1,t,z1),V=point(u0,t,z1);
                quad(p,q,Q,P);quad(r,v,V,R);quad(v,p,P,V);quad(q,r,R,Q);quad(P,Q,R,V);quad(v,r,q,p);
            };
            for(int i=0;i<5;++i){const double u=w*i/4.;box(std::max(0.,u-.035),std::min(w,u+.035),0,h);}
            for(double z:{.05,h*.5,h-.05})box(0,w,std::max(0.,z-.045),std::min(h,z+.045));
            staged.push_back(std::move(gate));
        } else if(!add(index,hinge+Vec2{std::cos(a)*w*.5,std::sin(a)*w*.5},0,yaw,w,.09,h))return nullptr;
    }
    cached={object.position,int(object._otype),pose,std::move(staged)};
    return &cached.meshes;
}

// Only render-side light positions: accepted model geometry remains the owner.
void PrepareSourceLighting()
{
    auto& field=FrameSourceLighting;
    field={};
    if(RecipePreviewActive||!KayoTerrainOwnedActive())return;
    if(MAXDUNX>int(SourceLightSide)||MAXDUNY>int(SourceLightSide))return;
    field.width=MAXDUNX;field.height=MAXDUNY;field.levels=NumLightingLevels;
    field.town=leveltype==DTYPE_TOWN;
    field.phase=float((SDL_GetTicks()%6000U)*(2.*Pi/6000.));
    field.grid.resize(size_t(MAXDUNX)*MAXDUNY);
    if(!field.town) {
        for(int y=0;y<MAXDUNY;++y)for(int x=0;x<MAXDUNX;++x)
            field.grid[size_t(y)*MAXDUNX+x]=uint8_t(std::clamp(int(dLight[x][y]),0,int(NumLightingLevels)-1));
    } else {
        // Palette-space warmth is local to the source scene, never the global
        // lighting table. Recompute only when the actual palette changes.
        static TownVolumePalette lastPalette{};
        static std::array<std::array<uint8_t,256>,4> warm{};
        static bool ready=false;
        TownVolumePalette palette{};
        for(size_t i=0;i<256;++i)palette[i]={system_palette[i].r,system_palette[i].g,system_palette[i].b};
        if(!ready||palette!=lastPalette) {
            for(int i=0;i<256;++i)warm[0][i]=uint8_t(i);
            for(int row=1;row<=3;++row)for(int i=0;i<256;++i) {
                if(!i){warm[row][i]=0;continue;}
                const double amount=row/3.;
                const int red=std::min(255,int(palette[i][0]+34*amount));
                const int green=std::min(255,int(palette[i][1]+11*amount));
                const int blue=int(palette[i][2]*(1.-.25*amount));
                int distance=std::numeric_limits<int>::max(),best=i;
                for(int j=1;j<256;++j) {
                    if(j>=112&&j<=127)continue;
                    const int dr=int(palette[j][0])-red,dg=int(palette[j][1])-green,db=int(palette[j][2])-blue;
                    const int d=3*dr*dr+6*dg*dg+db*db;if(d<distance){distance=d;best=j;}
                }
                warm[row][i]=uint8_t(best);
            }
            lastPalette=palette;ready=true;
        }
        field.warm=warm;field.warmReady=true;
        for(const auto& prop:TerrainProps) {
            if(prop.suppressed||!prop.procedural.townLampAnchor)continue;
            const auto& mesh=prop.procedural;
            for(auto lamp:mesh.townLampProbes) {
                if(field.lamps.size()>=SourceLampLimit)break;
                const float flicker=1.f+.07f*std::sin(field.phase*3.f+lamp.x*.37f+lamp.y*.53f);
                lamp.power*=flicker;field.lamps.push_back(lamp);
            }
        }
        field.IndexTownLamps();
    }
    RecordScene("source light",[&](SceneFrame& scene){scene.sourceLight=field;});
}

int KayoMeshFaceLight(const PropVolume& mesh,const TownVolumeFace& face,int fallback)
{
    if(RecipePreviewActive)return 0;
    if(KayoSourceTerrain&&KayoTerrainOwnedActive())
        return KayoFaceLight(face,NumLightingLevels,[](double x,double y){return fp::CleanLightAt(float(x),float(y));});
    if(mesh.directWorld)
        return KayoFaceLight(face,NumLightingLevels,[](double x,double y){
            return LightAt(Tile(x),Tile(y),std::hypot(x-Camera.x,y-Camera.y));});
    return std::clamp(fallback+int(face.lightBias),0,int(NumLightingLevels)-1);
}

IndexedMaterialView KayoMeshMaterial(const PropVolume& mesh,const TownVolumeFace& face,int fallback)
{
    if(FrameSourceLighting.Valid())
        return mesh.LiveMaterialForFace(face,fallback,&FrameSourceLighting);
    return mesh.MaterialForFace(face,KayoMeshFaceLight(mesh,face,fallback));
}

void DrawTerrainProps(const Surface &out, std::vector<float> &depths, double horizon, double focal, int height)
{
    FrameSourceLighting={};
    if(NativeBenchActive())return;
    if(!RecipePreviewActive)BuildTerrainProps();
    PrepareSourceLighting();
    const bool sourceLighting=KayoSourceTerrain&&KayoTerrainOwnedActive();
    if(sourceLighting)fp::BeginHelysLightFrame();
    const bool editing=!KayoWholeWorldActive()&&leveltype==DTYPE_TOWN&&!gbIsMultiplayer&&!QaSandboxSession&&!AutoQaSession
        &&ArchitectureEditedMeshes.size()==ArchitectureEdits.size()&&!ActiveArchitectureCatalog.empty();
    const auto drawMesh=[&](const PropVolume &mesh) {
        const auto p=Project(Camera,Yaw,mesh.center,out.w());
        if(IsoCapture?!IsoCaptureNear(mesh.center,mesh.radius):CollectOnly?std::hypot(mesh.center.x-Camera.x,mesh.center.y-Camera.y)>FarPlane+mesh.radius:!mesh.Visible(p,PlaneScale,FarPlane))return;
        const SoftwareMeshView view{Camera,Yaw,ViewEyeHeight(),horizon,focal,height};
        const int light=RecipePreviewActive?0:LightAt(Tile(mesh.center.x),Tile(mesh.center.y),std::max(0.0,p.depth));
        for(const auto &face:mesh.faces) {
            const WorldTriangle triangle{face.vertices,KayoMeshMaterial(mesh,face,light)};
            SubmitSceneTriangle(out,depths,view,triangle);
        }
    };
    if(RecipePreviewActive&&ArchitectureBlankActive()) {
        if(RecipePreviewPrimitive==RecipePrimitive::Billboard)
            drawMesh(GenerateGeometryRecipe(RecipePreset(RecipePreviewPrimitive),RecipePreviewRoot,RecipePreviewMaterials,Yaw));
        else drawMesh(RecipePreviewMesh);
        return;
    }
    if(ActorWorkshopMode&&ArchitectureBlankActive()) {
        // Original calibration mesh; its object-space position never follows the camera.
        const SoftwareMeshView view{Camera,Yaw,ViewEyeHeight(),horizon,focal,height};
        static const auto materials=[] {
            std::array<std::array<uint8_t,256>,12> result{};
            for(int d=0;d<6;++d)for(int style=0;style<2;++style)
                for(int y=0;y<16;++y)for(int x=0;x<16;++x)
                    result[d+6*style][y*16+x]=style&&(x==0||y==0||x==15||y==15||x==y)
                        ?uint8_t(PAL16_GRAY+14):uint8_t(PAL16_BLUE+3+d);
            return result;
        }();
        constexpr std::array<std::array<int,2>,4> uv{{{0,0},{1,0},{1,1},{0,1}}};
        for(const auto &f:ActorWorkshopHull.faces) {
            std::array<MeshVertex,4> v{};
            for(int i=0;i<4;++i)v[i]={ActorWorkshopRoot+Vec2{2.*f.vertices[i][0],2.*f.vertices[i][1]},
                2.5*f.vertices[i][2],.01+.98*uv[i][0],.01+.98*uv[i][1]};
            const auto &material=materials[f.direction+(ActorWorkshopGrid?6:0)];
            IndexedMaterialView selected{material.data(),16,16,0};
            const int direction=WorkshopVerticalView(f.direction);
            if(ActorWorkshopTexture&&!ActorWorkshopGrid&&direction>=0) {
                for(unsigned i=0;i<4;++i){
                    const auto p=WorkshopProjectedUv(f.vertices[i],direction);v[i].u=p[0];v[i].v=p[1];
                }
                selected={(*ActorWorkshopTexture)[direction].data(),WorkshopMaskSide,WorkshopMaskSide,0};
            }
            EmitWorldQuad(WorldQuad{v,selected},[&](const WorldTriangle &t){
                SubmitSceneTriangle(out,depths,view,t);
            });
        }
        return;
    }
    if(KayoTownTerrain&&KayoTerrainOwnedActive())for(const auto& entry:KayoTownGroundBatches)drawMesh(entry.mesh);
    if(!ArchitectureBlankActive())for (const StaticProp &prop : TerrainProps) {
        if(prop.suppressed)continue;
        if(prop.procedural.kind!=PropPrimitive::Native) {
            if(editing&&ArchitectureOverrideIndex(prop.architectureOwner))continue;
            drawMesh(prop.procedural);
            // Never render the fallback billboard on top of a valid volume.
            continue;
        }
        const auto projection = Project(Camera, Yaw, prop.position, out.w());
        if (IsoCapture?!IsoCaptureNear(prop.position,5):CollectOnly?std::hypot(prop.position.x-Camera.x,prop.position.y-Camera.y)>FarPlane+5:(projection.depth < 0.1 || projection.depth > FarPlane || std::abs(projection.lateral) > projection.depth * PlaneScale + 5)) continue;
		const double scale = (IsoCapture||CollectOnly)?1.:focal / (32 * projection.depth);
		const int w = std::max(1, static_cast<int>(prop.art.width * scale));
		const int h = std::max(1, static_cast<int>(prop.art.height * scale));
		const int left = (IsoCapture||CollectOnly)?0:static_cast<int>(projection.screenX) - w / 2;
		const int bottom = (IsoCapture||CollectOnly)?0:static_cast<int>(horizon + focal * (ViewEyeHeight() - prop.elevation) / projection.depth);
		const int top = bottom - h;
		const int light = LightAt(Tile(prop.position.x), Tile(prop.position.y), projection.depth);
        RecordScene("prop", [&](SceneFrame &scene){
            scene.AddBillboard({prop.position,prop.elevation,prop.art.width/32.0,prop.art.height/32.0,0,
                scene.materials.Intern(prop.art.pixels.data(),prop.art.width,prop.art.height,true),NoMaterial,
                light,left,top,w,h,{SceneEntityKind::Scenery,uintptr_t(&prop-TerrainProps.data())}});
        });
        if(CollectOnly)continue;
		for (int y = std::max(0, top); y < std::min(height, bottom); ++y)
			for (int x = std::max(0, left); x < std::min(out.w(), left + w); ++x) {
				if (projection.depth > depths[y * out.w() + x] + 0.02) continue;
				const int sx = std::clamp((x - left) * prop.art.width / w, 0, prop.art.width - 1);
				const int sy = std::clamp((y - top) * prop.art.height / h, 0, prop.art.height - 1);
				const uint8_t color = prop.art.pixels[sy * prop.art.width + sx];
				if (color == 0) continue;
				out[{ x, y }] = Shade(color, light);
				depths[y * out.w() + x] = static_cast<float>(projection.depth);
			}
	}
    if(editing)for(size_t i=0;i<ArchitectureEdits.size();++i)
        if(ArchitectureEditVisible(ArchitectureEdits[i],ArchitectureBlankActive())&&ArchitectureOwnerPresent(ArchitectureEdits[i].owner))drawMesh(ArchitectureEditedMeshes[i]);

}

void DrawStairways(const Surface &out, std::vector<float> &depths, double horizon, double focal, int height)
{
	for (const Stairway &stairs : Stairways) {
		const Vec2 center { (stairs.minX + stairs.maxX) * 0.5, (stairs.minY + stairs.maxY) * 0.5 };
		const double depth = Project(Camera, Yaw, center, out.w()).depth;
		if (IsoCapture?!IsoCaptureNear(center,5):(depth < -5 || depth > FarPlane + 5)) continue;
		const double low = stairs.alongY ? stairs.minY : stairs.minX;
		const double high = stairs.alongY ? stairs.maxY : stairs.maxX;
		const double sideLow = stairs.alongY ? stairs.minX : stairs.minY;
		const double sideHigh = stairs.alongY ? stairs.maxX : stairs.maxY;
		const auto vertex = [&](double along, double side, double z) -> MeshVertex {
			return { stairs.alongY ? Vec2 { side, along } : Vec2 { along, side }, z, side, along };
		};
		const int light = LightAt(Tile(center.x), Tile(center.y), std::max(0.0, depth));
        // Imported kit first; otherwise a renderer-neutral flight using the
        // source material sampler. Native collision and triggers are untouched.
        if(KayoSourceTerrain&&KayoTerrainOwnedActive()) {
            const size_t key=size_t(&stairs-Stairways.data());
            auto it=KayoStairMeshes.find(key);
            if(it==KayoStairMeshes.end()) {
                const std::string_view name=leveltype==DTYPE_HELL?(stairs.up?"hell_ribs":"hell_stairs"):"stairs_01";
                auto model=std::find_if(KayoRuntimeKit.begin(),KayoRuntimeKit.end(),[&](const auto& m){return m.name==name&&m.available;});
                PropVolume mesh;
                if(KayoRuntimeKitMaterials&&!stairs.spiral
                    &&((leveltype==DTYPE_CATHEDRAL&&stairs.up)||leveltype==DTYPE_HELL)
                    &&model!=KayoRuntimeKit.end()&&model->width>0&&model->depth>0&&model->height>0&&high>low&&sideHigh>sideLow) {
                    // Both source stairs run along their local X. The cathedral
                    // high end is local -X; the descending kit uses the inverse.
                    const bool positive=stairs.up?stairs.reverse:!stairs.reverse;
                    const double yaw=(stairs.alongY?90.:0.)+(positive?0.:180.);
                    const double rawSpan=model->sourceMax.z-model->sourceMin.z;
                    const double targetHeight=stairs.up?2.4:1.8;
                    double zScale=targetHeight/std::max(.01,rawSpan),base=0.;
                    if(leveltype==DTYPE_HELL&&!stairs.up) {
                        // The imported ribs' base is the shared source floor
                        // datum. Keep the cage above and flight below it.
                        const auto ribs=std::find_if(KayoRuntimeKit.begin(),KayoRuntimeKit.end(),[](const auto& m){return m.name=="hell_ribs";});
                        if(ribs!=KayoRuntimeKit.end()&&ribs->sourceMin.z>model->sourceMin.z) {
                            zScale=targetHeight/(ribs->sourceMin.z-model->sourceMin.z);
                            base=-targetHeight;
                        }
                    }
                    mesh=InstantiateArchitectureTransform(KayoRuntimeKit,size_t(model-KayoRuntimeKit.begin()),center,
                        base,yaw,{(high-low)/model->width,(sideHigh-sideLow)/model->depth,rawSpan*zScale/model->height},
                        PropPrimitive::Authored,KayoRuntimeKitMaterials);
                    mesh.architectureModel=-1;
                }
                std::vector<PropVolume> meshes;
                if(!mesh.faces.empty())meshes.push_back(std::move(mesh));
                else {
                    std::vector<fp::CleanQuad> quads;
                    KayoDirectScene scene;
                    std::vector<KayoWorldInstance> batches;
                    const fp::HelysFlight flight{float(stairs.minX),float(stairs.minY),float(stairs.maxX),float(stairs.maxY),
                        stairs.up,stairs.alongY,stairs.reverse,stairs.spiral,leveltype==DTYPE_CAVES};
                    if(fp::BuildHelysTransitionFlight(flight,quads)
                        &&AdaptKayoArchitecture(quads,quads.size(),1,1,fp::PrepareCleanSampler,scene)
                        &&BuildKayoDirectScene(scene,batches))
                        for(auto& batch:batches)meshes.push_back(std::move(batch.mesh));
                }
                it=KayoStairMeshes.emplace(key,std::move(meshes)).first;
            }
            if(!it->second.empty()) {
                const SoftwareMeshView view{Camera,Yaw,ViewEyeHeight(),horizon,focal,height};
                for(const auto& mesh:it->second)for(const auto& face:mesh.faces)
                    SubmitSceneTriangle(out,depths,view,{face.vertices,KayoMeshMaterial(mesh,face,light)});
                continue;
            }
        }
		constexpr int Steps = 12;
		if (stairs.spiral) {
			const double entrance = stairs.alongY ? (stairs.reverse ? Pi / 2 : -Pi / 2) : (stairs.reverse ? 0 : Pi);
			const auto polar = [&](double angle, double radius, double z, double u, double v) -> MeshVertex {
				return { center + Vec2 { std::cos(angle) * radius, std::sin(angle) * radius }, z, u, v };
			};
			constexpr int Sides = 24;
			for (int side = 0; side < Sides; ++side) {
				const double a = entrance - Pi + side * 2 * Pi / Sides;
				const double b = a + 2 * Pi / Sides;
				const double bottom = std::abs((a + b) * 0.5 - entrance) < 0.55 ? 2.1 : 0;
				DrawMeshQuad(out, depths, { polar(a, 0.48, bottom, side / 8.0, 1 - bottom / RoomHeight), polar(b, 0.48, bottom, (side + 1) / 8.0, 1 - bottom / RoomHeight), polar(b, 0.48, RoomHeight, (side + 1) / 8.0, 0), polar(a, 0.48, RoomHeight, side / 8.0, 0) }, PlainWallMaterial.data(), 64, 128, horizon, focal, height, light);
				// A narrow central newel supports the visible spiral treads.
				DrawMeshQuad(out, depths, { polar(a, 0.09, 0, side / 8.0, 1), polar(b, 0.09, 0, (side + 1) / 8.0, 1), polar(b, 0.09, 2.4, (side + 1) / 8.0, 0), polar(a, 0.09, 2.4, side / 8.0, 0) }, PlainWallMaterial.data(), 64, 128, horizon, focal, height, light + 1);
			}
			for (int step = 0; step < Steps; ++step) {
				const double a = entrance - 0.5 + step * 2 * Pi / Steps;
				const double b = a + 2 * Pi / Steps;
				const double z = (step + 1) * 2.4 / Steps;
				DrawMeshQuad(out, depths, { polar(a, 0.09, z, 0, 0), polar(a, 0.46, z, 1, 0), polar(b, 0.46, z, 1, 1), polar(b, 0.09, z, 0, 1) }, GetTexture(FloorPiece).floor.data(), 64, 64, horizon, focal, height, light);
				DrawMeshQuad(out, depths, { polar(a, 0.09, z - 0.2, 0, 1), polar(a, 0.46, z - 0.2, 1, 1), polar(a, 0.46, z, 1, 0), polar(a, 0.09, z, 0, 0) }, PlainWallMaterial.data(), 64, 128, horizon, focal, height, light + 1);
			}
			continue;
		}
		for (int step = 0; step < Steps; ++step) {
			const double a = stairs.reverse ? high - (high - low) * step / Steps : low + (high - low) * step / Steps;
			const double b = stairs.reverse ? high - (high - low) * (step + 1) / Steps : low + (high - low) * (step + 1) / Steps;
			const double z0 = (stairs.up ? 2.4 : -1.8) * step / Steps;
			const double z1 = (stairs.up ? 2.4 : -1.8) * (step + 1) / Steps;
			DrawMeshQuad(out, depths, { vertex(a, sideLow, z1), vertex(a, sideHigh, z1), vertex(b, sideHigh, z1), vertex(b, sideLow, z1) }, GetTexture(FloorPiece).floor.data(), 64, 64, horizon, focal, height, light);
			auto r0 = vertex(a, sideLow, z0); r0.u = 0; r0.v = 1 - z0 / RoomHeight;
			auto r1 = vertex(a, sideHigh, z0); r1.u = sideHigh - sideLow; r1.v = r0.v;
			auto r2 = vertex(a, sideHigh, z1); r2.u = sideHigh - sideLow; r2.v = 1 - z1 / RoomHeight;
			auto r3 = vertex(a, sideLow, z1); r3.u = 0; r3.v = r2.v;
			DrawMeshQuad(out, depths, { r0, r1, r2, r3 }, PlainWallMaterial.data(), 64, 128, horizon, focal, height, std::min(light + 1, 14));
			for (const double side : { sideLow, sideHigh }) {
				auto s0 = vertex(a, side, 0); s0.u = a; s0.v = 1;
				auto s1 = vertex(b, side, 0); s1.u = b; s1.v = 1;
				auto s2 = vertex(b, side, z1); s2.u = b; s2.v = 1 - z1 / RoomHeight;
				auto s3 = vertex(a, side, z1); s3.u = a; s3.v = s2.v;
				DrawMeshQuad(out, depths, { s0, s1, s2, s3 }, PlainWallMaterial.data(), 64, 128, horizon, focal, height, std::min(light + 1, 14));
			}
		}
		if (stairs.up)
			for (const Point rail : StairRails) {
				if (rail.x < stairs.minX - 1 || rail.x > stairs.maxX || rail.y < stairs.minY - 1 || rail.y > stairs.maxY) continue;
				const double coordinate = stairs.alongY ? rail.y + 0.5 : rail.x + 0.5;
				const double progress = std::clamp((stairs.reverse ? high - coordinate : coordinate - low) / std::max(1.0, high - low), 0.0, 1.0);
				const double z = 0.65 + progress * 2.0;
				for (int face = 0; face < 4; ++face) {
					const double x0 = rail.x + (face == 1 ? 1 : 0);
					const double y0 = rail.y + (face == 3 ? 1 : 0);
					const Vec2 a { x0, y0 };
					const Vec2 b = face < 2 ? Vec2 { x0, y0 + 1 } : Vec2 { x0 + 1, y0 };
					DrawMeshQuad(out, depths, { MeshVertex { a, 0, 0, 1 }, MeshVertex { b, 0, 1, 1 }, MeshVertex { b, z, 1, 1 - z / RoomHeight }, MeshVertex { a, z, 0, 1 - z / RoomHeight } }, PlainWallMaterial.data(), 64, 128, horizon, focal, height, light);
				}
				DrawMeshQuad(out, depths, { MeshVertex { { static_cast<double>(rail.x), static_cast<double>(rail.y) }, z, 0, 0 }, MeshVertex { { rail.x + 1.0, static_cast<double>(rail.y) }, z, 1, 0 }, MeshVertex { { rail.x + 1.0, rail.y + 1.0 }, z, 1, 1 }, MeshVertex { { static_cast<double>(rail.x), rail.y + 1.0 }, z, 0, 1 } }, GetTexture(FloorPiece).floor.data(), 64, 64, horizon, focal, height, light);
			}
	}
}

int ResolveFloorArt(int x,int y)
{
    int piece=FloorPiece;
    // Select reference floor art from the source tiles, not 3D movement
    // policy. Changing reference collision must not change its material.
    if(InDungeonBounds({x,y}) && dPiece[x][y]!=0 && !TileHasAny({x,y},TileProperties::BlockMissile)
        && (!(leveltype==DTYPE_TOWN?TileHasAny({x,y},TileProperties::Solid):IsTileSolid({x,y}))
            || (leveltype!=DTYPE_TOWN && !TileHasAny({x,y},TileProperties::BlockLight))))
        piece=dPiece[x][y];
    return piece;
}
bool HasFloorHole(int x,int y)
{
    return InDungeonBounds({x,y})&&StairTiles[x][y]<0;
}
int ResolveWallPiece(int x,int y)
{
    return InDungeonBounds({x,y})&&dPiece[x][y]!=0?dPiece[x][y]:WallPiece;
}
bool UseNativeWall(const Texture &texture,int face)
{
    return leveltype==DTYPE_HELL||texture.completeWallFace[face];
}

const Texture *FindCachedTexture(int piece)
{
    if(piece<=0||piece>=MAXTILES)piece=FloorPiece;
    if(piece<=0||piece>=MAXTILES)return nullptr;
    return TileTextureLookup[piece];
}

// The native loader re-encodes CEL frames into a trusted offset table.
// Validate the actual requested piece's frame IDs, offsets and decoder
// consumption before extending the cache beyond CPU-visible geometry.
// Do not decode arbitrary unused piece IDs or hide malformed assets.
bool CapturePieceReadable(int piece)
{
    if (piece <= 0 || piece >= MAXTILES || !pDungeonCels
        || MicroTileLen > sizeof(DPieceMicros[piece].mt) / sizeof(LevelCelBlock))
        return false;
    const auto *table = reinterpret_cast<const uint32_t *>(pDungeonCels.get());
    const uint32_t count = Swap32LE(table[0]);
    if (count == 0 || count > 4095) return false;
    const uint32_t first = Swap32LE(table[1]);
    const uint32_t end = Swap32LE(table[count + 1]);
    if (first < (count + 2) * sizeof(uint32_t) || end < first) return false;
    bool hasFrame = false;
    for (int i = 0; i < static_cast<int>(MicroTileLen); ++i) {
        const auto block = DPieceMicros[piece].mt[i];
        if (!block.hasValue()) continue;
        hasFrame = true;
        const uint32_t frame = block.frame();
        if (frame == 0 || frame > count) return false;
        const uint32_t begin = Swap32LE(table[frame]);
        const uint32_t limit = Swap32LE(table[frame + 1]);
        if (begin < first || limit > end || limit < begin) return false;
        const TileType type = block.type();
        if (static_cast<unsigned>(type) > static_cast<unsigned>(TileType::RightTrapezoid))
            return false;
        const bool floorBlock = i < 2 && !HasAnyOf(SOLData[piece],
            TileProperties::Solid | TileProperties::BlockMissile);
        std::size_t prefix = 0;
        int rows = 0;
        if (floorBlock) {
            prefix = ReencodedTriangleFrameSize;
            if (type == TileType::TransparentSquare) rows = 16;
        } else {
            switch (type) {
            case TileType::Square: prefix = 32 * 32; break;
            case TileType::TransparentSquare: rows = 32; break;
            case TileType::LeftTriangle:
            case TileType::RightTriangle: prefix = ReencodedTriangleFrameSize; break;
            case TileType::LeftTrapezoid:
            case TileType::RightTrapezoid: prefix = ReencodedTrapezoidFrameSize; break;
            }
        }
        const auto *bytes = reinterpret_cast<const uint8_t *>(pDungeonCels.get()) + begin;
        if (!CaptureFrameReadable(bytes, limit - begin, prefix, rows)) return false;
    }
    return hasFrame;
}

const Texture *EnsureCaptureTexture(int piece)
{
    if (piece <= 0 || piece >= MAXTILES) piece = FloorPiece;
    if (const auto *cached = FindCachedTexture(piece)) return cached;
    if (!CapturePieceReadable(piece)) return nullptr;
    return &GetTexture(piece);
}

const Texture *ResolveArchitecture(Point tile,bool allowDecode=true,bool *missing=nullptr)
{
	if (leveltype == DTYPE_TOWN || !InDungeonBounds(tile) || IsTileSolid(tile) || dPiece[tile.x][tile.y] == 0)
		return nullptr;
	const Object *door = FindObjectAtPosition(tile);
	if (door != nullptr && door->_oDoorFlag) return nullptr; // Native door sprite owns this opening.
	if (StairTiles[tile.x][tile.y] != 0) return nullptr;
	const int special = dSpecial[tile.x][tile.y] - 1;
	const Texture *architecture = nullptr;
	if (pSpecialCels && special >= 0 && special < static_cast<int>(pSpecialCels->numSprites())) {
        if(!allowDecode) {
            const auto entry=ArchTextures.find(special);
            if(entry==ArchTextures.end()) {
                if(missing)*missing=true;
                return nullptr;
            }
            return &entry->second;
        }
		auto [entry, inserted] = ArchTextures.try_emplace(special);
		Texture &arch = entry->second;
		if (inserted) {
			const SpritePixels &pixels = DecodeSprite((*pSpecialCels)[special]);
			for (int face = 0; face < 2; ++face) {
				for (int y = 0; y < 128; ++y)
					for (int x = 0; x < 64; ++x) {
						const int localX = x / 2;
						const int ground = face == 0 ? 240 - localX / 2 : 225 + localX / 2;
						const int sy = ground - (127 - y) * WallArtHeight / 128 - (256 - pixels.height);
						const int sx = face * 32 + localX;
						if (sy >= 0 && sy < pixels.height && sx < pixels.width)
							arch.wall[face][y * 64 + x] = pixels.pixels[sy * pixels.width + sx];
					}
				arch.wallCoverage[face] = static_cast<double>(std::count_if(arch.wall[face].begin(), arch.wall[face].end(), [](uint8_t color) { return color != 0; })) / arch.wall[face].size();
				arch.panelThickness[face] = PanelThickness(arch.wall[face]);
		arch.panelBounds[face] = FindPanelBounds(arch.wall[face]);
			}
		}
		architecture = &arch;
	} else if (TileHasAny(tile, TileProperties::BlockMissile | TileProperties::TransparentLeft | TileProperties::TransparentRight)) {
        const auto *texture=allowDecode?&GetTexture(dPiece[tile.x][tile.y]):FindCachedTexture(dPiece[tile.x][tile.y]);
        if(!texture) {
            if(missing)*missing=true;
        } else if(texture->hasUpperArt)architecture=texture;
	}
	return architecture;
}

// Resolve the same architecture as the CPU, including cells outside its
// visible rays. Special CLX frames come from the already loaded native list.
const Texture *EnsureCaptureArchitecture(Point tile, bool &missing)
{
    missing = false;
    const auto *cached = ResolveArchitecture(tile, false, &missing);
    if (!missing) return cached;
    const int special = dSpecial[tile.x][tile.y] - 1;
    if (pSpecialCels && special >= 0 && special < static_cast<int>(pSpecialCels->numSprites())) {
        const auto sprite = (*pSpecialCels)[special];
        if (sprite.width() <= 0 || sprite.height() <= 0
            || sprite.width() > 8192 || sprite.height() > 8192)
            return nullptr;
        const auto *decoded = ResolveArchitecture(tile, true);
        missing = decoded == nullptr;
        return decoded;
    }
    if (!EnsureCaptureTexture(dPiece[tile.x][tile.y])) return nullptr;
    missing = false;
    return ResolveArchitecture(tile, false, &missing);
}

void DrawArchitectureColumn(const Surface &out, std::vector<float> &depths, int column, Vec2 ray, Point tile, double horizon, double focal, int height)
{
    const Texture *architecture=ResolveArchitecture(tile);
    if(architecture==nullptr)return;
	const Texture &texture = *architecture;
	for (int face = 0; face < 2; ++face) {
		if (texture.wallCoverage[face] < 0.01)
			continue;
		PanelInterval span;
		if (!IntersectPanel(Camera, ray, tile.x, tile.y, face, texture.panelThickness[face], span))
			continue;
		const double along = face == 0 ? Camera.y - tile.y : Camera.x - tile.x;
		const double alongRay = face == 0 ? ray.y : ray.x;
		const auto &bounds = texture.panelBounds[face];
		if (bounds.x0 >= bounds.x1 || bounds.y0 >= bounds.y1)
			continue;
		const double upper = RoomHeight * (1.0 - bounds.y0 / 128.0);
		const double lower = RoomHeight * (1.0 - bounds.y1 / 128.0);
		const double topNear = horizon + (ViewEyeHeight() - upper) * focal / span.nearDepth;
		const double topFar = horizon + (ViewEyeHeight() - upper) * focal / span.farDepth;
		const double bottomNear = horizon + (ViewEyeHeight() - lower) * focal / span.nearDepth;
		const double bottomFar = horizon + (ViewEyeHeight() - lower) * focal / span.farDepth;
		const int top = std::max(0, static_cast<int>(std::floor(std::min(topNear, topFar))));
		const int bottom = std::min(height, static_cast<int>(std::ceil(std::max(bottomNear, bottomFar))));
		const int light = LightAt(tile.x, tile.y, span.nearDepth, face != 0);
		for (int y = top; y < bottom; ++y) {
			float &depth = depths[y * out.w() + column];
			if (span.nearDepth > depth) continue;
			PanelInterval visible = span;
			visible.farDepth = std::min(visible.farDepth, static_cast<double>(depth));
			const auto sample = TracePanel(texture.wall[face], texture.panelBounds[face], visible, along, alongRay, face == 0,
			    ViewEyeHeight(), (horizon - (y + 0.5)) / focal, RoomHeight);
			if (sample.color == 0) continue;
			out[{ column, y }] = Shade(sample.color, light);
			depth = static_cast<float>(sample.depth);
		}
	}
}

void BeginSceneCapture(int width,int height,double focal,double horizon)
{
    if(!CaptureEveryFrame&&!CaptureNextFrame)return;
    CaptureNextFrame=false;
    CaptureFailed=false;
    try {
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        if (LiveGpuCapture && LastScene && LastScene->liveCapture && LastScene.use_count() == 1
            && LastScene->materials.OwnedBytes() < 32U * 1024U * 1024U) {
            CapturingScene = std::const_pointer_cast<SceneFrame>(std::move(LastScene));
            LastScene.reset();
            CapturingScene->BeginLiveFrame();
        }
#endif
        if (!CapturingScene)
            CapturingScene = std::make_shared<SceneFrame>();
        auto &scene=*CapturingScene;
        scene.sequence=++SceneSequence;
        if (scene.materialGeneration == 0) scene.materialGeneration = scene.sequence;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        scene.liveCapture = LiveGpuCapture;
#endif
        scene.view={Camera,Yaw,Pitch,ViewEyeHeight(),RoomHeight,PlaneScale,focal,horizon,FarPlane,width,height,IsoCapture,IsoScreenOriginX,!IsoCapture};
        scene.town=leveltype==DTYPE_TOWN||NativeBenchActive();
        scene.skyColor=scene.town?PAL16_BLUE+15:0;
        scene.skyImage=NoMaterial;
        if(leveltype==DTYPE_HELL&&KayoHellSky.Valid()) {
            scene.skyImage=scene.materials.Intern(KayoHellSky.pixels.data(),KayoHellSky.width,KayoHellSky.height,true);
            scene.skyColor=KayoHellSky.pixels[KayoHellSky.pixels.size()/2];
        }
        for(size_t n=0;n<scene.palette.size();++n) {
            const auto &c=system_palette[n];
            scene.palette[n]={c.r,c.g,c.b};
        }
        scene.lighting.resize(NumLightingLevels);
        for(size_t l=0;l<scene.lighting.size();++l)
            for(size_t c=0;c<256;++c)scene.lighting[l][c]=Shade(static_cast<uint8_t>(c),static_cast<int>(l));
    } catch(const std::exception &error) {
        AbortSceneCapture("setup", error.what());
    } catch(...) {
        AbortSceneCapture("setup", "unknown error");
    }
}

uint64_t TerrainCaptureStamp(int x, int y)
{
    if(ActorCanvasGridActive()&&ArchitectureBlankActive())return uint64_t(1)<<62;
    if(ArchitectureBlankActive())return (uint64_t(1)<<63)|uint64_t(uint16_t(ResolveFloorArt(x,y)));
    if (!InDungeonBounds({ x, y }))
        return 0;
    const auto *object = dObject[x][y] != 0 ? FindObjectAtPosition({ x, y }) : nullptr;
    return uint64_t(uint16_t(dPiece[x][y]))
        | (uint64_t(uint8_t(dSpecial[x][y])) << 16)
        | (uint64_t(uint8_t(StairTiles[x][y])) << 24)
        | (uint64_t(object != nullptr && object->_oDoorFlag) << 33)
        | (uint64_t(TownSurfaceAt(x,y)) << 34) | (uint64_t(KayoStructureCovered(x,y)) << 40);
}

void FinishSceneCapture()
{
    // CPU visibility is not the scene's coverage boundary. Fill cache
    // misses for the actual referenced level materials, validating new CEL
    // reads first. Keep missing/invalid counters honest on rejection.
    RecordScene("terrain", [](SceneFrame &scene){
        if(KayoTerrainOwnedActive()) {
            if(!scene.cells.empty()||!scene.panels.empty()||scene.terrainRevision==0)scene.terrainRevision=scene.lightRevision=scene.sequence;
            scene.cells.clear();scene.panels.clear();scene.terrainStamp.clear();scene.kayoFilteredMaterials.clear();
            scene.x0=scene.x1=scene.y0=scene.y1=0;
            scene.missingTerrainMaterials=scene.missingPanelMaterials=scene.invalidTiles=0;
            scene.floorFallback=scene.ceiling=scene.wallFallback=NoMaterial;
            if(!scene.liveCapture)scene.materials.Seal();
            return;
        }
        const int range = scene.view.isometric ? IsoCaptureRadius(scene.view.width, scene.view.height, scene.view.focal) : static_cast<int>(std::ceil(FarPlane * std::hypot(1.0, PlaneScale))) + 2;
        const int centerX = Tile(Camera.x), centerY = Tile(Camera.y);
        if (scene.liveCapture && scene.Complete() && scene.terrainRevision != 0
            && centerX - range >= scene.x0 && centerX + range < scene.x1
            && centerY - range >= scene.y0 && centerY + range < scene.y1
            && scene.terrainStamp.size() == scene.cells.size()) {
            size_t i = 0;
            bool unchanged = true;
            for (int x = scene.x0; unchanged && x < scene.x1; ++x)
                for (int y = scene.y0; unchanged && y < scene.y1; ++y)
                    unchanged = scene.terrainStamp[i++] == TerrainCaptureStamp(x, y);
            if (unchanged) {
                bool lightChanged = false;
                for (auto &cell : scene.cells) {
                    if (!InDungeonBounds({ cell.x, cell.y })) continue;
                    const int light = ActorCanvasGridActive()?0:dLight[cell.x][cell.y];
                    lightChanged |= cell.nativeLight != light;
                    cell.nativeLight = light;
                }
                if (lightChanged) scene.lightRevision = scene.sequence;
                for (auto &panel : scene.panels)
                    panel.nativeLight = dLight[panel.x][panel.y];
                scene.terrainRetained = true;
                return;
            }
        }

        scene.cells.clear();
        scene.panels.clear();
        scene.terrainStamp.clear();
        scene.kayoFilteredMaterials.clear();
        scene.missingTerrainMaterials = scene.missingPanelMaterials = scene.invalidTiles = 0;
        const bool blank=ArchitectureBlankActive();
        const auto *fallback=EnsureCaptureTexture(FloorPiece);
        if(!fallback)throw std::runtime_error("Scene floor material unavailable");
        scene.floorFallback=scene.materials.Intern(fallback->floor.data(),64,64,true);
        scene.ceiling=scene.materials.Intern(CeilingMaterial.data(),64,64,true);
        scene.wallFallback=scene.materials.Intern(PlainWallMaterial.data(),64,128,true);
        std::array<MaterialId,4> kayoFloors{},kayoCeilings{};
        std::array<MaterialId,2> kayoWalls{};
        kayoFloors.fill(NoMaterial);kayoCeilings.fill(NoMaterial);kayoWalls.fill(NoMaterial);
        if(KayoSurfaceMaterials.valid&&!blank) {
            const auto bind=[&](const PropMaterialAtlas& m){
                if(!m.Valid())return NoMaterial;
                const auto id=scene.materials.Intern(m.pixels.data(),m.width,m.height,true);
                if(m.width==KayoMipBase&&m.height==KayoMipHeight)scene.kayoFilteredMaterials.push_back(id);
                return id;
            };
            for(size_t i=0;i<4;++i){kayoFloors[i]=bind(KayoSurfaceMaterials.floor[i]);kayoCeilings[i]=bind(KayoSurfaceMaterials.ceiling[i]);}
            for(size_t i=0;i<2;++i)kayoWalls[i]=bind(KayoSurfaceMaterials.wall[i]);
        }
        const int paddedRange = range + (scene.liveCapture ? 4 : 0);
        scene.x0 = centerX - paddedRange; scene.x1 = centerX + paddedRange + 1;
        scene.y0 = centerY - paddedRange; scene.y1 = centerY + paddedRange + 1;
        scene.cells.reserve(size_t(scene.x1-scene.x0)*(scene.y1-scene.y0));
        for(int x=scene.x0;x<scene.x1;++x)for(int y=scene.y0;y<scene.y1;++y) {
            if (scene.liveCapture) scene.terrainStamp.push_back(TerrainCaptureStamp(x, y));
            const bool inside=InDungeonBounds({x,y});
            const int piece=inside?dPiece[x][y]:0;
            const int native=inside?static_cast<int>(dLight[x][y]):-1;
            const bool invalid=piece>=MAXTILES;
            SceneCell c{x,y,scene.floorFallback,{scene.wallFallback,scene.wallFallback},native,
                !scene.town&&(!inside||invalid),false};

            if(ActorCanvasGridActive()&&blank){
                c.floor=scene.materials.Intern(ActorWorkshopFloor.data(),64,64,true);
                c.nativeLight=0;c.solidWall=false;c.floorHole=false;scene.cells.push_back(c);continue;
            }
            if(invalid) {
                ++scene.invalidTiles;
                scene.cells.push_back(c);
                continue;
            }
            if(inside&&!blank) {
                c.solidWall=VisualWallAt(x,y);
                c.floorHole=HasFloorHole(x,y);
            }
            c.surface=TownSurfaceAt(x,y);
            if(c.surface==SurfaceType::Water||c.surface==SurfaceType::Bridge)
                c.floor=scene.materials.Intern(SurfaceMaterial(c.surface).data(),64,64,true);
            else if(kayoFloors[KayoTilePhase(x,y)]!=NoMaterial)c.floor=kayoFloors[KayoTilePhase(x,y)];
            else if(const auto *texture=EnsureCaptureTexture(ResolveFloorArt(x,y)))
                c.floor=scene.materials.Intern(texture->floor.data(),64,64,true);
            else ++scene.missingTerrainMaterials;
            if(blank){c.solidWall=false;c.floorHole=false;scene.cells.push_back(c);continue;}
            c.ceiling=kayoCeilings[KayoTilePhase(x,y)];
            if(c.solidWall) {
                if(kayoWalls[0]!=NoMaterial) {
                    c.walls[0]=kayoWalls[(y%2+2)%2];c.walls[1]=kayoWalls[(x%2+2)%2];
                } else if(const auto *texture=EnsureCaptureTexture(ResolveWallPiece(x,y))) {
                    for(int face=0;face<2;++face)
                        if(UseNativeWall(*texture,face))c.walls[face]=scene.materials.Intern(texture->wall[face].data(),64,128,true);
                } else ++scene.missingTerrainMaterials;
            }
            scene.cells.push_back(c);
            bool missing=false;
            if(KayoStructureCovered(x,y))continue;
            if(const auto *arch=EnsureCaptureArchitecture({x,y},missing)) {
                for(int face=0;face<2;++face) {
                    const auto &bounds=arch->panelBounds[face];
                    if(arch->wallCoverage[face]<.01||bounds.x0>=bounds.x1||bounds.y0>=bounds.y1)continue;
                    scene.panels.push_back({x,y,face,arch->panelThickness[face],bounds,
                        scene.materials.Intern(arch->wall[face].data(),64,128,true),native});
                }
            }
            if(missing)++scene.missingPanelMaterials;
        }
        scene.terrainRevision = scene.lightRevision = scene.sequence;
        if (!scene.liveCapture) scene.materials.Seal();
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        if(!LiveGpuCapture)
#endif
        Log("Core2 capture {}: materials={} triangles={} sprites={} cells={} panels={} missing terrain={} panels={} invalid={}",
            scene.sequence,scene.materials.Images().size(),scene.triangles.size(),scene.billboards.size(),scene.cells.size(),
            scene.panels.size(),scene.missingTerrainMaterials,scene.missingPanelMaterials,scene.invalidTiles);
    });
    if(CapturingScene)LastScene=std::move(CapturingScene);
}

std::shared_ptr<const ActorReliefGrid> ResolveActorRelief(const Billboard &billboard,const SpritePixels &pixels)
{
    if(billboard.entity.kind!=SceneEntityKind::Towner && billboard.entity.kind!=SceneEntityKind::Monster)
        return {};
    ++ReliefEvidence.eligible;
    if(!ActorMakerEnabled||ReliefMode==ActorReliefMode::Off)return {};
    if(ReliefEvidence.accepted>=128){++ReliefEvidence.budget;return {};}
    if(!pixels.reliefAnalyzed) {
        pixels.actorRelief=BuildActorRelief(pixels.pixels.data(),pixels.width,pixels.height,pixels.pixels.size());
        pixels.reliefAnalyzed=true;
    }
    if(ChooseActorPresentation(false,true,bool(pixels.actorRelief))!=ActorPresentation::Relief) {
        ++ReliefEvidence.invalid;return {};
    }
    ++ReliefEvidence.accepted;
    return pixels.actorRelief;
}

std::optional<ActorWarpProfile> CachedActorWarpProfile(const SpritePixels &pixels)
{
    if(!pixels.warpAnalyzed) {
        pixels.warpProfile=BuildActorWarpProfile(pixels.pixels.data(),pixels.width,pixels.height,pixels.pixels.size());
        pixels.warpAnalyzed=true;
    }
    return pixels.warpProfile;
}
std::optional<ActorWarpGrid> ResolveActorWarp(const Billboard &billboard,const SpritePixels &pixels,
    const std::optional<ActorWarpProfile> &neighbor,bool relief)
{
    if(!billboard.warpRequested)return {};
    ++ReliefEvidence.warpEligible;
    if(relief&&neighbor) {
        const auto source=CachedActorWarpProfile(pixels);
        if(source) {
            const auto result=BuildActorDirectionWarp(*source,*neighbor,billboard.warpWeight);
            if(result){++ReliefEvidence.warpAccepted;return result;}
        }
    }
    ++ReliefEvidence.warpRejected;
    return {};
}

void DrawBillboard(const Surface &out, const Billboard &billboard, std::vector<float> &depths, double horizon, double focal)
{
    // Compose the original accessory onto the same indexed body plane.
    // This eliminates depth fights, independent scaling and incorrect
    // shoulder ordering in both Vulkan and CPU sprite paths.
    std::optional<SpritePixels> composite;
    if(billboard.thrusterBack&&billboard.thrusterFront) {
        const auto body=DecodeSprite(billboard.sprite);
        const auto back=DecodeSprite(*billboard.thrusterBack);
        const auto front=DecodeSprite(*billboard.thrusterFront);
        const auto view=[](const SpritePixels& p) {
            return two_fronts::ThrusterImageView{p.pixels.data(),p.width,p.height};
        };
        auto image=two_fronts::ComposeHelysThrusters(view(body),view(back),view(front),billboard.translation);
        if(!image.pixels.empty())composite.emplace(SpritePixels{image.width,image.height,std::move(image.pixels),body.bottomPadding});
    }
    const auto* translation=composite?nullptr:billboard.translation;
    const auto resolvePixels=[&]() -> const SpritePixels& {
        return composite?*composite:DecodeSprite(billboard.sprite);
    };
    if(IsoCapture) {
        if(!IsoCaptureNear(billboard.position,3))return;
        const auto &pixels=resolvePixels();
        const double worldScale=billboard.scale/96.;
        const auto relief=ResolveActorRelief(billboard,pixels);
        RecordScene("iso sprite",[&](SceneFrame &scene) {
            scene.AddBillboard({billboard.position,billboard.elevation,pixels.width*worldScale,pixels.height*worldScale,
                billboard.floorContact?pixels.bottomPadding*worldScale:0.,
                scene.materials.Intern(pixels.pixels.data(),pixels.width,pixels.height,!composite),
                translation?scene.materials.Intern(translation,256,1,true):NoMaterial,
                billboard.light,0,0,pixels.width,pixels.height,billboard.entity,0,relief,ReliefMode,{},billboard.energyField});
        });
        return;
    }
	const Projection p = Project(Camera, Yaw, billboard.position, out.w());
	if(CollectOnly) {
        if(std::hypot(billboard.position.x-Camera.x,billboard.position.y-Camera.y)>FarPlane+3)return;
        const auto neighbor=billboard.warpNeighbor&&ReliefEvidence.accepted<128?CachedActorWarpProfile(DecodeSprite(*billboard.warpNeighbor)):std::optional<ActorWarpProfile>{};
        const auto& pixels=resolvePixels();
        const auto relief=ResolveActorRelief(billboard,pixels);
        const auto warp=ResolveActorWarp(billboard,pixels,neighbor,bool(relief));
        const double worldScale=billboard.scale/96.;
        RecordScene("perspective sprite",[&](SceneFrame& scene){
            scene.AddBillboard({billboard.position,billboard.elevation,pixels.width*worldScale,pixels.height*worldScale,
                billboard.floorContact?pixels.bottomPadding*worldScale:0.,
                scene.materials.Intern(pixels.pixels.data(),pixels.width,pixels.height,!composite),
                translation?scene.materials.Intern(translation,256,1,true):NoMaterial,
                billboard.light,0,0,pixels.width,pixels.height,billboard.entity,0,relief,ReliefMode,warp,billboard.energyField});
        });
        return;
    }
    if (p.depth < 0.08 || p.depth > FarPlane)
        return;
	const double scale = focal * billboard.scale / (96 * p.depth);
	const int width = std::max(1, static_cast<int>((composite?composite->width:billboard.sprite.width()) * scale));
	const int height = std::max(1, static_cast<int>((composite?composite->height:billboard.sprite.height()) * scale));
    // Copy the neighbor silhouette before decoding the source: DecodeSprite
    // can clear the bounded cache, so no reference to the neighbor survives.
    const auto neighbor=billboard.warpNeighbor&&ReliefEvidence.accepted<128?CachedActorWarpProfile(DecodeSprite(*billboard.warpNeighbor)):std::optional<ActorWarpProfile>{};
	const SpritePixels &pixels = resolvePixels();
	const int left = static_cast<int>(p.screenX) - width / 2;
	// Native object/item frames can retain empty rows below the artwork.
	// Ground props by their visible base, rather than floating the art above
	// the floor. Actors, hanging scenery and airborne effects keep their anchors.
	const int bottom = static_cast<int>(horizon + focal * (ViewEyeHeight() - billboard.elevation) / p.depth + (billboard.floorContact ? pixels.bottomPadding * scale : 0));
	const int top = bottom - height;
	if (left >= out.w() || left + width <= 0 || top >= out.h() || bottom < 0)
		return;
    const auto relief=ResolveActorRelief(billboard,pixels);
    const auto warp=ResolveActorWarp(billboard,pixels,neighbor,bool(relief));
    RecordScene("sprite", [&](SceneFrame &scene){
        const double worldScale=billboard.scale/96.0;
        scene.AddBillboard({billboard.position,billboard.elevation,pixels.width*worldScale,pixels.height*worldScale,
            billboard.floorContact?pixels.bottomPadding*worldScale:0.0,
            scene.materials.Intern(pixels.pixels.data(),pixels.width,pixels.height,!composite),
            translation?scene.materials.Intern(translation,256,1,true):NoMaterial,
            billboard.light,left,top,width,height,billboard.entity,0,relief,ReliefMode,warp,billboard.energyField});
    });
    if(CollectOnly)return;
    if(relief) {
        const double worldScale=billboard.scale/96.;
        const SoftwareMeshView view{Camera,Yaw,ViewEyeHeight(),horizon,focal,out.h()};
        EmitActorReliefTriangles(*relief,billboard.position,
            billboard.elevation-(billboard.floorContact?pixels.bottomPadding*worldScale:0.),
            pixels.width*worldScale,pixels.height*worldScale,Forward(Yaw),Right(Yaw),
            [&](const std::array<MeshVertex,3> &vertices) {
                const WorldTriangle triangle{vertices,{pixels.pixels.data(),pixels.width,pixels.height,billboard.light}};
                RasterizeWorldTriangle(out,depths,view,triangle,[&](uint8_t color,int light) {
                    return Shade(translation?translation[color]:color,light);
                });
            },ReliefMode,warp?&*warp:nullptr);
        return;
    }
	for (int x = std::max(0, left); x < std::min(out.w(), left + width); ++x) {
		const int sx = std::clamp((x - left) * pixels.width / width, 0, pixels.width - 1);
		for (int y = std::max(0, top); y < std::min(out.h(), bottom); ++y) {
			if (p.depth > depths[y * out.w() + x] + 0.02)
				continue;
			const int sy = std::clamp((y - top) * pixels.height / height, 0, pixels.height - 1);
			uint8_t color = pixels.pixels[sy * pixels.width + sx];
			if (color == 0)
				continue;
			if (translation != nullptr)
				color = translation[color];
			out[{ x, y }] = billboard.energyField?paletteTransparencyLookup[Shade(color,billboard.light)][out[{x,y}]]:Shade(color, billboard.light);
			depths[y * out.w() + x] = static_cast<float>(p.depth);
		}
	}
}

void AddSprite(std::vector<Billboard> &sprites, Point tile, ClxSprite sprite, double scale = 1.4, double elevation = 0, const uint8_t *trn = nullptr, bool floorContact = false, SceneEntityId entity = {})
{
	if (!InDungeonBounds(tile))
		return;
	const Vec2 position { tile.x + 0.5, tile.y + 0.5 };
	const Projection p = Project(Camera, Yaw, position, 640);
	if (IsoCapture?!IsoCaptureNear(position,3):CollectOnly?std::hypot(position.x-Camera.x,position.y-Camera.y)>FarPlane+3:(p.depth < 0.05 || p.depth > FarPlane || std::abs(p.lateral) > p.depth * std::max(1.3, PlaneScale) + 2))
		return;
	sprites.push_back({ position, sprite, trn, LightAt(tile.x, tile.y, p.depth), scale, elevation, floorContact, entity });
}

void InteractWithTarget()
{
    if(ArchitectureBlankActive())return;
	PickingInteraction = true;
	FirstPersonUpdateTarget();
	PickingInteraction = false;
	if (leveltype == DTYPE_TOWN && pcursmonst >= 0) {
		NetSendCmdLocParam1(true, CMD_TALKXY, Towners[pcursmonst].position, pcursmonst);
		return;
	}
	PerformSecondaryAction();
}

bool SniperEquipped()
{
    return MyPlayer != nullptr && FirstPersonEnabled() && MyPlayer->HelysSniperZoomAllowed();
}
void SetSniperZoom(bool zoom)
{
    SniperZoom = zoom && SniperEquipped();
    PlaneScale = PlaneScaleForFov(SniperZoom ? 30 : TouchFovPresets[TouchFovIndex]);
    RedrawViewport();
}
Rectangle SniperZoomRect(int width)
{
    return {{width - 100, 110}, {94, 30}};
}
Point FirearmCrosshairTarget()
{
    // Do not consult pcursmonst, interaction focus or nearest-target aiming.
    const auto f = Forward(Yaw);
    const auto wall = CastRay(Camera, f, TargetBlocked);
    const auto *weapon = two_fronts::FindFirearm(MyPlayer->EquippedSonoWeapon());
    const double limit = MyPlayer->HelysDualFirearms() ? FarPlane : weapon->maxRangeTiles ? weapon->maxRangeTiles : FarPlane;
    const double maxDepth = std::min(limit, wall.distance);
    const double eye = ViewEyeHeight();
    double depth = std::max(0.75, maxDepth - 0.1);
    // The central view ray projects to height eye + pitch*depth.
    if (Pitch < -0.001) depth = std::min(depth, eye / -Pitch);
    if (Pitch > 0.001) depth = std::min(depth, (RoomHeight-eye)/Pitch);
    const auto end = Camera + f * std::max(0.75, depth);
    Point pos{std::clamp(Tile(end.x),0,MAXDUNX-1),std::clamp(Tile(end.y),0,MAXDUNY-1)};
    if (pos == MyPlayer->position.tile) {
        const auto next = Camera + f * 1.5;
        pos = {std::clamp(Tile(next.x),0,MAXDUNX-1),std::clamp(Tile(next.y),0,MAXDUNY-1)};
    }
    return pos;
}

void Attack()
{
    if(ArchitectureBlankActive())return;
	FirstPersonUpdateTarget();
	if (leveltype == DTYPE_TOWN) {
		InteractWithTarget();
		return;
	}
	if (pcurs > CURSOR_HAND && pcurs < CURSOR_FIRSTITEM) {
		TryIconCurs();
		NewCursor(CURSOR_HAND);
		return;
	}
	if (two_fronts::FindFirearm(MyPlayer->EquippedSonoWeapon()) != nullptr) {
        NetSendCmdLoc(MyPlayerId, true, CMD_RATTACKXY, FirearmCrosshairTarget());
        return;
    }
    if (PlayerUnderCursor != nullptr && !MyPlayer->friendlyMode) {
        NetSendCmdParam1(true, MyPlayer->UsesRangedWeapon() ? CMD_RATTACKPID : CMD_ATTACKPID, PlayerUnderCursor->getId());
	} else if (const int melee = FirstPersonMeleeTarget(); melee >= 0) {
        // Standing attack: do not ask native pathfinding to close the distance.
        NetSendCmdLoc(MyPlayerId, true, CMD_SATTACKXY, Monsters[melee].position.tile);
	} else if (pcursmonst >= 0 && (MyPlayer->UsesRangedWeapon() || CanTalkToMonst(Monsters[pcursmonst])
	                                || MyPlayer->position.future.WalkingDistance(Monsters[pcursmonst].position.tile) < 2)) {
		NetSendCmdParam1(true, MyPlayer->UsesRangedWeapon() ? CMD_RATTACKID : CMD_ATTACKID, pcursmonst);
	} else if (ObjectUnderCursor != nullptr && ObjectUnderCursor->_oBreak == 1) {
		NetSendCmdLoc(MyPlayerId, true, CMD_OPOBJXY, ObjectUnderCursor->position);
	} else {
		NetSendCmdLoc(MyPlayerId, true, MyPlayer->UsesRangedWeapon() ? CMD_RATTACKXY : CMD_SATTACKXY, cursPosition);
	}
}

void CastSpell()
{
    if(ArchitectureBlankActive())return;
	FirstPersonUpdateTarget();
	CheckPlrSpell(false, MyPlayer->_pRSpell, MyPlayer->_pRSplType);
}

// Native action integration checks are opt-in and run only on the isolated
// developer character. Setup moves that character and grants one test spell;
// attacks, spell casting, object use and pickups go through normal bindings.
bool DiagnosticStandNear(Point target, int separation = 1)
{
	constexpr std::array<Displacement, 8> offsets { Displacement { -1, 0 }, Displacement { 0, -1 }, Displacement { 1, 0 }, Displacement { 0, 1 }, Displacement { -1, -1 }, Displacement { -1, 1 }, Displacement { 1, -1 }, Displacement { 1, 1 } };
	for (Displacement offset : offsets) {
		offset *= separation;
		const Point tile = target + offset;
		if (!InDungeonBounds(tile) || !PosOkPlayer(*MyPlayer, tile)) continue;
		const Vec2 direction { static_cast<double>(-offset.deltaX), static_cast<double>(-offset.deltaY) };
		const double distance = std::hypot(direction.x, direction.y);
		const RayHit occluder = CastRay({ tile.x + 0.5, tile.y + 0.5 }, direction * (1 / distance), TargetBlocked);
		if (!HasLineOfSight(occluder, distance, target.x, target.y, true)) continue;
		FixPlrWalkTags(*MyPlayer);
		ClrPlrPath(*MyPlayer);
		MyPlayer->position.tile = tile;
		StartStand(*MyPlayer, Direction::South);
		if (leveltype != DTYPE_TOWN) {
			ChangeLightXY(MyPlayer->lightId, tile);
			ChangeVisionXY(MyPlayer->getId(), tile);
			ProcessLightList();
			ProcessVisionList();
		}
		CameraReady = true;
		Pitch = 0;
		UpdateCamera();
		Yaw = std::atan2(target.y + 0.5 - Camera.y, target.x + 0.5 - Camera.x);
		MousePosition = { GetScreenWidth() / 2, WorldHeight() / 2 };
		return true;
	}
	return false;
}

void DiagnosticUseKey()
{
	SDL_Event input {};
#if defined(USE_SDL3)
	input.key.key = SDLK_e;
#else
	input.key.keysym.sym = SDLK_e;
#endif
	input.type = SDL_EVENT_KEY_DOWN;
	FirstPersonHandleEvent(input);
	input.type = SDL_EVENT_KEY_UP;
	FirstPersonHandleEvent(input);
}

void DiagnosticMouseButton(uint8_t button)
{
	SDL_Event input {};
	input.button.button = button;
	input.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
	Captured = true;
	FirstPersonHandleEvent(input);
	input.type = SDL_EVENT_MOUSE_BUTTON_UP;
	FirstPersonHandleEvent(input);
}

bool DiagnosticGameplayTick()
{
	if (MyPlayer->_pLvlChanging) return false;
	const uint32_t now = SDL_GetTicks();
	if (leveltype == DTYPE_TOWN) {
		if (GameplayTownDone) return true;
		if (GameplayStage == 0) {
			for (const Towner &towner : Towners) {
				if (towner._ttype != TOWN_SMITH || !DiagnosticStandNear(towner.position)) continue;
				FirstPersonUpdateTarget();
				Log("First person: smith interaction setup target={}, tile={},{}; modal={}, capture={}", pcursmonst, MyPlayer->position.tile.x, MyPlayer->position.tile.y, Modal(), Captured);
				DiagnosticUseKey();
				GameplayStage = 1;
				GameplayTime = now;
				return false;
			}
			LogError("First person: gameplay setup could not reach Griswold");
			GameplayTownDone = true;
			return true;
		}
		if (GameplayStage == 11) {
			if (now - GameplayTime < 700) return false;
			GameplayStage = 2;
			GameplayTownDone = true;
			StartStore(TalkID::None);
			return true;
		}
		if (now - GameplayTime < 1500) return false;
		if (ActiveStore == TalkID::Smith) {
			Log("First person: E opened Griswold's native store");
			GameplayShot = "gameplay-smith-store";
			GameplayStage = 11;
			GameplayTime = now;
			return false;
		} else LogError("First person: E did not open the native store; active={}, target={}, modal={}", static_cast<int>(ActiveStore), pcursmonst, Modal());
		GameplayStage = 2;
		GameplayTownDone = true;
		StartStore(TalkID::None);
		return true;
	}
	if (GameplayDungeonDone) return true;
	if (GameplayStage == 2) {
		FirstPersonUpdateInput();
		const double beforeYaw = Yaw, beforePitch = Pitch;
		const bool beforeAttack = AttackHeld, beforeVertical = VerticalLook;
		AttackHeld = true;
		VerticalLook = false;
		SDL_Event motion {};
		motion.type = SDL_EVENT_MOUSE_MOTION;
		motion.motion.xrel = 80; motion.motion.yrel = 80;
		const bool consumed = FirstPersonHandleEvent(motion);
		if (consumed && Captured && std::abs(std::remainder(Yaw - beforeYaw, 2 * Pi) - 0.28) < 0.0001 && Pitch == beforePitch)
			Log("First person: relative mouse input rotates while attack is held; horizontal mode ignores vertical drift");
		else LogError("First person: held-attack mouse input check failed");
		Yaw = beforeYaw; Pitch = beforePitch;
		AttackHeld = beforeAttack; VerticalLook = beforeVertical;
		for (int i = 0; i < ActiveObjectCount; ++i) {
			const int id = ActiveObjects[i];
			Object &object = Objects[id];
			if (!object._oDoorFlag || object._oVar4 != 0 || dMonster[object.position.x][object.position.y] != 0 || !DiagnosticStandNear(object.position)) continue;
			FirstPersonUpdateTarget();
			if (ObjectUnderCursor != &object) continue;
			GameplayObject = id;
			GameplayValue = object._oVar4;
			DiagnosticUseKey();
			GameplayStage = 3;
			GameplayTime = now;
			return false;
		}
		LogError("First person: gameplay setup found no targetable door");
		GameplayStage = 4;
		return false;
	}
	if (GameplayStage == 3) {
		if (now - GameplayTime < 100) return false;
		if (Objects[GameplayObject]._oVar4 != GameplayValue) {
			Log("First person: E changed a native door's open/closed state");
			GameplayShot = "gameplay-door";
		} else LogError("First person: E did not change the native door state");
		const Point door = Objects[GameplayObject].position;
		if (PosOkPlayer(*MyPlayer, door) && CanStep(MyPlayer->position.future, door)) {
			NetSendCmdLoc(MyPlayerId, true, CMD_WALKXY, door);
			GameplayStage = 15; GameplayTime = now;
			return false;
		}
		Log("First person: door traversal check blocked: door={},{} monster={} solid={} step={} objectSolid={}", door.x, door.y, dMonster[door.x][door.y], IsTileSolid(door), CanStep(MyPlayer->position.future, door), Objects[GameplayObject]._oSolidFlag);
		GameplayStage = 4;
		return false;
	}
	if (GameplayStage == 15) {
		if (now - GameplayTime < 1000) return false;
		if (MyPlayer->position.tile == Objects[GameplayObject].position) {
			Log("First person: native movement entered the opened doorway");
			GameplayShot = "gameplay-door-traversed";
		} else LogError("First person: native open-door traversal failed");
		GameplayStage = 4;
		return false;
	}
	if (GameplayStage == 4) {
		for (size_t i = 0; i < ActiveMonsterCount; ++i) {
			const int id = ActiveMonsters[i];
			Monster &monster = Monsters[id];
			if (id < MAX_PLRS || monster.hitPoints <= 0 || (monster.flags & MFLAG_HIDDEN) || !DiagnosticStandNear(monster.position.tile)) continue;
			GameplayMonster = id;
			GameplayValue = monster.hitPoints;
			GameplayStage = 5;
			GameplayTime = now;
			GameplayActionTime = 0;
			return false;
		}
		LogError("First person: gameplay setup found no reachable monster");
		GameplayDungeonDone = true;
		return true;
	}
	if (GameplayStage == 5) {
		Monster &monster = Monsters[GameplayMonster];
		UpdateCamera();
		Yaw = std::atan2(monster.position.tile.y + 0.5 - Camera.y, monster.position.tile.x + 0.5 - Camera.x);
		MousePosition = { GetScreenWidth() / 2, WorldHeight() / 2 };
		if (monster.hitPoints < GameplayValue) {
			Log("First person: native left-click melee reduced monster HP from {} to {}", GameplayValue, monster.hitPoints);
			GameplayShot = "gameplay-melee";
			GameplayStage = 6;
			GameplayTime = now;
			return false;
		}
		if (now - GameplayTime > 15000) {
			LogError("First person: native melee did not damage the selected monster");
			GameplayStage = 6;
			GameplayTime = now;
			return false;
		}
		if (MyPlayer->CanChangeAction() && now - GameplayActionTime > 750) {
			DiagnosticMouseButton(SDL_BUTTON_LEFT);
			GameplayActionTime = now;
		}
		return false;
	}
	if (GameplayStage == 6) {
		if (!MyPlayer->CanChangeAction() || now - GameplayTime < 1000) return false;
		MyPlayer->_pRSpell = SpellID::Firebolt;
		MyPlayer->_pRSplType = SpellType::Spell;
		MyPlayer->_pMemSpells |= GetSpellBitmask(SpellID::Firebolt);
		MyPlayer->_pSplLvl[static_cast<size_t>(SpellID::Firebolt)] = 1;
		MyPlayer->_pMana = MyPlayer->_pManaBase = 32 << 6;
		MyPlayer->_pMaxMana = MyPlayer->_pMaxManaBase = 32 << 6;
		GameplayValue = MyPlayer->_pMana;
		DiagnosticMouseButton(SDL_BUTTON_RIGHT);
		GameplayStage = 7;
		GameplayTime = now;
		return false;
	}
	if (GameplayStage == 7) {
		if (now - GameplayTime < 1500) return false;
		if (MyPlayer->_pMana < GameplayValue) {
			Log("First person: native right-click Firebolt spent mana ({} -> {})", GameplayValue, MyPlayer->_pMana);
			GameplayShot = "gameplay-firebolt";
		} else LogError("First person: native right-click Firebolt did not cast");
		const Point position = MyPlayer->position.tile + Displacement { 1, 0 };
		CreateRndItem(position, false, false, false);
		GameplayItem = ActiveItemCount > 0 ? ActiveItems[ActiveItemCount - 1] : -1;
		GameplayStage = 8;
		GameplayTime = now;
		return false;
	}
	if (GameplayStage == 8) {
		if (now - GameplayTime < 2000) return false;
		if (GameplayItem < 0 || !DiagnosticStandNear(Items[GameplayItem].position)) {
			LogError("First person: gameplay setup could not position the test item");
			GameplayDungeonDone = true;
			return true;
		}
		GameplayValue = ActiveItemCount;
		Log("First person: test pickup setup item={}, at {},{}; nearby monster={}, held={}", GameplayItem, Items[GameplayItem].position.x, Items[GameplayItem].position.y, pcursmonst, !MyPlayer->HoldItem.isEmpty());
		DiagnosticUseKey();
		GameplayStage = 9;
		GameplayTime = now;
		return false;
	}
	if (GameplayStage == 9) {
		if (now - GameplayTime < 1500) return false;
		if (ActiveItemCount < GameplayValue || (InDungeonBounds(Items[GameplayItem].position) && dItem[Items[GameplayItem].position.x][Items[GameplayItem].position.y] == 0)) {
			Log("First person: E picked up a native ground item");
			GameplayShot = "gameplay-item-picked-up";
		} else LogError("First person: E did not pick up the test item");
		GameplayStage = 12;
		GameplayTime = now;
		return false;
	}
	if (GameplayStage == 12) {
		if (!MyPlayer->CanChangeAction() || now - GameplayTime < 700) return false;
		// Exercise the same disk-backed save/load functions as F2/F3. This
		// runs only in the explicitly selected, disposable QA profile.
		const Point position = MyPlayer->position.tile;
		const int gold = MyPlayer->_pGold;
		const int mana = MyPlayer->_pMana;
		const int inventory = MyPlayer->_pNumInv;
		const int level = currlevel;
		NewCursor(CURSOR_HAND);
		gamemenu_save_game(false);
		MyPlayer->_pGold += 17;
		MyPlayer->_pMana = 0;
		gamemenu_load_game(false);
		if (currlevel == level && MyPlayer->position.tile == position
		    && MyPlayer->_pGold == gold && MyPlayer->_pMana == mana && MyPlayer->_pNumInv == inventory) {
			Log("First person: native disk save/load restored level, position, gold, mana and inventory count");
			GameplayShot = "gameplay-save-restored";
		} else LogError("First person: native save/load did not restore the QA snapshot");
		GameplayStage = 13;
		GameplayTime = SDL_GetTicks();
		return false;
	}
	if (GameplayStage == 13) {
		if (now - GameplayTime < 700) return false;
		for (int i = 0; i < numtrigs; ++i) {
			if (trigs[i]._tmsg != WM_DIABNEXTLVL || !DiagnosticStandNear(trigs[i].position)) continue;
			FirstPersonUpdateTarget();
			if (pcurstrig != i) continue;
			GameplayValue = currlevel;
			DiagnosticUseKey();
			GameplayStage = 14;
			GameplayTime = now;
			return false;
		}
		LogError("First person: gameplay setup found no targetable downward stair");
		GameplayDungeonDone = true;
		return true;
	}
	if (GameplayStage == 14) {
		if (currlevel != GameplayValue) {
			Log("First person: E walked onto the native stair and transitioned from level {} to {}", GameplayValue, currlevel);
			GameplayShot = "gameplay-stair-transition";
			GameplayDungeonDone = true;
			return true;
		}
		if (now - GameplayTime < 5000) return false;
		LogError("First person: E did not complete the native stair transition");
		GameplayDungeonDone = true;
		return true;
	}
	return false;
}

void StopRecipePreview()
{
    if(!RecipePreviewActive)return;
    RecipePreviewActive=false;RecipePreviewMesh={};RecipePreviewMaterials.reset();RecipePreviewCollision.Reset(0,0);
    ArchitectureBlankCameraReady=false;Yaw=RecipePreviewYaw;Pitch=RecipePreviewPitch;
    LastScene.reset();
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    InvalidateVulkanDirectScene();
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"GEOMETRY RECIPE exit");
#endif
    RedrawEverything();
}
} // namespace

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
void FirstPersonCycleRenderer()
{
    auto &renderer = GetOptions().Graphics.renderer;
    const auto next = *renderer == GraphicsRenderer::Cpu
        ? GraphicsRenderer::Vulkan : GraphicsRenderer::Cpu;
    renderer.SetValue(next);
    SaveOptions();
    RenderState.Retry();
    LiveGpuError.clear();
    RedrawEverything();
}

namespace {

uint64_t PassiveUiMask();

void EndIndexedPresentation()
{
    if (ActiveIndexedPresentation == IndexedPresentation::None)
        return;
    ReleaseDirectInput();
    ActiveIndexedPresentation = IndexedPresentation::None;
    VideoCommands = {};
}

#ifdef __ANDROID__
bool ConsumeVulkanCrashRecovery()
{
    auto *env=DirectEnv();
    if (!env) return false;
    auto activity=DirectActivity();
    if (!activity) return false;
    auto cls=env->GetObjectClass(activity);
    auto method=cls?env->GetMethodID(cls,"consumeVulkanCrashRecovery","()Z"):nullptr;
    const bool recover=method&&!env->ExceptionCheck()&&env->CallBooleanMethod(activity,method);
    const bool valid=!env->ExceptionCheck();
    if (!valid) env->ExceptionClear();
    if (cls) env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
    return valid&&recover;
}

void MarkVulkanSession(bool wanted)
{
    auto *env=DirectEnv();
    if (!env) return;
    auto activity=DirectActivity();
    if (!activity) return;
    auto cls=env->GetObjectClass(activity);
    auto method=cls?env->GetMethodID(cls,"markVulkanSession","(Z)V"):nullptr;
    if (method&&!env->ExceptionCheck()) env->CallVoidMethod(activity,method,jboolean(wanted));
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (cls) env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
}

void OfferManualVulkanRecovery()
{
    auto *env=DirectEnv();
    if (!env) return;
    auto activity=DirectActivity();
    if (!activity) return;
    auto cls=env->GetObjectClass(activity);
    auto method=cls?env->GetMethodID(cls,"offerVulkanRecoveryChoice","()V"):nullptr;
    if (method&&!env->ExceptionCheck()) {
        env->CallVoidMethod(activity,method);
        ManualChoicePending=!env->ExceptionCheck();
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (cls) env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
}

int PollManualVulkanRecovery()
{
    const uint32_t now=SDL_GetTicks();
    if (!ManualChoicePending || uint32_t(now-ManualChoicePoll)<250) return 0;
    ManualChoicePoll=now;
    auto *env=DirectEnv();
    if (!env) return 0;
    auto activity=DirectActivity();
    if (!activity) return 0;
    auto cls=env->GetObjectClass(activity);
    auto method=cls?env->GetMethodID(cls,"consumeVulkanRecoveryChoice","()I"):nullptr;
    int choice=method&&!env->ExceptionCheck()?env->CallIntMethod(activity,method):0;
    if (env->ExceptionCheck()) { env->ExceptionClear(); choice=0; }
    if (cls) env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
    if (choice) ManualChoicePending=false;
    return choice;
}

#else
// OS-confirmed Android crash evidence cannot be inferred on Windows.
// Returned Vulkan errors never trigger automatic CPU rendering.
bool ConsumeVulkanCrashRecovery() { return false; }
void MarkVulkanSession(bool) {}
int WindowsRecoveryChoice=0;
void OfferManualVulkanRecovery()
{
    const SDL_MessageBoxButtonData buttons[] {
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT,2,"Keep Vulkan"},
        {0,1,"Switch to CPU"}
    };
    SDL_MessageBoxData dialog{};
    dialog.flags=SDL_MESSAGEBOX_WARNING;
    dialog.window=ghMainWnd;
    dialog.title="Vulkan output unavailable";
    dialog.message="Vulkan has not produced a frame. Retry Vulkan or explicitly select CPU rendering.";
    dialog.numbuttons=2;dialog.buttons=buttons;
    int selected=0;
    if (SDL_ShowMessageBox(&dialog,&selected)==0 && selected==1)
        WindowsRecoveryChoice=1;
}
int PollManualVulkanRecovery()
{
    const int choice=WindowsRecoveryChoice;
    WindowsRecoveryChoice=0;
    return choice;
}
#endif
void NoteVulkanHeld()
{
    first_person::RecordPresentationIo(PresentationIoKind::VulkanHeld);
    const uint32_t now=SDL_GetTicks();
    if (!VulkanTroubleActive) {
        VulkanTroubleActive=true;
        VulkanTroubleSince=now;
    }
    if (gbActive && !VulkanChoiceOffered && !ManualChoicePending &&
        uint32_t(now-VulkanTroubleSince)>=5000) {
        VulkanChoiceOffered=true;
        OfferManualVulkanRecovery();
    }
}

void ClearVulkanTrouble()
{
    VulkanTroubleActive=false;
    VulkanChoiceOffered=false;
}

void SyncRendererPreference()
{
    const bool firstCheck=!CrashRecoveryChecked;
    if (firstCheck) {
        CrashRecoveryChecked=true;
        if (ConsumeVulkanCrashRecovery() && *GetOptions().Graphics.renderer!=GraphicsRenderer::Cpu) {
            GetOptions().Graphics.renderer.SetValue(GraphicsRenderer::Cpu);
            SaveOptions();
            PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"Previous Android crash: CPU recovery selected");
        }
    }
    if (PollManualVulkanRecovery()==1) {
        GetOptions().Graphics.renderer.SetValue(GraphicsRenderer::Cpu);
        SaveOptions();
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"Manual CPU recovery selected in platform dialog");
    }
    const auto renderer = *GetOptions().Graphics.renderer;
    if (firstCheck || renderer != LastRendererRequest)
        MarkVulkanSession(renderer!=GraphicsRenderer::Cpu);
    if (renderer != LastRendererRequest) {
        LastRendererRequest = renderer;
        RenderState.Retry();
        DirectUnportedReported = false;
        LiveGpuShown = false;
        LiveGpuError.clear();
        LiveGpuFrame = {};
        ClearLiveProfile();
        if (!LiveGpuRequested()) {
            ClearVulkanTrouble();
            StopDirectPresentation();
            ResetVulkanWorldFrame();
        }
        PassiveDiagnostics.Event(SDL_GetTicks(), currlevel, PassiveUiMask(),
            renderer == GraphicsRenderer::Cpu ? "Renderer requested: CPU" : "Renderer requested: Vulkan");
        RedrawEverything();
    }
    if (RenderState.Failed() && int32_t(uint32_t(SDL_GetTicks())-DirectRetryAt)>=0)
        RenderState.Retry();
}

void RetryDirectAfterError(const std::string &reason, bool resetOutput=true)
{
    ReleaseDirectInput();
    if (resetOutput) ResetVulkanDirectFrame();
    DirectShown=LiveGpuShown=false;
    LiveGpuFrame={};ClearLiveProfile();
    RenderState.MarkFailed();
    const uint32_t now=SDL_GetTicks();
    DirectRetryAt=now+250;
    LiveGpuError=reason;
    ++PassiveDiagnostics.VulkanErrors;
    if (reason!=LastLoggedVulkanError || uint32_t(now-LastVulkanErrorTick)>=5000) {
        LastLoggedVulkanError=reason; LastVulkanErrorTick=now;
        PassiveDiagnostics.Event(now,currlevel,0,"Vulkan retry (no CPU): "+reason);
        LogError("Vulkan retry (no CPU): {}",reason);
    }
    RedrawEverything();
}

void HoldGameplayFrame(RenderRoute route)
{
    NoteVulkanHeld();
    PassiveFrameDropped=true;
    if (PassiveFrameActive) PassiveFrame.renderRoute=route;
    ReleaseDirectInput();
    RedrawEverything();
}

template <class Prepare>
bool PresentIndexedFrame(IndexedPresentation owner, unsigned width, unsigned height,
    const SDL_Color *palette, Prepare prepare, bool screenshot=false,
    std::vector<uint32_t> *shot=nullptr, int *shotWidth=nullptr, int *shotHeight=nullptr)
{
    SyncRendererPreference();
    FrameProducer producer = FrameProducer::Video;
    if (owner == IndexedPresentation::Menu)
        producer = FrameProducer::Menu;
    else if (owner == IndexedPresentation::Loading)
        producer = FrameProducer::Loading;
    const auto record = [&](RenderRoute route) {
        PassiveDiagnostics.Presentation(producer, route);
        if (route==RenderRoute::VulkanSurfaceWait || route==RenderRoute::VulkanRetry || route==RenderRoute::VulkanUnported)
            NoteVulkanHeld();
    };
    const char *name = FrameProducerNames[unsigned(producer)];

    const bool manualCpu = *GetOptions().Graphics.renderer == GraphicsRenderer::Cpu;
    if (manualCpu) {
        if (gbActive) record(RenderRoute::CpuManual);
        EndIndexedPresentation();
        return false;
    }
    if (!gbActive) return true;
    if (RenderState.Failed()) {
        record(RenderRoute::VulkanRetry);
        SDL_Delay(8);
        first_person::ServicePresentationDiagnostics();
        return true;
    }
    if (palette == nullptr || width == 0 || height == 0
#ifdef FP_WIN32_DIRECT
        || width > 4096 || height > 4096
        || (owner==IndexedPresentation::Video && (width>1280 || height>720))
#else
        || width > 1280 || height > 720
#endif
    ) {
        record(RenderRoute::VulkanUnported);
        SDL_Delay(8);
        first_person::ServicePresentationDiagnostics();
        return true;
    }

    if (ActiveIndexedPresentation != owner) {
        ReleaseDirectInput();
        LiveGpuShown = false;
        ActiveIndexedPresentation = owner;
    }

    try {
        std::unique_ptr<void, decltype(&ReleaseNativeDirectWindow)> window(
            PrepareDirectWindow(), ReleaseNativeDirectWindow);
        const auto route = RenderState.Observe(RenderRequest::Vulkan, true, window != nullptr);
        if (!window) {
            record(RenderRoute::VulkanSurfaceWait);
            if (route.startedWait)
                PassiveDiagnostics.Event(SDL_GetTicks(), currlevel, 0,
                    std::string(name) + " waiting for Vulkan surface; no CPU presentation");
            SDL_Delay(8);
            first_person::ServicePresentationDiagnostics();
            return true;
        }

        const auto *commands = prepare();
        if (commands == nullptr || commands->failed) {
            record(RenderRoute::VulkanUnported);
            RetryDirectAfterError("Incomplete indexed Vulkan command frame", false);
            first_person::ServicePresentationDiagnostics();
            return true;
        }
        PrepareIndexedDisplayScene(VideoScene, width, height);
        for (unsigned index = 0; index < VideoScene.palette.size(); ++index) {
            const SDL_Color color = palette[index];
            VideoScene.palette[index] = { color.r, color.g, color.b };
        }
        VulkanDirectInput input;
        input.window = window.get();
        input.width = width;
        input.height = height;
        input.vsync = *GetOptions().Graphics.frameRateControl == FrameRateControl::VerticalSync;
        input.integerScale = *GetOptions().Graphics.integerScaling;
        input.nativeUi = commands;
        input.transientUiAssets = owner == IndexedPresentation::Video;
        input.blendLut = &paletteTransparencyLookup[0][0];
        input.screenshot=screenshot;
        auto result = RunVulkanDirectFrame(VideoScene, input);
        if (!result.passed)
            throw std::runtime_error(result.detail);
        if (!DirectShown)
            PassiveDiagnostics.Event(SDL_GetTicks(), currlevel, 0, std::string(name) + " using Vulkan Direct");
        DirectShown = true;
        if (shot) *shot=std::move(result.screenshotArgb);
        if (shotWidth) *shotWidth=int(result.width);
        if (shotHeight) *shotHeight=int(result.height);
        record(RenderRoute::VulkanDirect);
        ClearVulkanTrouble();
        first_person::RecordPresentationIo(PresentationIoKind::VulkanDirect);
        first_person::ServicePresentationDiagnostics();
        return true;
    } catch (const std::exception &error) {
        record(RenderRoute::VulkanRetry);
        RetryDirectAfterError(error.what());
        first_person::ServicePresentationDiagnostics();
        return true;
    }
}

} // namespace

void EndIndexedVideoPresentation()
{
    if (ActiveIndexedPresentation == IndexedPresentation::Video)
        EndIndexedPresentation();
}

bool PresentIndexedVideoFrame(const uint8_t *indices, unsigned width, unsigned height, const SDL_Color *palette)
{
    return PresentIndexedFrame(IndexedPresentation::Video, width, height, palette, [&]() -> const NativeUiFrame * {
        return PrepareIndexedVideoFrame(VideoScene, VideoCommands, indices, width, height) ? &VideoCommands : nullptr;
    });
}

void EndIndexedMenuPresentation()
{
    if (ActiveIndexedPresentation == IndexedPresentation::Menu
        || ActiveIndexedPresentation == IndexedPresentation::Loading)
        EndIndexedPresentation();
}

bool PresentIndexedMenuFrame(const Surface &surface, void (*draw)(void *), void *context, bool loading,
    bool screenshot, std::vector<uint32_t> *shot, int *shotWidth, int *shotHeight)
{
    const auto owner = loading ? IndexedPresentation::Loading : IndexedPresentation::Menu;
    const bool presented = PresentIndexedFrame(owner, surface.w(), surface.h(),
        system_palette.data(), [&] {
            NativeUiCapture.Begin(surface.surface, surface.w(), surface.h());
            NativeUiCapture.Solid(surface, 0, 0, surface.w(), surface.h(), 0);
            draw(context);
            return &NativeUiCapture.frame;
        }, screenshot, shot, shotWidth, shotHeight);
    NativeUiCapture.Reset();
    return presented;
}

#endif

bool FirstPersonArchitectureMovementActive()
{
    return !KayoWholeWorldActive()&&(Enabled||FirstPersonIsoWorldEnabled())&&ArchitectureDeletionScope()
        &&!ArchitectureBlankActive()&&TerrainPropsReady;
}
int FirstPersonArchitectureCollision(Point position)
{
    // Native 2D and unsupported/unprepared scenes retain native policy.
    if(!FirstPersonArchitectureMovementActive())return -1;
    const auto d=ArchitectureSurfaceDecision(position,Enabled);
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if(d.collision>0||(d.collision<0&&InDungeonBounds(position)&&TileHasAny(position,TileProperties::Solid)))
        ReportCollisionReason(position,SurfaceBlockName(d.reason));
#endif
    return d.collision;
}

bool FirstPersonArchitectureStep(Point a,Point b)
{
    if(!FirstPersonArchitectureMovementActive())return true;
    if(!InDungeonBounds(a)||!InDungeonBounds(b)||a.WalkingDistance(b)>1)return false;
    if(a==b)return true;
    // Use the same base squares and mesh-circle tests as FPS. Dynamic actors
    // and objects are live queries, never cached in the static edge cache.
    const Vec2 start{a.x+.5,a.y+.5},end{b.x+.5,b.y+.5};
    const bool mesh=ArchitectureNavigation.TileStepFits(a.x,a.y,b.x,b.y);
    const bool fits=mesh&&SceneSweepFits(start,end,
        [](int x,int y){return ArchitectureSceneTileBlocked({x,y});},
        [](Vec2){return true;});
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if(!fits)ReportCollisionReason(b,mesh?"scene-edge":"mesh-edge");
#endif
    return fits;
}
bool FirstPersonEnabled()
{
    // View mode is independent of the last active input device. Hot switching
    // must not silently change camera mode.
    return Enabled;
}
bool FirstPersonIsoWorldEnabled()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    return IsoWorldRequested&&!Enabled&&QaIsoAllowed(LiveGpuRequested(),gbIsMultiplayer,AutoQaSession,GeometryLabRunning||GeometryLabPending);
#else
    return false;
#endif
}
namespace {
struct IsoViewAnchor { Vec2 world,screen; double focal; };
[[maybe_unused]] IsoViewAnchor CurrentIsoAnchor(int width,int height)
{
    const int zoom=*GetOptions().Graphics.zoom?2:1;
    const auto tile=ViewPosition;
    const auto pos=GetScreenPosition(tile);
    Vec2 screen{double((pos.x+32)*zoom),double((pos.y-15)*zoom)};
    if(zoom==2&&CanPanelsCoverView()&&IsLeftPanelOpen())screen.x+=SidePanelSize.width;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if(ArchitectureBlankActive()&&ArchitectureEditorOpen&&ArchitectureMapReady)
        return {ArchitectureMapCenter,{width*.5,height*.5},IsoTileFocal*zoom};
#else
    (void)width;(void)height;
#endif
    return {{tile.x+.5,tile.y+.5},screen,IsoTileFocal*zoom};
}
}
bool FirstPersonMouseLook() { return FirstPersonEnabled() && Captured; }
bool FirstPersonQaSandboxUnlimited()
{
    return QaSandboxSession && QaSandboxGod && gbRunGame && !gbIsMultiplayer && MyPlayer!=nullptr;
}
bool FirstPersonQaEnabled()
{
    if(QaSandboxSession)return FirstPersonQaSandboxUnlimited();
    return (QaMode || AutoQaSession) && gbRunGame && !gbIsMultiplayer && MyPlayer != nullptr && FirstPersonEnabled();
}
// Both modes own the isolated preference/save path until the process exits.
bool FirstPersonAutoQaSession() { return AutoQaSession || QaSandboxSession; }
bool FirstPersonQaSandboxAllowTick()
{
    return !QaSandboxPause.WorldPaused(QaSandboxSession,gbIsMultiplayer);
}
bool FirstPersonQaSandboxAllowActorTick()
{
    return QaSandboxPause.AllowActorTick(QaSandboxSession,gbIsMultiplayer);
}
bool FirstPersonQaSandboxActorsFrozen()
{
    return QaSandboxPause.ActorsFrozen(QaSandboxSession,gbIsMultiplayer);
}

int FirstPersonMeleeTarget()
{
    if (MyPlayer == nullptr || gbIsMultiplayer || leveltype == DTYPE_TOWN
        || !FirstPersonMouseLook() || GeometryReview() || MyPlayer->UsesRangedWeapon())
        return -1;
    const Vec2 origin = FreeMatchesPlayer() ? FreePosition
        : ActorLocation(MyPlayer->position.tile, MyPlayer->AnimInfo, MyPlayer->_pdir, MyPlayer->isWalking());
    int nearest = -1;
    double best = std::numeric_limits<double>::infinity();
    for (size_t i = 0; i < ActiveMonsterCount; ++i) {
        const unsigned id = ActiveMonsters[i];
        const Monster &monster = Monsters[id];
        if (monster.hasNoLife() || (monster.flags & MFLAG_HIDDEN) || CanTalkToMonst(monster)
            || !IsTileVisible(monster.position.tile))
            continue;
        const Vec2 center = ActorLocation(monster.position.tile, monster.animInfo, monster.direction, monster.isWalking(),!FirstPersonQaSandboxActorsFrozen());
        if (!FpsMeleeAim(origin, Yaw, center, MyPlayer->position.tile.WalkingDistance(monster.position.tile)))
            continue;
        const Vec2 delta = center - origin;
        const double distance = std::hypot(delta.x,delta.y);
        if (distance <= 0.001 || distance > best)
            continue;
        const auto blocked = [](int x, int y) {
            if (TargetBlocked(x,y) || IsTileSolid({x,y})) return true;
            const Object *object = FindObjectAtPosition({x,y});
            return object != nullptr && object->_oSolidFlag;
        };
        const auto occluder = CastRay(origin, delta*(1/distance), blocked);
        if (!HasLineOfSight(occluder, distance, monster.position.tile.x, monster.position.tile.y))
            continue;
        nearest = static_cast<int>(id);
        best = distance;
    }
    return nearest;
}

void FirstPersonReleaseMouse()
{
	Keys.fill(false);
	PendingSteps.fill(false);
	MovementError = PreviousMovement = { 0, 0 };
	AttackHeld = SpellHeld = false;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
	LookFingerActive = false;
	if (TouchCaptured || GamepadCaptured) {
		TouchCaptured = GamepadCaptured = false;
		Captured = false;
		SetHardwareCursorVisible(true);
		return;
	}
#endif
	if (!Captured)
		return;
#if !defined(USE_SDL1) && !defined(USE_SDL3)
	SDL_SetRelativeMouseMode(SDL_FALSE);
#elif defined(USE_SDL3)
	SDL_SetWindowRelativeMouseMode(ghMainWnd, false);
#endif
	Captured = false;
	SetHardwareCursorVisible(true);
}

void FirstPersonResetLevel()
{
    FreeValid = false;
    ResetPresentedFootHeight();
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    VkWorldPending=false;VkWorldPreview={};VkWorldLabel="VK WORLD";
    PassiveLevelChangeStart = LiveGpuRequested() ? LiveProfileClock::now() : LiveProfileClock::time_point {};
    PassiveLevelResetDone = {};
    PassiveLevelLoadDone = {};
    PassiveLevelSurfaceRequested = PassiveLevelSurfaceReady = {};
    PassiveLevelSurfaceMisses = 0;
    ReleaseDirectInput();InvalidateVulkanDirectScene();LiveGpuShown=false;LiveGpuFrame={};ClearLiveProfile();
    QaSandboxMenuOpen=false;QaSandboxMonster=0;
    NativeBenchMode=false;NativeBenchActors.clear();
    FinishGeometryLab("Geometry Lab partial: level transition");
    GeometryLabMenu=false;
#endif
    CapturingScene.reset();
    LastScene.reset();
    CaptureNextFrame=CaptureEveryFrame;
    CaptureFailed=false;
	FirstPersonReleaseMouse();
	CameraReady = false;PendingIsoFacing.reset();
	TileTextures.clear();
    KayoSurfaceMaterials={};KayoHellSky={};
	TileTextureLookup.fill(nullptr);
	SpriteCache.clear();
	ArchTextures.clear();
	TerrainProps.clear();
    KayoWholeWorld=false;KayoSourceTerrain=false;KayoSourceStructures=false;KayoSourceAttempted=false;KayoTownTerrain=false;KayoTownGroundBatches.clear();KayoStructureCoverage.fill(0);
    KayoRuntimeKit.clear();KayoRuntimeKitMaterials.reset();KayoObjectMeshes.clear();KayoStairMeshes.clear();KayoCurrentLayoutSignature=0;
    RecipePreviewActive=false;RecipePreviewMesh={};RecipePreviewMaterials.reset();RecipePreviewCollision.Reset(0,0);
    ActorWorkshopMode=false;ActorWorkshopHull={};ActorWorkshopTexture.reset();
#ifdef __ANDROID__
    ActorWorkshopHistory.reset();ActorWorkshopStatus.clear();ActorWorkshopDirty=false;ActorWorkshopCatalogOpen=false;ActorWorkshopCatalog.clear();ActorWorkshopSelected=0;ActorWorkshopProfile=0;ActorWorkshopTextureSeed.clear();
#endif
    ArchitectureEditorOpen=false;ArchitectureSelectedId=0;ArchitectureSelectedOwner=0;ArchitectureBlankCameraReady=false;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    CompactDevOpen=false;ArchitectureMapReady=ArchitecturePinValid=false;
#endif
#ifdef __ANDROID__
    CompactMenuOpen=false;ArchitectureMapFingerActive=false;
#endif
    ActiveArchitectureCatalog.clear();ActiveArchitectureMaterials.reset();ArchitectureEditedMeshes.clear();
	TerrainPropsReady = false;
    ArchitectureNavigation.Reset(MAXDUNX,MAXDUNY);
    TownSurfacesLoaded=TownSurfacesWritable=false;TownSurfaceFile.clear();
    TownSurfaces.Reset(MAXDUNX,MAXDUNY);
    TownVegetationSpecialClaimed.fill(0);
    PropGeneratorCounts.fill(0);
    PropGeneratorCandidates = 0;
    PropGeneratorRejects.fill(0);
	FloorPiece = WallPiece = WallFrame = 0;
	WallMaterialPiece.fill(0);
	PlainWallPiece = PlainWallFace = 0;
	Stairways.clear();
	StairRails.clear();
	for (auto &column : StairTiles) column.fill(0);
	PreviousTarget = -1;
	TargetHP = 0;
	FrameTime = 0;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if (PassiveLevelChangeStart != LiveProfileClock::time_point {})
        PassiveLevelResetDone = LiveProfileClock::now();
#endif
}

void FirstPersonLevelLoadCompleted()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if (PassiveLevelChangeStart != LiveProfileClock::time_point {})
        PassiveLevelLoadDone = LiveProfileClock::now();
    // Native level loading has populated the map, CEL and objects. Build only
    // camera-independent render caches now, while the loading screen is still
    // active, so switching to first person does not cold-build them mid-play.
    // These are the same builders and invalidation rules as the draw path.
    // No world snapshot, simulation action, presentation or GPU readback here.
    if (LiveGpuRequested() && !gbIsMultiplayer) {
        const auto start = LiveProfileClock::now();
        FindTerrainDefaults();
        const double defaultsMs = LiveElapsed(start);
        const auto props = LiveProfileClock::now();
        BuildTerrainProps();
        char event[200];
        std::snprintf(event, sizeof(event), "STATIC PREWARM reference total=%.2f defaults=%.2f props=%.2f ms",
            LiveElapsed(start), defaultsMs, LiveElapsed(props));
        PassiveDiagnostics.Event(SDL_GetTicks(), currlevel, 0, event);
    }
#endif
}

bool FirstPersonControllerLookWanted()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    return gbRunGame && MyPlayer!=nullptr && Enabled && !Modal() && !CursorReleased
        && !AutomapActive && !PadMenuNavigatorActive && !PadHotspellMenuActive;
#else
    return false;
#endif
}

void FirstPersonResetDeviceInput()
{
    FirstPersonReleaseMouse();
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    leftStickX=leftStickY=rightStickX=rightStickY=0;
    leftStickXUnscaled=leftStickYUnscaled=rightStickXUnscaled=rightStickYUnscaled=0;
    leftStickNeedsScaling=rightStickNeedsScaling=false;
    ToggleFingerActive=false;
#ifdef __ANDROID__
    ArchitectureMapFingerActive=false;
#endif
    PadmapperReleaseAllActiveButtons();
    ControllerActionHeld=GameActionType_NONE;
#endif
}

void FirstPersonUpdateInput()
{
    if (SniperZoom && !SniperEquipped()) SetSniperZoom(false);
    if(PlayerHeightAnimating&&FirstPersonArchitectureMovementActive())RedrawViewport();
    if(!Enabled)ApplyPendingIsoFacing();
	if (MyPlayer == nullptr || !FirstPersonEnabled() || Modal() || CursorReleased) {
		FirstPersonReleaseMouse();
		return;
	}
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if (ControlDevice == ControlTypes::Gamepad && FirstPersonControllerLookWanted()) {
        if (Captured && !GamepadCaptured) FirstPersonReleaseMouse();
        const uint32_t now=SDL_GetTicks();
        if (!Captured) {
            Captured=GamepadCaptured=true;
            FrameTime=now;
            SetHardwareCursorVisible(false);
        }
        // SDL supplies normalized dead-zoned axes. Integrate with elapsed time,
        // not event frequency; discard long gaps after focus/modal transitions.
        const auto look=ControllerLookDelta(rightStickX,rightStickY,now-FrameTime);
        FrameTime=now;
        Yaw=std::remainder(Yaw+look.x,2*Pi);
        Pitch=AddLookPitch(Pitch,look.y);
        UpdateCamera();
        MousePosition={GetScreenWidth()/2,WorldHeight()/2};
        return;
    }
    if (GamepadCaptured) FirstPersonReleaseMouse();
    if (ControlDevice==ControlTypes::Gamepad) return; // native modal/map/pad menus own cursor
	if (ControlMode == ControlTypes::VirtualGamepad) {
		if (Captured && !TouchCaptured)
			FirstPersonReleaseMouse();
		if (!Captured) {
			Captured = true;
			TouchCaptured = true;
			FrameTime = SDL_GetTicks();
			SetHardwareCursorVisible(false);
		}
		UpdateCamera();
		MousePosition = { GetScreenWidth() / 2, WorldHeight() / 2 };
		return;
	}
	if (TouchCaptured)
		FirstPersonReleaseMouse();
#endif
	if (ControlMode != ControlTypes::KeyboardAndMouse) {
		FirstPersonReleaseMouse();
		return;
	}
	UpdateCamera();
	if (!Captured) {
#if !defined(USE_SDL1) && !defined(USE_SDL3)
		// Use raw relative input rather than a cursor warped against the edge.
		SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_MODE_WARP, "0");
		if (SDL_SetRelativeMouseMode(SDL_TRUE) != 0)
			return;
#elif defined(USE_SDL3)
		if (!SDL_SetWindowRelativeMouseMode(ghMainWnd, true))
			return;
#endif
		Captured = true;
		SetHardwareCursorVisible(false);
		FrameTime = SDL_GetTicks();
	}
#if !defined(USE_SDL1) && !defined(USE_SDL3)
	// SDL can drop relative mode on focus transitions independently of our flag.
	if (SDL_GetRelativeMouseMode() == SDL_FALSE) {
		Captured = false;
		return;
	}
#endif
	const uint32_t now = SDL_GetTicks();
	const double elapsed = std::min(now - FrameTime, uint32_t { 100 }) / 1000.0;
	FrameTime = now;
	Yaw += (static_cast<int>(Keys[5]) - static_cast<int>(Keys[4])) * elapsed * 2;
	Yaw = std::remainder(Yaw, 2 * Pi);
	MousePosition = { GetScreenWidth() / 2, WorldHeight() / 2 };
}

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
namespace {
#ifdef __ANDROID__
constexpr int AutoQaLastLevel = 16;
constexpr std::array<int, 4> AutoQaHeadings {4, 8, 16, 32};
int AutoQaHeadingIndex = 1, AutoQaSpacing = 3;
bool AutoQaAdaptive = true, AutoQaRefining = false, AutoQaPointIssue = false;
bool AutoQaGpu=true,AutoQaGpuAttempted=false;
std::string AutoQaEvidenceDir,AutoQaShotName;
std::array<bool,AutoQaLastLevel+1> AutoQaRepresentative{},AutoQaPanelShot{},AutoQaSpriteShot{};
std::array<unsigned,AutoQaLastLevel+1> AutoQaErrorShots{};
constexpr unsigned AutoQaErrorShotLimit=6;
constexpr int AutoQaCoarseSpacing = 8, AutoQaCoarseViews = 4;
constexpr int AutoQaRefineRadius = 2, AutoQaRefineViews = 8;
constexpr size_t AutoQaRefineLimit = 256;
constexpr uint32_t AutoQaDwell = 500;
constexpr uint32_t AutoQaTimeout = 15000;
bool AutoQaRunning = false, AutoQaPending = false, AutoQaArmed = false;
uint32_t AutoQaArmTime = 0, AutoQaNextAt = 0, AutoQaProgressTime = 0;
int AutoQaLevel = -1, AutoQaView = 0, AutoQaSamples = 0;
int AutoQaSelectedLevel = -1, AutoQaRequestedLevel = -1;
size_t AutoQaPoint = 0;
int AutoQaWorst = 0;
std::vector<Vec2> AutoQaPoints, AutoQaIssues;
Vec2 AutoQaCamera {};
double AutoQaYaw = 0;
// Config is displayed only before the session, below the CAP status.
constexpr int AutoQaConfigY = 150, AutoQaGridX = 8, AutoQaGridW = 116;
constexpr int AutoQaDirsX = AutoQaGridX + AutoQaGridW + 4, AutoQaDirsW = 116;
constexpr int AutoQaModeX = AutoQaDirsX + AutoQaDirsW + 4, AutoQaModeW = 116;
constexpr int AutoQaLevelX = AutoQaModeX + AutoQaModeW + 4, AutoQaLevelW = 88;
constexpr int AutoQaVkX=AutoQaLevelX+AutoQaLevelW+4,AutoQaVkW=96;
std::string AutoQaLevelLabel()
{
    return AutoQaSelectedLevel < 0 ? "L ALL" : "L " + std::to_string(AutoQaSelectedLevel);
}
int AutoQaBaseSpacing() { return AutoQaAdaptive ? (AutoQaGpu?16:AutoQaCoarseSpacing) : AutoQaSpacing; }
int AutoQaBaseViews() { return AutoQaAdaptive ? AutoQaCoarseViews : AutoQaHeadings[AutoQaHeadingIndex]; }
int AutoQaViews() { return AutoQaRefining ? AutoQaRefineViews : AutoQaBaseViews(); }
bool AutoQaWalkable(int x, int y)
{
    const Point tile {x, y};
    return InDungeonBounds(tile) && dPiece[x][y] != 0
        && dPiece[x][y] < MAXTILES && IsTileWalkable(tile);
}
uint64_t AutoQaBeforeSequence = 0;
std::array<int, AutoQaLastLevel + 1> AutoQaResults {};
std::array<std::string, AutoQaLastLevel + 1> AutoQaFirstIssue {};
std::array<int, 4> AutoQaSampleCounts {};
bool AutoQaReportWriteFailed = false;
std::string AutoQaMessage;

void AutoQaLog(const std::string &line)
{
    Log("AUTO QA: {}", line);
    std::ofstream report(paths::PrefPath() + "auto-qa-report.txt", std::ios::app);
    if (report) {
        report << line << '\n';
        report.flush();
    }
    if (!report) AutoQaReportWriteFailed = true;
}

std::string AutoQaSummary()
{
    std::string result = std::string(AutoQaGpu?"Diablo FPS AUTO VK\n":"Diablo FPS CAP QA\n") + AutoQaMessage
        + std::string(AutoQaAdaptive ? "\nADAPT " : "\nMANUAL ") + "GRID " + std::to_string(AutoQaBaseSpacing()) + " DIRS " + std::to_string(AutoQaBaseViews()) + " " + AutoQaLevelLabel()
        + "\nSamples " + std::to_string(AutoQaSamples)
        + ": OK " + std::to_string(AutoQaSampleCounts[1])
        + " PARTIAL " + std::to_string(AutoQaSampleCounts[2])
        + " ERR " + std::to_string(AutoQaSampleCounts[3]) + "\nLevels 0-16: ";
    for (int level : AutoQaResults) result += "-OPE"[level];
    result += "\nO=OK P=PARTIAL E=ERR -=unfinished";
    for (const auto &issue : AutoQaFirstIssue)
        if (!issue.empty()) result += "\n" + issue;
    if (AutoQaReportWriteFailed) result += "\nWARNING: report write failed";
    return result;
}

// Send only the report path and bounded summary to Java. The full report
// remains a file, rather than a potentially oversized clipboard/Intent string.
void ExportAutoQaReport(int mode)
{
    if (!AutoQaSession || AutoQaRunning) return;
#ifdef USE_SDL3
    auto *env = static_cast<JNIEnv *>(SDL_GetAndroidJNIEnv());
    auto activity = static_cast<jobject>(SDL_GetAndroidActivity());
#else
    auto *env = static_cast<JNIEnv *>(SDL_AndroidGetJNIEnv());
    auto activity = static_cast<jobject>(SDL_AndroidGetActivity());
#endif
    if (env == nullptr || activity == nullptr) {
        LogError("AUTO QA: Android export unavailable");
        return;
    }
    jclass cls = env->GetObjectClass(activity);
    jmethodID method = cls != nullptr
        ? env->GetMethodID(cls, "exportAutoQaReport", "(Ljava/lang/String;Ljava/lang/String;I)V")
        : nullptr;
    if (method != nullptr && !env->ExceptionCheck()) {
        const std::string path = paths::PrefPath() + "auto-qa-report.txt";
        const std::string summary = AutoQaSummary();
        jstring jpath = env->NewStringUTF(path.c_str());
        jstring jsummary = env->ExceptionCheck() ? nullptr : env->NewStringUTF(summary.c_str());
        if (jpath != nullptr && jsummary != nullptr && !env->ExceptionCheck())
            env->CallVoidMethod(activity, method, jpath, jsummary, static_cast<jint>(mode));
        if (jpath != nullptr) env->DeleteLocalRef(jpath);
        if (jsummary != nullptr) env->DeleteLocalRef(jsummary);
    }
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        LogError("AUTO QA: report export JNI failed");
    }
    if (cls != nullptr) env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
}

#endif
// Passive reporting shares the existing QA export facility, but never changes
// save paths or starts a QA scan. Reports remain local until EXPORT is tapped.
uint64_t PassiveUiMask()
{
    uint64_t mask=0;
    const auto flag=[&](unsigned i,bool active){if(active)mask|=uint64_t(1)<<i;};
    flag(1,invflag);flag(2,CharFlag);flag(3,SpellbookFlag);flag(4,QuestLogIsOpen);
    flag(5,SpellSelectFlag);flag(6,IsStashOpen);flag(7,IsVisualStoreOpen);
    flag(8,IsPlayerInStore());flag(9,qtextflag);flag(10,InGameMenu());
    flag(11,PauseMode!=0);flag(12,AutomapActive);flag(13,MyPlayer&&!MyPlayer->HoldItem.isEmpty());
    flag(14,DropGoldFlag);flag(15,IsWithdrawGoldOpen);flag(16,HelpFlag);flag(17,ChatLogFlag);
    flag(18,DoomFlag);flag(19,QaSandboxMenuOpen||QaSandboxSession);flag(20,NativeBenchActive());
    return mask?mask:1;
}
void PreparePassivePath()
{
    if(PassivePathReady)return;
    PassiveRoot=paths::PrefPath();
    if(PassiveRoot.empty())return;
    if(PassiveRoot.back()!='/'&&PassiveRoot.back()!='\\')PassiveRoot+='/';
    PassivePathReady=true;
}
bool WritePassiveReport(const AutoDiagnostics &diagnostics,const ReadbackTotals &readbacks,
    const std::string &root,bool exportSnapshot,bool rotate,const std::string &architectureJson)
{
    if (rotate) {
        const auto live=root+"auto-diagnostics-live.txt",previous=root+"auto-diagnostics-previous.txt";
#ifdef FP_WIN32_DIRECT
        if (std::filesystem::exists(std::filesystem::u8path(live)) && !ReplaceDiagnosticFile(live,previous))
            return false;
#else
        if (std::rename(live.c_str(),previous.c_str())!=0 && errno!=ENOENT)
            return false;
#endif
    }
    const auto path=root+(exportSnapshot?"auto-diagnostics-report.txt":"auto-diagnostics-live.txt");
    return WriteDiagnosticReportAtomically(path,[&](std::ostream &out) {
        diagnostics.Write(out,readbacks);
        if (!exportSnapshot) return;
        out<<"\n--- ARCHITECTURE EDITS JSON ---\n"<<architectureJson<<"\n--- END ARCHITECTURE EDITS JSON ---\n";
        for(const auto *name:{"auto-diagnostics-previous.txt","auto-diagnostics-crash.txt","auto-diagnostics-loading-previous.txt","auto-diagnostics-loading.txt"}) {
            std::ifstream prior(root+name,std::ios::binary);
            if(!prior)continue;
            out<<"\n--- "<<name<<" (previous process, not current frame totals) ---\n";
            std::array<char,4096> chunk{};
            size_t remaining=512U*1024U;
            while(remaining&&prior){
                prior.read(chunk.data(),std::min(chunk.size(),remaining));
                const auto n=prior.gcount();
                if(n<=0)break;
                out.write(chunk.data(),n);remaining-=size_t(n);
            }
            if(!remaining)out<<"\n[previous report truncated at 512 KiB]\n";
        }
    });
}
void OpenPassiveReportExport()
{
#ifdef __ANDROID__
    auto *env=DirectEnv();
    auto activity=DirectActivity();
    if(!env||!activity){LogError("AutoDiagnostics: Android export unavailable");return;}
    jclass cls=env->GetObjectClass(activity);
    jmethodID method=cls?env->GetMethodID(cls,"exportAutoQaReport","(Ljava/lang/String;Ljava/lang/String;I)V"):nullptr;
    if(method&&!env->ExceptionCheck()){
        const std::string path=PassiveRoot+"auto-diagnostics-report.txt";
        const std::string summary="Helys AutoDiagnostics";
        jstring jpath=env->NewStringUTF(path.c_str());
        jstring jsummary=env->ExceptionCheck()?nullptr:env->NewStringUTF(summary.c_str());
        if(jpath&&jsummary&&!env->ExceptionCheck())
            env->CallVoidMethod(activity,method,jpath,jsummary,static_cast<jint>(1));
        if(jpath)env->DeleteLocalRef(jpath);
        if(jsummary)env->DeleteLocalRef(jsummary);
    }
    if(env->ExceptionCheck()){env->ExceptionClear();LogError("AutoDiagnostics: export JNI failed");}
    if(cls)env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
#else
    Log("AutoDiagnostics saved at {}", PassiveRoot+"auto-diagnostics-report.txt");
#endif
}
void ServicePassiveReport(uint32_t tick, bool outsideGameplay = false)
{
    if (PassiveWrite.valid()) {
        if (PassiveWrite.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return;
        bool written=false;
        try { written=PassiveWrite.get(); } catch (const std::exception &error) {
            LogError("AutoDiagnostics: report worker failed: {}",error.what());
        }
        if (!written) {
            LogError("AutoDiagnostics: report write failed");
            PassiveDiagnostics.Event(tick,currlevel,PassiveUiMask(),"Diagnostics report write failed");
        } else if (PassiveExportWriting) {
            OpenPassiveReportExport();
        }
    }
    if (!PassivePathReady || (!PassiveExportQueued && ((!PassiveFrameActive && !outsideGameplay)
            || (PassiveLastFlush && tick-PassiveLastFlush<15000)))) return;
    const bool exporting=PassiveExportQueued;
#ifdef __ANDROID__
    // Collect Java SAF outcomes at every automatic or explicit report boundary.
    // The JNI call takes a synchronized scalar snapshot, not any input contents.
    GeometryLabActivity("actorWorkshopIoEvidence","()Ljava/lang/String;",[](JNIEnv *env,jobject activity,jmethodID method){
        auto value=static_cast<jstring>(env->CallObjectMethod(activity,method));
        if(!value||env->ExceptionCheck())return;
        const char *chars=env->GetStringUTFChars(value,nullptr);
        if(chars){
            std::string report(chars);env->ReleaseStringUTFChars(value,chars);
            if(report!=PassiveDiagnostics.workshopAndroidIo){
                PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"ACTOR WORKSHOP ANDROID IO updated");
                PassiveDiagnostics.workshopAndroidIo=std::move(report);
            }
        }
        env->DeleteLocalRef(value);
    });
#endif
    try {
        PassiveWrite=std::async(std::launch::async,
            [snapshot=std::make_unique<AutoDiagnostics>(PassiveDiagnostics),readbacks=RenderReadbacks,
                root=PassiveRoot,exporting,rotate=PassiveRotatePending,
                architectureJson=exporting?ArchitectureEditsJson(ArchitectureEdits,ArchitectureBlankMode,ArchitectureDeletedOrigins):std::string{}] {
                return WritePassiveReport(*snapshot,readbacks,root,exporting,rotate,architectureJson);
            });
        PassiveExportQueued=false;
        PassiveExportWriting=exporting;
        PassiveRotatePending=false;
        PassiveLastFlush=tick;
    } catch (const std::exception &error) {
        PassiveExportQueued=false;
        PassiveLastFlush=tick;
        LogError("AutoDiagnostics: cannot start report worker: {}",error.what());
        PassiveDiagnostics.Event(tick,currlevel,PassiveUiMask(),"Diagnostics worker unavailable");
    }
}
void ExportPassiveReport()
{
    PreparePassivePath();
    PassiveExportQueued=true;
}
void PassiveFailure(const std::string &reason)
{
    if(PassiveFrameActive)
        PassiveDiagnostics.Failure(SDL_GetTicks(),currlevel,PassiveUiMask(),reason);
}
#ifdef __ANDROID__
void FinishAutoQa(const char *reason)
{
    AutoQaRunning = false;
    AutoQaPending = false;
    CaptureEveryFrame = CaptureNextFrame = false;
    AutoQaMessage = reason;
    if(!AutoQaShotName.empty()) {
        AutoQaLog("SHOT not captured "+AutoQaShotName);
        AutoQaShotName.clear();
    }
    AutoQaLog(AutoQaMessage + " samples=" + std::to_string(AutoQaSamples)
        + " OK=" + std::to_string(AutoQaSampleCounts[1])
        + " PARTIAL=" + std::to_string(AutoQaSampleCounts[2])
        + " ERR=" + std::to_string(AutoQaSampleCounts[3]));
    if(AutoQaGpu)ExportAutoQaReport(3);
    RedrawViewport();
}

void AutoQaRequestLevel(int next, uint32_t now)
{
    AutoQaRequestedLevel = next;
    AutoQaLog("BEGIN level transition L" + std::to_string(next));
    DungeonSeeds[next] = 0xD1AB1000U + next * 7919;
    LevelSeeds[next].reset();
    StartNewLvl(*MyPlayer, WM_DIABNEXTLVL, next);
    AutoQaProgressTime = now;
}

void StartAutoQa()
{
    if (AutoQaSession || QaSandboxSession || gbIsMultiplayer || MyPlayer == nullptr || currlevel != 0
        || setlevel || MyPlayer->_pLvlChanging || MyPlayer->hasNoLife()
        || !MyPlayer->CanChangeAction()) {
        AutoQaMessage = "AUTO: start in Tristram while standing";
        return;
    }
    // Force config path initialization before redirecting the save directory.
    (void)paths::ConfigPath();
    const std::string original = paths::PrefPath();
    const auto sessionTime = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    const std::string isolated = original + "fps-auto-qa-" + std::to_string(sessionTime)
        + "-" + std::to_string(SDL_GetTicks());
    if (DirectoryExists(isolated) || FileExists(isolated) || !CreateDir(isolated.c_str())) {
        AutoQaMessage = "AUTO: cannot create isolated save directory";
        return;
    }
    AutoQaEvidenceDir.clear();
    if(AutoQaGpu) {
        const auto evidence=isolated+"/qa-evidence";
        if(!CreateDir(evidence.c_str())) {
            AutoQaMessage="AUTO: cannot create evidence folder";
            return;
        }
        AutoQaEvidenceDir=evidence+"/";
    }
    paths::SetPrefPath(isolated);
    AutoQaSession = true;
    AutoQaRunning = true;
    AutoQaArmed = false;
    AutoQaPending = false;
    AutoQaLevel = -1;
    AutoQaRequestedLevel = -1;
    AutoQaView = AutoQaSamples = 0;
    AutoQaPoint = 0;
    AutoQaWorst = 0;
    AutoQaPoints.clear();
    AutoQaIssues.clear();
    AutoQaRefining = AutoQaPointIssue = false;
    AutoQaResults.fill(0);
    AutoQaFirstIssue.fill(std::string {});
    AutoQaSampleCounts.fill(0);
    AutoQaReportWriteFailed = false;
    AutoQaGpuAttempted=false;
    AutoQaShotName.clear();
    AutoQaRepresentative.fill(false);AutoQaPanelShot.fill(false);AutoQaSpriteShot.fill(false);AutoQaErrorShots.fill(0);
    VkWorldPending=false;VkWorldPreview={};VkWorldLabel="VK WORLD";
    AutoQaProgressTime = SDL_GetTicks();
    AutoQaNextAt = AutoQaProgressTime;
    AutoQaMessage = "AUTO running";
    // Clone the current hero/town into the isolated session. Do not try to
    // load visited maps from the original save: generate new test levels.
    for (bool &visited : MyPlayer->_pLvlVisited) visited = false;
    for (bool &visited : MyPlayer->_pSLvlVisited) visited = false;
    MyPlayer->Stop();
    MyPlayer->_pInvincible = true;
    Keys.fill(false);
    PendingSteps.fill(false);
    AttackHeld = SpellHeld = false;
    LookFingerActive = false;
    CaptureEveryFrame = CaptureNextFrame = false;
    LastScene.reset();
    CaptureFailed = false;
    AutoQaLog("SESSION START versionCode " + std::to_string(DiagnosticsBuildVersion));
    AutoQaLog(std::string("Diablo campaign ") + (AutoQaSelectedLevel < 0 ? "levels 0-16" : "single level " + std::to_string(AutoQaSelectedLevel))
        + "; grid=" + std::to_string(AutoQaBaseSpacing())
        + " directions=" + std::to_string(AutoQaBaseViews())
        + (AutoQaAdaptive ? (AutoQaGpu?"; ADAPT refine radius=2 dirs=8 limit=16 points/level":"; ADAPT refine radius=2 dirs=8 limit=256 points/level") : "; MANUAL")
        + (AutoQaGpu?"; AUTO VK independent capture; up to 12 panel-near points/level; first good, panel-visible and sprite-visible shots; up to 6 issue shots/level":"; CAP only")
        + "; restart app to restore normal save path");
    AutoQaLog("BEGIN isolated save initialization");
    SaveGame();
    AutoQaLog("END isolated save initialization");
    RedrawViewport();
}

// Interactive QA lab: only an explicit start in Tristram can activate it.
// Redirect saves before hero mutations; never restore the live path mid-game.
int SandboxLastLevel(){return gbIsSpawn?2:gbIsHellfire?24:16;}

void SandboxGrantSpells()
{
    const int last=int(gbIsHellfire?SpellID::LAST:SpellID::LastDiablo);
    for(int i=int(SpellID::Firebolt);i<=last && size_t(i)<SpellsData.size();++i) {
        const auto id=static_cast<SpellID>(i);
        if(!IsValidSpell(id)||GetSpellBookLevel(id)<0)continue;
        MyPlayer->_pMemSpells|=GetSpellBitmask(id);
        MyPlayer->_pSplLvl[size_t(i)]=uint8_t(QaSandboxSpellLevel);
    }
    RedrawEverything();
}

bool SandboxReady()
{
    return QaSandboxSession&&!gbIsMultiplayer&&gbRunGame&&MyPlayer!=nullptr&&
        !MyPlayer->hasNoLife()&&!MyPlayer->_pLvlChanging&&!setlevel&&MyPlayer->CanChangeAction();
}

void StartSandbox()
{
    if(AutoQaSession||QaSandboxSession||gbIsMultiplayer||MyPlayer==nullptr||currlevel!=0||
        setlevel||MyPlayer->_pLvlChanging||MyPlayer->hasNoLife()||!MyPlayer->CanChangeAction()) {
        QaSandboxMessage="Start lab standing in Tristram";return;
    }
    (void)paths::ConfigPath();
    const auto stamp=std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    const std::string isolated=paths::PrefPath()+"fps-sandbox-"+std::to_string(stamp)
        +"-"+std::to_string(SDL_GetTicks());
    if(DirectoryExists(isolated)||FileExists(isolated)||!CreateDir(isolated.c_str())) {
        QaSandboxMessage="Cannot create isolated lab save";return;
    }
    paths::SetPrefPath(isolated);
    QaSandboxSession=true;QaSandboxGod=true;QaSandboxPause.Reset();
    QaSandboxLevel=1;QaSandboxSpellLevel=5;QaSandboxMonster=0;QaSandboxItem=0;
    QaMode=false;AutoQaArmed=false;AutoQaMessage.clear();
    for(bool &visited:MyPlayer->_pLvlVisited)visited=false;
    for(bool &visited:MyPlayer->_pSLvlVisited)visited=false;
    MyPlayer->Stop();
    FirstPersonReleaseMouse();
    CaptureNextFrame=CaptureEveryFrame=false;LastScene.reset();CaptureFailed=false;
    VkWorldPending=false;VkWorldPreview={};VkWorldLabel="VK WORLD";
    SandboxGrantSpells();
    if(IsValidSpell(SpellID::Fireball)&&(MyPlayer->_pMemSpells&GetSpellBitmask(SpellID::Fireball))) {
        MyPlayer->_pRSpell=SpellID::Fireball;MyPlayer->_pRSplType=SpellType::Spell;
    }
    MyPlayer->RestoreFullLife();MyPlayer->RestoreFullMana();
    SaveGame();
    QaSandboxMessage="Isolated lab; restart app to exit";
    Log("QA Sandbox started; all save IO isolated, spells level {}",QaSandboxSpellLevel);
    RedrawEverything();
}

size_t SandboxMonsterType(size_t from)
{
    if(leveltype==DTYPE_TOWN||LevelMonsterTypeCount==0)return LevelMonsterTypeCount;
    for(size_t n=0;n<LevelMonsterTypeCount;++n) {
        const size_t i=(from+n)%LevelMonsterTypeCount;
        if(LevelMonsterTypes[i].type!=MT_GOLEM)return i;
    }
    return LevelMonsterTypeCount;
}

std::optional<Point> SandboxSpawnPoint(bool item)
{
    const Vec2 origin{MyPlayer->position.tile.x+.5,MyPlayer->position.tile.y+.5};
    const auto forward=Forward(Yaw),right=Right(Yaw);
    for(int d=2;d<=6;++d)for(int side:{0,-1,1,-2,2}) {
        const Vec2 v=origin+forward*d+right*side;
        const Point pos{Tile(v.x),Tile(v.y)};
        if(!InDungeonBounds(pos)||!IsTileWalkable(pos)||dPlayer[pos.x][pos.y]!=0||
            dMonster[pos.x][pos.y]!=0||dObject[pos.x][pos.y]!=0)continue;
        if(leveltype!=DTYPE_TOWN&&!IsTileLit(pos))continue;
        const Vec2 delta=Vec2{pos.x+.5,pos.y+.5}-origin;
        const double distance=std::hypot(delta.x,delta.y);
        if(distance<.5||!HasLineOfSight(CastRay(origin,delta*(1/distance),TargetBlocked),
            distance,pos.x,pos.y))continue;
        if(item&&!ItemSpaceOk(pos))continue;
        return pos;
    }
    return std::nullopt;
}

void SandboxSpawnMonster()
{
    if(!SandboxReady()||FirstPersonQaSandboxActorsFrozen()||leveltype==DTYPE_TOWN||!MyPlayer->isLevelOwnedByLocalClient()) {
        QaSandboxMessage="Spawn: unfreeze in dungeon";return;
    }
    const auto type=SandboxMonsterType(QaSandboxMonster);
    const auto pos=SandboxSpawnPoint(false);
    if(type>=LevelMonsterTypeCount||!pos||ActiveMonsterCount>=MaxMonsters) {
        QaSandboxMessage="No loaded monster / free tile";return;
    }
    const auto count=ActiveMonsterCount;
    SpawnMonster(*pos,MyPlayer->_pdir,type);
    QaSandboxMessage=ActiveMonsterCount>count?"Spawned native monster":"Monster spawn rejected";
    Log("QA Sandbox monster type {} at {},{}: {}",type,pos->x,pos->y,QaSandboxMessage);
}

void SandboxSpawnItem()
{
    if(!SandboxReady()||FirstPersonQaSandboxActorsFrozen()) {QaSandboxMessage="Spawn: unfreeze first";return;}
    const auto pos=SandboxSpawnPoint(true);
    if(!pos||ActiveItemCount>=MAXITEMS){QaSandboxMessage="No free item tile / slot";return;}
    const auto count=ActiveItemCount;
    switch(QaSandboxItem) {
    case 1:CreateTypeItem(*pos,false,ItemType::Gold,0,false,false);break;
    case 2:CreateTypeItem(*pos,false,ItemType::Misc,IMISC_HEAL,false,false);break;
    case 3:CreateTypeItem(*pos,false,ItemType::Misc,IMISC_MANA,false,false);break;
    default:CreateRndItem(*pos,false,false,false);break;
    }
    QaSandboxMessage=ActiveItemCount>count?"Spawned native item":"Item spawn rejected";
    Log("QA Sandbox item type {} at {},{}: {}",QaSandboxItem,pos->x,pos->y,QaSandboxMessage);
}

constexpr int SandboxMenuY=72, SandboxRowH=28, SandboxCols=3, SandboxRows=5;
bool SandboxMenuFits(int width,int height)
{
    return width>=320&&height>=SandboxMenuY+SandboxRowH*SandboxRows+20&&
        WorldHeight()>=SandboxMenuY+SandboxRowH*SandboxRows+20;
}
Rectangle SandboxButtonRect(int width,int slot)
{
    const int w=std::min(480,width-16)/SandboxCols;
    return {{8+(slot%SandboxCols)*w,SandboxMenuY+(slot/SandboxCols)*SandboxRowH},{w,SandboxRowH}};
}

#endif // Android QA-only controls
// Live single-player visual authoring. Existing collision, actors and doors
// remain simulation-owned; this panel never changes grid tiles or game saves.
constexpr int ArchitectureEditorY=72,ArchitectureEditorCols=4,ArchitectureEditorRows=9,ArchitectureEditorSlots=ArchitectureEditorRows*ArchitectureEditorCols;
int ArchitectureEditorRowHeight()
{
    return std::clamp((WorldHeight()-ArchitectureEditorY-31)/ArchitectureEditorRows,17,22);
}
EditorSafeArea ArchitectureEditorSafeArea(int width)
{
#ifdef __ANDROID__
    // UI thread publishes display-relative insets; poll at most twice a
    // second and on an orientation/viewport width change, never per draw.
    static uint32_t packed=0,last=0;
    static int previousWidth=0;
    const uint32_t now=SDL_GetTicks();
    if(previousWidth!=width||uint32_t(now-last)>=500) {
        const auto previous=packed;
        const bool resized=previousWidth!=width;
        previousWidth=width;last=now;
        GeometryLabActivity("worldEditorSafeInsets","()I",[](JNIEnv *env,jobject activity,jmethodID method){
            const auto value=env->CallIntMethod(activity,method);
            if(!env->ExceptionCheck())packed=uint32_t(value);
        });
        if(resized||previous!=packed) {
            const auto safe=EditorCutoutArea(packed,width);
            char event[100];
            std::snprintf(event,sizeof(event),"ARCH EDITOR SAFE width=%d left=%d right=%d",width,safe.left,safe.right);
            PassiveDiagnostics.Event(now,currlevel,0,event);
        }
    }
    return EditorCutoutArea(packed,width);
#else
    (void)width;
    return {};
#endif
}
int ArchitectureEditorLeft(int width)
{
    return ArchitectureEditorSafeArea(width).left+8;
}
int ArchitectureEditorWidth(int width)
{
    const auto safe=ArchitectureEditorSafeArea(width);
    const int usable=std::max(16,width-safe.left-safe.right);
    return std::max(4,std::min(320,FirstPersonEnabled()?usable-16:std::max(160,(usable-24)*45/100))/4*4);
}
Rectangle ArchitectureMapRect(int width)
{
    const int left=ArchitectureEditorLeft(width)+ArchitectureEditorWidth(width)+8;
    const int right=width-ArchitectureEditorSafeArea(width).right-8;
    return {{left,ArchitectureEditorY+26},{std::clamp(right-left,1,960),std::clamp(WorldHeight()-ArchitectureEditorY-34,1,600)}};
}
ArchitectureMapView CurrentArchitectureMap(int width)
{
    const auto r=ArchitectureMapRect(width);
    return MakeArchitectureMapView(ArchitectureMapCenter,r.size.width,r.size.height,MAXDUNX,MAXDUNY,ArchitectureMapZoom);
}
Rectangle ArchitectureMapButtonRect(int width,int slot)
{
    const auto r=ArchitectureMapRect(width);
    const int w=r.size.width/5;
    return {{r.position.x+slot*w,ArchitectureEditorY},{w,24}};
}
void EnsureArchitectureMap()
{
    if(ArchitectureMapReady)return;
    const auto p=MyPlayer->position.tile;
    ArchitectureMapCenter=ArchitectureBlankActive()&&ArchitectureBlankCameraReady?ArchitectureBlankCamera:Vec2{p.x+.5,p.y+.5};
    ArchitectureMapReady=true;
}
bool ArchitectureNumericOpen=false;
unsigned ArchitectureNumericField=0;
std::string ArchitectureNumericValue;
constexpr std::array<const char *,7> ArchitectureNumericNames{"X","Y","Z","YAW","SCALE X","SCALE Y","SCALE Z"};
void SetArchitectureNumericValue(const ArchitectureEdit &e)
{
    const std::array<double,7> vals{e.root.x,e.root.y,e.z,e.yaw,e.scale[0],e.scale[1],e.scale[2]};
    std::ostringstream str;str.imbue(std::locale::classic());str<<std::setprecision(12)<<vals[ArchitectureNumericField];
    ArchitectureNumericValue=str.str();
}
Rectangle ArchitectureEditorRect(int width,int slot)
{
    const int w=ArchitectureEditorWidth(width)/ArchitectureEditorCols;
    return {{ArchitectureEditorLeft(width)+(slot%ArchitectureEditorCols)*w,ArchitectureEditorY+(slot/ArchitectureEditorCols)*ArchitectureEditorRowHeight()},{w,ArchitectureEditorRowHeight()}};
}
bool ArchitectureEditorAvailable()
{
    if(ActorWorkshopMode||leveltype!=DTYPE_TOWN||gbIsMultiplayer||QaSandboxSession||AutoQaSession||Modal())return false;
    const int width=GetScreenWidth();
    const auto safe=ArchitectureEditorSafeArea(width);
    return width-safe.left-safe.right>=380&&WorldHeight()>=ArchitectureEditorY+ArchitectureEditorRows*17+31;
}
std::vector<ArchitectureEdit> ArchitectureSelections()
{
    std::vector<ArchitectureEdit> result;
    if(!ArchitectureBlankActive())for(const auto &p:TerrainProps) {
        const auto &m=p.procedural;
        if(!p.architectureOwner||m.architectureModel<0||ArchitectureOriginDeleted(ArchitectureDeletedOrigins,p.architectureOwner)||ArchitectureOverrideIndex(p.architectureOwner))continue;
        result.push_back({0,p.architectureOwner,size_t(m.architectureModel),m.center,m.architectureZ,
            m.architectureYaw,m.architectureScale});
    }
    for(const auto &e:ArchitectureEdits)if(ArchitectureOwnerPresent(e.owner))result.push_back(e);
    return result;
}
bool ArchitectureSelectable(const ArchitectureEdit &e)
{
    if(e.model>=ActiveArchitectureCatalog.size()||
        !ArchitectureCategoryMatches(ArchitectureBrowseCategory,ActiveArchitectureCatalog[e.model].kind))return false;
    switch(ArchitecturePickScope) {
    case 1:return e.owner&&!e.hidden;
    case 2:return !e.owner;
    case 3:return e.hidden;
    default:return true;
    }
}
bool ArchitectureIsSelected(const ArchitectureEdit &e)
{
    return ArchitectureSelectedId?e.id==ArchitectureSelectedId:
        ArchitectureSelectedOwner&&e.owner==ArchitectureSelectedOwner;
}
void ArchitectureSelect(const ArchitectureEdit &e)
{
    ArchitectureSelectedId=e.id;ArchitectureSelectedOwner=e.owner;ArchitectureNextModel=e.model;
    ArchitectureEditorStatus=e.hidden?"Hidden model; SHOW to restore":e.id?"Editing saved/local model":"Editing automatic model";
}
std::optional<ArchitectureEdit> ArchitectureCurrentSelection()
{
    if(!ArchitectureSelectedId&&!ArchitectureSelectedOwner)return std::nullopt;
    for(const auto &e:ArchitectureEdits)if(ArchitectureIsSelected(e)&&ArchitectureOwnerPresent(e.owner))return e;
    if(!ArchitectureBlankActive()&&!ArchitectureSelectedId)for(const auto &p:TerrainProps) {
        const auto &m=p.procedural;
        if(p.architectureOwner==ArchitectureSelectedOwner&&m.architectureModel>=0)
            return ArchitectureEdit{0,p.architectureOwner,size_t(m.architectureModel),m.center,m.architectureZ,m.architectureYaw,m.architectureScale};
    }
    return std::nullopt;
}
uint32_t NextArchitectureEditId()
{
    for(uint32_t i=1;i<=ArchitectureEditLimit;++i)
        if(std::none_of(ArchitectureEdits.begin(),ArchitectureEdits.end(),[&](const auto &e){return e.id==i;}))return i;
    return 0;
}
bool CommitArchitectureEdit(ArchitectureEdit e)
{
    auto candidate=ArchitectureEdits;
    if(!e.id) {
        e.id=NextArchitectureEditId();
        if(!e.id){ArchitectureEditorStatus="64 edit limit";return false;}
        candidate.push_back(e);
    } else {
        const auto it=std::find_if(candidate.begin(),candidate.end(),[&](const auto &p){return e.id==p.id;});
        if(it==candidate.end()){ArchitectureEditorStatus="Selection unavailable";return false;}
        *it=e;
    }
    std::vector<PropVolume> meshes;
    if(!BuildArchitectureEditMeshes(candidate,meshes)){ArchitectureEditorStatus="Transform/mesh limit";return false;}
    ArchitectureEdits=std::move(candidate);ArchitectureEditedMeshes=std::move(meshes);
    RebuildArchitectureNavigation();
    LastScene.reset();InvalidateVulkanDirectScene();
    ArchitectureSelect(e);ArchitectureDirty=true;ArchitectureEditorStatus=e.hidden?"Hidden; SAVE to persist":"Unsaved transform";
    return true;
}
void OpenArchitectureEditor()
{
    if(RecipePreviewActive)return;
    if(!ArchitectureEditorAvailable()){
        ArchitectureEditorStatus="Editor needs single-player town and enough screen space";return;
    }
    FindTerrainDefaults();BuildTerrainProps();UpdateCamera();
    ArchitectureEditorOpen=true;ArchitectureNumericOpen=false;
    CompactDevOpen=false;QaSandboxMenuOpen=false;EnsureArchitectureMap();
    ArchitectureEditorStatus=ActiveArchitectureCatalog.empty()?"No model catalog":
        !ArchitectureBlankMode&&!ArchitectureDeletionStoreReady?"Delete store unavailable":
        FirstPersonEnabled()?"PICK or NEW; SAVE / EXPORT":"Tap map, NEW or MOVE";
}
void ToggleArchitectureCanvas()
{
    if(RecipePreviewActive||leveltype!=DTYPE_TOWN||gbIsMultiplayer||QaSandboxSession||AutoQaSession)return;
    FindTerrainDefaults();BuildTerrainProps();
    if(ArchitectureDirty&&!SaveArchitectureEdits())return;
    ArchitectureBlankMode=!ArchitectureBlankMode;
    ArchitectureBlankCameraReady=false;ArchitectureEditsLoaded=false;ArchitectureDirty=false;
    ArchitectureEdits.clear();ArchitectureEditedMeshes.clear();ArchitectureEditFile.clear();
    ArchitectureSelectedId=0;ArchitectureSelectedOwner=0;ArchitecturePinValid=false;ArchitectureNumericOpen=false;
    ArchitectureMapReady=false;ArchitectureMapCollision=false;ArchitecturePickScope=0;
    LoadArchitectureEdits();
    RebuildArchitectureNavigation();
    // Invalidate only scene residency, retaining the native presentation device.
    LastScene.reset();InvalidateVulkanDirectScene();
    ArchitectureEditorStatus=ArchitectureBlankMode?"Blank: free editor camera":"Generated scene restored";
    RedrawEverything();
}
void ArchitecturePickPoint(Vec2 point,double tolerance)
{
    const auto candidates=ArchitectureSelections();
    double best=1e9;const ArchitectureEdit *picked=nullptr;
    for(const auto &e:candidates) {
        if(!ArchitectureSelectable(e)||!ArchitecturePointInFootprint(e,ActiveArchitectureCatalog[e.model],point,tolerance))continue;
        // A visible overlapping footprint wins unless hidden-only is selected.
        const double d=std::hypot(e.root.x-point.x,e.root.y-point.y)+(e.hidden&&ArchitecturePickScope!=3?1000.:0.);
        if(d<best){best=d;picked=&e;}
    }
    if(picked)ArchitectureSelect(*picked);
    else ArchitectureEditorStatus="Pin set; NEW or MOVE";
}
void ArchitectureMapTap(Point point)
{
    EnsureArchitectureMap();
    const auto r=ArchitectureMapRect(GetScreenWidth());
    const auto view=CurrentArchitectureMap(GetScreenWidth());
    ArchitecturePin=ClampArchitecturePoint(view.World({double(point.x-r.position.x)+.5,double(point.y-r.position.y)+.5}),MAXDUNX,MAXDUNY);
    ArchitecturePinValid=true;
    ArchitecturePickPoint(ArchitecturePin,1./view.pixelsPerTile);
}
void ArchitectureMapButton(int slot)
{
    EnsureArchitectureMap();
    if(slot==0)ArchitectureMapZoom=std::min(32.,ArchitectureMapZoom*2);
    else if(slot==1)ArchitectureMapZoom=std::max(1.,ArchitectureMapZoom*.5);
    else if(slot==2) {
        if(ArchitecturePinValid)ArchitectureMapCenter=ArchitecturePin;
        else {ArchitectureMapReady=false;EnsureArchitectureMap();}
    } else if(slot==3)ArchitectureMapCollision=!ArchitectureMapCollision;
    else if(slot==4) {
        auto e=ArchitectureCurrentSelection();
        if(e&&!e->hidden&&ArchitecturePinValid){e->root=ArchitecturePin;CommitArchitectureEdit(*e);}
        else ArchitectureEditorStatus="Pick model and tap pin first";
    }
}
void ArchitectureNumericButton(int slot)
{
    auto e=ArchitectureCurrentSelection();
    if(!e){ArchitectureNumericOpen=false;return;}
    if(slot>=0&&slot<7) {
        ArchitectureNumericField=unsigned(slot);SetArchitectureNumericValue(*e);return;
    }
    if(slot==7){ArchitectureNumericOpen=false;return;}
    if(slot>=8&&slot<=17&&ArchitectureNumericValue.size()<24)ArchitectureNumericValue+=char('0'+slot-8);
    else if(slot==18&&ArchitectureNumericValue.find('.')==std::string::npos)ArchitectureNumericValue+='.';
    else if(slot==19&&ArchitectureNumericValue.size()<24) {
        if(!ArchitectureNumericValue.empty()&&ArchitectureNumericValue.front()=='-')ArchitectureNumericValue.erase(0,1);
        else ArchitectureNumericValue.insert(0,1,'-');
    } else if(slot==20&&!ArchitectureNumericValue.empty())ArchitectureNumericValue.pop_back();
    else if(slot==21)ArchitectureNumericValue.clear();
    else if(slot==22)SetArchitectureNumericValue(*e);
    else if(slot==23) {
        std::istringstream parser(ArchitectureNumericValue);parser.imbue(std::locale::classic());
        double value;char trailing;
        if(!(parser>>value)||(parser>>trailing)||!std::isfinite(value)){ArchitectureEditorStatus="Invalid number";return;}
        switch(ArchitectureNumericField) {
        case 0:e->root.x=value;break;
        case 1:e->root.y=value;break;
        case 2:e->z=value;break;
        case 3:e->yaw=ArchitectureRotate(value,0);break;
        default:e->scale[ArchitectureNumericField-4]=value;break;
        }
        if(CommitArchitectureEdit(*e))ArchitectureNumericOpen=false;
    }
}
void DeleteArchitectureInstance(const ArchitectureEdit &e)
{
    auto candidate=ArchitectureEdits;
    candidate.erase(std::remove_if(candidate.begin(),candidate.end(),[&](const auto &p){
        return e.owner?p.owner==e.owner:p.id==e.id;
    }),candidate.end());
    std::vector<PropVolume> meshes;
    if(!BuildArchitectureEditMeshes(candidate,meshes)){
        ArchitectureEditorStatus="Delete failed: invalid scene";return;
    }
    if(e.owner) {
        if(!ArchitectureDeletionScope()||!ArchitectureDeletionStoreReady){
            ArchitectureEditorStatus="Delete store unavailable";return;
        }
        const auto it=std::find_if(TerrainProps.begin(),TerrainProps.end(),[&](const auto &p){return p.architectureOwner==e.owner;});
        if(it==TerrainProps.end()||it->sourceCells.empty()){
            ArchitectureEditorStatus="Origin unavailable; not deleted";return;
        }
        auto deleted=ArchitectureDeletedOrigins;
        if(!AddArchitectureDeletion(deleted,e.owner,it->sourceCells,size_t(MAXDUNX)*MAXDUNY)){
            ArchitectureEditorStatus="Origin invalid or deletion limit";return;
        }
        if(!SaveArchitectureDeletions(deleted)){
            ArchitectureEditorStatus="Delete save failed; unchanged";return;
        }
        // Persisted before rebuilding. Old game saves and old transform
        // records cannot reintroduce the excluded origin. Catalog is intact.
        ArchitectureDeletedOrigins=std::move(deleted);
        ArchitectureDeletedCells=ArchitectureDeletionMask(ArchitectureDeletedOrigins,size_t(MAXDUNX)*MAXDUNY);
        ArchitectureEdits=std::move(candidate);ArchitectureEditedMeshes=std::move(meshes);
    RebuildArchitectureNavigation();
        ArchitectureDirty=true;
        const bool editsSaved=SaveArchitectureEdits();
        TerrainProps.clear();TerrainPropsReady=false;
        BuildTerrainProps();
        LastScene.reset();InvalidateVulkanDirectScene();
        ArchitectureEditorStatus=editsSaved?"Deleted from map; saved":"Deleted; other edits unsaved";
    } else {
        if(!e.id||ArchitectureEditFile.empty()||
            !WriteDiagnosticReportAtomically(ArchitectureEditFile,[&](std::ostream &out){WriteArchitectureEdits(out,candidate);})){
            ArchitectureEditorStatus="Delete save failed; unchanged";return;
        }
        ArchitectureEdits=std::move(candidate);ArchitectureEditedMeshes=std::move(meshes);
    RebuildArchitectureNavigation();
        ArchitectureDirty=false;
        LastScene.reset();InvalidateVulkanDirectScene();
        ArchitectureEditorStatus="Instance deleted; saved";
    }
    ArchitectureSelectedId=0;ArchitectureSelectedOwner=0;
    ArchitecturePin=e.root;ArchitecturePinValid=true;
    ArchitecturePickScope=0;
    RedrawEverything();
}

void ArchitectureEditorButton(int slot)
{
    if(ArchitectureNumericOpen){ArchitectureNumericButton(slot);return;}
    if(slot>=32&&slot<=35) {
        if(FirstPersonEnabled()||ArchitectureBlankActive()||!ArchitecturePinValid) {
            ArchitectureEditorStatus="Use town ISO; tap map pin";return;
        }
        const int x=Tile(ArchitecturePin.x),y=Tile(ArchitecturePin.y);
        if(ArchitectureGameplayProtectedCell({x,y})||MyPlayer->position.tile==Point{x,y}) {
            ArchitectureEditorStatus="Protected or occupied tile";return;
        }
        LoadTownSurfaces();
        const auto kind=slot==35?SurfaceType::Native:SurfaceType(slot-31);
        auto candidate=TownSurfaces;
        if(!candidate.Set(x,y,kind)||!SaveTownSurfaces(candidate)) {
            ArchitectureEditorStatus="Surface save failed; no change";return;
        }
        TownSurfaces=std::move(candidate);
        if(leveltype==DTYPE_TOWN&&!KayoWholeWorldActive()){TerrainProps.clear();TerrainPropsReady=false;BuildTerrainProps();}
        RebuildArchitectureNavigation();
        LastScene.reset();InvalidateVulkanDirectScene();
        ArchitectureEditorStatus=std::string(SurfaceName(kind))+" surface saved";
        return;
    }
    BuildTerrainProps();
    if(slot==28) {
#ifdef __ANDROID__
        GeometryLabActivity("worldEditorImportModels","()V",[](JNIEnv *env,jobject activity,jmethodID method){env->CallVoidMethod(activity,method);});
        ArchitectureEditorStatus="Select GLB files, then REFRESH";
#else
        auto dir=CustomModelSourceDirectory();
        std::error_code ec;if(!dir.empty())fs::create_directories(dir,ec);
        if(dir.empty()||ec)ArchitectureEditorStatus="Models folder unavailable";
        else {ArchitectureEditorStatus="Documents/DevX-Helys-Engine/Models; REFRESH";}
#endif
        return;
    }
    if(slot==29) {
        RefreshCustomModels(ActiveArchitectureCatalog,true);
        const auto status=ArchitectureEditorStatus;
        BuildArchitectureEditMeshes(ArchitectureEdits,ArchitectureEditedMeshes);
        RebuildArchitectureNavigation();LastScene.reset();InvalidateVulkanDirectScene();
        ArchitectureEditorStatus=status;return;
    }
    if(slot==30) {
        for(size_t i=0;i<CustomModelSlots;++i){
            size_t start=ArchitectureNextModel>=BuiltinArchitectureModels?ArchitectureNextModel-BuiltinArchitectureModels+1:0;
            size_t index=BuiltinArchitectureModels+(start+i)%CustomModelSlots;
            if(index<ActiveArchitectureCatalog.size()&&ActiveArchitectureCatalog[index].available){
                ArchitectureNextModel=index;ArchitectureBrowseCategory=ArchitectureCategory::All;
                ArchitectureEditorStatus=ActiveArchitectureCatalog[index].name;return;
            }
        }
        ArchitectureEditorStatus="No custom models; IMPORT then REFRESH";return;
    }
    if(slot==31){ToggleArchitectureCanvas();return;}
    if(ActiveArchitectureCatalog.empty()){ArchitectureEditorStatus="No model catalog";if(slot==23)ArchitectureEditorOpen=false;return;}
    auto current=ArchitectureCurrentSelection();
    const double step=ArchitecturePositionSteps[ArchitecturePrecision],angle=ArchitectureRotationSteps[ArchitecturePrecision];
    if(slot==0||slot==1) {
        auto candidates=ArchitectureSelections();
        candidates.erase(std::remove_if(candidates.begin(),candidates.end(),[](const auto &e){return !ArchitectureSelectable(e);}),candidates.end());
        if(candidates.empty()){ArchitectureEditorStatus="No models in filter";return;}
        if(slot==0) {
            if(!FirstPersonEnabled()) {
                if(ArchitecturePinValid)ArchitecturePickPoint(ArchitecturePin,0.1);
                else ArchitectureEditorStatus="Tap map to set pin";
                return;
            }
            double best=1e9;const ArchitectureEdit *picked=nullptr;
            for(const auto &e:candidates) {
                if(e.hidden&&ArchitecturePickScope!=3)continue;
                const double hit=ArchitecturePickDistance(e,ActiveArchitectureCatalog[e.model],Camera,Yaw);
                if(hit<best){best=hit;picked=&e;}
            }
            if(picked)ArchitectureSelect(*picked);else ArchitectureEditorStatus="Aim at model or NEXT";
        } else {
            const auto it=std::find_if(candidates.begin(),candidates.end(),ArchitectureIsSelected);
            const size_t i=it==candidates.end()?0:(size_t(it-candidates.begin())+1)%candidates.size();
            ArchitectureSelect(candidates[i]);
        }
        return;
    }
    if(slot==2) {
        ArchitectureEdit e;
        e.model=ArchitectureNextModel%ActiveArchitectureCatalog.size();
        const auto &m=ActiveArchitectureCatalog[e.model];
        if(!m.available){ArchitectureEditorStatus="Missing model; select a valid catalog entry";return;}
        if(!FirstPersonEnabled()&&!ArchitecturePinValid){ArchitectureEditorStatus="Tap map to set pin";return;}
        e.root=ClampArchitecturePoint(!FirstPersonEnabled()?ArchitecturePin:Camera+Forward(Yaw)*std::min(16.,std::max(3.,m.depth*.5+2)),MAXDUNX,MAXDUNY);
        ArchitecturePickScope=0;CommitArchitectureEdit(e);return;
    }
    if(slot==3||slot==20) {
        ArchitectureNextModel=ArchitectureBrowse(ActiveArchitectureCatalog,ArchitectureNextModel,ArchitectureBrowseCategory,slot==3?1:-1);
        ArchitectureEditorStatus="Catalog model ready: NEW or SWAP";return;
    }
    if(slot==21) {
        if(!current){ArchitectureEditorStatus="PICK or NEXT first";return;}
        if(ArchitectureNextModel>=ActiveArchitectureCatalog.size()||!ActiveArchitectureCatalog[ArchitectureNextModel].available){ArchitectureEditorStatus="Missing catalog model";return;}
        current->model=ArchitectureNextModel;current->hidden=false;CommitArchitectureEdit(*current);return;
    }
    if(slot==24) {
        for(unsigned n=0;n<5;++n) {
            ArchitectureBrowseCategory=ArchitectureCategory((unsigned(ArchitectureBrowseCategory)+1)%5);
            if(std::any_of(ActiveArchitectureCatalog.begin(),ActiveArchitectureCatalog.end(),[](const auto &m){return m.available&&ArchitectureCategoryMatches(ArchitectureBrowseCategory,m.kind);}))break;
        }
        if(!ArchitectureCategoryMatches(ArchitectureBrowseCategory,ActiveArchitectureCatalog[ArchitectureNextModel%ActiveArchitectureCatalog.size()].kind))
            ArchitectureNextModel=ArchitectureBrowse(ActiveArchitectureCatalog,ArchitectureNextModel,ArchitectureBrowseCategory,1);
        if(current&&!ArchitectureSelectable(*current)){ArchitectureSelectedId=0;ArchitectureSelectedOwner=0;}
        ArchitectureEditorStatus="Category changed";return;
    }
    if(slot==26) {
        ArchitecturePickScope=(ArchitecturePickScope+1)%4;
        if(current&&!ArchitectureSelectable(*current)){ArchitectureSelectedId=0;ArchitectureSelectedOwner=0;}
        ArchitectureEditorStatus="Selection filter changed";return;
    }
    if(slot==27) {
        if(!FirstPersonEnabled()){ArchitectureMapGround=!ArchitectureMapGround;}
        else if(current) {
            ArchitecturePin=current->root;ArchitecturePinValid=true;
            ArchitectureMapCenter=ArchitecturePin;ArchitectureMapReady=true;
            if(ArchitectureBlankActive()) {
                ArchitectureBlankCamera=ClampArchitecturePoint(current->root-Forward(Yaw)*4.,MAXDUNX,MAXDUNY);
                ArchitectureBlankCameraReady=true;
                const auto aim=current->root-ArchitectureBlankCamera;
                Yaw=std::atan2(aim.y,aim.x);Pitch=0;
            }
            ArchitectureEditorStatus="Selected root pinned";
        } else ArchitectureEditorStatus="PICK or NEXT first";
        return;
    }
    if(slot==19){ArchitectureSelectedId=0;ArchitectureSelectedOwner=0;ArchitectureEditorStatus="Selection cleared";return;}
    if(slot==22){
        if(!current||current->hidden){ArchitectureEditorStatus="Select a visible model first";return;}
        ArchitectureNumericOpen=true;ArchitectureNumericField=0;SetArchitectureNumericValue(*current);return;
    }
    if(slot==14){ArchitectureScaleAxis=(ArchitectureScaleAxis+1)%4;return;}
    if(slot==15){ArchitecturePrecision=(ArchitecturePrecision+1)%ArchitectureRotationSteps.size();return;}
    if(slot==17){SaveArchitectureEdits();return;}
    if(slot==18){
        if(SaveArchitectureEdits()){
            ExportPassiveReport();
#ifdef __ANDROID__
            ArchitectureEditorStatus="Export queued; see notification";
#else
            ArchitectureEditorStatus="Export queued; see log";
#endif
        }
        return;
    }
    if(slot==23){if(!ArchitectureDirty||SaveArchitectureEdits())ArchitectureEditorOpen=false;return;}
    if(!current){ArchitectureEditorStatus="PICK, NEXT or NEW first";return;}
    if(slot==16){DeleteArchitectureInstance(*current);return;}
    if(slot==25) {
        if(!current->owner){ArchitectureEditorStatus="New model: use DELETE";return;}
        if(current->hidden) {
            // Legacy V88.3 hidden records can still be shown or deleted.
            current->hidden=false;CommitArchitectureEdit(*current);return;
        }
        if(!current->id){ArchitectureEditorStatus="Already baseline";return;}
        const auto id=current->id;const auto owner=current->owner;
        auto candidate=ArchitectureEdits;
        candidate.erase(std::remove_if(candidate.begin(),candidate.end(),[&](const auto &p){return p.id==id;}),candidate.end());
        std::vector<PropVolume> meshes;
        if(!BuildArchitectureEditMeshes(candidate,meshes))return;
        ArchitectureEdits=std::move(candidate);ArchitectureEditedMeshes=std::move(meshes);
    RebuildArchitectureNavigation();
        LastScene.reset();InvalidateVulkanDirectScene();
        ArchitectureSelectedId=0;ArchitectureSelectedOwner=owner;ArchitectureDirty=true;
        ArchitectureEditorStatus="Automatic model restored";return;
    }
    if(current->hidden){ArchitectureEditorStatus="SHOW model before transform";return;}
    switch(slot) {
    case 4:current->root.x-=step;break;
    case 5:current->root.x+=step;break;
    case 6:current->root.y-=step;break;
    case 7:current->root.y+=step;break;
    case 8:current->z-=step;break;
    case 9:current->z+=step;break;
    case 10:current->yaw=ArchitectureRotate(current->yaw,-angle);break;
    case 11:current->yaw=ArchitectureRotate(current->yaw,angle);break;
    case 12:case 13:
        for(unsigned i=0;i<3;++i)if(!ArchitectureScaleAxis||ArchitectureScaleAxis==i+1)
            current->scale[i]=std::clamp(current->scale[i]+(slot==12?-1.:1.)*ArchitectureScaleSteps[ArchitecturePrecision],.05,10.);
        break;
    default:return;
    }
    CommitArchitectureEdit(*current);
}
void DrawArchitectureMap(const Surface &out)
{
    EnsureArchitectureMap();
    const auto r=ArchitectureMapRect(out.w());
    const auto view=CurrentArchitectureMap(out.w());
    const int w=r.size.width,h=r.size.height;
    if(w<1||h<1||size_t(w)*h>1024U*1024U)return;
    const std::array<const char *,5> buttons{"ZOOM +","ZOOM -","CENTER",ArchitectureMapCollision?"SOLID ON":"SOLID OFF","MOVE PIN"};
    for(int i=0;i<5;++i) {
        const auto button=ArchitectureMapButtonRect(out.w(),i);
        DrawHalfTransparentRectTo(out,button.position.x,button.position.y,button.size.width,button.size.height);
        DrawString(out,buttons[i],button,{.flags=UiFlags::ColorGold|UiFlags::AlignCenter|UiFlags::VerticalCenter});
    }
    // Cache the static textured editor map separately from live actor and
    // transform markers. Rebuild only on pan/zoom, source change or toggle.
    static std::vector<uint8_t> pixels,basePixels;
    static std::array<uint8_t,sizeof(dPiece)> baseSource{};
    static ArchitectureMapView baseView{};
    static bool baseGround=false,baseCollision=false;
    static int baseFloorPiece=-1,baseLevel=-1;
    static uint64_t baseNavigationRevision=0;
    const bool rebuild=basePixels.size()!=size_t(w)*h||baseView.width!=w||baseView.height!=h
        ||baseView.center.x!=view.center.x||baseView.center.y!=view.center.y
        ||baseView.pixelsPerTile!=view.pixelsPerTile||baseGround!=ArchitectureMapGround
        ||baseCollision!=ArchitectureMapCollision||baseFloorPiece!=FloorPiece||baseLevel!=currlevel
        ||baseNavigationRevision!=ArchitectureNavigationRevision
        ||std::memcmp(baseSource.data(),dPiece,sizeof(dPiece))!=0;
    if(rebuild) {
        basePixels.assign(size_t(w)*h,PAL16_GRAY+14);
        std::array<uint8_t,MAXDUNX*MAXDUNY> solid{};
        if(ArchitectureMapCollision)for(int x=0;x<MAXDUNX;++x)for(int y=0;y<MAXDUNY;++y)
            {
                const int collision=ArchitectureGeneratedCollision({x,y});
                solid[size_t(x)*MAXDUNY+y]=!ArchitectureBlankActive()&&(dPiece[x][y]==0||(collision>=0?collision!=0:TileHasAny({x,y},TileProperties::Solid)));
            }
        const double scale=view.pixelsPerTile,grid=scale>=8?1.:scale>=2?5.:10.;
        static std::vector<const Texture *> floorCache;
        if(ArchitectureMapGround)floorCache.assign(size_t(MAXDUNX)*MAXDUNY,nullptr);
        for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
            const auto p=view.World({x+.5,y+.5});
            const int tx=Tile(p.x),ty=Tile(p.y);
            if(tx<0||tx>=MAXDUNX||ty<0||ty>=MAXDUNY)continue;
            uint8_t c=PAL16_GRAY+11;
            if(ArchitectureMapGround) {
                auto &texture=floorCache[size_t(tx)*MAXDUNY+ty];
                if(!texture)texture=&GetTexture(ResolveFloorArt(tx,ty));
                const int u=std::clamp(int((p.x-tx)*64),0,63),v=std::clamp(int((p.y-ty)*64),0,63);
                uint8_t sample=texture->floor[v*64+u];
                if(!sample)sample=GetTexture(FloorPiece).floor[v*64+u];
                if(sample)c=sample;
            }
            const auto surface=TownSurfaceAt(tx,ty);
            if(surface==SurfaceType::Water)c=PAL16_BLUE+6;
            else if(surface==SurfaceType::Bridge)c=PAL16_BEIGE+5;
            if(ArchitectureMapCollision&&solid[size_t(tx)*MAXDUNY+ty])c=PAL16_RED+9;
            if(std::abs(std::remainder(p.x,grid))*scale<.55||std::abs(std::remainder(p.y,grid))*scale<.55)c=PAL16_GRAY+8;
            basePixels[size_t(y)*w+x]=c;
        }
        baseView=view;baseGround=ArchitectureMapGround;baseCollision=ArchitectureMapCollision;baseNavigationRevision=ArchitectureNavigationRevision;
        baseFloorPiece=FloorPiece;baseLevel=currlevel;
        std::memcpy(baseSource.data(),dPiece,sizeof(dPiece));
    }
    pixels=basePixels;
    const auto pixel=[&](int x,int y,uint8_t color) {
        if(x>=0&&x<w&&y>=0&&y<h)pixels[size_t(y)*w+x]=color;
    };
    const auto line=[&](Vec2 a,Vec2 b,uint8_t color) {
        a=view.Screen(a);b=view.Screen(b);
        const int steps=std::max(1,int(std::ceil(std::max(std::abs(b.x-a.x),std::abs(b.y-a.y)))));
        for(int i=0;i<=steps;++i) {
            const auto v=a+(b-a)*(double(i)/steps);
            pixel(int(std::lround(v.x)),int(std::lround(v.y)),color);
        }
    };
    const auto mark=[&](Vec2 p,int radius,uint8_t color) {
        const auto v=view.Screen(p);const int x=int(std::lround(v.x)),y=int(std::lround(v.y));
        for(int i=-radius;i<=radius;++i){pixel(x+i,y,color);pixel(x,y+i,color);}
    };
    const auto instances=ArchitectureSelections();
    for(const auto &e:instances) {
        if(e.model>=ActiveArchitectureCatalog.size())continue;
        const auto &m=ActiveArchitectureCatalog[e.model];
        const uint8_t color=ArchitectureIsSelected(e)?PAL16_YELLOW+1:e.hidden?PAL16_RED+1:
            !ArchitectureSelectable(e)?PAL16_GRAY+7:e.id?PAL16_BLUE+2:PAL16_BEIGE+3;
        const auto c=ArchitectureFootprintCorners(e,m);
        for(unsigned j=0;j<c.size();++j)line(c[j],c[(j+1)%c.size()],color);
        const auto f=Forward(e.yaw*Pi/180.);
        line(e.root,e.root+f*(m.width*e.scale[0]*.5),color);
        mark(e.root,2,color);
    }
    for(const auto &t:Towners)if(t.anim)mark({t.position.x+.5,t.position.y+.5},2,PAL16_BEIGE);
    const auto player=MyPlayer->position.tile;
    mark({player.x+.5,player.y+.5},4,PAL16_BLUE);
    if(ArchitectureBlankActive()&&ArchitectureBlankCameraReady)mark(ArchitectureBlankCamera,4,PAL16_ORANGE);
    if(ArchitecturePinValid)mark(ArchitecturePin,6,PAL16_YELLOW);
    if(!NativeUiCapture.Pixels(out,r.position.x,r.position.y,w,h,false,[&](int x,int y) {
        return uint16_t(0x100|pixels[size_t(y)*w+x]);})) {
        for(int y=0;y<h;++y)std::memcpy(out.at(r.position.x,r.position.y+y),pixels.data()+size_t(y)*w,w);
    }
    char info[100];
    if(ArchitecturePinValid)std::snprintf(info,sizeof(info),"PIN X %.3f  Y %.3f  |  %.0fx",ArchitecturePin.x,ArchitecturePin.y,ArchitectureMapZoom);
    else std::snprintf(info,sizeof(info),"TAP PIN / DRAG PAN  |  %.0fx",ArchitectureMapZoom);
    DrawHalfTransparentRectTo(out,r.position.x,r.position.y,w,18);
    DrawString(out,info,Rectangle{r.position,{w,18}},{.flags=UiFlags::ColorWhite|UiFlags::AlignCenter});
}
void DrawArchitectureEditor(const Surface &out)
{
    if(!ArchitectureEditorOpen||!ArchitectureEditorAvailable())return;
    const std::array<const char *,4> axes{"XYZ","X","Y","Z"};
    const std::array<const char *,4> precisions{"45 DEG","5 DEG","1 DEG","0.1 DEG"};
    const std::array<const char *,5> categories{"CAT ALL","CAT BLDG","CAT HALL","CAT WALL","CAT PROP"};
    const std::array<const char *,4> scopes{"ALL","AUTO ONLY","NEW ONLY","HIDDEN"};
    const auto selected=ArchitectureCurrentSelection();
    const char *resetLabel=selected&&selected->hidden?"SHOW":"RESET";
    std::array<std::string,ArchitectureEditorSlots> labels{
        "PICK","NEXT","NEW","MODEL +","X -","X +","Y -","Y +","Z -","Z +","ROT -","ROT +",
        "SCALE -","SCALE +",std::string("AX ")+axes[ArchitectureScaleAxis],precisions[ArchitecturePrecision],
        "DELETE","SAVE","EXPORT","UNSELECT","MODEL -","SWAP","NUMERIC","CLOSE",
        categories[unsigned(ArchitectureBrowseCategory)],resetLabel,scopes[ArchitecturePickScope],
        FirstPersonEnabled()?(ArchitectureBlankActive()?"FOCUS":"PIN SEL"):ArchitectureMapGround?"GROUND ON":"GROUND OFF",
        "IMPORT","REFRESH","CUSTOM +","CANVAS",
        "GROUND","WATER","BRIDGE","SURF RESET"};
    if(ArchitectureNumericOpen) {
        labels={"X","Y","Z","YAW","SCALE X","SCALE Y","SCALE Z","CANCEL",
            "0","1","2","3","4","5","6","7","8","9",".","+/-","BACK","CLEAR","RESET","APPLY"};
    }
    const int width=ArchitectureEditorWidth(out.w());
    const int rowHeight=ArchitectureEditorRowHeight(),rows=ArchitectureNumericOpen?6:ArchitectureEditorRows;
    const int left=ArchitectureEditorLeft(out.w());
    DrawHalfTransparentRectTo(out,left,ArchitectureEditorY,width,rows*rowHeight+31);
    for(int i=0;i<(ArchitectureNumericOpen?24:ArchitectureEditorSlots);++i) {
        const auto r=ArchitectureEditorRect(out.w(),i);
        DrawHalfTransparentRectTo(out,r.position.x+1,r.position.y+1,r.size.width-2,r.size.height-2);
        DrawString(out,labels[i],r,{.flags=UiFlags::ColorGold|UiFlags::AlignCenter|UiFlags::VerticalCenter});
    }
    char info[150]{};
    auto e=ArchitectureCurrentSelection();
    if(ArchitectureNumericOpen)std::snprintf(info,sizeof(info),"%s = %s",ArchitectureNumericNames[ArchitectureNumericField],ArchitectureNumericValue.c_str());
    else if(e)std::snprintf(info,sizeof(info),"M%zu>%zu X%.2f Y%.2f Z%.2f R%.1f",e->model,ArchitectureNextModel,e->root.x,e->root.y,e->z,e->yaw);
    else if(ArchitectureNextModel<ActiveArchitectureCatalog.size()&&ActiveArchitectureCatalog[ArchitectureNextModel].custom)
        std::snprintf(info,sizeof(info),"M%zu %s | NEW or SWAP",ArchitectureNextModel,ActiveArchitectureCatalog[ArchitectureNextModel].name.c_str());
    else std::snprintf(info,sizeof(info),"MODEL %zu | PICK or NEW",ArchitectureNextModel);
    const int y=ArchitectureEditorY+rows*rowHeight;
    DrawString(out,info,Rectangle{{left,y},{width,16}},{.flags=UiFlags::ColorWhite|UiFlags::AlignCenter});
    if(!FirstPersonEnabled())DrawArchitectureMap(out);
    else if(e) {
        const auto p=Project(Camera,Yaw,e->root,out.w());
        if(p.depth>.1&&p.screenX>0&&p.screenX<out.w()-20) {
            DrawString(out,"[SEL]",Rectangle{{int(p.screenX)-24,WorldHeight()/2-28},{48,18}},
                {.flags=UiFlags::ColorGold|UiFlags::AlignCenter});
        }
    }
    DrawString(out,ArchitectureEditorStatus+(ArchitectureDirty?" *":""),Rectangle{{left,y+16},{width,15}},
        {.flags=UiFlags::ColorWhite|UiFlags::AlignCenter});
}

#ifdef __ANDROID__
void SandboxButton(int slot)
{
    if(!QaSandboxSession) {
        if(slot==0){QaMode=!QaMode;QaSandboxMenuOpen=false;}
        else if(slot==1){StartSandbox();if(QaSandboxSession)QaSandboxMenuOpen=false;}
        else if(slot==2)QaSandboxMenuOpen=false;
        else if(slot==3){QaSandboxMenuOpen=false;ExportPassiveReport();}
        else if(slot==4) {
            QaSandboxMenuOpen=false;
            if(ArchitectureEditorAvailable()) {
                OpenArchitectureEditor();
            }
        }
        return;
    }
    if (GeometryLabMenu) {
        if ((GeometryLabLoad.valid() || GeometryLabRunning) && slot!=7 && slot!=8 && slot!=9) return;
        switch (slot) {
        case 0: GeometryLabModeIndex=(GeometryLabModeIndex+1)%3;break;
        case 1: GeometryLabCountIndex=(GeometryLabCountIndex+1)%GeometryLabCounts.size();break;
        case 2: GeometryLabCapIndex=(GeometryLabCapIndex+1)%GeometryLabCaps.size();break;
        case 3: GeometryLabCull=!GeometryLabCull;break;
        case 6:
            if (GeometryLabLoad.valid()) break;
            ReadGeometryLabPressure();
            if (GeometryLabThermal>=3) { QaSandboxMessage="Stopped for memory or thermal pressure";break; }
            if (GeometryLabSustained && GeometryLabModeIndex!=2 && GeometryLabCounts[GeometryLabCountIndex]>GeometryLabSustainedTriangleLimit) {
                QaSandboxMessage="Use burst for loads above 2.8M";
                break;
            }
            GeometryLabClockStarted=false;
            GeometryLabRequestedAt=SDL_GetTicks();
            if (GeometryLabModeIndex!=2) {
                GeometryLabMesh.reset();
                GeometryLabPending=true;
                try {
                    GeometryLabLoad=std::async(std::launch::async,[] { return LabGeometry::Synthetic(); });
                } catch (const std::exception &) {
                    FinishGeometryLab("Geometry Lab partial: cannot start loader");
                    break;
                }
                QaSandboxMessage="Loading Geometry Lab. STOP cancels run.";
            } else {
                GeometryLabStart=SDL_GetTicks();
                GeometryLabRunning=true;
                QaSandboxMenuOpen=false;
            }
            RenderState.Retry();
            LiveGpuError.clear();
            break;
        case 7:
            FinishGeometryLab("Geometry Lab partial: cancelled");
            break;
        case 8:
            FinishGeometryLab("Geometry Lab partial: exited");
            GeometryLabMenu=false;
            break;
        case 9:
            QaSandboxMenuOpen=false;
            ExportPassiveReport();
            break;
        case 10:
            GeometryLabSustained=!GeometryLabSustained;
            GeometryLabDurationMs=GeometryLabSustained?60000:12000;
            break;
        case 11:
            GeometryLabWarmupMs=GeometryLabWarmupMs==0?1000:GeometryLabWarmupMs==1000?3000:GeometryLabWarmupMs==3000?5000:0;
            break;
        case 12:
            GeometryLabDurationMs=GeometryLabDurationMs==5000?12000:GeometryLabDurationMs==12000?30000:GeometryLabDurationMs==30000?60000:5000;
            GeometryLabSustained=GeometryLabDurationMs>12000;
            break;
        case 13: GeometryLabShowOverlay=!GeometryLabShowOverlay;break;
        }
        return;
    }
    switch(slot) {
    case 0:QaSandboxLevel=(QaSandboxLevel+SandboxLastLevel())%(SandboxLastLevel()+1);break;
    case 1:
        if(!SandboxReady()||QaSandboxLevel==currlevel) {
            QaSandboxMessage="Stand still; choose another level";break;
        }
        QaSandboxPause.Reset();QaSandboxMenuOpen=false;
        StartNewLvl(*MyPlayer,QaSandboxLevel==0?WM_DIABPREVLVL:WM_DIABNEXTLVL,QaSandboxLevel);
        Log("QA Sandbox native level request {}",QaSandboxLevel);break;
    case 2:QaSandboxLevel=(QaSandboxLevel+1)%(SandboxLastLevel()+1);break;
    case 3:
        QaSandboxSpellLevel=QaSandboxSpellLevel%MaxSpellLevel+1;
        SandboxGrantSpells();break;
    case 4:QaSandboxGod=!QaSandboxGod;break;
    case 5:
        QaSandboxPause.ToggleActors();QaSandboxMenuOpen=false;
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,QaSandboxPause.mode==QaPauseMode::Actors?"QA FREEZE ACTORS":"QA RESUME");break;
    case 6:
        QaSandboxPause.StepActors();QaSandboxMenuOpen=false;
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"QA STEP ACTORS");break;
    case 7:
        QaSandboxPause.ToggleAll();QaSandboxMenuOpen=false;
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,QaSandboxPause.mode==QaPauseMode::All?"QA PAUSE ALL":"QA RESUME");break;
    case 8:QaSandboxMenuOpen=false;break;
    case 9:
        QaSandboxMonster=SandboxMonsterType(QaSandboxMonster+1);break;
    case 10:SandboxSpawnMonster();break;
    case 11:QaSandboxItem=(QaSandboxItem+1)%4;break;
    case 12:SandboxSpawnItem();break;
    case 13:
        if(!FirstPersonEnabled()){QaSandboxMessage="Geometry Lab: switch to FPS";break;}
        GeometryLabMenu=true;QaSandboxMessage="Geometry Lab  •  finite burst";break;
    case 14:
        QaSandboxMenuOpen=false;QaSandboxPause.Reset();
        gbRunGameResult=false;gbRunGame=false;break;
    }
}

void DrawSandboxMenu(const Surface &out)
{
    if(!QaSandboxMenuOpen||!SandboxMenuFits(out.w(),out.h()))return;
    const auto type=SandboxMonsterType(QaSandboxMonster);
    const std::string mon=type<LevelMonsterTypeCount&&leveltype!=DTYPE_TOWN
        ?std::string(LevelMonsterTypes[type].data().name).substr(0,16):"No monster";
    const std::array<std::string,4> itemNames{"Loot","Gold","Health pot","Mana pot"};
    const std::array<std::string,15> labels{
        "L -","GO L "+std::to_string(QaSandboxLevel),"L +",
        "SPELL LV "+std::to_string(QaSandboxSpellLevel),QaSandboxGod?"GOD ON":"GOD OFF",
        QaSandboxPause.mode==QaPauseMode::Actors?"RESUME ACTORS":"FREEZE ACTORS","STEP ACTORS",QaSandboxPause.mode==QaPauseMode::All?"RESUME ALL":"PAUSE ALL","CLOSE",
        mon,"SPAWN MON",itemNames[size_t(QaSandboxItem)],"SPAWN ITEM",
        "GEOMETRY LAB","EXIT LAB"};
    const std::array<std::string,5> entry{QaMode?"QA 2X ON":"QA 2X OFF","START LAB","CLOSE","EXPORT REPORT","ARCH EDITOR"};
    const std::array<std::string,3> modes{"RAW","PERSISTENT","REAL WORLD"};
    const auto cap=GeometryLabCaps[GeometryLabCapIndex];
    const std::array<std::string,15> geometry{
        modes[GeometryLabModeIndex],std::to_string(GeometryLabCounts[GeometryLabCountIndex]),cap?std::to_string(cap)+" FPS":"UNLIMITED",
        GeometryLabCull?"FRUSTUM":"CULL OFF","","",
        "START","STOP","BACK","EXPORT REPORT",GeometryLabSustained?"SUSTAINED":"BURST","WARM "+std::to_string(GeometryLabWarmupMs/1000)+"S",
        "RUN "+std::to_string(GeometryLabDurationMs/1000)+"S",GeometryLabShowOverlay?"HUD COMPARE":"HUD OFF",""};
    const int count=QaSandboxSession?int(labels.size()):int(entry.size());
    const int w=std::min(480,out.w()-16)/SandboxCols*SandboxCols;
    DrawHalfTransparentRectTo(out,8,SandboxMenuY,w,((count+2)/3)*SandboxRowH+20);
    for(int i=0;i<count;++i) {
        if (QaSandboxSession && GeometryLabMenu && geometry[size_t(i)].empty()) continue;
        const auto rect=SandboxButtonRect(out.w(),i);
        DrawHalfTransparentRectTo(out,rect.position.x,rect.position.y,rect.size.width,rect.size.height);
        DrawString(out,QaSandboxSession?(GeometryLabMenu?geometry[size_t(i)]:labels[size_t(i)]):entry[size_t(i)],rect,
            {.flags=UiFlags::ColorGold|UiFlags::AlignCenter|UiFlags::VerticalCenter});
    }
    DrawString(out,QaSandboxMessage,Rectangle{{10,SandboxMenuY+((count+2)/3)*SandboxRowH},{w-4,20}},
        {.flags=UiFlags::ColorWhite|UiFlags::AlignCenter});
}

// Supplement sparse grid with positions close to actual panel geometry.
void AddAutoVkPanelTargets()
{
    if(!AutoQaGpu||!AutoQaAdaptive||leveltype==DTYPE_TOWN)return;
    size_t added=0;
    for(int x=0;x<MAXDUNX&&added<12;++x)for(int y=0;y<MAXDUNY&&added<12;++y) {
        if(dPiece[x][y]==0||dPiece[x][y]>=MAXTILES)continue;
        bool missing=false;
        const auto *arch=EnsureCaptureArchitecture({x,y},missing);
        if(!arch||missing)continue;
        bool hasPanel=false;
        for(int face=0;face<2;++face) {
            const auto &p=arch->panelBounds[face];
            hasPanel|=arch->wallCoverage[face]>=.01&&p.x0<p.x1&&p.y0<p.y1;
        }
        if(!hasPanel)continue;
        bool chosen=false;
        for(int r=1;r<=3&&!chosen;++r)for(int dx=-r;dx<=r&&!chosen;++dx)for(int dy=-r;dy<=r&&!chosen;++dy) {
            if(std::max(std::abs(dx),std::abs(dy))!=r||!AutoQaWalkable(x+dx,y+dy))continue;
            const Vec2 p{double(x+dx)+.5,double(y+dy)+.5};
            if(std::any_of(AutoQaPoints.begin(),AutoQaPoints.end(),[&](Vec2 q){
                return std::abs(q.x-p.x)<.01&&std::abs(q.y-p.y)<.01;
            }))continue;
            AutoQaPoints.push_back(p);++added;chosen=true;
        }
    }
    AutoQaLog("L"+std::to_string(AutoQaLevel)+" panel target points="+std::to_string(added));
}

void QueueAutoVkEvidence()
{
    if(!AutoQaGpu||AutoQaLevel<0||AutoQaLevel>AutoQaLastLevel)return;
    const bool capOk=!CaptureFailed&&LastScene&&LastScene->Complete();
    const bool good=capOk&&VkWorldPreview.passed;
    const bool panel=good&&std::find(VkWorldPreview.pixels.begin(),VkWorldPreview.pixels.end(),uint8_t(6))!=VkWorldPreview.pixels.end();
    const bool sprite=good&&std::find(VkWorldPreview.pixels.begin(),VkWorldPreview.pixels.end(),uint8_t(7))!=VkWorldPreview.pixels.end();
    const bool firstSprite=sprite&&!AutoQaSpriteShot[AutoQaLevel];
    bool selected=false;
    if(good&&!AutoQaRepresentative[AutoQaLevel]) {
        AutoQaRepresentative[AutoQaLevel]=true;selected=true;
    }
    if(panel&&!AutoQaPanelShot[AutoQaLevel]) {
        AutoQaPanelShot[AutoQaLevel]=true;selected=true;
    }
    if(firstSprite) {
        AutoQaSpriteShot[AutoQaLevel]=true;selected=true;
    }
    if(!good&&AutoQaErrorShots[AutoQaLevel]<AutoQaErrorShotLimit) {
        ++AutoQaErrorShots[AutoQaLevel];selected=true;
    }
    if(selected)
        AutoQaShotName="shot-L"+std::to_string(AutoQaLevel)+"-X"+std::to_string(Tile(AutoQaCamera.x))
            +"-Y"+std::to_string(Tile(AutoQaCamera.y))+"-V"+std::to_string(AutoQaView+1)
            +"-S"+std::to_string(AutoQaSamples+1)+(good?(firstSprite?"-SPRITE":panel?"-PANEL":"-OK"):"-ISSUE")+".bmp";
}

void TickAutoQa()
{
    if (!AutoQaRunning || MyPlayer == nullptr) return;
    const uint32_t now = SDL_GetTicks();
    if (!gbActive) {
        AutoQaProgressTime = now;
        return;
    }
    if (now - AutoQaProgressTime > AutoQaTimeout) {
        if (AutoQaLevel >= 0 && AutoQaLevel <= AutoQaLastLevel)
            AutoQaResults[AutoQaLevel] = 3;
        FinishAutoQa("AUTO stopped: timeout");
        return;
    }
    if (MyPlayer->_pLvlChanging || !CameraReady || !FirstPersonEnabled() || Modal()) return;
    if (currlevel < 0 || currlevel > AutoQaLastLevel || setlevel) {
        FinishAutoQa("AUTO stopped: unexpected level");
        return;
    }
    MyPlayer->_pInvincible = true;
    // Do not sample Tristram or intervening levels for a single-level run.
    // The isolated save has already been initialized before this request.
    if (AutoQaRequestedLevel >= 0) {
        if (currlevel != AutoQaRequestedLevel) return;
        AutoQaRequestedLevel = -1;
    }
    if (AutoQaLevel < 0 && AutoQaSelectedLevel > 0 && currlevel == 0) {
        AutoQaRequestLevel(AutoQaSelectedLevel, now);
        return;
    }
    if (AutoQaSelectedLevel >= 0 && currlevel != AutoQaSelectedLevel) {
        FinishAutoQa("AUTO stopped: unexpected target level");
        return;
    }
    if (AutoQaLevel != currlevel) {
        AutoQaLevel = currlevel;
        AutoQaView = 0;
        AutoQaPoint = 0;
        AutoQaWorst = 0;
        AutoQaPending = false;
        // Test the camera independently of player occupancy and native pathfinding.
        // Use native walkable nonempty map tiles, not actor occupancy.
        AutoQaRefining = AutoQaPointIssue = false;
        AutoQaIssues.clear();
        AutoQaPoints = BuildQaGrid(MAXDUNX, MAXDUNY, AutoQaBaseSpacing(), AutoQaWalkable);
        try { AddAutoVkPanelTargets(); } catch(const std::exception &error) {
            AutoQaLog(std::string("Panel target scan failed: ")+error.what());
        } catch(...) { AutoQaLog("Panel target scan failed: unknown"); }
        if (AutoQaPoints.empty()) {
            AutoQaResults[AutoQaLevel] = 3;
            FinishAutoQa("AUTO stopped: no valid grid points");
            return;
        }
        AutoQaLog("END level arrival L" + std::to_string(AutoQaLevel));
        AutoQaLog("L" + std::to_string(AutoQaLevel) + " points=" + std::to_string(AutoQaPoints.size())
            + " samples=" + std::to_string(AutoQaPoints.size() * AutoQaViews()));
        AutoQaProgressTime = now;
        AutoQaNextAt = now + AutoQaDwell;
    }
    if (AutoQaPending) {
        if (CaptureNextFrame || CapturingScene || (AutoQaGpu&&(!AutoQaGpuAttempted||!AutoQaShotName.empty()))) return;
        if (!CaptureFailed && (!LastScene || LastScene->sequence <= AutoQaBeforeSequence)) return;
        // A fresh sequence alone is insufficient: verify the snapshot was
        // produced at the requested camera pose before crediting a sample.
        const bool poseMismatch = !CaptureFailed
            && (std::abs(LastScene->view.camera.x - AutoQaCamera.x) > 0.001
                || std::abs(LastScene->view.camera.y - AutoQaCamera.y) > 0.001
                || std::abs(std::remainder(LastScene->view.yaw - AutoQaYaw, 2 * Pi)) > 0.001);
        const int capResult = CaptureFailed || poseMismatch ? 3 : LastScene->Complete() ? 1 : 2;
        const int result=AutoQaGpu&&capResult==1&&!VkWorldPreview.passed?3:capResult;
        AutoQaWorst = std::max(AutoQaWorst, result);
        std::string line = "L" + std::to_string(AutoQaLevel)
            + " X" + std::to_string(Tile(AutoQaCamera.x)) + " Y" + std::to_string(Tile(AutoQaCamera.y))
            + " V" + std::to_string(AutoQaView + 1);
        if (poseMismatch) {
            line += " ERR camera pose mismatch";
        } else if (CaptureFailed) {
            line += " " + std::string(CaptureError.data());
        } else {
            const auto &scene = *LastScene;
            line += std::string(result==3?" ERR":result==1?" OK":" PARTIAL")
                + " M=" + std::to_string(scene.materials.Images().size())
                + " T=" + std::to_string(scene.triangles.size())
                + " B=" + std::to_string(scene.billboards.size())
                + " P=" + std::to_string(scene.panels.size())
                + " Missing=" + std::to_string(scene.missingTerrainMaterials + scene.missingPanelMaterials + scene.invalidTiles)
                + " MeshSkipped=" + std::to_string(scene.invalidMeshTriangles)
                + " TerrainMissing=" + std::to_string(scene.missingTerrainMaterials)
                + " PanelMissing=" + std::to_string(scene.missingPanelMaterials)
                + " InvalidTiles=" + std::to_string(scene.invalidTiles);
        }
        if(AutoQaGpu)line+=std::string(capResult!=1?" VK=SKIP":VkWorldPreview.passed?" VK=OK ":" VK=ERR ")
            +(capResult==1?VkWorldPreview.detail:std::string());
        line += AutoQaRefining ? " pass=REFINE" : AutoQaAdaptive ? " pass=COARSE" : " pass=MANUAL";
        AutoQaLog(line);
        if (AutoQaAdaptive && !AutoQaRefining && result != 1 && !AutoQaPointIssue) {
            AutoQaIssues.push_back(AutoQaCamera);
            AutoQaPointIssue = true;
        }
        ++AutoQaSampleCounts[result];
        if (result != 1 && AutoQaFirstIssue[AutoQaLevel].empty())
            AutoQaFirstIssue[AutoQaLevel] = line;
        ++AutoQaSamples;
        if(AutoQaGpu&&capResult==1&&!VkWorldPreview.passed
            &&((VkWorldPreview.detail=="Vulkan depth witness mismatch"
                ||VkWorldPreview.detail=="Vulkan indexed material witness mismatch"
                ||VkWorldPreview.detail=="Vulkan sprite material witness mismatch")
                ||VkWorldPreview.detail=="No non-CPU Vulkan graphics device"
                ||VkWorldPreview.detail=="Vulkan world probe not built")) {
            AutoQaResults[AutoQaLevel]=3;
            FinishAutoQa("AUTO stopped: Vulkan capability/depth failure");
            return;
        }
        if (++AutoQaView >= AutoQaViews()) {
            AutoQaView = 0;
            AutoQaPointIssue = false;
            ++AutoQaPoint;
        }
        AutoQaPending = false;
        AutoQaProgressTime = now;
        // No artificial dwell between samples: wait only for a new render.
        AutoQaNextAt = now;
        RedrawViewport();
        return;
    }
    if (static_cast<int32_t>(now - AutoQaNextAt) < 0) return;
    if (AutoQaPoint >= AutoQaPoints.size()) {
        if (AutoQaAdaptive && !AutoQaRefining && !AutoQaIssues.empty()) {
            auto refinement = BuildQaRefinement(MAXDUNX, MAXDUNY, AutoQaIssues,
                AutoQaRefineRadius, AutoQaGpu?16:AutoQaRefineLimit, AutoQaWalkable);
            AutoQaRefining = true;
            AutoQaLog("L" + std::to_string(AutoQaLevel) + " refinement points="
                + std::to_string(refinement.points.size()) + " issue centers="
                + std::to_string(AutoQaIssues.size()) + " truncated="
                + std::to_string(refinement.truncated));
            if (!refinement.points.empty()) {
                AutoQaPoints.swap(refinement.points);
                AutoQaPoint = 0;
                AutoQaView = 0;
                AutoQaProgressTime = now;
                return;
            }
        }
        AutoQaResults[AutoQaLevel] = AutoQaWorst;
        AutoQaLog("L" + std::to_string(AutoQaLevel) + " complete: "
            + std::string(1, "-OPE"[AutoQaWorst]));
        if (QaReachedLastLevel(AutoQaLevel, AutoQaSelectedLevel, AutoQaLastLevel)) {
            FinishAutoQa("AUTO complete");
            return;
        }
        AutoQaRequestLevel(AutoQaLevel + 1, now);
        return;
    }
    AutoQaCamera = AutoQaPoints[AutoQaPoint];
    AutoQaYaw = QaHeading(AutoQaView, AutoQaViews());
    AutoQaBeforeSequence = SceneSequence;
    AutoQaPending = true;
    AutoQaGpuAttempted=false;
    AutoQaLog("BEGIN CAP L" + std::to_string(AutoQaLevel)
        + " X" + std::to_string(Tile(AutoQaCamera.x)) + " Y" + std::to_string(Tile(AutoQaCamera.y))
        + " V" + std::to_string(AutoQaView + 1)
        + (AutoQaRefining ? " pass=REFINE" : AutoQaAdaptive ? " pass=COARSE" : " pass=MANUAL"));
    FirstPersonRequestSceneCapture(false);
    RedrawViewport();
}

// The same predicate is used for painting and hit-testing. If the device
// cannot fit the strip above the pad, do not install invisible hitboxes.
bool DiagnosticStripVisible(int width,int height,int endX=ShotX+ShotW)
{
    if(AutoQaSession || QaSandboxMenuOpen || (AutoQaArmed && SDL_GetTicks()-AutoQaArmTime<=5000)
        || width/2<endX || height<DiagnosticY+ToggleH
        || WorldHeight()<DiagnosticY+ToggleH)return false;
    const auto &pad=VirtualGamepadState;
    const auto overlaps=[endX](const Circle &circle) {
        return circle.radius>0 && circle.position.x+circle.radius>=VkProbeX
            && circle.position.x-circle.radius<endX
            && circle.position.y+circle.radius>=DiagnosticY
            && circle.position.y-circle.radius<DiagnosticY+ToggleH+4;
    };
    return !overlaps(pad.directionPad.area)&&!overlaps(pad.healthButton.area)
        &&!overlaps(pad.manaButton.area)&&!overlaps(pad.standButton.area)
        &&!overlaps(pad.primaryActionButton.area)&&!overlaps(pad.secondaryActionButton.area)
        &&!overlaps(pad.spellActionButton.area)&&!overlaps(pad.cancelButton.area);
}

// Old isolated QA sessions retain their dedicated controls while running.
// Ordinary gameplay exposes only one compact menu; no hidden legacy hitboxes.
bool CompactLegacyControls()
{
    return AutoQaSession||GeometryLabRunning||GeometryLabPending
        ||(AutoQaArmed&&SDL_GetTicks()-AutoQaArmTime<=5000);
}
Rectangle CompactTopRect(int width,int slot)
{
    const int w=std::min(104,(width-16)/5);
    return {{8+slot*w,ToggleY},{w,ToggleH}};
}
Rectangle CompactDevRect(int width,int slot)
{
    const int w=std::min(480,width-16)/4;
    return {{8+(slot%4)*w,72+(slot/4)*30},{w,30}};
}
constexpr int CompactDevSlots=16;
void CompactSwitchView(bool legacy)
{
    if(ActorWorkshopMode||NativeBenchActive()||NativeBenchPending||GeometryLabRunning||GeometryLabPending||AutoQaSession)return;
    if(legacy)FirstPersonToggleLegacyView();else FirstPersonToggleView();
    QaSandboxMenuOpen=false;GeometryLabMenu=false;QaMode=false;CursorReleased=false;
    ArchitectureMapFingerActive=false;CompactDevOpen=false;
    if(Enabled&&ArchitectureBlankActive()&&ArchitectureEditorOpen&&ArchitecturePinValid) {
        ArchitectureBlankCamera=ClampArchitecturePoint(ArchitecturePin-Forward(Yaw)*4.,MAXDUNX,MAXDUNY);
        ArchitectureBlankCameraReady=true;
        const auto aim=ArchitecturePin-ArchitectureBlankCamera;
        Yaw=std::atan2(aim.y,aim.x);Pitch=0;
    }
    RedrawEverything();
}
// The editor operates on its own unit cube. Its local recipe is the only
// editable persistent source; the OBJ is an optional derived preview.
std::string ActorWorkshopPath(const WorkshopSeed &seed,std::string_view suffix)
{
    std::string root=paths::ConfigPath();
    if(root.empty())return {};
    if(root.back()!='/'&&root.back()!='\\')root+='/';
    return root+(seed.masks.empty()?"actor-workshop-calibration-v1":"actor-workshop-"+seed.id)+std::string(suffix);
}
// Each action has an outcome, elapsed wall time and numeric state in the
// existing passive report. Counters survive its bounded event ring.
struct WorkshopTrace {
    WorkshopAction action;
    std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
    WorkshopOutcome outcome=WorkshopOutcome::Rejected;
    std::string reason="uncompleted";
    uint64_t bytes=0;
    unsigned attemptedProfile=0;
    explicit WorkshopTrace(WorkshopAction a,unsigned p=0):action(a),attemptedProfile(p){}
    void Set(WorkshopOutcome result,std::string why,uint64_t size=0){
        outcome=result;reason=std::move(why);bytes=size;
    }
    void Ok(std::string why="ok",uint64_t size=0){Set(WorkshopOutcome::Ok,std::move(why),size);}
    void Deferred(std::string why){Set(WorkshopOutcome::Deferred,std::move(why));}
    void Reject(std::string why){Set(WorkshopOutcome::Rejected,std::move(why));}
    ~WorkshopTrace(){
        const auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();
        WorkshopMeasurement m{action,outcome,uint64_t(std::max<int64_t>(0,us)),bytes,
            ActorWorkshopHull.cells,ActorWorkshopHull.faces.size(),
            ActorWorkshopHistory?ActorWorkshopHistory->Count():0,
            attemptedProfile?attemptedProfile:unsigned(ActorWorkshopHistory?ActorWorkshopHistory->Volume().Resolution():0)};
        PassiveDiagnostics.workshop.Add(m);
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,std::string("ACTOR_WORKSHOP action=")+WorkshopActionNames[unsigned(action)]
            +" outcome="+WorkshopOutcomeNames[unsigned(outcome)]+" reason="+reason
            +" us="+std::to_string(m.elapsedUs)+" profile="+std::to_string(m.resolution)
            +" cells="+std::to_string(m.cells)+" faces="+std::to_string(m.faces)
            +" strokes="+std::to_string(m.strokes)+" bytes="+std::to_string(bytes)
            +" dirty="+std::to_string(ActorWorkshopDirty));
    }
};
void WorkshopStatus(std::string message)
{
    ActorWorkshopStatus=std::move(message);
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"ACTOR WORKSHOP "+ActorWorkshopStatus);
    RedrawEverything();
}
void WorkshopSetColors(const WorkshopSeed &seed,bool force=false)
{
    if(!force&&ActorWorkshopTextureSeed==seed.id)return;
    WorkshopTrace trace(WorkshopAction::Texture);
    ActorWorkshopTextureSeed=seed.id;ActorWorkshopTexture.reset();
    for(const auto &entry:ActorWorkshopCatalog)if(entry.seed.id==seed.id&&entry.colors){
        WorkshopPalette palette{};
        for(unsigned i=0;i<palette.size();++i)palette[i]={logical_palette[i].r,logical_palette[i].g,logical_palette[i].b};
        ActorWorkshopTexture=WorkshopBakeIndexed(*entry.colors,palette);
        trace.Ok("directional_projection",entry.colors->size());return;
    }
    trace.Deferred("no_color_input_fallback");
}
bool WorkshopCommit(WorkshopHistory candidate,const char *label,bool dirty)
{
    WorkshopTrace trace(WorkshopAction::Mesh,unsigned(candidate.Volume().Resolution()));
    auto mesh=WorkshopMesh(candidate.Volume());
    if(!mesh){trace.Reject("mesh_limit_or_invalid");WorkshopStatus("MESH LIMIT");return false;}
    ActorWorkshopHistory=std::move(candidate);ActorWorkshopHull=std::move(*mesh);
    WorkshopSetColors(ActorWorkshopHistory->Seed());
    ActorWorkshopDirty=dirty;
    LastScene.reset();InvalidateVulkanDirectScene();
    trace.Ok();WorkshopStatus(label);return true;
}
void WorkshopApply()
{
    WorkshopTrace trace(WorkshopAction::Edit);
    if(!ActorWorkshopHistory){trace.Reject("no_history");return;}
    const auto camera=ArchitectureBlankCamera;
    const auto direction=Forward(Yaw);
    const auto hit=WorkshopPick(ActorWorkshopHistory->Volume(),
        {(camera.x-ActorWorkshopRoot.x)/2.+.5,(camera.y-ActorWorkshopRoot.y)/2.+.5,ViewEyeHeight()/2.5},
        {direction.x/2.,direction.y/2.,Pitch/2.5});
    if(!hit){trace.Reject("ray_miss");WorkshopStatus("AIM AT MODEL");return;}
    WorkshopHistory candidate=*ActorWorkshopHistory;
    if(!candidate.Edit({ActorWorkshopTool,*hit,WorkshopRadius[ActorWorkshopSize],WorkshopStrength[ActorWorkshopStrength]})){
        trace.Reject("stroke_limit");WorkshopStatus("STROKE LIMIT");return;
    }
    if(WorkshopCommit(std::move(candidate),"EDIT OK",true))
        trace.Ok("tool_"+std::to_string(unsigned(ActorWorkshopTool))+"_radius_"+std::to_string(WorkshopRadius[ActorWorkshopSize])+"_strength_"+std::to_string(WorkshopStrength[ActorWorkshopStrength]));
    else trace.Reject("mesh_limit");
}
void WorkshopSave()
{
    WorkshopTrace trace(WorkshopAction::Save);
    if(!ActorWorkshopHistory){trace.Reject("no_history");return;}
    const auto recipe=EncodeWorkshopRecipe(ActorWorkshopHistory->Recipe(),ActorWorkshopHistory->Seed());
    const auto path=ActorWorkshopPath(ActorWorkshopHistory->Seed(),".recipe");
    if(path.empty()||!recipe||!WriteDiagnosticReportAtomically(path,[&](std::ostream &out){out<<*recipe;})){
        trace.Reject("recipe_write");WorkshopStatus("SAVE ERROR");return;
    }
    ActorWorkshopDirty=false;
    const auto obj=ActorWorkshopPath(ActorWorkshopHistory->Seed(),".obj");
    // Save derived mesh locally, not in the distributed recipe or native save.
    const bool saved=WriteDiagnosticReportAtomically(obj,[&](std::ostream &out){
        out.imbue(std::locale::classic());
        out<<"# Local derived Actor Workshop preview\n";
        size_t first=1;
        for(const auto &face:ActorWorkshopHull.faces){
            for(const auto &v:face.vertices)out<<"v "<<v[0]<<' '<<v[1]<<' '<<v[2]<<'\n';
            out<<"f "<<first<<' '<<first+1<<' '<<first+2<<' '<<first+3<<'\n';
            first+=4;
        }
    });
    trace.Set(saved?WorkshopOutcome::Ok:WorkshopOutcome::Partial,saved?"recipe_obj_saved":"obj_write_failed",recipe->size());
    WorkshopStatus(saved?"SAVED RECIPE + OBJ":"RECIPE OK OBJ ERR");
}
// Bounded read distinguishes missing/unreadable content and input limit.
std::optional<std::string> WorkshopReadRecipe(const std::string &path,std::string &error)
{
    if(path.empty()){error="config_error";return std::nullopt;}
    std::ifstream in(path,std::ios::binary);
    if(!in){error=FileExists(path)?"read_failed":"missing_recipe";return std::nullopt;}
    std::string bytes(WorkshopMaxRecipeBytes+1,'\0');
    in.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
    bytes.resize(static_cast<size_t>(in.gcount()));
    if(in.bad()||bytes.size()>WorkshopMaxRecipeBytes){error="recipe_limit_or_io";return std::nullopt;}
    return bytes;
}
void WorkshopLoad()
{
    WorkshopTrace trace(WorkshopAction::Load);
    if(!ActorWorkshopHistory){trace.Reject("no_history");return;}
    std::string error;
    const auto bytes=WorkshopReadRecipe(ActorWorkshopPath(ActorWorkshopHistory->Seed(),".recipe"),error);
    if(!bytes){trace.Reject(error);WorkshopStatus(error=="missing_recipe"?"NO RECIPE":"LOAD ERROR");return;}
    const auto recipe=DecodeWorkshopRecipe(*bytes,ActorWorkshopHistory->Seed());
    WorkshopHistory candidate(ActorWorkshopHistory->Volume().Resolution(),ActorWorkshopHistory->Seed());
    if(!recipe||!candidate.Load(*recipe)){trace.Reject("invalid_or_wrong_seed");WorkshopStatus("INVALID RECIPE");return;}
    if(WorkshopCommit(std::move(candidate),"REPLAY OK",false))trace.Ok("replay",bytes->size());
    else trace.Reject("mesh_limit");
}
void WorkshopRefreshCatalog()
{
    WorkshopTrace trace(WorkshopAction::Catalog);
    std::string selected;
    if(ActorWorkshopSelected<ActorWorkshopCatalog.size())selected=ActorWorkshopCatalog[ActorWorkshopSelected].seed.id;
    ActorWorkshopCatalog={{"Calibration",WorkshopSeed{}},{"Original Capsule",WorkshopTestSeed()}};
    const auto folder=CustomModelSourceDirectory();
    std::error_code ec;
    std::vector<fs::path> paths;
    size_t visited=0;
    if(!folder.empty())for(fs::directory_iterator it(folder,ec),end;!ec&&it!=end&&visited<256;it.increment(ec)){
        ++visited;
        if(it->path().extension()==".awactor"&&it->is_regular_file(ec)&&!it->is_symlink(ec))paths.push_back(it->path());
    }
    std::sort(paths.begin(),paths.end());
    unsigned rejected=0,duplicates=0,limited=0,colorAccepted=0,colorRejected=0;
    uint64_t readBytes=0;
    for(const auto &path:paths){
        if(ActorWorkshopCatalog.size()>=34){++limited;continue;}
        std::ifstream in(path,std::ios::binary);
        if(!in){++rejected;continue;}
        std::string bytes(WorkshopInputMaxBytes+1,'\0');
        in.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));bytes.resize(size_t(in.gcount()));
        readBytes+=bytes.size();
        auto seed=in.bad()?std::optional<WorkshopSeed>{}:DecodeWorkshopInput(bytes);
        if(!seed){++rejected;continue;}
        if(std::any_of(ActorWorkshopCatalog.begin(),ActorWorkshopCatalog.end(),[&](const auto &entry){return entry.seed.id==seed->id;})){++duplicates;continue;}
        auto colorPath=path;colorPath+=".awcolor";
        std::optional<WorkshopColorViews> colors;
        std::error_code colorError;
        if(fs::is_regular_file(colorPath,colorError)&&!fs::is_symlink(colorPath,colorError)){
            std::ifstream colorIn(colorPath,std::ios::binary);
            if(colorIn){
                std::string pixels(WorkshopColorBytes+10,'\0');
                colorIn.read(pixels.data(),static_cast<std::streamsize>(pixels.size()));pixels.resize(size_t(colorIn.gcount()));
                if(!colorIn.bad())colors=WorkshopDecodeColors(pixels,*seed);
            }
            if(colors)++colorAccepted;else ++colorRejected;
        }
        ActorWorkshopCatalog.push_back({ModelDisplayName(path).substr(0,24),std::move(*seed),std::move(colors)});
    }
    ActorWorkshopSelected=0;
    for(size_t i=0;i<ActorWorkshopCatalog.size();++i)if(ActorWorkshopCatalog[i].seed.id==selected)ActorWorkshopSelected=i;
    const std::string detail="entries_"+std::to_string(ActorWorkshopCatalog.size())+"_rejected_"+std::to_string(rejected)
        +"_duplicates_"+std::to_string(duplicates)+"_limited_"+std::to_string(limited)+"_visited_"+std::to_string(visited)+"_colors_"+std::to_string(colorAccepted)+"_color_bad_"+std::to_string(colorRejected)
        +(ec?"_scan_error":"")+(visited==256?"_scan_cap":"");
    trace.Set(rejected||limited||colorRejected||ec||visited==256?WorkshopOutcome::Partial:WorkshopOutcome::Ok,detail,readBytes);
    WorkshopStatus("CATALOG "+std::to_string(ActorWorkshopCatalog.size())+" BAD "+std::to_string(rejected));
}
struct WorkshopQueuedJob {
    WorkshopSeed seed;
    WorkshopRecipe recipe;
    bool apply=false,fresh=false;
};
std::vector<WorkshopQueuedJob> WorkshopJobs;
std::future<WorkshopJobResult> WorkshopWorker;
bool WorkshopWorkerApply=false,WorkshopWorkerFresh=false,WorkshopWorkerCancelled=false;
int WorkshopQueueProfile=0;
uint32_t WorkshopNextPressureCheck=0;
bool WorkshopPressurePaused=false;
bool WorkshopBusy(){return WorkshopWorker.valid()||!WorkshopJobs.empty();}
void WorkshopCancelQueue()
{
    const bool running=WorkshopBusy();
    WorkshopJobs.clear();WorkshopWorkerCancelled=true;
    WorkshopPressurePaused=false;
    if(running) {
        WorkshopTrace trace(WorkshopAction::Generate);trace.Deferred("queue_cancel_requested");
        if(ActorWorkshopMode)WorkshopStatus("QUEUE CANCELLED");
    }
}
void WorkshopPollQueue()
{
    if(!ActorWorkshopMode&&WorkshopBusy()&&!WorkshopWorkerCancelled)WorkshopCancelQueue();
    if(WorkshopWorker.valid()){
        if(WorkshopWorker.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;
        WorkshopJobResult result;
        try {result=WorkshopWorker.get();}catch(const std::exception &){result.reason="worker_exception";}
        const bool ok=result.history.has_value()&&result.mesh.has_value();
        const bool cancelled=WorkshopWorkerCancelled||!ActorWorkshopMode;
        WorkshopMeasurement m{WorkshopWorkerFresh?WorkshopAction::NewBase:WorkshopAction::Generate,
            cancelled?WorkshopOutcome::Deferred:ok?WorkshopOutcome::Ok:WorkshopOutcome::Rejected,
            result.elapsedUs,result.cacheBytes,result.mesh?result.mesh->cells:0,result.mesh?result.mesh->faces.size():0,
            result.history?result.history->Count():0,unsigned(std::max(0,result.resolution))};
        PassiveDiagnostics.workshop.Add(m);
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"ACTOR_WORKSHOP worker result="+result.reason+" cache="+result.cache
            +" profile="+std::to_string(result.resolution)+" us="+std::to_string(result.elapsedUs)
            +" cells="+std::to_string(m.cells)+" faces="+std::to_string(m.faces)+" strokes="+std::to_string(m.strokes)
            +" cache_bytes="+std::to_string(result.cacheBytes)+" bench32_ms="+std::to_string(result.bench32Ms)
            +" bench64_ms="+std::to_string(result.bench64Ms)+" cancelled="+std::to_string(cancelled));
        if(!cancelled&&ok){
            if(WorkshopQueueProfile==0)WorkshopQueueProfile=result.resolution; // one benchmark per queue
            if(WorkshopWorkerApply){
                ActorWorkshopHistory=std::move(result.history);ActorWorkshopHull=std::move(*result.mesh);
                WorkshopSetColors(ActorWorkshopHistory->Seed(),true);
                ActorWorkshopDirty=WorkshopWorkerFresh;ActorWorkshopCatalogOpen=false;
                LastScene.reset();InvalidateVulkanDirectScene();
                WorkshopStatus(WorkshopWorkerFresh?"NEW BASE":"GENERATE OK");
            }else WorkshopStatus("CACHED "+std::to_string(WorkshopJobs.size())+" LEFT");
        }else if(!cancelled)WorkshopStatus("GENERATION ERROR");
    }
    if(WorkshopJobs.empty()||!ActorWorkshopMode)return;
    const auto now=SDL_GetTicks();
    if(WorkshopPressurePaused&&static_cast<int32_t>(now-WorkshopNextPressureCheck)<0)return;
    ReadGeometryLabPressure();
    const int pressure=GeometryLabThermal;
    if(pressure>=4){
        if(!WorkshopPressurePaused) {
            WorkshopTrace trace(WorkshopAction::Generate);trace.Deferred("device_pressure_"+std::to_string(pressure));
            WorkshopStatus("QUEUE PAUSED PRESSURE");
        }
        WorkshopPressurePaused=true;WorkshopNextPressureCheck=now+1000;return;
    }
    WorkshopPressurePaused=false;
    auto job=std::move(WorkshopJobs.front());WorkshopJobs.erase(WorkshopJobs.begin());
    WorkshopWorkerApply=job.apply;WorkshopWorkerFresh=job.fresh;WorkshopWorkerCancelled=false;
    const auto root=paths::ConfigPath();
    const auto folder=root.empty()?fs::path{}:fs::path(root)/"actor-workshop-preview-cache";
    const int profile=pressure>=3?32:WorkshopQueueProfile;
    try{
        WorkshopWorker=std::async(std::launch::async,[job=std::move(job),profile,pressure,folder]() mutable {
            return WorkshopRunJob(std::move(job.seed),std::move(job.recipe),profile,pressure,folder);
        });
    }catch(const std::exception &){WorkshopTrace trace(WorkshopAction::Generate);trace.Reject("worker_start");WorkshopStatus("WORKER ERROR");}
}
void WorkshopGenerate(bool fresh)
{
    WorkshopTrace trace(fresh?WorkshopAction::NewBase:WorkshopAction::Generate,unsigned(ActorWorkshopProfile));
    if(WorkshopBusy()){trace.Deferred("queue_busy");return;}
    if(ActorWorkshopSelected>=ActorWorkshopCatalog.size()){trace.Reject("no_selection");return;}
    if(ActorWorkshopDirty&&ActorWorkshopStatus!=(fresh?"NEW AGAIN":"GENERATE AGAIN")){
        trace.Deferred("confirm_discard");WorkshopStatus(fresh?"NEW AGAIN":"GENERATE AGAIN");return;
    }
    const auto &seed=ActorWorkshopCatalog[ActorWorkshopSelected].seed;
    WorkshopRecipe recipe;
    uint64_t bytesRead=0;
    if(!fresh){
        std::string error;
        const auto bytes=WorkshopReadRecipe(ActorWorkshopPath(seed,".recipe"),error);
        if(bytes){
            bytesRead=bytes->size();auto decoded=DecodeWorkshopRecipe(*bytes,seed);
            if(!decoded){trace.Reject("invalid_or_wrong_seed");WorkshopStatus("INVALID RECIPE");return;}
            recipe=std::move(*decoded);
        }else if(error!="missing_recipe"){trace.Reject(error);WorkshopStatus("LOAD ERROR");return;}
    }
    WorkshopQueueProfile=ActorWorkshopProfile;WorkshopJobs.push_back({seed,std::move(recipe),true,fresh});
    trace.Set(WorkshopOutcome::Deferred,"queued",bytesRead);WorkshopStatus("GENERATING");
    WorkshopPollQueue();
}
void WorkshopGenerateAll()
{
    WorkshopTrace trace(WorkshopAction::Generate,unsigned(ActorWorkshopProfile));
    if(WorkshopBusy()){trace.Deferred("queue_busy");return;}
    unsigned rejected=0;
    for(const auto &entry:ActorWorkshopCatalog){
        std::string error;WorkshopRecipe recipe;
        const auto bytes=WorkshopReadRecipe(ActorWorkshopPath(entry.seed,".recipe"),error);
        if(bytes){
            auto decoded=DecodeWorkshopRecipe(*bytes,entry.seed);
            if(!decoded){++rejected;continue;}
            recipe=std::move(*decoded);
        }else if(error!="missing_recipe"){++rejected;continue;}
        WorkshopJobs.push_back({entry.seed,std::move(recipe),false,false});
    }
    WorkshopQueueProfile=ActorWorkshopProfile;
    trace.Set(WorkshopOutcome::Deferred,"batch_queued_"+std::to_string(WorkshopJobs.size())+"_rejected_"+std::to_string(rejected));
    WorkshopStatus("QUEUE "+std::to_string(WorkshopJobs.size())+" BAD "+std::to_string(rejected));
    WorkshopPollQueue();
}
void WorkshopImportedRecipe()
{
    WorkshopTrace trace(WorkshopAction::ImportRecipe,unsigned(ActorWorkshopProfile));
    if(ActorWorkshopSelected>=ActorWorkshopCatalog.size()){trace.Reject("no_selection");return;}
    if(ActorWorkshopDirty&&ActorWorkshopStatus!="IMPORT AGAIN"){
        trace.Deferred("confirm_discard");WorkshopStatus("IMPORT AGAIN");return;
    }
    const auto &seed=ActorWorkshopCatalog[ActorWorkshopSelected].seed;
    const auto folder=CustomModelSourceDirectory();
    std::string error;
    const auto bytes=WorkshopReadRecipe(folder.empty()?std::string{}:(fs::path(folder)/"actor-import.recipe").string(),error);
    if(!bytes){trace.Reject(error);WorkshopStatus("NO IMPORT RECIPE");return;}
    const auto recipe=DecodeWorkshopRecipe(*bytes,seed);
    WorkshopHistory candidate(ActorWorkshopProfile?ActorWorkshopProfile:64,seed);
    if(!recipe||!candidate.Load(*recipe)){trace.Reject("invalid_or_wrong_seed");WorkshopStatus("WRONG OR BAD RECIPE");return;}
    if(!WorkshopCommit(std::move(candidate),"IMPORT REPLAY OK",true)){trace.Reject("mesh_limit");return;}
    // No implicit persistence: explicit SAVE RECIPE commits this local slot.
    ActorWorkshopCatalogOpen=false;trace.Ok("import_replay",bytes->size());
}
void WorkshopOpenPicker(bool recipe)
{
    WorkshopTrace trace(recipe?WorkshopAction::ImportRecipePicker:WorkshopAction::ImportPicker);
    bool called=false;
    GeometryLabActivity(recipe?"actorWorkshopImportRecipe":"actorWorkshopImportInputs","()V",[&](JNIEnv *env,jobject activity,jmethodID method){
        env->CallVoidMethod(activity,method);called=!env->ExceptionCheck();
    });
    if(called){trace.Deferred("await_android_result");WorkshopStatus("PICKER REQUESTED");}
    else {trace.Reject("jni_unavailable");WorkshopStatus("PICKER ERROR");}
}
void WorkshopExportRecipe()
{
    WorkshopTrace trace(WorkshopAction::ExportRecipe);
    if(!ActorWorkshopHistory){trace.Reject("no_history");return;}
    const auto recipe=EncodeWorkshopRecipe(ActorWorkshopHistory->Recipe(),ActorWorkshopHistory->Seed());
    if(!recipe){trace.Reject("invalid_recipe");WorkshopStatus("EXPORT ERROR");return;}
    bool called=false;
    GeometryLabActivity("actorWorkshopExportRecipe","(Ljava/lang/String;)V",[&](JNIEnv *env,jobject activity,jmethodID method){
        auto text=env->NewStringUTF(recipe->c_str());
        if(text&&!env->ExceptionCheck()){env->CallVoidMethod(activity,method,text);called=!env->ExceptionCheck();}
        if(text)env->DeleteLocalRef(text);
    });
    if(called){trace.Set(WorkshopOutcome::Deferred,"await_android_export",recipe->size());WorkshopStatus("EXPORT REQUESTED");}
    else {trace.Reject("jni_unavailable");WorkshopStatus("EXPORT ERROR");}
}
constexpr int WorkshopCatalogSlots=16;
// Native runtime preview uses the existing QA level/type table. It cannot
// silently load arbitrary monster types into the engine's fixed type slots.
struct NativeBenchTrace {
    WorkshopAction action;
    uint64_t start=SDL_GetTicks();
    WorkshopOutcome outcome=WorkshopOutcome::Rejected;
    const char *reason="uncompleted";
    ~NativeBenchTrace(){
        const auto us=uint64_t(SDL_GetTicks()-start)*1000;
        PassiveDiagnostics.workshop.Add({action,outcome,us,0,0,0,0,0});
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,std::string("ACTOR_BENCH action=")+WorkshopActionNames[unsigned(action)]
            +" outcome="+WorkshopOutcomeNames[unsigned(outcome)]+" reason="+reason
            +" us="+std::to_string(us)+" profile=native tracked="+std::to_string(NativeBenchActors.size())
            +" active="+std::to_string(ActiveMonsterCount)+" loaded_types="+std::to_string(LevelMonsterTypeCount)
            +" selected="+std::to_string(SandboxMonsterType(QaSandboxMonster))+" cells=0 faces=0 cache=none");
    }
    void Ok(const char *why="ok"){outcome=WorkshopOutcome::Ok;reason=why;}
    void Reject(const char *why){reason=why;QaSandboxMessage=why;if(ActorWorkshopMode)WorkshopStatus(why);}
    void Deferred(const char *why){outcome=WorkshopOutcome::Deferred;reason=why;}
};
void NativeBenchFocus(Point pos)
{
    const Vec2 target{pos.x+.5,pos.y+.5};
    ArchitectureBlankCamera=ClampArchitecturePoint(target-Forward(Yaw)*3.,MAXDUNX,MAXDUNY);
    ArchitectureBlankCameraReady=true;
    const auto aim=target-ArchitectureBlankCamera;
    Yaw=std::atan2(aim.y,aim.x);Pitch=0;
}
void NativeBenchEnter()
{
    NativeBenchTrace trace{WorkshopAction::NativeEnter};
    if(!FirstPersonEnabled()||gbIsMultiplayer||AutoQaSession||GeometryLabRunning||GeometryLabPending||WorkshopBusy()){
        trace.Reject("LIVE BENCH: FPS / SINGLE PLAYER");return;
    }
    if(ActorWorkshopMode&&ActorWorkshopDirty&&ActorWorkshopStatus!="LIVE BENCH AGAIN"){
        trace.Deferred("confirm_discard");WorkshopStatus("LIVE BENCH AGAIN");return;
    }
    if(!QaSandboxSession){
        if(leveltype!=DTYPE_TOWN){trace.Reject("START LIVE BENCH IN TOWN");return;}
        StartSandbox();
        if(!QaSandboxSession){trace.Reject("ISOLATION FAILED");return;}
    }
    if(!SandboxReady()){trace.Reject("STAND STILL IN LAB");return;}
    // Only after isolation succeeds discard the original/authorized sculpt preview.
    if(ActorWorkshopMode){
        ActorWorkshopMode=false;ActorWorkshopHull={};ActorWorkshopTexture.reset();ActorWorkshopHistory.reset();
        ActorWorkshopCatalogOpen=false;ActorWorkshopCatalog.clear();ActorWorkshopDirty=false;
        Yaw=ActorWorkshopOriginalYaw;Pitch=ActorWorkshopOriginalPitch;
    }
    ArchitectureBlankMode=false;ArchitectureEditorOpen=false;ArchitectureBlankCameraReady=false;
    QaSandboxMenuOpen=false;QaSandboxPause.Reset();QaSandboxGod=true;PauseMode=0;
    if(leveltype==DTYPE_TOWN){
        NativeBenchPending=true;CompactDevOpen=false;
        QaSandboxLevel=1;StartNewLvl(*MyPlayer,WM_DIABNEXTLVL,QaSandboxLevel);
        trace.Deferred("loading_native_level");return;
    }
    NativeBenchPending=false;NativeBenchMode=true;NativeBenchActors.clear();
    QaSandboxMonster=SandboxMonsterType(0);QaSandboxLevel=currlevel;
    NativeBenchFocus(MyPlayer->position.tile);
    CompactMenuOpen=true;CompactDevOpen=true;CompactHud=true;
    QaSandboxMessage="LIVE: SELECT / SPAWN";
    LastScene.reset();InvalidateVulkanDirectScene();trace.Ok();RedrawEverything();
}
void NativeBenchButton(int slot)
{
    const auto action=slot==0||slot==1?WorkshopAction::NativeSelect:slot==2?WorkshopAction::NativeSpawn:
        slot==3?WorkshopAction::NativeFocus:slot==4?WorkshopAction::NativeReport:slot==5?WorkshopAction::NativeShot:
        slot==6||slot==7?WorkshopAction::NativePlayback:slot>=8&&slot<=10?WorkshopAction::NativeLevel:WorkshopAction::NativeExit;
    NativeBenchTrace trace{action};
    if(!NativeBenchActive()){trace.Reject("BENCH NOT ACTIVE");return;}
    if(slot==0||slot==1){
        const size_t count=LevelMonsterTypeCount;
        if(!count||SandboxMonsterType(0)>=count){trace.Reject("NO LOADED MONSTERS");return;}
        if(slot==0){
            for(size_t n=1;n<=count;++n){
                const size_t i=(QaSandboxMonster+count-n)%count;
                if(LevelMonsterTypes[i].type!=MT_GOLEM){QaSandboxMonster=i;break;}
            }
        }else QaSandboxMonster=SandboxMonsterType(QaSandboxMonster+1);
        trace.Ok();QaSandboxMessage="SELECTED";
    }else if(slot==2){
        if(!SandboxReady()||!MyPlayer->isLevelOwnedByLocalClient()){trace.Reject("PLAYER BUSY");return;}
        const auto type=SandboxMonsterType(QaSandboxMonster);
        const auto point=SandboxSpawnPoint(false);
        if(type>=LevelMonsterTypeCount){trace.Reject("NO LOADED MONSTERS");return;}
        if(!point||ActiveMonsterCount>=MaxMonsters){trace.Reject("NO FREE SPAWN TILE");return;}
        if(NativeBenchActors.size()>=16){trace.Reject("16 SPAWNS: CHANGE LEVEL");return;}
        const size_t count=ActiveMonsterCount;
        const size_t id=ActiveMonsters[count];
        SpawnMonster(*point,MyPlayer->_pdir,type);
        if(ActiveMonsterCount<=count){trace.Reject("NATIVE SPAWN REJECTED");return;}
        NativeBenchActors.push_back({id,Monsters[id].rndItemSeed,type});
        NativeBenchFocus(*point);QaSandboxMessage="NATIVE SPAWN OK";trace.Ok();CompactDevOpen=false;
    }else if(slot==3){
        bool focused=false;
        for(auto it=NativeBenchActors.rbegin();it!=NativeBenchActors.rend();++it)
            if(NativeBenchContains(it->index)){NativeBenchFocus(Monsters[it->index].position.tile);focused=true;break;}
        if(!focused){trace.Reject("SPAWN FIRST");return;}
        trace.Ok();CompactDevOpen=false;
    }else if(slot==4){trace.Ok("report_queued");ExportPassiveReport();}
    else if(slot==5){trace.Ok("shot_queued");RequestInGameScreenshot();}
    else if(slot==6){QaSandboxPause.ToggleActors();trace.Ok(QaSandboxPause.mode==QaPauseMode::Actors?"frozen":"running");CompactDevOpen=false;}
    else if(slot==7){QaSandboxPause.StepActors();trace.Ok("one_native_tick");CompactDevOpen=false;}
    else if(slot==8||slot==10){
        const int max=SandboxLastLevel();
        QaSandboxLevel=slot==8?std::max(1,QaSandboxLevel-1):std::min(max,QaSandboxLevel+1);
        trace.Ok("level_selected");
    }else if(slot==9){
        if(!SandboxReady()||QaSandboxLevel==currlevel){trace.Reject("CHOOSE ANOTHER LEVEL");return;}
        QaSandboxPause.Reset();NativeBenchMode=false;NativeBenchActors.clear();NativeBenchPending=true;
        ArchitectureBlankCameraReady=false;CompactDevOpen=false;LastScene.reset();InvalidateVulkanDirectScene();
        StartNewLvl(*MyPlayer,WM_DIABNEXTLVL,QaSandboxLevel);trace.Deferred("loading_native_level");
    }else if(slot==11){CompactDevOpen=false;trace.Ok("hide_controls");}
    else if(slot==14){
        NativeBenchMode=false;NativeBenchPending=false;NativeBenchActors.clear();QaSandboxPause.Reset();
        ArchitectureBlankCameraReady=false;CompactDevOpen=false;LastScene.reset();InvalidateVulkanDirectScene();
        QaSandboxMessage="ISOLATED LAB: RESTART TO EXIT";trace.Ok("restore_native_view");
    }else {trace.Reject("UNUSED CONTROL");return;}
    RedrawEverything();
}

void WorkshopCatalogButton(int slot)
{
    if(ActorWorkshopCatalog.empty())WorkshopRefreshCatalog();
    if(WorkshopBusy()&&slot!=12&&slot!=14){WorkshopStatus("QUEUE BUSY - CANCEL OR WAIT");return;}
    switch(slot){
    case 0:case 1:{
        WorkshopTrace trace(WorkshopAction::Select);
        ActorWorkshopSelected=(ActorWorkshopSelected+ActorWorkshopCatalog.size()+(slot==0?-1:1))%ActorWorkshopCatalog.size();
        trace.Ok("index_"+std::to_string(ActorWorkshopSelected));WorkshopStatus("SELECTED");break;}
    case 2:WorkshopOpenPicker(false);break;
    case 3:WorkshopRefreshCatalog();break;
    case 4:WorkshopGenerate(false);break;
    case 5:WorkshopGenerate(true);break;
    case 6:
        if(ActorWorkshopHistory&&ActorWorkshopCatalog[ActorWorkshopSelected].seed.id==ActorWorkshopHistory->Seed().id)WorkshopSave();
        else {WorkshopTrace trace(WorkshopAction::Save);trace.Reject("selected_not_active");WorkshopStatus("GENERATE FIRST");}
        break;
    case 7:{WorkshopTrace trace(WorkshopAction::Back);ActorWorkshopCatalogOpen=false;trace.Ok();break;}
    case 8:{
        WorkshopTrace trace(WorkshopAction::Quality);
        ActorWorkshopProfile=ActorWorkshopProfile==0?32:ActorWorkshopProfile==32?64:ActorWorkshopProfile==64?128:0;
        trace.attemptedProfile=unsigned(ActorWorkshopProfile);trace.Ok("next_generate");WorkshopStatus(ActorWorkshopProfile?"QUALITY "+std::to_string(ActorWorkshopProfile):"QUALITY AUTO");break;}
    case 9:WorkshopOpenPicker(true);break;
    case 10:WorkshopImportedRecipe();break;
    case 11:
        if(ActorWorkshopHistory&&ActorWorkshopCatalog[ActorWorkshopSelected].seed.id==ActorWorkshopHistory->Seed().id)WorkshopExportRecipe();
        else {WorkshopTrace trace(WorkshopAction::ExportRecipe);trace.Reject("selected_not_active");WorkshopStatus("GENERATE FIRST");}
        break;
    case 12:{WorkshopTrace trace(WorkshopAction::Report);trace.Ok("queued");ExportPassiveReport();break;}
    case 13:WorkshopGenerateAll();break;
    case 14:WorkshopCancelQueue();break;
    case 15:NativeBenchEnter();break;
    default:break;
    }
    RedrawEverything();
}
void WorkshopButton(int slot)
{
    if(!ActorWorkshopHistory)return;
    if(ActorWorkshopCatalogOpen){WorkshopCatalogButton(slot);return;}
    switch(slot){
    case 0:{
        WorkshopTrace trace(WorkshopAction::Focus);
        ArchitectureBlankCamera=ActorWorkshopRoot-Forward(Yaw)*4.;
        ArchitectureBlankCameraReady=true;Pitch=0;CompactDevOpen=false;trace.Ok();RedrawEverything();break;}
    case 1:{WorkshopTrace trace(WorkshopAction::Tool);ActorWorkshopTool=static_cast<WorkshopOp>((unsigned(ActorWorkshopTool)+1)%3);trace.Ok("tool_"+std::to_string(unsigned(ActorWorkshopTool)));break;}
    case 2:{WorkshopTrace trace(WorkshopAction::Size);ActorWorkshopSize=(ActorWorkshopSize+1)%3;trace.Ok("radius_"+std::to_string(WorkshopRadius[ActorWorkshopSize]));break;}
    case 3:{WorkshopTrace trace(WorkshopAction::Strength);ActorWorkshopStrength=(ActorWorkshopStrength+1)%3;trace.Ok("strength_"+std::to_string(WorkshopStrength[ActorWorkshopStrength]));break;}
    case 4:{WorkshopTrace trace(WorkshopAction::Report);trace.Ok("queued");ExportPassiveReport();break;}
    case 5:{WorkshopTrace trace(WorkshopAction::Shot);trace.Ok("queued");RequestInGameScreenshot();break;}
    case 6:WorkshopApply();break;
    case 7:{
        WorkshopTrace trace(WorkshopAction::Undo);
        WorkshopHistory candidate=*ActorWorkshopHistory;
        if(!candidate.Undo()){trace.Reject("empty_history");WorkshopStatus("NOTHING TO UNDO");}
        else if(WorkshopCommit(std::move(candidate),"UNDO OK",true))trace.Ok();else trace.Reject("mesh_limit");
        break;}
    case 8:{
        WorkshopTrace trace(WorkshopAction::Redo);
        WorkshopHistory candidate=*ActorWorkshopHistory;
        if(!candidate.Redo()){trace.Reject("empty_redo");WorkshopStatus("NOTHING TO REDO");}
        else if(WorkshopCommit(std::move(candidate),"REDO OK",true))trace.Ok();else trace.Reject("mesh_limit");
        break;}
    case 9:WorkshopSave();break;
    case 10:
        if(ActorWorkshopDirty&&ActorWorkshopStatus!="LOAD AGAIN"){
            WorkshopTrace trace(WorkshopAction::Load);trace.Deferred("confirm_discard");WorkshopStatus("LOAD AGAIN");}
        else WorkshopLoad();
        break;
    case 11:{WorkshopTrace trace(WorkshopAction::Back);CompactDevOpen=false;trace.Ok();break;}
    case 12:{
        WorkshopTrace trace(WorkshopAction::Reset);
        if(ActorWorkshopDirty&&ActorWorkshopStatus!="RESET AGAIN"){trace.Deferred("confirm_discard");WorkshopStatus("RESET AGAIN");}
        else if(WorkshopCommit(WorkshopHistory(ActorWorkshopHistory->Volume().Resolution(),ActorWorkshopHistory->Seed()),"RESET OK",true))trace.Ok();
        else trace.Reject("mesh_limit");
        break;}
    case 13:
        ActorWorkshopCatalogOpen=true;WorkshopRefreshCatalog();break;
    case 14:{
        WorkshopTrace trace(WorkshopAction::Exit);
        if(ActorWorkshopDirty&&ActorWorkshopStatus!="EXIT AGAIN"){trace.Deferred("confirm_discard");WorkshopStatus("EXIT AGAIN");break;}
        ActorWorkshopMode=false;ActorWorkshopHull={};ActorWorkshopTexture.reset();ActorWorkshopHistory.reset();ActorWorkshopCatalogOpen=false;ActorWorkshopCatalog.clear();
        ArchitectureBlankCameraReady=false;Yaw=ActorWorkshopOriginalYaw;Pitch=ActorWorkshopOriginalPitch;
        CompactDevOpen=false;QaSandboxMenuOpen=false;ActorWorkshopDirty=false;
        LastScene.reset();InvalidateVulkanDirectScene();trace.Ok();WorkshopStatus("EXIT");break;}
    case 15:{
        WorkshopTrace trace(WorkshopAction::Grid);
        ActorWorkshopGrid=!ActorWorkshopGrid;LastScene.reset();InvalidateVulkanDirectScene();trace.Ok(ActorWorkshopGrid?"on":"off");break;}
    default:break;
    }
    // A different action disarms the discard-confirmation buttons.
    if(slot!=10&&slot!=12&&slot!=14&&(ActorWorkshopStatus=="LOAD AGAIN"||ActorWorkshopStatus=="RESET AGAIN"||ActorWorkshopStatus=="EXIT AGAIN"))
        ActorWorkshopStatus="EDIT READY";
    RedrawEverything();
}
bool HelysItemPickerAvailable()
{
    return MyPlayer!=nullptr&&leveltype==DTYPE_TOWN&&!gbIsMultiplayer&&!gbVanilla&&!QaSandboxSession&&!AutoQaSession&&!ArchitectureBlankActive()&&!ActorWorkshopMode&&!NativeBenchActive();
}
Rectangle HelysItemPickerRect(int width,int slot)
{
    const int w=std::min(480,width-16)/2;
    return {{8+(slot%2)*w,72+(slot/2)*30},{w,30}};
}
bool RecipePreviewAvailable()
{
    return HelysLegacyWorldUnlocked&&FirstPersonEnabled()&&MyPlayer!=nullptr&&leveltype==DTYPE_TOWN&&!gbIsMultiplayer&&!gbVanilla
        &&!QaSandboxSession&&!AutoQaSession&&!ArchitectureEditorOpen&&!ArchitectureBlankActive()
        &&!NativeBenchPending&&!GeometryLabRunning&&!GeometryLabPending;
}
bool RuntimeRecipeAvailable()
{
    return HelysLegacyWorldUnlocked&&(FirstPersonEnabled()||FirstPersonIsoWorldEnabled())&&MyPlayer!=nullptr&&leveltype==DTYPE_TOWN
        &&!gbIsMultiplayer&&!gbVanilla&&!QaSandboxSession&&!AutoQaSession&&!ArchitectureEditorOpen
        &&!ArchitectureBlankActive()&&!NativeBenchPending&&!GeometryLabRunning&&!GeometryLabPending;
}
void ToggleRuntimeRecipe()
{
    if(!RuntimeRecipeAvailable())return;
    RuntimeRecipeGenerator=!RuntimeRecipeGenerator;
    TerrainProps.clear();TerrainPropsReady=false;LastScene.reset();
    InvalidateVulkanDirectScene();
    BuildTerrainProps();RedrawEverything();
}
void FocusRecipePreview()
{
    ArchitectureBlankCamera=RecipePreviewRoot-Forward(Yaw)*4.;
    ArchitectureBlankCameraReady=true;Pitch=0;CameraReady=true;
}
void RebuildRecipePreview()
{
    RecipePreviewMesh=GenerateGeometryRecipe(RecipePreset(RecipePreviewPrimitive),RecipePreviewRoot,RecipePreviewMaterials);
    RecipePreviewCollision.Reset(MAXDUNX,MAXDUNY);
    RecipePreviewCollision.Add(RecipePreviewMesh,true);
    FocusRecipePreview();
    LastScene.reset();InvalidateVulkanDirectScene();
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"GEOMETRY RECIPE "+std::string(GeometryRecipeNames[unsigned(RecipePreviewPrimitive)])
        +" triangles="+std::to_string(RecipePreviewMesh.faces.size()));
    RedrawEverything();
}
void StartRecipePreview()
{
    if(!RecipePreviewAvailable())return;
    RecipePreviewYaw=Yaw;RecipePreviewPitch=Pitch;
    RecipePreviewRoot={MAXDUNX*.5,MAXDUNY*.5};
    RecipePreviewMaterials=RecipeCalibrationMaterials({PAL16_BLUE+7,PAL16_GRAY+10,PAL16_BEIGE+9,PAL16_BLUE+11,PAL16_ORANGE+7},PAL16_GRAY+4);
    RecipePreviewPrimitive=RecipePrimitive::Ring;RecipePreviewActive=true;
    RebuildRecipePreview();
}
void CompactDevButton(int slot)
{
    const bool threeD=FirstPersonEnabled();
    if(NativeBenchActive()){NativeBenchButton(slot);return;}
    if(ActorWorkshopMode){WorkshopButton(slot);return;}
    if(RecipePreviewActive){
        switch(slot){
        case 0:case 13:StopRecipePreview();break;
        case 1:case 2:RecipePreviewPrimitive=static_cast<RecipePrimitive>((unsigned(RecipePreviewPrimitive)+(slot==1?1:6))%GeometryRecipeNames.size());RebuildRecipePreview();break;
        case 3:FocusRecipePreview();RedrawEverything();break;
        case 4:ExportPassiveReport();break;
        case 5:RequestInGameScreenshot();break;
        case 11:CompactDevOpen=false;break;
        default:break;
        }
        RedrawEverything();return;
    }
    if(HelysItemPickerOpen) {
        if(!HelysItemPickerAvailable()){HelysItemPickerOpen=false;return;}
        const auto entries=HelysDevItems();
        const size_t last=entries.empty()?0:(entries.size()-1)/HelysItemsPerPage;
        if(slot==6){if(HelysItemPage>0)--HelysItemPage;}
        else if(slot==7){if(HelysItemPage<last)++HelysItemPage;}
        else if(slot==8){HelysItemPickerOpen=false;}
        else if(slot>=0&&slot<6){
            const auto idx=HelysItemPage*HelysItemsPerPage+slot;
            if(idx<entries.size()){
                const bool ok=GrantHelysDevItem(*MyPlayer,entries[idx]);
                HelysItemPickerStatus=ok?"Granted "+entries[idx].name:"Inventory full or unavailable";
                PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"HELYS ITEM PICKER unique="+std::to_string(entries[idx].uniqueIndex)+" ok="+std::to_string(ok));
            }
        }
        RedrawEverything();return;
    }
    switch(slot) {
    case 0:
        OpenArchitectureEditor();
        break;
    case 1:
        if(leveltype==DTYPE_TOWN&&!gbIsMultiplayer) {
            ToggleArchitectureCanvas();
            CompactDevOpen=false;
            if(ArchitectureBlankActive()&&ArchitectureEditorAvailable())OpenArchitectureEditor();
        }
        break;
    case 2:
        if(threeD) {
            TouchFovIndex=(TouchFovIndex+1)%TouchFovPresets.size();
            PlaneScale=PlaneScaleForFov(TouchFovPresets[TouchFovIndex]);
        }
        break;
    case 3:if(threeD)FirstPersonRequestSceneCapture(false);break;
    case 4:if(!gbIsMultiplayer)ExportPassiveReport();break;
    case 5:if(threeD||FirstPersonIsoWorldEnabled())RequestInGameScreenshot();break;
    case 6:
        if(threeD) {
            if(!VkWorldPreview.pixels.empty()){VkWorldPreview={};VkWorldLabel="VK WORLD";}
            else{VkWorldPending=true;VkWorldLabel="VK ...";}
        }
        break;
    case 7:
        if(threeD){const auto result=RunVulkanProbe();VkProbeLabel=result.passed?"VK OK":"VK ERR";VkProbeDetail=result.detail;}
        break;
    case 8:
        if((threeD||FirstPersonIsoWorldEnabled())&&!gbIsMultiplayer&&!AutoQaSession) {
            CompactDevOpen=false;QaSandboxMenuOpen=SandboxMenuFits(GetScreenWidth(),gnScreenHeight);
            if(!QaSandboxMenuOpen)QaMode=!QaMode;
            FirstPersonReleaseMouse();
        }
        break;
    case 9:
        if(threeD&&!gbIsMultiplayer&&!QaSandboxSession&&!ArchitectureBlankActive()) {
            CompactDevOpen=false;AutoQaArmed=true;AutoQaArmTime=SDL_GetTicks();
            AutoQaMessage="Set MODE / LEVEL; tap AUTO to start";
        }
        break;
    case 10:
        CompactHud=!CompactHud;
        if(CompactHud&&EffectiveDiagnosticsOverlay()==DiagnosticsOverlay::Off)
            GetOptions().Graphics.diagnosticsOverlay.SetValue(DiagnosticsOverlay::Minimal);
        break;
    case 11:CompactDevOpen=false;break;
    case 12:
        if(!ActorMakerEnabled){
            if(HelysItemPickerAvailable()){
                HelysItemPickerOpen=true;HelysItemPage=0;HelysItemPickerStatus="Select an item; tap to grant";
                RedrawEverything();
            }
            break;
        }
        ReliefMode=static_cast<ActorReliefMode>((unsigned(ReliefMode)+1)%4);
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"ACTOR RELIEF mode="+std::to_string(unsigned(ReliefMode)));
        RedrawEverything();break;
    case 13:
        if(!ActorMakerEnabled){StartRecipePreview();break;}
        ActorWarpEnabled=!ActorWarpEnabled;
        PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,ActorWarpEnabled?"ACTOR WARP ON":"ACTOR WARP OFF");
        RedrawEverything();break;
    case 14:{
        if(!ActorMakerEnabled){ToggleRuntimeRecipe();break;}
        WorkshopTrace trace(WorkshopAction::Enter,64);
        if(!threeD||leveltype!=DTYPE_TOWN||gbIsMultiplayer||QaSandboxSession||AutoQaSession||WorkshopBusy()||
            GeometryLabRunning||GeometryLabPending||ArchitectureBlankMode||ArchitectureEditorOpen){trace.Reject("context");break;}
        // Preview cache is not the future production gameplay cache. Start
        // a fresh canvas session only after its previous worker has drained.
        // Leave the previous session available until the next entry for QA.
        const auto previewRoot=paths::ConfigPath();
        if(!previewRoot.empty()){
            std::error_code previewError;
            fs::remove_all(fs::path(previewRoot)/"actor-workshop-preview-cache",previewError);
            PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,previewError?
                "ACTOR WORKSHOP preview cache reset error":"ACTOR WORKSHOP preview cache reset");
            if(previewError){trace.Reject("preview_cache_reset");WorkshopStatus("PREVIEW CACHE ERROR");break;}
        }
        ActorWorkshopTextureSeed.clear();ActorWorkshopProfile=0;ActorWorkshopHistory.emplace();ActorWorkshopCatalogOpen=false;ActorWorkshopSelected=0;ActorWorkshopCatalog.clear();
        if(!WorkshopCommit(*ActorWorkshopHistory,"ENTER 64",false)){ActorWorkshopHistory.reset();trace.Reject("mesh_limit");break;}
        trace.Ok();
        ActorWorkshopMode=true;ActorWorkshopGrid=false;
        ActorWorkshopTool=WorkshopOp::Carve;ActorWorkshopSize=1;ActorWorkshopStrength=2;
        ActorWorkshopOriginalYaw=Yaw;ActorWorkshopOriginalPitch=Pitch;
        ActorWorkshopRoot={MAXDUNX*.5,MAXDUNY*.5};
        ArchitectureBlankCamera=ActorWorkshopRoot-Forward(Yaw)*4.;
        ArchitectureBlankCameraReady=true;Pitch=0;
        CompactDevOpen=true;QaSandboxMenuOpen=false;LastScene.reset();InvalidateVulkanDirectScene();
        RedrawEverything();break;}
    case 15:NativeBenchEnter();break;
    default:break;
    }
}
bool HandleCompactTouch(Point point,SDL_FingerID id,uint32_t type)
{
    if(ArchitectureMapFingerActive&&id==ArchitectureMapFinger) {
        if(type==SDL_EVENT_FINGER_MOTION) {
            const auto v=CurrentArchitectureMap(GetScreenWidth());
            const int dx=point.x-ArchitectureMapStart.x,dy=point.y-ArchitectureMapStart.y;
            if(ArchitectureMapDragged||std::abs(dx)+std::abs(dy)>5) {
                ArchitectureMapDragged=true;
                ArchitectureMapCenter=ClampArchitecturePoint(ArchitectureMapDragOrigin-Vec2{dx/v.pixelsPerTile,dy/v.pixelsPerTile},MAXDUNX,MAXDUNY);
                RedrawEverything();
            }
        } else if(type==SDL_EVENT_FINGER_UP) {
            ArchitectureMapFingerActive=false;
            if(!ArchitectureMapDragged&&ArchitectureEditorOpen&&!FirstPersonEnabled()&&!Modal()&&ArchitectureMapRect(GetScreenWidth()).contains(point))
                ArchitectureMapTap(point);
            RedrawEverything();
        }
        return true;
    }
    if(type!=SDL_EVENT_FINGER_DOWN||Modal())return false;
    const auto hit=[&]{ToggleFinger=id;ToggleFingerActive=true;RedrawEverything();return true;};
    const int width=GetScreenWidth();
    if(CompactTopRect(width,0).contains(point)) {
        CompactMenuOpen=!CompactMenuOpen;
        if(!CompactMenuOpen){CompactDevOpen=false;QaSandboxMenuOpen=false;}
        return hit();
    }
    if(CompactMenuOpen)for(int slot=1;slot<5;++slot)if(CompactTopRect(width,slot).contains(point)) {
        if(slot==1)CompactSwitchView(false);
        else if(slot==2)CompactSwitchView(true);
        else if(slot==3)FirstPersonCycleRenderer();
        else{CompactDevOpen=!CompactDevOpen;QaSandboxMenuOpen=false;HelysItemPickerOpen=false;}
        return hit();
    }
    if(CompactDevOpen&&HelysItemPickerOpen) {
        for(int i=0;i<9;++i)if(HelysItemPickerRect(width,i).contains(point)){CompactDevButton(i);return hit();}
        return hit();
    }
    if(CompactDevOpen) {
        for(int i=0;i<CompactDevSlots;++i)if(CompactDevRect(width,i).contains(point)) {
            CompactDevButton(i);return hit();
        }
    }
    if(QaSandboxMenuOpen) {
        for(int i=0;i<(QaSandboxSession?SandboxCols*SandboxRows:5);++i)if(SandboxButtonRect(width,i).contains(point)) {
            SandboxButton(i);return hit();
        }
        QaSandboxMenuOpen=false;return hit();
    }
    if(!CompactDevOpen&&ArchitectureEditorOpen&&ArchitectureEditorAvailable()) {
        for(int i=0;i<(ArchitectureNumericOpen?24:ArchitectureEditorSlots);++i)if(ArchitectureEditorRect(width,i).contains(point)) {
            ArchitectureEditorButton(i);return hit();
        }
        if(!FirstPersonEnabled()) {
            for(int i=0;i<5;++i)if(ArchitectureMapButtonRect(width,i).contains(point)) {
                if(!ArchitectureNumericOpen)ArchitectureMapButton(i);
                return hit();
            }
            if(ArchitectureMapRect(width).contains(point)) {
                if(ArchitectureNumericOpen)return hit();
                EnsureArchitectureMap();ArchitectureMapFinger=id;ArchitectureMapFingerActive=true;
                ArchitectureMapDragged=false;ArchitectureMapStart=point;ArchitectureMapDragOrigin=ArchitectureMapCenter;
                return true;
            }
        }
    }
    if(FirstPersonIsoWorldEnabled()&&ArchitectureEditorOpen&&point.y<WorldHeight()) {
        const auto v=CurrentIsoAnchor(width,std::min(int(GetViewportHeight()),int(GetScreenHeight())));
        ArchitecturePin=ClampArchitecturePoint(IsoGroundFromScreen({double(point.x),double(point.y)},v.screen,v.focal,v.world),MAXDUNX,MAXDUNY);
        ArchitecturePinValid=true;
        ArchitecturePickPoint(ArchitecturePin,.12);
        return hit();
    }
    // Outside the panel ordinary controls continue to function, except for
    // detached 2D Blank authoring where game-world clicks must not move player.
    if(ArchitectureBlankActive()&&!FirstPersonEnabled()&&ArchitectureEditorOpen&&point.y<WorldHeight())return hit();
    return false;
}
void DrawCompactMenu(const Surface &out)
{
    const auto draw=[&](Rectangle rect,const std::string &text) {
        DrawHalfTransparentRectTo(out,rect.position.x,rect.position.y,rect.size.width,rect.size.height);
        DrawString(out,text,rect,{.flags=UiFlags::ColorGold|UiFlags::AlignCenter|UiFlags::VerticalCenter});
    };
    draw(CompactTopRect(out.w(),0),NativeBenchActive()?"LIVE BENCH":ActorWorkshopMode?"ACTOR LAB":ArchitectureBlankActive()?"BLANK MENU":"MENU");
    if(CompactMenuOpen) {
        const bool isoAllowed=QaIsoAllowed(LiveGpuRequested(),gbIsMultiplayer,AutoQaSession,GeometryLabRunning||GeometryLabPending);
        const bool active3D=Enabled||IsoWorldRequested;
        const bool preferIso=active3D?IsoWorldRequested:PreferredIso3D;
        if(!NativeBenchActive()){
            draw(CompactTopRect(out.w(),1),(!isoAllowed&&!IsoWorldRequested)?"CAM FPS":active3D?(preferIso?"GO FPS":"GO ISO"):(preferIso?"CAM ISO":"CAM FPS"));
            draw(CompactTopRect(out.w(),2),active3D?"GO 2D":"GO 3D");
        }
        draw(CompactTopRect(out.w(),3),LiveGpuRequested()?"GPU":"CPU");
        draw(CompactTopRect(out.w(),4),CompactDevOpen?"DEV CLOSE":"DEV");
    }
    if(CompactDevOpen&&NativeBenchActive()) {
        const auto selected=SandboxMonsterType(QaSandboxMonster);
        const std::string name=selected<LevelMonsterTypeCount?std::string(LevelMonsterTypes[selected].data().name):"NO MONSTERS";
        size_t eligible=0,ordinal=0;
        for(size_t i=0;i<LevelMonsterTypeCount;++i)if(LevelMonsterTypes[i].type!=MT_GOLEM){
            ++eligible;if(i==selected)ordinal=eligible;
        }
        const std::array<std::string,CompactDevSlots> controls{"PREV","NEXT","SPAWN","FOCUS","REPORT","SHOT",
            QaSandboxPause.mode==QaPauseMode::Actors?"RUN":"FREEZE","STEP","L -","GO L "+std::to_string(QaSandboxLevel),"L +","BACK","","","EXIT BENCH",""};
        for(int i=0;i<CompactDevSlots;++i)if(!controls[i].empty())draw(CompactDevRect(out.w(),i),controls[i]);
        draw(Rectangle{{8,194},{std::min(480,out.w()-16),24}},std::to_string(ordinal)+"/"+std::to_string(eligible)+" "+name+" | "+std::to_string(NativeBenchActors.size())+"/16 SPAWNS");
        draw(Rectangle{{8,218},{std::min(480,out.w()-16),24}},QaSandboxMessage);
    } else if(CompactDevOpen&&ActorWorkshopMode&&ActorWorkshopCatalogOpen&&!ActorWorkshopCatalog.empty()) {
        const std::array<std::string,WorkshopCatalogSlots> buttons{"PREV","NEXT","IMPORT","REFRESH","GENERATE","NEW","SAVE RECIPE","BACK",
            (ActorWorkshopProfile?"QUALITY "+std::to_string(ActorWorkshopProfile):"QUALITY AUTO"),"RECIPE IN","APPLY IMPORT","RECIPE OUT","REPORT","GEN ALL","CANCEL","LIVE BENCH"};
        for(int i=0;i<WorkshopCatalogSlots;++i)if(!buttons[i].empty())draw(CompactDevRect(out.w(),i),buttons[i]);
        draw(Rectangle{{8,194},{std::min(480,out.w()-16),24}},
            std::to_string(ActorWorkshopSelected+1)+"/"+std::to_string(ActorWorkshopCatalog.size())+" "+ActorWorkshopCatalog[ActorWorkshopSelected].name);
        draw(Rectangle{{8,218},{std::min(480,out.w()-16),24}},ActorWorkshopStatus);
    } else if(CompactDevOpen&&ActorWorkshopMode&&ActorWorkshopHistory) {
        const std::array<std::string,CompactDevSlots> tools{
            "FOCUS",std::array<const char *,3>{"CARVE","ADD","SMOOTH"}[unsigned(ActorWorkshopTool)],
            std::array<const char *,3>{"FINE","MEDIUM","LARGE"}[ActorWorkshopSize],
            std::to_string(WorkshopStrength[ActorWorkshopStrength])+"%",
            "REPORT","SHOT","APPLY","UNDO","REDO","SAVE RECIPE","LOAD","BACK","RESET","CATALOG","EXIT ACTOR",
            ActorWorkshopGrid?"GRID ON":"GRID OFF"};
        for(int i=0;i<CompactDevSlots;++i)if(!tools[i].empty())draw(CompactDevRect(out.w(),i),tools[i]);
        draw(Rectangle{{8,194},{std::min(480,out.w()-16),22}},ActorWorkshopStatus+" "+std::to_string(ActorWorkshopHistory->Count())+
            "/"+std::to_string(WorkshopMaxStrokes)+" Q"+std::to_string(ActorWorkshopHistory->Volume().Resolution())+(ActorWorkshopDirty?" *":""));
    } else if(CompactDevOpen&&RecipePreviewActive) {
        const std::array<std::string,CompactDevSlots> controls{"GEN PRIMARY","NEXT","PREV","FOCUS","REPORT","SHOT","","","","","","BACK","","GEN RECIPE","",""};
        for(int i=0;i<CompactDevSlots;++i)if(!controls[i].empty())draw(CompactDevRect(out.w(),i),controls[i]);
        DrawString(out,std::string(GeometryRecipeNames[unsigned(RecipePreviewPrimitive)])+" / "+std::to_string(RecipePreviewMesh.faces.size())+" TRI",
            Rectangle{{8,194},{std::min(480,out.w()-16),22}},{.flags=UiFlags::ColorWhite|UiFlags::AlignCenter});
    } else if(CompactDevOpen&&HelysItemPickerOpen&&HelysItemPickerAvailable()) {
        const auto entries=HelysDevItems();
        const size_t start=HelysItemPage*HelysItemsPerPage;
        for(size_t i=0;i<HelysItemsPerPage&&start+i<entries.size();++i){
            const auto &entry=entries[start+i];
            draw(HelysItemPickerRect(out.w(),static_cast<int>(i)),entry.name+(entry.tier.empty()?"":" "+entry.tier)+(entry.godlike?" (G)":" (R)"));
        }
        draw(HelysItemPickerRect(out.w(),6),"PREV");draw(HelysItemPickerRect(out.w(),7),"NEXT");
        draw(HelysItemPickerRect(out.w(),8),"BACK");
        draw(HelysItemPickerRect(out.w(),9),std::to_string(HelysItemPage+1)+"/"+std::to_string(std::max<size_t>(1,(entries.size()+HelysItemsPerPage-1)/HelysItemsPerPage)));
        DrawString(out,HelysItemPickerStatus,Rectangle{{8,224},{std::min(480,out.w()-16),24}},{.flags=UiFlags::ColorWhite|UiFlags::AlignCenter});
    } else if(CompactDevOpen) {
        const std::array<std::string,CompactDevSlots> names{
            ActorWorkshopMode?"FOCUS":"WORLD EDITOR",ArchitectureBlankActive()?"GENERATED":"BLANK CANVAS",
            "FOV "+std::to_string(TouchFovPresets[TouchFovIndex]),CaptureFailed?"CAP ERR":"CAP",
            "REPORT","SHOT",VkWorldLabel,VkProbeLabel,
            QaSandboxSession?(QaSandboxPause.mode==QaPauseMode::Actors?"LAB ACTORS":QaSandboxPause.mode==QaPauseMode::All?"LAB PAUSED":"LAB MENU"):"QA LAB","AUTO QA",CompactHud?"HUD ON":"HUD OFF","BACK",ActorMakerEnabled?std::array<const char *,4>{"RELIEF OFF","RELIEF ON","RELIEF DEEP","RELIEF GRID"}[unsigned(ReliefMode)]:"ITEMY",ActorMakerEnabled?(ActorWarpEnabled?"WARP ON":"WARP OFF"):"GEN RECIPE",
            ActorMakerEnabled?(ActorWorkshopMode?"EXIT ACTOR":"ACTOR LAB"):(RuntimeRecipeGenerator?"WORLD RECIPE":"WORLD MAIN"),ActorWorkshopMode?(ActorWorkshopGrid?"GRID ON":"GRID OFF"):"LIVE BENCH"};
        for(int i=0;i<CompactDevSlots;++i)
            if((ActorMakerEnabled||i<12||i>14||(i==12&&HelysItemPickerAvailable())||(i==13&&RecipePreviewAvailable())||(i==14&&RuntimeRecipeAvailable()))&&!names[i].empty()&&(!ActorWorkshopMode||i==0||i==4||i==5||i==11||i==14||i==15))
                draw(CompactDevRect(out.w(),i),names[i]);
        if(!ActorWorkshopMode&&!ArchitectureEditorAvailable()&&!ArchitectureEditorStatus.empty())
            DrawString(out,ArchitectureEditorStatus,Rectangle{{8,194},{std::min(480,out.w()-16),18}},
                {.flags=UiFlags::ColorWhite|UiFlags::AlignCenter});
    } else if(QaSandboxMenuOpen)DrawSandboxMenu(out);
    else DrawArchitectureEditor(out);
    if(NativeBenchActive()&&!CompactDevOpen&&!QaSandboxMenuOpen){
        std::string info=QaSandboxPause.mode==QaPauseMode::Actors?"FROZEN":"LIVE";
        for(auto it=NativeBenchActors.rbegin();it!=NativeBenchActors.rend();++it)if(NativeBenchContains(it->index)){
            const auto &m=Monsters[it->index];
            info+=" | "+std::string(LevelMonsterTypes[m.levelType].data().name);
            info+=" MODE "+std::to_string(unsigned(m.mode))+" FRAME "+std::to_string(int(m.animInfo.currentFrame)+1)+"/"+std::to_string(int(m.animInfo.numberOfFrames));
            break;
        }
        draw(Rectangle{{8,44},{std::min(480,out.w()-16),24}},info);
        if(const double gap=PassiveDiagnostics.LatestIntervalForMask(uint64_t(1)<<20);gap>0){
            draw(Rectangle{{8,68},{std::min(480,out.w()-16),20}},"FRAME GAP "+std::to_string(int(gap+.5))+" MS");
        }
    }
}

void DrawAutoQaStatus(const Surface &out)
{
    if ((!AutoQaSession && AutoQaMessage.empty()) || out.w() <= 16 || out.h() < 150) return;
    const int w = std::min(out.w(), 600), x = (out.w() - w) / 2;
    std::string line = AutoQaMessage;
    if (AutoQaRunning)
        line = "L" + std::to_string(std::max(0, AutoQaLevel)) + "/16 " + (AutoQaRefining ? "REFINE " : AutoQaAdaptive ? "COARSE " : "GRID ")
            + std::to_string(std::min(AutoQaPoint + 1, AutoQaPoints.size())) + "/" + std::to_string(AutoQaPoints.size())
            + " V" + std::to_string(AutoQaView + 1) + "/" + std::to_string(AutoQaViews())
            + (AutoQaGpu?"  VK ":"  CAP ") + std::to_string(AutoQaSamples);
    DrawHalfTransparentRectTo(out, x, 108, w, 38);
    DrawString(out, line, Rectangle{{x + 4, 109}, {w - 8, 17}}, {.flags=UiFlags::ColorWhite | UiFlags::AlignCenter});
    if (AutoQaSession) {
        std::string results = "0-16: ";
        for (int result : AutoQaResults) results += "-OPE"[result];
        results += "  O=OK P=PART E=ERR";
        DrawString(out, results, Rectangle{{x + 4, 127}, {w - 8, 17}}, {.flags=UiFlags::ColorWhite | UiFlags::AlignCenter});
    }
}
#endif
} // namespace
#endif

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
namespace first_person {
namespace {
bool AwaitFirstGameplayFrame = false;
bool LoadingCheckpointStarted = false;
bool FirstGameplayEntryRecorded = false;
}
void RecordPresentationIo(PresentationIoKind kind, uint64_t bytes)
{
    PassiveDiagnostics.presentationIo.Add(LiveGpuRequested(), kind, bytes);
}
void ServicePresentationDiagnostics()
{
    PreparePassivePath();
    ServicePassiveReport(SDL_GetTicks(), true);
}
void RecordLoadingCheckpoint(const char *stage, bool awaitFirstFrame)
{
    AwaitFirstGameplayFrame = awaitFirstFrame;
    if (std::strcmp(stage,"first gameplay frame begin")!=0)
        FirstGameplayEntryRecorded=false;
    Log("HELYS LOAD: {}", stage);
    try {
        PreparePassivePath();
        if (!PassivePathReady) return;
        const auto path = PassiveRoot + "auto-diagnostics-loading.txt";
        if (!LoadingCheckpointStarted) {
            ReplaceDiagnosticFile(path, PassiveRoot + "auto-diagnostics-loading-previous.txt");
            LoadingCheckpointStarted = true;
        }
        WriteDiagnosticReportAtomically(path, [&](std::ostream &out) {
            out << "HELYS LOAD CHECKPOINT version=" << DiagnosticsBuildVersion
                << " tick=" << SDL_GetTicks() << " stage=" << stage << '\n';
            PassiveDiagnostics.presentationIo.Write(out);
        });
    } catch (const std::exception &error) {
        LogError("HELYS LOAD checkpoint: {}", error.what());
    }
}
} // namespace first_person
#endif

bool FirstPersonHandleTouchEvent(const SDL_Event &event)
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
	if (event.type != SDL_EVENT_FINGER_DOWN && event.type != SDL_EVENT_FINGER_UP && event.type != SDL_EVENT_FINGER_MOTION)
		return false;
	const auto &finger = event.tfinger;
#ifdef USE_SDL3
	const SDL_FingerID id = finger.fingerID;
#else
	const SDL_FingerID id = finger.fingerId;
#endif
	if (ToggleFingerActive && id == ToggleFinger) {
		if (event.type == SDL_EVENT_FINGER_UP)
			ToggleFingerActive = false;
		return true;
	}
	if (!gbRunGame || MyPlayer == nullptr)
		return false;
	const Point point { static_cast<int>(finger.x * GetScreenWidth()), static_cast<int>(finger.y * gnScreenHeight) };
    if (event.type == SDL_EVENT_FINGER_DOWN && SniperEquipped() && !Modal() && SniperZoomRect(GetScreenWidth()).contains(point)) {
        SetSniperZoom(!SniperZoom); ToggleFinger = id; ToggleFingerActive = true; return true;
    }
    if (event.type==SDL_EVENT_FINGER_DOWN)
        DetectInputMethod(event,{ControllerButton_NONE,false});
#ifdef __ANDROID__
    const bool legacyControls=CompactLegacyControls();
    if(!legacyControls&&HandleCompactTouch(point,id,event.type))return true;
    if(legacyControls) {
    if (event.type==SDL_EVENT_FINGER_DOWN && (GeometryLabRunning||GeometryLabPending)
        && Rectangle{{QaX,ToggleY},{QaW,ToggleH}}.contains(point)) {
        FinishGeometryLab("Geometry Lab partial: cancelled");
        ToggleFinger=id;ToggleFingerActive=true;
        RedrawEverything();
        return true;
    }
    if(event.type==SDL_EVENT_FINGER_DOWN&&ArchitectureEditorOpen&&ArchitectureEditorAvailable()) {
        for(int i=0;i<(ArchitectureNumericOpen?24:ArchitectureEditorSlots);++i)if(ArchitectureEditorRect(GetScreenWidth(),i).contains(point)) {
            ArchitectureEditorButton(i);ToggleFinger=id;ToggleFingerActive=true;
            RedrawEverything();return true;
        }
    }
    if(event.type==SDL_EVENT_FINGER_DOWN&&!gbIsMultiplayer&&!AutoQaSession&&FirstPersonEnabled()&&
        !Modal()&&GetScreenWidth()>=QaX+QaW&&SandboxMenuFits(GetScreenWidth(),gnScreenHeight)) {
        if(Rectangle{{QaX,ToggleY},{QaW,ToggleH}}.contains(point)) {
            if(ArchitectureEditorOpen) {
                if(!ArchitectureDirty||SaveArchitectureEdits())ArchitectureEditorOpen=false;
            } else QaSandboxMenuOpen=!QaSandboxMenuOpen;
            AutoQaArmed=false;AutoQaMessage.clear();
            FirstPersonReleaseMouse();
            if(QaSandboxMenuOpen&&QaSandboxMessage.empty())
                QaSandboxMessage="QA lab: isolated single player";
            ToggleFinger=id;ToggleFingerActive=true;
            RedrawEverything();return true;
        }
        if(QaSandboxMenuOpen) {
            const int count=QaSandboxSession?SandboxCols*SandboxRows:5;
            bool hit=false;
            for(int i=0;i<count;++i)if(SandboxButtonRect(GetScreenWidth(),i).contains(point)) {
                SandboxButton(i);hit=true;break;
            }
            if(!hit)QaSandboxMenuOpen=false;
            ToggleFinger=id;ToggleFingerActive=true;
            RedrawEverything();return true;
        }
    }
    if (event.type == SDL_EVENT_FINGER_DOWN && !gbIsMultiplayer && !QaSandboxSession && FirstPersonEnabled()
        && GetScreenWidth() >= AutoQaX + AutoQaW
        && Rectangle{{AutoQaX,ToggleY},{AutoQaW,ToggleH}}.contains(point)
        && (AutoQaSession || !Modal())) {
        ToggleFinger = id;
        ToggleFingerActive = true;
        if (AutoQaSession) {
            if (AutoQaRunning) FinishAutoQa("AUTO cancelled");
            else { gbRunGameResult = false; gbRunGame = false; }
        } else if (AutoQaArmed && SDL_GetTicks() - AutoQaArmTime <= 5000) {
            AutoQaArmed = false;
            StartAutoQa();
        } else {
            AutoQaArmed = true;
            AutoQaArmTime = SDL_GetTicks();
            AutoQaMessage = "Set MODE / LEVEL; tap AUTO to start";
        }
        RedrawViewport();
        return true;
    }
    if (AutoQaSession) {
        if (!AutoQaRunning && event.type == SDL_EVENT_FINGER_DOWN) {
            const bool copy = Rectangle{{AutoQaGridX,AutoQaConfigY},{AutoQaGridW,ToggleH}}.contains(point);
            const bool save = Rectangle{{AutoQaDirsX,AutoQaConfigY},{AutoQaDirsW,ToggleH}}.contains(point);
            const bool share = GetScreenWidth() >= AutoQaModeX + AutoQaModeW
                && Rectangle{{AutoQaModeX,AutoQaConfigY},{AutoQaModeW,ToggleH}}.contains(point);
            if (copy || save || share) {
                ToggleFinger = id;
                ToggleFingerActive = true;
                ExportAutoQaReport(share ? 2 : save ? 1 : 0);
            }
        }
        return true;
    }
    if(event.type==SDL_EVENT_FINGER_DOWN&&!AutoQaSession&&!QaSandboxMenuOpen&&!gbIsMultiplayer&&
        FirstPersonEnabled()&&ControlDevice==ControlTypes::VirtualGamepad&&GetScreenWidth()>=ReportX+ReportW&&
        Rectangle{{ReportX,ToggleY},{ReportW,ToggleH}}.contains(point)){
        ToggleFinger=id;ToggleFingerActive=true;
        ExportPassiveReport();RedrawEverything();return true;
    }
    }
#endif
    if (Modal()) return false;
#ifdef __ANDROID__
    if(legacyControls) {
    if(event.type==SDL_EVENT_FINGER_DOWN&&FirstPersonEnabled()&&!ToggleFingerActive&&
        ControlDevice==ControlTypes::VirtualGamepad&&DiagnosticStripVisible(GetScreenWidth(),gnScreenHeight)&&
        Rectangle{{BackendX,BackendY},{BackendW,BackendH}}.contains(point)) {
        FirstPersonCycleRenderer();
        ToggleFinger=id;ToggleFingerActive=true;
        RedrawEverything();return true;
    }
    if(event.type==SDL_EVENT_FINGER_DOWN && FirstPersonEnabled()
        && !ToggleFingerActive && ControlDevice==ControlTypes::VirtualGamepad
        && DiagnosticStripVisible(GetScreenWidth(),gnScreenHeight)
        && Rectangle{{ShotX,DiagnosticY},{ShotW,ToggleH}}.contains(point)) {
        ToggleFinger=id;ToggleFingerActive=true;
        RequestInGameScreenshot();
        RedrawEverything();return true;
    }
    if (event.type == SDL_EVENT_FINGER_DOWN && FirstPersonEnabled()
        && !ToggleFingerActive && ControlDevice==ControlTypes::VirtualGamepad
        && DiagnosticStripVisible(GetScreenWidth(),gnScreenHeight)
        && Rectangle{{VkWorldX,DiagnosticY},{VkWorldW,ToggleH}}.contains(point)) {
        ToggleFinger=id;ToggleFingerActive=true;
        if(!VkWorldPreview.pixels.empty()){VkWorldPreview={};VkWorldLabel="VK WORLD";}
        else {VkWorldPending=true;VkWorldLabel="VK ...";}
        RedrawViewport();return true;
    }
    if (event.type == SDL_EVENT_FINGER_DOWN && FirstPersonEnabled()
        && !ToggleFingerActive && ControlDevice==ControlTypes::VirtualGamepad
        && DiagnosticStripVisible(GetScreenWidth(),gnScreenHeight,ExtraProbeX+VkProbeW)
        && Rectangle{{ExtraProbeX,DiagnosticY},{VkProbeW,ToggleH}}.contains(point)) {
        ToggleFinger = id;
        ToggleFingerActive = true;
        const auto result = RunVulkanProbe();
        VkProbeLabel = result.passed ? "VK OK" : "VK ERR";
        VkProbeDetail = result.detail;
        Log("Core3 Vulkan probe {}: {}", VkProbeLabel, VkProbeDetail);
        RedrawViewport();
        return true;
    }
    if (event.type == SDL_EVENT_FINGER_DOWN && FirstPersonEnabled() && !gbIsMultiplayer
        && AutoQaArmed && SDL_GetTicks() - AutoQaArmTime <= 5000) {
        const bool grid = Rectangle{{AutoQaGridX,AutoQaConfigY},{AutoQaGridW,ToggleH}}.contains(point);
        const bool dirs = Rectangle{{AutoQaDirsX,AutoQaConfigY},{AutoQaDirsW,ToggleH}}.contains(point);
        const bool mode = GetScreenWidth() >= AutoQaModeX + AutoQaModeW
            && Rectangle{{AutoQaModeX,AutoQaConfigY},{AutoQaModeW,ToggleH}}.contains(point);
        const bool level = GetScreenWidth() >= AutoQaLevelX + AutoQaLevelW
            && Rectangle{{AutoQaLevelX,AutoQaConfigY},{AutoQaLevelW,ToggleH}}.contains(point);
        const bool vk=GetScreenWidth()>=AutoQaVkX+AutoQaVkW
            && Rectangle{{AutoQaVkX,AutoQaConfigY},{AutoQaVkW,ToggleH}}.contains(point);
        if (grid || dirs || mode || level || vk) {
            if(vk)AutoQaGpu=!AutoQaGpu;
            else if (level) AutoQaSelectedLevel = QaNextLevelChoice(AutoQaSelectedLevel, AutoQaLastLevel);
            else if (mode) AutoQaAdaptive = !AutoQaAdaptive;
            else if (AutoQaAdaptive) AutoQaAdaptive = false;
            else {
                if (grid) AutoQaSpacing = AutoQaSpacing % 4 + 1;
                if (dirs) AutoQaHeadingIndex = (AutoQaHeadingIndex + 1) % AutoQaHeadings.size();
            }
            AutoQaArmTime = SDL_GetTicks();
            ToggleFinger = id;
            ToggleFingerActive = true;
            RedrawViewport();
            return true;
        }
    }
    if (event.type == SDL_EVENT_FINGER_DOWN && FirstPersonEnabled() && !gbIsMultiplayer && !QaSandboxSession
        && !SandboxMenuFits(GetScreenWidth(),gnScreenHeight) && GetScreenWidth() >= QaX + QaW
        && Rectangle { { QaX, ToggleY }, { QaW, ToggleH } }.contains(point)) {
        QaMode = !QaMode;
        ToggleFinger = id;
        ToggleFingerActive = true;
        RedrawViewport();
        return true;
    }
    }
#endif
#ifdef __ANDROID__
    if(legacyControls) {
#endif
    if(event.type==SDL_EVENT_FINGER_DOWN&&FirstPersonEnabled()&&
        Rectangle{{CaptureX,ToggleY},{CaptureW,ToggleH}}.contains(point)) {
        FirstPersonRequestSceneCapture(false);
        ToggleFinger=id;
        ToggleFingerActive=true;
        RedrawViewport();
        return true;
    }
	if (event.type == SDL_EVENT_FINGER_DOWN && FirstPersonEnabled()
	    && Rectangle { { FovX, ToggleY }, { FovW, ToggleH } }.contains(point)) {
		TouchFovIndex = (TouchFovIndex + 1) % TouchFovPresets.size();
		PlaneScale = PlaneScaleForFov(TouchFovPresets[TouchFovIndex]);
		ToggleFinger = id;
		ToggleFingerActive = true;
		RedrawViewport();
		return true;
	}
	if (event.type == SDL_EVENT_FINGER_DOWN && Rectangle { { ToggleX, ToggleY }, { ToggleW, ToggleH } }.contains(point)) {
        if(GeometryLabRunning||GeometryLabPending||AutoQaSession)return true;
		DetectInputMethod(event, { ControllerButton_NONE, false });
		FirstPersonReleaseMouse();
		Enabled = !Enabled;
        if(!Enabled){ReleaseDirectInput();LiveGpuShown=false;LiveGpuFrame={};ClearLiveProfile();}
		QaSandboxMenuOpen=false;
		QaMode = false;
		CursorReleased = false;
		ToggleFinger = id;
		ToggleFingerActive = true;
		RedrawEverything();
		return true;
	}
#ifdef __ANDROID__
    }
#endif
	if (!FirstPersonEnabled() || ControlMode != ControlTypes::VirtualGamepad || CursorReleased || AutomapActive)
		return false;
	if (LookFingerActive && id == LookFinger) {
		if (event.type == SDL_EVENT_FINGER_UP)
			LookFingerActive = false;
		else if (event.type == SDL_EVENT_FINGER_MOTION) {
			Yaw = std::remainder(Yaw + std::clamp(static_cast<double>(finger.dx), -0.15, 0.15) * (SniperZoom ? 1.5 : 5.0), 2 * Pi);
			Pitch = TouchLookPitch(Pitch, static_cast<double>(finger.dy) * (SniperZoom ? 0.3 : 1.0));
			RedrawViewport();
		}
		return true;
	}
	if (event.type != SDL_EVENT_FINGER_DOWN || LookFingerActive || finger.x < 0.5f || point.y >= WorldHeight())
		return false;
	auto &pad = VirtualGamepadState;
	if (pad.menuPanel.area.contains(point) || pad.directionPad.area.contains(point)
	    || pad.primaryActionButton.contains(point) || pad.secondaryActionButton.contains(point)
	    || pad.spellActionButton.contains(point) || pad.cancelButton.contains(point)
	    || pad.standButton.contains(point) || pad.healthButton.contains(point)
	    || pad.manaButton.contains(point) || GetMainPanel().contains(point))
		return false;
	FirstPersonUpdateInput();
	if (!TouchCaptured)
		return false;
	LookFinger = id;
	LookFingerActive = true;
	return true;
#else
	(void)event;
	return false;
#endif
}

void FirstPersonBeginFrameProfile()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if (first_person::AwaitFirstGameplayFrame && !first_person::FirstGameplayEntryRecorded && gbRunGame && gbActive) {
        first_person::FirstGameplayEntryRecorded=true;
        first_person::RecordLoadingCheckpoint("first gameplay frame begin", true);
    }
    EndIndexedMenuPresentation();
    ReleaseDirectInput();
    SyncRendererPreference();
    LiveProfileCurrent={};
    PassiveFrameActive=gbRunGame&&MyPlayer!=nullptr&&!gbIsMultiplayer&&!AutoQaSession;
    PassiveFrameDropped=false;PassiveBridgeReason=nullptr;
    if ((GeometryLabRunning || GeometryLabPending) && (!gbActive || !gbRunGame || !FirstPersonEnabled()))
        FinishGeometryLab("Geometry Lab partial: backgrounded or 3D exited");
    if(PassiveFrameActive){
        if(!QaSandboxSession)PreparePassivePath();
        PassiveFrame={};PassiveFrame.requested=LiveGpuRequested();
        if (LiveGpuRequested())
            PassiveFrame.renderRoute=RenderState.Failed()?RenderRoute::VulkanRetry:RenderRoute::VulkanUnported;
        PassiveFrame.overlayMode=unsigned(EffectiveDiagnosticsOverlay());
        PassiveFrame.v79.labTimed=GeometryLabRunning && GeometryLabClockStarted
            && uint32_t(SDL_GetTicks()-GeometryLabStart)>=GeometryLabWarmupMs;
        PassiveReadbackStart=RenderReadbacks;
    } else PassiveLastFrameEnd={};
    ServicePassiveReport(SDL_GetTicks());
    // Direct UI uses a fresh command stream, so all native panel components must redraw.
    if(LiveGpuRequested()&&!RenderState.Failed()&&(FirstPersonEnabled()||FirstPersonIsoWorldEnabled())&&!AutoQaSession)RedrawEverything();
#endif
}

void FirstPersonRecordFramePacing(double milliseconds)
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if (PassiveFrameActive) PassiveFrame.v79.pacingMs += milliseconds;
#else
    (void)milliseconds;
#endif
}

int FirstPersonGeometryLabFrameCap()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if (QaSandboxSession && GeometryLabRunning)
        return int(GeometryLabCaps[GeometryLabCapIndex]);
#endif
    return -1;
}

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
bool FirstPersonVulkanOwnsOutput()
{
    // Explicit isolated QA/evidence runs are intentionally separate.
    return LiveGpuRequested() && !AutoQaSession && DiagnosticDirectory.empty();
}

bool FirstPersonGameplayFrameDropped() { return PassiveFrameDropped; }

bool FirstPersonCanDrawGameplayFrame()
{
    if (!FirstPersonVulkanOwnsOutput()) return true;
    if (!gbActive || RenderState.Failed()) {
        HoldGameplayFrame(RenderState.Failed()?RenderRoute::VulkanRetry:RenderRoute::VulkanSurfaceWait);
        SDL_Delay(8);
        return false;
    }
    DirectInput.window=PrepareDirectWindow();
    if (!DirectInput.window) {
        const auto decision=RenderState.Observe(RenderRequest::Vulkan,true,false);
        if (decision.startedWait)
            PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,"Vulkan output waiting; hold frame");
        HoldGameplayFrame(RenderRoute::VulkanSurfaceWait);
        SDL_Delay(8);
        return false;
    }
    return true;
}

void PrepareIsometricPresentation(const Surface &out)
{
    // The CPU buffer can be stale after Direct rendering. A route change
    // must rebuild the panel as well as the viewport before SDL presents.
    if (DirectShown)
        RedrawEverything();

    if (!FirstPersonVulkanOwnsOutput()) return;
    if (RenderDirectlyToOutputSurface || out.surface != PalSurface) {
        HoldGameplayFrame(RenderRoute::VulkanUnported);
        return;
    }

    try {
        if (!DirectInput.window) DirectInput.window = PrepareDirectWindow();
        const auto decision = RenderState.Observe(RenderRequest::Vulkan, true, DirectInput.window != nullptr);
        if (!DirectInput.window) {
            if (decision.startedWait)
                PassiveDiagnostics.Event(SDL_GetTicks(), currlevel, PassiveUiMask(),
                    "Isometric surface wait; hold Vulkan frame");
            HoldGameplayFrame(RenderRoute::VulkanSurfaceWait);
            return;
        }

        DirectInput.width = out.w();
        DirectInput.height = out.h();
        DirectInput.vsync = *GetOptions().Graphics.frameRateControl == FrameRateControl::VerticalSync;
        DirectInput.integerScale = *GetOptions().Graphics.integerScaling;
        PrepareIndexedDisplayScene(IsometricScene, out.w(), out.h());
        NativeUiCapture.Begin(out.surface, out.w(), out.h());
        NativeUiCapture.Solid(out, 0, 0, out.w(), out.h(), 0);
        IsometricDirectPrepared = DirectPrepared = true;
        RedrawEverything();
    } catch (const std::exception &error) {
        RetryDirectAfterError(error.what());
        HoldGameplayFrame(RenderRoute::VulkanRetry);
    }
}
#endif

bool FirstPersonDirectFramePrepared()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    return DirectPrepared;
#else
    return false;
#endif
}
void FirstPersonStopDirectPresentation()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    StopDirectPresentation();
#endif
}

bool FirstPersonPresentDirect(bool screenshot,std::vector<uint32_t> &argb,int &width,int &height)
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if(!DirectPrepared) {
        SyncRendererPreference();
        if (FirstPersonVulkanOwnsOutput()) {
            HoldGameplayFrame(RenderState.Failed()?RenderRoute::VulkanRetry:RenderRoute::VulkanUnported);
            SDL_Delay(8);
            return true;
        }
        return false;
    }
    const auto start=LiveProfileClock::now();
    try {
        if (!DirectInput.window || !NativeUiCapture.Active() || NativeUiCapture.frame.failed
            || (!IsometricDirectPrepared && (!LastScene || LastScene->sequence != LiveProfileCurrent.sequence)))
            throw std::runtime_error("Invalid or stale native UI command frame");
        if (IsometricDirectPrepared) {
            for (size_t color = 0; color < IsometricScene.palette.size(); ++color) {
                const auto &entry = system_palette[color];
                IsometricScene.palette[color] = { entry.r, entry.g, entry.b };
            }
        }
        const SceneFrame &scene = IsometricDirectPrepared ? IsometricScene : *LastScene;
        DirectInput.screenshot=screenshot;
        DirectInput.nativeUi=&NativeUiCapture.frame;
        DirectInput.blendLut=&paletteTransparencyLookup[0][0];
        DirectInput.uiQuads.clear();
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        if(ControlMode==ControlTypes::VirtualGamepad) {
            // Native button state and layout, GPU scaling/composition. Only
            // original-sized asset texels are prepared on the CPU; no screen
            // sized SDL touch overlay or software scaled blit.
            VisitVirtualGamepadArt([&](const ButtonTexture &art,SDL_Rect *src,SDL_Rect *dst) {
                if(!art.surface||!dst)throw std::runtime_error("Missing direct touch art");
                if(dst->w<=0||dst->h<=0)return;
                const SDL_Rect region=src?*src:SDL_Rect{0,0,art.surface->w,art.surface->h};
                if(region.x<0||region.y<0||region.w<=0||region.h<=0||
                    region.x>art.surface->w-region.w||region.y>art.surface->h-region.h)
                    throw std::runtime_error("Invalid direct touch source");
                const auto &pixels=art.DirectPixels();
                VulkanDirectUiQuad q;
                q.x=dst->x;q.y=dst->y;q.width=unsigned(dst->w);q.height=unsigned(dst->h);
                q.texWidth=unsigned(region.w);q.texHeight=unsigned(region.h);
                q.source = &pixels;
                q.sourceGeneration = art.directPixelsGeneration;
                q.srcX = unsigned(region.x); q.srcY = unsigned(region.y); q.stride = unsigned(art.surface->w);
                DirectInput.uiQuads.push_back(std::move(q));
            });
        }
#endif
        const double uiMs=LiveElapsed(start);
        LiveGpuFrame=RunVulkanDirectFrame(scene,DirectInput);
        if(!LiveGpuFrame.passed)throw std::runtime_error(LiveGpuFrame.detail);
        LiveProfileCurrent.gpu=LiveGpuFrame.timing;
        LiveProfileCurrent.copy=uiMs;
        LiveProfileCurrent.world+=LiveElapsed(start);
        LiveProfileCurrent.valid=true;
        LiveGpuShown=DirectShown=true;
        StartGeometryLabClock();
        width=int(LiveGpuFrame.width);height=int(LiveGpuFrame.height);
        argb=std::move(LiveGpuFrame.screenshotArgb);
        ReleaseDirectInput();
        ClearVulkanTrouble();
        first_person::RecordPresentationIo(PresentationIoKind::VulkanDirect);
        return true;
    } catch(const std::exception &error) {
        LiveGpuError=error.what();
    } catch(...) {
        LiveGpuError="Unknown direct presentation error";
    }
    const std::string reason=LiveGpuError;
    RetryDirectAfterError(reason);
    HoldGameplayFrame(RenderRoute::VulkanRetry);
    FinishGeometryLab("Geometry Lab partial: direct GPU failure");
    return true;
#else
    (void)screenshot;(void)argb;(void)width;(void)height;
    return false;
#endif
}

void FirstPersonFinishFrameProfile(double drawMs,double viewMs,double blitMs,double presentMs)
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if (first_person::AwaitFirstGameplayFrame && gbRunGame && gbActive && !PassiveFrameDropped)
        first_person::RecordLoadingCheckpoint("first gameplay frame completed");
    if(PassiveFrameActive){
        auto &f=PassiveFrame;
        f.tick=SDL_GetTicks();f.level=currlevel;f.mask=PassiveUiMask();
        f.draw=drawMs;f.view=viewMs;f.blit=blitMs;f.present=presentMs;
        f.rb=RenderReadbacks.Since(PassiveReadbackStart);
        f.shot=f.rb.count[unsigned(ReadbackKind::Shot)]!=0;
        const auto now=LiveProfileClock::now();
        if(PassiveLastFrameEnd!=LiveProfileClock::time_point{}){
            const auto dt=std::chrono::duration<double,std::milli>(now-PassiveLastFrameEnd).count();
            if(dt<=2000)f.interval=dt;
        }
        PassiveLastFrameEnd=now;
        f.backend=PassiveFrameDropped||!gbActive?DiagBackend::Dropped:
            LiveProfileCurrent.valid&&LiveGpuShown?
                (LiveProfileCurrent.gpu.direct?DiagBackend::Direct:DiagBackend::Bridge):
                (FirstPersonEnabled()?DiagBackend::Cpu3D:DiagBackend::Cpu2D);
        if(LiveProfileCurrent.valid&&LiveGpuShown){
            const auto &p=LiveProfileCurrent;const auto &g=p.gpu;
            if(f.backend==DiagBackend::Direct)PassiveDiagnostics.RecordActorRelief(g.reliefEvidence);
            f.scene=p.scene;f.geometry=g.geometry;f.resources=g.resources;f.upload=g.upload;
            f.record=g.record;f.submit=g.submit;f.wait=g.wait;f.readback=g.readback;
            f.uiPrep=p.copy;f.gpuPresent=g.present;f.recreated=g.recreated;
            f.vertexBytes=g.vertexBytes;f.materialBytes=g.materialBytes;
            f.vertexUploaded=g.vertexUploaded;f.materialUploaded=g.materialUploaded;
            f.materialHits=g.materialHits;f.materialMisses=g.materialMisses;
            f.gpuTimed=g.gpuTimed;f.gpuMs=g.gpuMs;
            f.captureSetup=p.setup;f.captureObjects=p.objects;f.captureTerrain=p.terrain;
            f.captureRetained=LastScene && LastScene->terrainRetained;
            f.sceneGeometry=g.sceneGeometry;f.uiPacket=g.uiPacket;
            f.entityReused=g.entityReused;f.entityRevised=g.entityRevised;
            f.entityCreated=g.entityCreated;f.entityRemoved=g.entityRemoved;
            f.meshReused=g.meshReused;f.meshRevised=g.meshRevised;
            f.atlasUploaded=g.atlasUploaded;f.rawUploaded=g.rawUploaded;f.uiUploaded=g.uiUploaded;
            f.v79.terrainUploaded=g.terrainUploaded;f.v79.dynamicUploaded=g.dynamicUploaded;
            f.v79.uiVertexUploaded=g.uiVertexUploaded;f.v79.geometryChunks=g.geometryChunks;
            f.v79.lightChunks=g.lightChunks;f.v79.terrainUploadRanges=g.terrainUploadRanges;
            f.v79.boundsChanges=g.terrainBoundsChanged;f.v79.compactions=g.terrainCompacted;
            f.v79.uiExactHits=g.uiExactHits;f.v79.uiLayoutHits=g.uiLayoutHits;
            f.v79.uiLayoutMisses=g.uiLayoutMisses;f.v79.uiResidentBytes=g.uiResidentBytes;
            f.v79.uiAssetMs=g.uiAssetMs;f.v79.uiLayoutMs=g.uiLayoutMs;
            f.v79.surfaceMs=p.surfaceMs;
            f.v79.uiMissMask=g.uiMissMask;
            f.v79.clay=g.clay;
            f.v79.labMode=g.labMode;f.v79.labCap=g.labCap;f.v79.labFrustum=g.labFrustum;f.v79.labThermal=g.labThermal;f.v79.labSustained=g.labSustained;
            f.v79.labUnique=g.labUnique;f.v79.labSubmitted=g.labSubmitted;f.v79.labCulled=g.labCulled;
            f.v79.labInstances=g.labInstances;f.v79.labClusters=g.labClusters;f.v79.labUploadBytes=g.labUploadBytes;
            f.v79.labFrames=unsigned(g.labMode!=0);
            if (g.labMode!=0 && GeometryLabClockStarted) {
                f.v79.labElapsedMs=uint32_t(f.tick-GeometryLabStart);

            }
            f.v79.billboardUploaded=g.billboardUploaded; f.v79.billboardOrderUploaded=g.billboardOrderUploaded;
            f.v79.gpuPreviousSamples=g.gpuSamplePrevious;
            f.v79.uiDirtyTiles=g.uiDirtyTiles;f.v79.uiTileRefs=g.uiTileRefs;f.v79.uiPeakOccupancy=g.uiPeakOccupancy;
            f.v79.drawCalls=g.drawCalls;f.v79.visibleVertices=g.visibleVertices;f.v79.acquireMs=g.acquireMs;
            f.v79.uiClxHits=g.uiClxHits;f.v79.uiClxDecodes=g.uiClxDecodes;f.v79.uiClxMs=g.uiClxMs;
            f.v79.gpuRenderMs=g.gpuRenderMs;f.v79.gpuPostRenderMs=g.gpuPostRenderMs;f.v79.pipelineMs=g.pipelineMs;f.v79.allocationMs=g.allocationMs;
            f.bufferGrowth=g.bufferGrowth;f.terrainReused=g.terrainReused;
            f.terrainChunks=g.terrainChunks;f.culledChunks=g.culledChunks;
            f.residentMaterials=g.residentMaterials;f.residentBytes=g.residentBytes;
            f.vertexCapacity=g.vertexCapacity;f.materialCapacity=g.materialCapacity;f.allocationBytes=g.allocationBytes;
            f.uiBytes=g.uiBytes;f.uiCommands=g.uiCommands;f.labels=g.labels;
            f.width=LiveGpuFrame.width;f.height=LiveGpuFrame.height;
        }
        if(f.backend==DiagBackend::Bridge&&PassiveBridgeReason!=PassiveLastBridgeReason&&PassiveBridgeReason)
            PassiveDiagnostics.Event(f.tick,f.level,f.mask,PassiveBridgeReason);
        PassiveLastBridgeReason=f.backend==DiagBackend::Bridge?PassiveBridgeReason:nullptr;
        if (f.backend == DiagBackend::Direct || f.backend == DiagBackend::Bridge) {
            if (PassiveGpuObserved && (PassiveGpuBackend != f.backend || PassiveGpuLevel != f.level))
                ++f.v79.transitions;
            PassiveGpuObserved = true;
            PassiveGpuBackend = f.backend;
            PassiveGpuLevel = f.level;
        }
        if (f.backend == DiagBackend::Direct && PassiveLevelChangeStart != LiveProfileClock::time_point {}) {
            f.v79.levelResumeMs = LiveElapsed(PassiveLevelChangeStart);
            f.v79.levelResumes = 1;
            f.v79.surfaceMisses = PassiveLevelSurfaceMisses;
            if (PassiveLevelSurfaceReady != LiveProfileClock::time_point {}) {
                f.v79.surfaceWaitSamples = 1;
                f.v79.surfaceWaitMs = std::chrono::duration<double, std::milli>(PassiveLevelSurfaceReady - PassiveLevelSurfaceRequested).count();
                f.v79.surfaceToDirectMs = std::chrono::duration<double, std::milli>(now - PassiveLevelSurfaceReady).count();
            }
            f.v79.levelResetMs = std::chrono::duration<double, std::milli>(PassiveLevelResetDone - PassiveLevelChangeStart).count();
            if (PassiveLevelLoadDone != LiveProfileClock::time_point {}) {
                f.v79.levelLoadSamples = 1;
                f.v79.levelLoadMs = std::chrono::duration<double, std::milli>(PassiveLevelLoadDone - PassiveLevelResetDone).count();
                f.v79.levelPostLoadMs = std::chrono::duration<double, std::milli>(now - PassiveLevelLoadDone).count();
            }
            PassiveLevelChangeStart = {};
        } else if (!LiveGpuRequested()) {
            PassiveLevelChangeStart = {};
        }
        if (f.backend==DiagBackend::Direct) f.renderRoute=RenderRoute::VulkanDirect;
        else if (f.backend==DiagBackend::Bridge) f.renderRoute=RenderRoute::ExplicitBridge;
        else if (f.requested && RenderState.Failed()) f.renderRoute=RenderRoute::VulkanRetry;
        if (f.backend != DiagBackend::Dropped || f.requested) {
            PassiveDiagnostics.Presentation(FirstPersonEnabled() ? FrameProducer::FirstPerson : FirstPersonIsoWorldEnabled()?FrameProducer::Isometric3D:FrameProducer::Isometric,
                f.renderRoute);
        }
        PassiveDiagnostics.Frame(f);
        PassiveFrameActive=false;
        if (
#ifdef FP_WIN32_DIRECT
            f.overlayMode!=unsigned(DiagnosticsOverlay::Off)
#else
            f.overlayMode==unsigned(DiagnosticsOverlay::Minimal)
#endif
            && (MinimalOverlayText[0]==0 || f.backend!=MinimalOverlayBackend || uint32_t(f.tick)-MinimalOverlayTick>=500)) {
            MinimalOverlayTick=uint32_t(f.tick);
            MinimalOverlayBackend=f.backend;
            const double fps=f.interval>0 ? 1000/f.interval : 0;
            if (fps>0 && (FirstPersonEnabled()||FirstPersonIsoWorldEnabled())) std::snprintf(MinimalOverlayText.data(),MinimalOverlayText.size(),"%.0f FPS  %s  G %u/%u/%u/%u/%u",
                fps,DiagBackendNames[unsigned(f.backend)],PropGeneratorCounts[1],PropGeneratorCounts[2],PropGeneratorCounts[3],PropGeneratorCounts[4],PropGeneratorCounts[5]);
            else if (fps>0) std::snprintf(MinimalOverlayText.data(),MinimalOverlayText.size(),"%.0f FPS  %s",fps,DiagBackendNames[unsigned(f.backend)]);
            else std::snprintf(MinimalOverlayText.data(),MinimalOverlayText.size(),"%s",DiagBackendNames[unsigned(f.backend)]);
        }
    }
    if(!LiveProfileCurrent.valid||!LiveGpuShown)return;
    auto &profile=LiveProfileCurrent;
    profile.draw=drawMs;profile.view=viewMs;profile.blit=blitMs;profile.present=presentMs;
    const auto now=LiveProfileClock::now();
    if(LiveProfileLastEnd!=LiveProfileClock::time_point{})
        profile.interval=std::chrono::duration<double,std::milli>(now-LiveProfileLastEnd).count();
    LiveProfileLastEnd=now;
    LiveProfileLast=profile;
    if (EffectiveDiagnosticsOverlay()!=DiagnosticsOverlay::Debug) return;
    const uint32_t tick=SDL_GetTicks();
    if(!LiveProfileLogTick||tick-LiveProfileLogTick>=2000||profile.gpu.recreated) {
        LiveProfileLogTick=tick;
        Log("Core3.5 profile ms seq={} L={} draw={} interval={} view={} scene={} setup={} objects={} terrain={} witness={} geometry={} resources={} recreated={} upload={} record={} submit={} wait={} readback={} copy={} world={} blit={} present={}",
            profile.sequence,profile.level,profile.draw,profile.interval,profile.view,profile.scene,
            profile.setup,profile.objects,profile.terrain,profile.gpu.witness,profile.gpu.geometry,
            profile.gpu.resources,profile.gpu.recreated,profile.gpu.upload,profile.gpu.record,
            profile.gpu.submit,profile.gpu.wait,profile.gpu.readback,profile.copy,profile.world,
            profile.blit,profile.present);
        const auto &rb=profile.gpu;
        if(rb.direct)Log("Core3.5 direct seq={} present={} readback={}",profile.sequence,rb.present,rb.readback);
        Log("Core3.5 readback ms seq={} type={} flags={} bytes={} map={} invalidate={} bulkCopy={} decode={} unmap={}",
            profile.sequence,rb.readType,rb.readFlags,rb.readBytes,rb.map,rb.invalidate,
            rb.bulkCopy,rb.decode,rb.unmap);
    }
#else
    (void)drawMs;(void)viewMs;(void)blitMs;(void)presentMs;
#endif
}

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
static void DrawLiveFrameProfile(const Surface &out)
{
    if(!LiveGpuShown||!LiveProfileLast.valid||QaSandboxMenuOpen||AutoQaSession||out.w()<420||out.h()<148)return;
    // Show one completed frame, not a mixture of current world and old SDL times.
    const auto &p=LiveProfileLast;
    const auto &g=p.gpu;
    const double other=std::max(0.0,p.draw-(g.direct?p.scene:p.world)-p.blit-p.present);
    char a[192],b[192];
    std::snprintf(a,sizeof(a),"MS L%d F%.0f GAP%.0f SC%.1f (O%.1f T%.1f) GEO%.1f INIT%.1f%s WIT%.1f",
        p.level,p.draw,p.interval,p.scene,p.objects,p.terrain,g.geometry,g.resources,g.recreated?"*":"",g.witness);
    std::snprintf(b,sizeof(b),"UP%.1f CMD%.1f SUB%.1f WAIT%.1f RB%.1f CP%.1f UI%.1f BL%.1f SDL%.1f",
        g.upload,g.record,g.submit,g.wait,g.readback,p.copy,other,p.blit,p.present);
    DrawHalfTransparentRectTo(out,4,108,out.w()-8,36);
    DrawString(out,a,Rectangle{{6,109},{out.w()-12,17}},{.flags=UiFlags::ColorWhite|UiFlags::AlignCenter});
    DrawString(out,b,Rectangle{{6,126},{out.w()-12,17}},{.flags=UiFlags::ColorWhite|UiFlags::AlignCenter});
    // Below the existing diagnostic strip; read-only, no extra hitbox.
    if(out.h()>=204&&WorldHeight()>=204) {
        char c[192];
        if(g.direct)std::snprintf(c,sizeof(c),"VK DIRECT PRES%.1f RB%.1f UI PREP %.1f",g.present,g.readback,p.copy);
        else std::snprintf(c,sizeof(c),"RB MEM%u FL%X B%llu MAP%.1f INV%.1f COPY%.1f DEC%.1f UNMAP%.1f",
            static_cast<unsigned>(g.readType),static_cast<unsigned>(g.readFlags),
            static_cast<unsigned long long>(g.readBytes),g.map,g.invalidate,g.bulkCopy,g.decode,g.unmap);
        DrawHalfTransparentRectTo(out,4,184,out.w()-8,18);
        DrawString(out,c,Rectangle{{6,184},{out.w()-12,17}},{.flags=UiFlags::ColorWhite|UiFlags::AlignCenter});
    }
}
#endif

void FirstPersonDrawTouchToggle(const Surface &out)
{
#ifdef __ANDROID__
	if (!gbRunGame || MyPlayer == nullptr || ControlDevice != ControlTypes::VirtualGamepad)
		return;
    if (SniperEquipped() && !Modal()) {
        const auto rect = SniperZoomRect(out.w());
        DrawHalfTransparentRectTo(out, rect.position.x, rect.position.y, rect.size.width, rect.size.height);
        DrawString(out, SniperZoom ? "UNZOOM" : "ZOOM", rect, {.flags=UiFlags::ColorGold|UiFlags::AlignCenter|UiFlags::VerticalCenter});
    }
    if(!CompactLegacyControls()) {
        if(Modal())return;
        if(CompactHud&&(FirstPersonEnabled()||FirstPersonIsoWorldEnabled())&&!ArchitectureEditorOpen&&!CompactDevOpen&&!QaSandboxMenuOpen) {
            const auto overlay=EffectiveDiagnosticsOverlay();
            if(overlay==DiagnosticsOverlay::Debug){DrawSceneCaptureStatus(out);DrawLiveFrameProfile(out);}
            else if(overlay==DiagnosticsOverlay::Minimal&&MinimalOverlayText[0])
                DrawString(out,MinimalOverlayText.data(),Rectangle{{6,108},{out.w()-12,17}},
                    {.flags=UiFlags::ColorWhite|UiFlags::AlignCenter});
        }
        DrawCompactMenu(out);return;
    }
    if (FirstPersonEnabled()&&!gbIsMultiplayer&&!AutoQaSession&&!QaSandboxMenuOpen&&out.w()>=ReportX+ReportW) {
        DrawHalfTransparentRectTo(out,ReportX,ToggleY,ReportW,ToggleH);
        DrawString(out,"EXPORT REPORT",Rectangle{{ReportX,ToggleY},{ReportW,ToggleH}},
            {.flags=UiFlags::ColorGold|UiFlags::AlignCenter|UiFlags::VerticalCenter});
    }
    if ((GeometryLabRunning||GeometryLabPending) && out.w()>=QaX+QaW) {
        DrawHalfTransparentRectTo(out,QaX,ToggleY,QaW,ToggleH);
        DrawString(out,GeometryLabPending?"LOAD / STOP":!GeometryLabClockStarted?"START / STOP":
            uint32_t(SDL_GetTicks()-GeometryLabStart)<GeometryLabWarmupMs?"WARM / STOP":"RUN / STOP",
            Rectangle{{QaX,ToggleY},{QaW,ToggleH}}, {.flags=UiFlags::ColorGold|UiFlags::AlignCenter|UiFlags::VerticalCenter});
    }
    if (Modal()) return;
	DrawHalfTransparentRectTo(out, ToggleX, ToggleY, ToggleW, ToggleH);
	DrawString(out, FirstPersonEnabled() ? "2D" : "3D",
	    Rectangle { { ToggleX, ToggleY }, { ToggleW, ToggleH } },
	    { .flags = UiFlags::ColorGold | UiFlags::AlignCenter | UiFlags::VerticalCenter });
	if (FirstPersonEnabled()) {
		DrawHalfTransparentRectTo(out, FovX, ToggleY, FovW, ToggleH);
		DrawString(out, "FOV " + std::to_string(TouchFovPresets[TouchFovIndex]),
		    Rectangle { { FovX, ToggleY }, { FovW, ToggleH } },
		    { .flags = UiFlags::ColorGold | UiFlags::AlignCenter | UiFlags::VerticalCenter });
        DrawHalfTransparentRectTo(out,CaptureX,ToggleY,CaptureW,ToggleH);
        DrawString(out,CaptureFailed?"ERR":"CAP",Rectangle{{CaptureX,ToggleY},{CaptureW,ToggleH}},
            {.flags=UiFlags::ColorGold|UiFlags::AlignCenter|UiFlags::VerticalCenter});
        const auto overlay=EffectiveDiagnosticsOverlay();
        if (overlay==DiagnosticsOverlay::Debug && !AutoQaSession && !AutoQaArmed && !QaSandboxMenuOpen) {
            DrawSceneCaptureStatus(out);
            DrawLiveFrameProfile(out);
        } else if (overlay==DiagnosticsOverlay::Minimal && !AutoQaSession && !QaSandboxMenuOpen && MinimalOverlayText[0]) {
            DrawString(out,MinimalOverlayText.data(),Rectangle{{6,108},{out.w()-12,17}},
                {.flags=UiFlags::ColorWhite|UiFlags::AlignCenter});
        }
        if (AutoQaSession || AutoQaArmed) DrawAutoQaStatus(out);
        if(DiagnosticStripVisible(out.w(),out.h())) {
            const auto button=[&](int x,int w,const std::string &label) {
                DrawHalfTransparentRectTo(out,x,DiagnosticY,w,ToggleH);
                DrawString(out,label,Rectangle{{x,DiagnosticY},{w,ToggleH}},
                    {.flags=UiFlags::ColorGold|UiFlags::AlignCenter|UiFlags::VerticalCenter});
            };
            button(BackendX,BackendW,DirectPrepared?(DirectShown?"VK DIRECT":"VK START"):
                LiveGpuShown?"GPU BRIDGE":RenderState.Failed()?"VK RETRY":
                LiveGpuRequested()?"GPU START":"CPU");
            button(VkWorldX,VkWorldW,VkWorldLabel);
            button(ShotX,ShotW,"SHOT");
            const bool extraProbe=DiagnosticStripVisible(out.w(),out.h(),ExtraProbeX+VkProbeW);
            if(extraProbe)button(ExtraProbeX,VkProbeW,VkProbeLabel);
            // Detailed status stays in the debug panel, away from touch controls.
        }
        if (AutoQaSession && !AutoQaRunning) {
            DrawHalfTransparentRectTo(out, AutoQaGridX, AutoQaConfigY, AutoQaGridW, ToggleH);
            DrawHalfTransparentRectTo(out, AutoQaDirsX, AutoQaConfigY, AutoQaDirsW, ToggleH);
            DrawString(out, "COPY", Rectangle{{AutoQaGridX,AutoQaConfigY},{AutoQaGridW,ToggleH}},
                {.flags=UiFlags::ColorGold | UiFlags::AlignCenter | UiFlags::VerticalCenter});
            DrawString(out, AutoQaGpu?"SAVE ZIP":"SAVE TXT", Rectangle{{AutoQaDirsX,AutoQaConfigY},{AutoQaDirsW,ToggleH}},
                {.flags=UiFlags::ColorGold | UiFlags::AlignCenter | UiFlags::VerticalCenter});
            if (out.w() >= AutoQaModeX + AutoQaModeW) {
                DrawHalfTransparentRectTo(out, AutoQaModeX, AutoQaConfigY, AutoQaModeW, ToggleH);
                DrawString(out, "SHARE TXT", Rectangle{{AutoQaModeX,AutoQaConfigY},{AutoQaModeW,ToggleH}},
                    {.flags=UiFlags::ColorGold | UiFlags::AlignCenter | UiFlags::VerticalCenter});
            }
        }
        if (!gbIsMultiplayer && !AutoQaSession && !QaSandboxSession && AutoQaArmed
            && SDL_GetTicks() - AutoQaArmTime <= 5000) {
            DrawHalfTransparentRectTo(out, AutoQaGridX, AutoQaConfigY, AutoQaGridW, ToggleH);
            DrawHalfTransparentRectTo(out, AutoQaDirsX, AutoQaConfigY, AutoQaDirsW, ToggleH);
            DrawString(out, "GRID " + std::to_string(AutoQaBaseSpacing()),
                Rectangle{{AutoQaGridX,AutoQaConfigY},{AutoQaGridW,ToggleH}},
                {.flags=UiFlags::ColorGold | UiFlags::AlignCenter | UiFlags::VerticalCenter});
            DrawString(out, "DIRS " + std::to_string(AutoQaBaseViews()),
                Rectangle{{AutoQaDirsX,AutoQaConfigY},{AutoQaDirsW,ToggleH}},
                {.flags=UiFlags::ColorGold | UiFlags::AlignCenter | UiFlags::VerticalCenter});
            if (out.w() >= AutoQaModeX + AutoQaModeW) {
                DrawHalfTransparentRectTo(out, AutoQaModeX, AutoQaConfigY, AutoQaModeW, ToggleH);
                DrawString(out, AutoQaAdaptive ? "ADAPT" : "MANUAL",
                    Rectangle{{AutoQaModeX,AutoQaConfigY},{AutoQaModeW,ToggleH}},
                    {.flags=UiFlags::ColorGold | UiFlags::AlignCenter | UiFlags::VerticalCenter});
            }
            if (out.w() >= AutoQaLevelX + AutoQaLevelW) {
                DrawHalfTransparentRectTo(out, AutoQaLevelX, AutoQaConfigY, AutoQaLevelW, ToggleH);
                DrawString(out, AutoQaLevelLabel(),
                    Rectangle{{AutoQaLevelX,AutoQaConfigY},{AutoQaLevelW,ToggleH}},
                    {.flags=UiFlags::ColorGold | UiFlags::AlignCenter | UiFlags::VerticalCenter});
            }
        }
        if(!gbIsMultiplayer&&!AutoQaSession&&!QaSandboxSession&&AutoQaArmed&&SDL_GetTicks()-AutoQaArmTime<=5000
            &&out.w()>=AutoQaVkX+AutoQaVkW) {
            DrawHalfTransparentRectTo(out,AutoQaVkX,AutoQaConfigY,AutoQaVkW,ToggleH);
            DrawString(out,AutoQaGpu?"VK ON":"VK OFF",Rectangle{{AutoQaVkX,AutoQaConfigY},{AutoQaVkW,ToggleH}},
                {.flags=UiFlags::ColorGold|UiFlags::AlignCenter|UiFlags::VerticalCenter});
        }
        if (!gbIsMultiplayer && !QaSandboxSession && out.w() >= AutoQaX + AutoQaW) {
            DrawHalfTransparentRectTo(out, AutoQaX, ToggleY, AutoQaW, ToggleH);
            DrawString(out, AutoQaSession ? (AutoQaRunning ? "STOP" : "EXIT") : (AutoQaGpu?"AUTO VK":"AUTO QA"),
                Rectangle{{AutoQaX,ToggleY},{AutoQaW,ToggleH}},
                {.flags=UiFlags::ColorGold | UiFlags::AlignCenter | UiFlags::VerticalCenter});
        }
        if (!GeometryLabRunning && !GeometryLabPending && !gbIsMultiplayer && out.w() >= QaX + QaW) {
            DrawHalfTransparentRectTo(out, QaX, ToggleY, QaW, ToggleH);
            DrawString(out, QaSandboxSession?(QaSandboxPause.mode==QaPauseMode::All?"LAB PAUSED":QaSandboxPause.mode==QaPauseMode::Actors?"LAB ACTORS":"LAB MENU"):
                SandboxMenuFits(out.w(),out.h())?"QA LAB":QaMode?"QA 2X ON":"QA OFF",
                Rectangle { { QaX, ToggleY }, { QaW, ToggleH } },
                { .flags = UiFlags::ColorGold | UiFlags::AlignCenter | UiFlags::VerticalCenter });
        }
        DrawSandboxMenu(out);
        DrawArchitectureEditor(out);
	}
#elif defined(FP_WIN32_DIRECT)
    if (!gbRunGame || MyPlayer==nullptr) return;
    DrawArchitectureEditor(out);
    const auto overlay=EffectiveDiagnosticsOverlay();
    if (overlay==DiagnosticsOverlay::Debug) DrawLiveFrameProfile(out);
    if (overlay!=DiagnosticsOverlay::Off && MinimalOverlayText[0])
        DrawString(out,MinimalOverlayText.data(),Rectangle{{6,8},{out.w()-12,17}},
            {.flags=UiFlags::ColorWhite|UiFlags::AlignCenter});
    if (ControlDevice==ControlTypes::VirtualGamepad && !Modal()) {
        const auto button=[&](int x,int w,std::string_view text) {
            DrawHalfTransparentRectTo(out,x,ToggleY,w,ToggleH);
            DrawString(out,text,Rectangle{{x,ToggleY},{w,ToggleH}},
                {.flags=UiFlags::ColorGold|UiFlags::AlignCenter|UiFlags::VerticalCenter});
        };
        button(ToggleX,ToggleW,FirstPersonEnabled()?"2D":"3D");
        if (FirstPersonEnabled()) {
            button(FovX,FovW,"FOV "+std::to_string(TouchFovPresets[TouchFovIndex]));
            button(CaptureX,CaptureW,CaptureFailed?"ERR":"CAP");
        }
    }
#else
	(void)out;
#endif
}

bool FirstPersonHandleGameAction(const GameAction &action)
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
	if (MyPlayer == nullptr || !FirstPersonEnabled()
        || (ControlDevice != ControlTypes::VirtualGamepad && ControlDevice != ControlTypes::Gamepad)
        || Modal() || CursorReleased)
		return false;
	if (action.type != GameActionType_PRIMARY_ACTION && action.type != GameActionType_SECONDARY_ACTION
	    && action.type != GameActionType_CAST_SPELL)
		return false;
    if(ArchitectureBlankActive()||QaSandboxMenuOpen||!FirstPersonQaSandboxAllowTick())return true;
	FirstPersonUpdateInput();
	if (!TouchCaptured && !GamepadCaptured)
		return false;
	if (TouchCaptured) ControllerActionHeld = GameActionType_NONE;
	LastPlayerAction = PlayerActionType::None;
	if (MyPlayer->CanChangeAction()) {
		if (action.type == GameActionType_PRIMARY_ACTION)
			Attack();
		else if (action.type == GameActionType_SECONDARY_ACTION)
			InteractWithTarget();
		else
			CastSpell();
	}
	return true;
#else
	(void)action;
	return false;
#endif
}

namespace {
void ApplyPendingIsoFacing()
{
    if(!PendingIsoFacing||!gbRunGame||!MyPlayer||MyPlayer->_pLvlChanging||MyPlayer->hasNoLife())return;
    if(MyPlayer->_pmode!=PM_STAND)return; // don't cancel active walk, attack or spell
    {
        MyPlayer->_pdir=*PendingIsoFacing;
        NewPlrAnim(*MyPlayer,player_graphic::Stand,*PendingIsoFacing);
        RedrawViewport();
    }
    PendingIsoFacing.reset();
}
void SyncFacingTransition(bool fromFps,bool toFps)
{
    if(!MyPlayer||fromFps==toFps||ArchitectureBlankActive()||gbIsMultiplayer)return;
    if(fromFps) {
        if(CameraReady)PendingIsoFacing=static_cast<Direction>(NativeFacing(Yaw));
        ApplyPendingIsoFacing();
        // Keep native tile location, clear sub-tile interpolation before native movement.
        FreeValid=false;
    } else {
        const auto facing=PendingIsoFacing.value_or(MyPlayer->_pdir);
        PendingIsoFacing.reset();
        Yaw=FacingYaw(unsigned(facing));Pitch=0;CameraReady=true;
        FreeValid=false;
    }
}
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
void SwitchViewControl(bool legacy)
{
    if(ActorWorkshopMode||NativeBenchActive()||NativeBenchPending||GeometryLabRunning||GeometryLabPending||AutoQaSession)return;
    const bool allowIso=QaIsoAllowed(LiveGpuRequested(),gbIsMultiplayer,AutoQaSession,false);
    const ViewSelection current{Enabled,IsoWorldRequested,PreferredIso3D};
    const auto next=legacy?ToggleLegacyView(current,allowIso):Switch3DCamera(current,allowIso);
    PreferredIso3D=next.preferIso;
    if(next.fps==Enabled&&next.iso==IsoWorldRequested){RedrawEverything();return;}
    if(RecipePreviewActive&&!next.fps)StopRecipePreview();
    SyncFacingTransition(Enabled,next.fps);
    Enabled=next.fps;IsoWorldRequested=next.iso;
    if(!Enabled&&!IsoWorldRequested)ResetPresentedFootHeight();
    ReleaseDirectInput();
    LastScene.reset();InvalidateVulkanDirectScene();LiveGpuShown=false;LiveGpuFrame={};ClearLiveProfile();
    PassiveDiagnostics.Event(SDL_GetTicks(),currlevel,0,Enabled?"VIEW FPS3D":IsoWorldRequested?"VIEW ISO3D":"VIEW LEGACY2D");
    CursorReleased=false;FirstPersonReleaseMouse();RedrawEverything();
}
#endif
}
void FirstPersonToggleView()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    SwitchViewControl(false);
#else
    SyncFacingTransition(Enabled,!Enabled);
    Enabled=!Enabled;
    if(!Enabled)ResetPresentedFootHeight();
    CursorReleased=false;FirstPersonReleaseMouse();RedrawEverything();
#endif
}
void FirstPersonToggleLegacyView()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    SwitchViewControl(true);
#else
    FirstPersonToggleView();
#endif
}

bool FirstPersonHandleEvent(const SDL_Event &event)
{
#ifdef FP_WIN32_DIRECT
    if(event.type==SDL_EVENT_KEY_DOWN&&SDLC_EventKey(event)==SDLK_F12&&!event.key.repeat) {
        if(ArchitectureEditorOpen){if(!ArchitectureDirty||SaveArchitectureEdits()){ArchitectureEditorOpen=false;CursorReleased=false;}}
        else {OpenArchitectureEditor();if(ArchitectureEditorOpen){CursorReleased=true;FirstPersonReleaseMouse();}}
        RedrawEverything();return true;
    }
    if(ArchitectureEditorOpen&&ArchitectureEditorAvailable()&&event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.button==SDL_BUTTON_LEFT) {
        const Point point{SDLC_EventButtonIntX(event),SDLC_EventButtonIntY(event)};
        for(int i=0;i<(ArchitectureNumericOpen?24:ArchitectureEditorSlots);++i)if(ArchitectureEditorRect(GetScreenWidth(),i).contains(point)){
            ArchitectureEditorButton(i);if(!ArchitectureEditorOpen)CursorReleased=false;RedrawEverything();return true;
        }
        if(!FirstPersonEnabled()){
            for(int i=0;i<5;++i)if(ArchitectureMapButtonRect(GetScreenWidth(),i).contains(point)){ArchitectureMapButton(i);RedrawEverything();return true;}
            if(ArchitectureMapRect(GetScreenWidth()).contains(point)){ArchitectureMapTap(point);RedrawEverything();return true;}
        }
    }
    if (event.type==SDL_EVENT_KEY_DOWN && SDLC_EventKey(event)==SDLK_F6 && !event.key.repeat) {
        ExportPassiveReport();
        return true;
    }
#endif
	// Consumed camera/movement events must still activate the native input device.
	// Otherwise switching from a controller (or the initial None state) drops WASD.
	if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP
	    || event.type == SDL_EVENT_MOUSE_MOTION || event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP)
		DetectInputMethod(event, { ControllerButton_NONE, event.type == SDL_EVENT_KEY_UP });
	if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP)
		LogVerbose("First person: key {} {}", SDLC_EventKey(event), event.type == SDL_EVENT_KEY_DOWN ? "down" : "up");
#if !defined(USE_SDL1) && !defined(USE_SDL3)
	if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
		FirstPersonResetDeviceInput();
#elif defined(USE_SDL3)
	if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST)
		FirstPersonResetDeviceInput();
#endif
	#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if (event.type == SDL_EVENT_KEY_DOWN && SDLC_EventKey(event) == SDLK_F11 && !event.key.repeat) {
        FirstPersonToggleLegacyView();
        return true;
    }
#endif
    if (event.type == SDL_EVENT_KEY_DOWN && SDLC_EventKey(event) == SDLK_F10 && !event.key.repeat) {
		FirstPersonToggleView();
		return true;
	}
	if (!FirstPersonEnabled() || MyPlayer == nullptr)
		return false;
	if (event.type == SDL_EVENT_KEY_DOWN && SDLC_EventKey(event) == SDLK_F9 && !event.key.repeat) {
		CursorReleased = !CursorReleased;
		FirstPersonReleaseMouse();
		return true;
	}
	if (CursorReleased && !Modal() && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN
	    && event.button.button == SDL_BUTTON_LEFT && SDLC_EventButtonIntY(event) < WorldHeight()) {
		CursorReleased = false;
		FirstPersonUpdateInput();
		return true; // The recapture click must not also attack.
	}
	if (Modal() || CursorReleased) {
		FirstPersonReleaseMouse();
		return false;
	}
	if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) {
		const bool down = event.type == SDL_EVENT_KEY_DOWN;
		// The native automap owns its original arrow-key panning controls.
		// WASD still moves the player while the overlay is visible.
		if (AutomapActive) {
			int mapKey = -1;
			switch (SDLC_EventKey(event)) {
			case SDLK_UP: mapKey = 0; break;
			case SDLK_DOWN: mapKey = 1; break;
			case SDLK_LEFT: mapKey = 4; break;
			case SDLK_RIGHT: mapKey = 5; break;
			default: break;
			}
			if (mapKey >= 0) {
				Keys[mapKey] = false;
				if (mapKey < 4) PendingSteps[mapKey] = false;
				return false;
			}
		}
		int index = -1;
		switch (SDLC_EventKey(event)) {
        case SDLK_F7:
            if(down&&!event.key.repeat)FirstPersonRequestSceneCapture(false);
            return true;
		case SDLK_z:
            if (down && !event.key.repeat && SniperEquipped()) SetSniperZoom(!SniperZoom);
            return SniperEquipped();
		case SDLK_F8:
			if (down && !event.key.repeat) { VerticalLook = !VerticalLook; Pitch = 0; }
			return true;
		case SDLK_x:
			if (down) Pitch = 0;
			return true;
		case SDLK_w: case SDLK_UP: index = 0; break;
		case SDLK_s: case SDLK_DOWN: index = 1; break;
		case SDLK_a: index = 2; break;
		case SDLK_d: index = 3; break;
		case SDLK_LEFT: index = 4; break;
		case SDLK_RIGHT: index = 5; break;
		case SDLK_e:
			if (down && !event.key.repeat)
				InteractWithTarget();
			return true;
		case SDLK_r:
			if (down && !event.key.repeat)
				ProcessGameAction(GameAction { GameActionType_TOGGLE_QUICK_SPELL_MENU });
			return true;
		default: break;
		}
		if (index >= 0) {
			if (down && !event.key.repeat) {
				if (index < 4) PendingSteps[index] = true;
				else Yaw += (index == 4 ? -1 : 1) * Pi / 32;
			}
			Keys[index] = down;
			return true;
		}
	}
	if (!Captured)
		FirstPersonUpdateInput();
	if (!Captured) return false;
	if (event.type == SDL_EVENT_MOUSE_MOTION) {
		Yaw = std::remainder(Yaw + event.motion.xrel * 0.0035 * (SniperZoom ? 0.3 : 1.0), 2 * Pi);
		if (VerticalLook) Pitch = AddLookPitch(Pitch,-event.motion.yrel * 0.0025 * (SniperZoom ? 0.3 : 1.0));
		return true;
	}
	if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
		const bool down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
		if (event.button.button == SDL_BUTTON_LEFT)
			AttackHeld = down;
		if (event.button.button == SDL_BUTTON_RIGHT)
			SpellHeld = down;
		if (down && MyPlayer->CanChangeAction()) {
			if (event.button.button == SDL_BUTTON_LEFT)
				Attack();
			if (event.button.button == SDL_BUTTON_RIGHT)
				CastSpell();
		}
		return true;
	}
	return false;
}

two_fronts::AimRay FirstPersonFirearmAim()
{
    if (!FirstPersonMouseLook() || MyPlayer == nullptr) return {};
    UpdateCamera();
    const auto f=Forward(Yaw);
    double maxDepth=FarPlane;
    const auto *weapon=two_fronts::FindFirearm(MyPlayer->EquippedSonoWeapon());
    if(weapon&&weapon->maxRangeTiles)maxDepth=std::min(maxDepth,double(weapon->maxRangeTiles)*std::sqrt(2.0));
    const double eye=ViewEyeHeight();
    if(Pitch<-.001)maxDepth=std::min(maxDepth,eye/-Pitch);
    if(Pitch>.001)maxDepth=std::min(maxDepth,(RoomHeight-eye)/Pitch);
    return {Camera.x, Camera.y, f.x, f.y, eye, Pitch, true,maxDepth};
}

void FirstPersonUpdateTarget()
{
	if (!FirstPersonEnabled() || MyPlayer == nullptr || Modal())
		return;
	if (!Captured && (GetMainPanel().contains(MousePosition)
	        || (IsLeftPanelOpen() && GetLeftPanel().contains(MousePosition))
	        || (IsRightPanelOpen() && GetRightPanel().contains(MousePosition))))
		return;
	UpdateCamera();
	pcursmonst = -1;
	pcursitem = -1;
	pcursinvitem = -1;
	ObjectUnderCursor = nullptr;
	PlayerUnderCursor = nullptr;
	pcursmissile = nullptr;
	pcurstrig = -1;
	pcursquest = Q_INVALID;
	InfoString = std::string_view {};
    if(ArchitectureBlankActive())return;
	const double pointerX = Captured ? GetScreenWidth() * 0.5 : MousePosition.x;
	const double focal=GetScreenWidth()/(2*PlaneScale);
    const double pointerY=Captured?WorldHeight()*.5:MousePosition.y;
    const auto basis=PerspectiveBasis::FromSlope(Pitch);
    const double screenDown=(pointerY-WorldHeight()*.5)/focal;
    const double flat=basis.cosine+basis.sine*screenDown;
    const double vertical=basis.sine-basis.cosine*screenDown;
    const Vec2 forward=Forward(Yaw)+Right(Yaw)*((pointerX-GetScreenWidth()*.5)/focal/std::max(.05,flat));
	const RayHit wall = CastRay(Camera, forward, TargetBlocked);
	// Native doors and shop counters can be solid in the target's own cell.
	// Include its center while retaining the separate wall-occlusion check.
	const double range = std::min(12.0, wall.distance + 0.75);
	double targetDepth = std::max(0.5, std::min(wall.distance - 0.2, 8.0));
	if(vertical<-.001)targetDepth=std::min(targetDepth,ViewEyeHeight()*std::max(.05,flat)/-vertical);
	const Vec2 endpoint = Camera + forward * targetDepth;
	cursPosition = { std::clamp(Tile(endpoint.x), 0, MAXDUNX - 1), std::clamp(Tile(endpoint.y), 0, MAXDUNY - 1) };
	double nearest = range;
	auto candidate = [&](Point tile, double width, double maxRange, bool allowSolidTarget = false) {
		const Projection p = Project(Camera, Yaw, { tile.x + 0.5, tile.y + 0.5 }, GetScreenWidth());
		const double aimLateral=(pointerX-GetScreenWidth()*.5)*p.depth/focal/std::max(.05,flat);
		if (p.depth <= 0 || p.depth > maxRange || p.depth > nearest || std::abs(p.lateral - aimLateral) > width)
			return false;
		const Vec2 toTarget = Vec2 { tile.x + 0.5, tile.y + 0.5 } - Camera;
		const double distance = std::hypot(toTarget.x, toTarget.y);
		const auto occluder = CastRay(Camera, toTarget * (1 / std::max(distance, 0.001)), TargetBlocked);
		if (!HasLineOfSight(occluder, distance, tile.x, tile.y, allowSolidTarget))
			return false;
		nearest = p.depth;
		cursPosition = tile;
		return true;
	};
	if (leveltype == DTYPE_TOWN) {
		for (size_t i = 0; i < Towners.size(); ++i) {
			if (Towners[i].anim && candidate(Towners[i].position, 0.5, 3.0, true)) {
				pcursmonst = static_cast<int>(i);
				InfoString = Towners[i].name;
			}
		}
	} else {
		for (size_t i = 0; !PickingInteraction && !GeometryReview() && i < ActiveMonsterCount; ++i) {
			const unsigned id = ActiveMonsters[i];
			const Monster &monster = Monsters[id];
			if (monster.hitPoints > 0 && !(monster.flags & MFLAG_HIDDEN) && IsTileVisible(monster.position.tile)
			    && candidate(monster.position.tile, 0.45, range)) {
				pcursmonst = static_cast<int>(id);
				InfoString = monster.name();
			}
		}
		for (const Player &player : Players) {
			if (PickingInteraction) break;
			if (&player != MyPlayer && player.plractive && player.isOnActiveLevel() && !player.hasNoLife()
			    && candidate(player.position.tile, 0.4, range)) {
				PlayerUnderCursor = &player;
				pcursmonst = -1;
			}
		}
	}
	if (pcursmonst >= 0 || PlayerUnderCursor != nullptr)
		return;
	nearest = std::min(range, 3.5);
	for (int i = 0; i < ActiveObjectCount; ++i) {
		Object &object = Objects[ActiveObjects[i]];
		if (!object.IsDisabled() && object.selectionRegion != SelectionRegion::None && candidate(object.position, 0.7, 3.5, true)) {
			ObjectUnderCursor = &object;
			if (object._oDoorFlag)
				InfoString = std::string_view(object._oVar4 == 0 ? "Open door" : object._oVar4 == 2 ? "Door blocked - clear the doorway" : "Close door (open)");
			else InfoString = object.name();
		}
	}
	for (int i = 0; i < ActiveItemCount; ++i) {
		const int id = ActiveItems[i];
		const Item &item = Items[id];
		// A nearby item behind the camera must not steal E from the door or
		// stairs being aimed at. Use the same visible-forward test as objects.
		if (item.selectionRegion != SelectionRegion::None && candidate(item.position, 0.6, 2.5)) {
			pcursitem = static_cast<int8_t>(id);
			ObjectUnderCursor = nullptr;
			cursPosition = item.position;
			InfoString = std::string_view(item._iIdentified ? item._iIName : item._iName);
		}
	}
	if (pcursitem >= 0 || ObjectUnderCursor != nullptr)
		return;
	for (Missile &missile : Missiles) {
		if ((missile._mitype == MissileID::TownPortal || missile._mitype == MissileID::RedPortal)
		    && candidate(missile.position.tile, 0.7, 3.5)) {
			pcursmissile = &missile;
			InfoString = std::string_view(missile._mitype == MissileID::TownPortal ? "Town Portal" : "Red Portal");
		}
	}
	if (pcursmissile != nullptr)
		return;
	for (int i = 0; i < numtrigs; ++i) {
		if (candidate(trigs[i].position, 0.8, 4.0, true)) {
			pcurstrig = i;
			InfoString = std::string_view("Use stairs");
		}
	}
	if (pcurstrig < 0) {
		for (const Quest &quest : Quests) {
			if (quest._qidx != Q_BETRAYER && currlevel == quest._qlevel && quest._qslvl != 0
			    && candidate(quest.position, 0.8, 4.0, true)) {
				pcursquest = quest._qidx;
				InfoString = std::string_view("Enter quest area");
			}
		}
	}
}

void FirstPersonGameTick()
{
    if (SniperZoom && !SniperEquipped()) SetSniperZoom(false);
    if(!Enabled)ApplyPendingIsoFacing();
    if (AutoQaSession || QaSandboxMenuOpen || !FirstPersonQaSandboxAllowTick()) return;
	if (!FirstPersonMouseLook() || MyPlayer == nullptr || Modal())
		return;
	FirstPersonUpdateTarget();
	if (MyPlayer->hasNoLife() || MyPlayer->_pLvlChanging)
		return;
	const bool ranged=MyPlayer->UsesRangedWeapon()||two_fronts::FindFirearm(MyPlayer->EquippedSonoWeapon())!=nullptr;
    const bool movingRangedAttack=FpsRangedMovementAllowed(FirstPersonMouseLook(),gbIsMultiplayer,leveltype==DTYPE_TOWN,MyPlayer->_pmode==PM_RATTACK,ranged);
    const bool actionReady=MyPlayer->CanChangeAction();
    if (!ArchitectureBlankActive()&&!actionReady&&!movingRangedAttack)
		return;
	double forward = static_cast<int>(Keys[0] || PendingSteps[0]) - static_cast<int>(Keys[1] || PendingSteps[1]);
	double sideways = static_cast<int>(Keys[3] || PendingSteps[3]) - static_cast<int>(Keys[2] || PendingSteps[2]);
	bool attack = AttackHeld;
	bool spell = SpellHeld;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if (GamepadCaptured) {
        const auto move=ControllerMoveAxes(leftStickX,leftStickY);
        forward=move.y;sideways=move.x;
        if (forward==0 && sideways==0) {
            const auto dir=GetLeftStickOrDpadDirection(true);
            forward=(dir.y==AxisDirectionY_UP)-(dir.y==AxisDirectionY_DOWN);
            sideways=(dir.x==AxisDirectionX_RIGHT)-(dir.x==AxisDirectionX_LEFT);
        }
        attack=leveltype!=DTYPE_TOWN && ControllerActionHeld==GameActionType_PRIMARY_ACTION;
        spell=ControllerActionHeld==GameActionType_CAST_SPELL;
    }
	if (TouchCaptured) {
		const auto &pad = VirtualGamepadState;
		const Displacement offset = pad.directionPad.position - pad.directionPad.area.position;
		const Vec2 stick = TouchStickMovement(offset.deltaX, offset.deltaY, pad.directionPad.area.radius);
		forward = stick.x;
		sideways = stick.y;
		attack = pad.isActive && leveltype != DTYPE_TOWN && pad.primaryActionButton.isHeld;
		spell = pad.isActive && pad.spellActionButton.isHeld;
		if (!pad.isActive)
			forward = sideways = 0;
	}
#endif
	const Vec2 movement = CameraMovement(Yaw, forward, sideways);
	const double length = std::hypot(movement.x, movement.y);
    if(ArchitectureBlankActive()) {
        if(!ArchitectureBlankCameraReady) {
            ArchitectureBlankCamera=Camera;ArchitectureBlankCameraReady=true;
        }
        if(length>=.01) {
            const auto next=ArchitectureFreeCameraStep(ArchitectureBlankCamera,movement,MAXDUNX,MAXDUNY);
            if(!RecipePreviewActive||RecipePreviewCollision.StepFits(ArchitectureBlankCamera,next))ArchitectureBlankCamera=next;
            Camera=ArchitectureBlankCamera;RedrawViewport();
        }
        PendingSteps.fill(false);
        return;
    }

    // Native attack/path/interaction animations retain authority. Free movement
    // starts from the actual tile after such actions, not a stale camera offset.
    if (!gbIsMultiplayer && (MyPlayer->_pmode == PM_STAND || movingRangedAttack)) {
        if (!FreeMatchesPlayer()) {
            FreePosition = { MyPlayer->position.tile.x + 0.5, MyPlayer->position.tile.y + 0.5 };
            FreePrevious = FreePosition;
            // Exactly one authoritative occupancy tag in standing free mode.
            FixPlrWalkTags(*MyPlayer);
            MyPlayer->occupyTile(MyPlayer->position.tile, false);
            FreeValid = true;
        }
        FreePrevious = FreePosition;
        FreeTickTime = SDL_GetTicks();
        if (length >= 0.01) {
            // Never clear a queued ranged attack or restart the native attack animation.
            if(!movingRangedAttack)MyPlayer->Stop();
            PendingSteps.fill(false);
            // Approximate the native walk duration from the class's animation
            // frames; tune run-in-town and class balance with measured tests.
            const int frames = std::max(4, int(MyPlayer->_pWFrames) + (leveltype == DTYPE_TOWN && sgGameInitInfo.bRunInTown ? -2 : 2));
            const double distance = std::min(1.0, length) / frames;
            std::vector<Vec2> actors;
            if (leveltype != DTYPE_TOWN) {
                for (size_t i = 0; i < ActiveMonsterCount; ++i) {
                    const Monster &monster = Monsters[ActiveMonsters[i]];
                    if (monster.hasNoLife()) continue;
                    const Vec2 center = ActorLocation(monster.position.tile, monster.animInfo, monster.direction, monster.isWalking(),!FirstPersonQaSandboxActorsFrozen());
                    if (std::hypot(center.x-FreePosition.x, center.y-FreePosition.y) < 3.0)
                        actors.push_back(center);
                }
            }
            const auto fits = [&](Vec2 p) {
                const Point tile { Tile(p.x), Tile(p.y) };
                if(!InDungeonBounds(tile))return false;
                if(!PosOkPlayer(*MyPlayer,tile)) {
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
                    const auto *object=FindObjectAtPosition(tile);
                    if(object&&object->_oSolidFlag)ReportCollisionReason(tile,"dynamic-solid-object");
                    else if(dMonster[tile.x][tile.y]!=0)ReportCollisionReason(tile,"actor");
#endif
                    return false;
                }
                return FreeCircleFits(p, FreeBlocked) && AuthoredFreeFits(p) && ActorFits(p, actors);
            };
            // QA speed uses two ordinary collision-checked substeps.
            const int substeps = (QaSandboxSession?QaMode:FirstPersonQaEnabled()) ? 2 : 1;
            for (int step = 0; step < substeps; ++step) {
                const Vec2 next = SlideActors(FreePosition, movement * (distance / length), actors, fits);
                const Point tile { Tile(next.x), Tile(next.y) };
                if (tile == MyPlayer->position.tile || FirstPersonCommitFreeTile(*MyPlayer, tile))
                    FreePosition = next;
                else
                    break;
            }
            // Fire from the newly committed position, respecting the native
            // animation/fire clock and equipment. Melee movement stays unchanged.
            if(attack&&ranged&&leveltype!=DTYPE_TOWN&&actionReady){UpdateCamera();Attack();}
            RedrawViewport();
            return;
        }
    } else if (MyPlayer->isWalking()) {
        FreeValid = false;
    }
	if (length < 0.01) {
		PendingSteps.fill(false);
		MovementError = PreviousMovement = { 0, 0 };
		if (actionReady) {
            if (attack) Attack();
            else if (spell) CastSpell();
        }
		return;
	}
	const Vec2 direction = movement * (1 / length);
	PendingSteps.fill(false);
	if (direction.x * PreviousMovement.x + direction.y * PreviousMovement.y < 0.5)
		MovementError = { 0, 0 };
	PreviousMovement = direction;
	const Point origin = MyPlayer->position.future;
	const Vec2 step = SteeredStep(direction, MovementError, [&](int dx, int dy) {
		const Point destination = origin + Displacement { dx, dy };
		return InDungeonBounds(destination) && CanStep(origin, destination) && PosOkPlayer(*MyPlayer, destination);
	});
	const Point destination = origin + Displacement { static_cast<int>(step.x), static_cast<int>(step.y) };
	if (destination != origin)
		NetSendCmdLoc(MyPlayerId, true, CMD_WALKXY, destination);
}

// Opt-in developer smoke check. Uses the normal level loader and an isolated QA character/profile.
void FirstPersonSetDiagnostics(const char *directory, bool tour)
{
	DiagnosticDirectory = directory;
	DiagnosticTour = tour;
	DiagnosticGameplay = std::getenv("DEVILUTIONX_FP_CHECK_GAMEPLAY") != nullptr;
	if (const char *endLevel = std::getenv("DEVILUTIONX_FP_CHECK_END_LEVEL"))
		DiagnosticEndLevel = std::clamp(std::atoi(endLevel), 0, 16);
	if (const char *firstLevel = std::getenv("DEVILUTIONX_FP_CHECK_FIRST_LEVEL"))
		DiagnosticFirstLevel = std::clamp(std::atoi(firstLevel), 0, DiagnosticEndLevel);
	if (const char *dwell = std::getenv("DEVILUTIONX_FP_TOUR_DWELL_MS"))
		DiagnosticTourDwell = std::clamp(std::atoi(dwell), 1000, 30000);
	if (const char *quest = std::getenv("DEVILUTIONX_FP_CHECK_QUEST"))
		DiagnosticQuest = std::clamp(std::atoi(quest), 0, 5);
}
bool FirstPersonDiagnosticsEnabled() { return !DiagnosticDirectory.empty(); }

void FirstPersonDiagnosticTick()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    // Observe all seven classes in native 2D and both 3D views. No input reads
    // with side effects, no simulation changes. Sample more often than the event log.
    static two_fronts::MotionWatch movementWatch;
    static uint64_t lastSample=0,lastEvent=0;
    static int lastClass=-1,lastView=-1,lastLevel=-1,lastX=0,lastY=0,lastMode=-1,lastFrame=-1;
    if(MyPlayer!=nullptr&&gbRunGame&&!gbIsMultiplayer){
        const auto now=SDL_GetTicks();
        if(now-lastSample>=100){
            lastSample=now;
            const auto &p=*MyPlayer;
            const int id=static_cast<int>(p._pClass),view=Enabled?2:FirstPersonIsoWorldEnabled()?1:0;
            const auto &pad=VirtualGamepadState;
            const auto offset=pad.directionPad.position-pad.directionPad.area.position;
            const Vec2 touch=pad.isActive?TouchStickMovement(offset.deltaX,offset.deltaY,pad.directionPad.area.radius):Vec2{};
            const bool touchInput=ControlDevice==ControlTypes::VirtualGamepad&&std::hypot(touch.x,touch.y)>.10;
            const bool gamepadInput=ControlDevice==ControlTypes::Gamepad&&std::hypot(leftStickX,leftStickY)>.15;
            const bool keyInput=Enabled&&(Keys[0]||Keys[1]||Keys[2]||Keys[3]||PendingSteps[0]||PendingSteps[1]||PendingSteps[2]||PendingSteps[3]);
            const bool input=touchInput||gamepadInput||keyInput;
            const bool pending=p.walkpath[0]!=WALK_NONE||p.isWalking();
            const bool effective=gbActive&&gbProcessPlayers&&PauseMode==0&&!p._pLvlChanging&&!p.hasNoLife()&&!Modal()&&!QaSandboxMenuOpen;
            // FPS progress can occur inside one tile; compare centitile position.
            const int x=view==2&&FreeValid?int(FreePosition.x*100):p.position.tile.x*100;
            const int y=view==2&&FreeValid?int(FreePosition.y*100):p.position.tile.y*100;
            const int mode=int(p._pmode),frame=int(p.AnimInfo.currentFrame);
            const bool same=id==lastClass&&view==lastView&&currlevel==lastLevel;
            if(!same)movementWatch.Sample(now,currlevel,x,y,false,false);
            const bool stall=movementWatch.Sample(now,currlevel,x,y,input||pending,effective);
            PassiveDiagnostics.movement.Add(id,view,input,pending,p.isWalking(),effective,same&&(x!=lastX||y!=lastY),same&&(mode!=lastMode||frame!=lastFrame),stall);
            if(!same||stall||now-lastEvent>=1000){
                lastEvent=now;
                const std::string prefix="MOVE class="+std::to_string(id)+" view="+std::to_string(view);
                if(stall)PassiveDiagnostics.Event(now,currlevel,0,prefix+" suspected stall >=3s (input/path, no position progress; collision possible)");
                PassiveDiagnostics.Event(now,currlevel,0,prefix+" mode="+std::to_string(mode)+" frame="+std::to_string(frame)+"/"+std::to_string(p.AnimInfo.numberOfFrames)
                    +" tile="+std::to_string(p.position.tile.x)+","+std::to_string(p.position.tile.y)+" future="+std::to_string(p.position.future.x)+","+std::to_string(p.position.future.y)
                    +" pos100="+std::to_string(x)+","+std::to_string(y)+" path0="+std::to_string(int(p.walkpath[0]))+" action="+std::to_string(int(p.destAction)));
                PassiveDiagnostics.Event(now,currlevel,0,prefix+" input="+std::to_string(int(ControlDevice))+" touch="+std::to_string(int(touch.x*100))+","+std::to_string(int(touch.y*100))
                    +" stick="+std::to_string(int(leftStickX*100))+","+std::to_string(int(leftStickY*100))+" key="+std::to_string(keyInput)
                    +" captured="+std::to_string(TouchCaptured)+","+std::to_string(GamepadCaptured)+" active="+std::to_string(gbActive)+" process="+std::to_string(gbProcessPlayers)
                    +" pause="+std::to_string(int(PauseMode))+" modal="+std::to_string(Modal())+" changing="+std::to_string(p._pLvlChanging)+" effective="+std::to_string(effective));
            }
            lastClass=id;lastView=view;lastLevel=currlevel;lastX=x;lastY=y;lastMode=mode;lastFrame=frame;
        }
    }else{
        lastClass=-1;
        movementWatch.Sample(0,0,0,0,false,false);
    }
    if ((!gbActive || !LiveGpuRequested() || AutoQaSession)
        && (DirectSurfaceRequested || DirectPrepared || DirectShown)) {
        StopDirectPresentation();ResetVulkanWorldFrame();LiveGpuShown=false;LiveGpuFrame={};ClearLiveProfile();
    }
#ifdef __ANDROID__
    if(ActorMakerEnabled)WorkshopPollQueue();
    if(NativeBenchPending&&leveltype!=DTYPE_TOWN&&SandboxReady()){
        NativeBenchPending=false;
        NativeBenchEnter();
    }
    if(NativeBenchActive()){
        // Sample native phase alongside the existing per-frame timing stream.
        // The event ring is bounded; frame aggregates are separate; no pixel data.
        static uint64_t lastSample=0;
        const auto now=SDL_GetTicks();
        if(now-lastSample>=1000){
            lastSample=now;
            for(const auto &actor:NativeBenchActors)if(NativeBenchContains(actor.index)){
                const auto &m=Monsters[actor.index];
                PassiveDiagnostics.Event(now,currlevel,uint64_t(1)<<20,"ACTOR_BENCH sample id="+std::to_string(actor.index)
                    +" type="+std::to_string(actor.type)+" mode="+std::to_string(unsigned(m.mode))
                    +" frame="+std::to_string(int(m.animInfo.currentFrame))+" frames="+std::to_string(int(m.animInfo.numberOfFrames))
                    +" frozen="+std::to_string(FirstPersonQaSandboxActorsFrozen()));
            }
        }
    }
    if (AutoQaSession) { TickAutoQa(); return; }
    if(QaSandboxSession) {
        if(MyPlayer!=nullptr&&!gbIsMultiplayer&&gbRunGame) {
            if(QaSandboxMenuOpen&&Modal())QaSandboxMenuOpen=false;
            if(FirstPersonQaSandboxUnlimited()&&!MyPlayer->hasNoLife()&&!MyPlayer->_pLvlChanging) {
                MyPlayer->RestoreFullLife();MyPlayer->RestoreFullMana();
            }
        }
        return;
    }
#endif
#endif
	if (DiagnosticDirectory.empty() || MyPlayer == nullptr)
		return;
	PauseMode = 0;
	gbActive = true;
	MyPlayer->_pInvincible = true;
	if (DiagnosticQuest != 0 && !setlevel && !MyPlayer->_pLvlChanging) {
		if (DiagnosticQuest == SL_MAZE) {
			LogError("First person: Maze is an unused native set-map slot");
			gbRunGame = false;
			return;
		}
		setlvltype = DiagnosticQuest == SL_BONECHAMB ? DTYPE_CATACOMBS : DiagnosticQuest == SL_POISONWATER ? DTYPE_CAVES : DTYPE_CATHEDRAL;
		StartNewLvl(*MyPlayer, WM_DIABSETLVL, DiagnosticQuest);
		return;
	}
	if (currlevel < DiagnosticFirstLevel && !MyPlayer->_pLvlChanging) {
		DungeonSeeds[DiagnosticFirstLevel] = 0xD1AB1000U + DiagnosticFirstLevel * 7919;
		LevelSeeds[DiagnosticFirstLevel].reset();
		StartNewLvl(*MyPlayer, WM_DIABNEXTLVL, DiagnosticFirstLevel);
		return;
	}
	if (const char *review = std::getenv("DEVILUTIONX_FP_OBJECT_VIEW")) {
		const int map = currlevel + (setlevel ? 100 * static_cast<int>(setlvlnum) : 0);
		if (leveltype != DTYPE_TOWN && !MyPlayer->_pLvlChanging && DiagnosticObjectMap != map) {
			for (int i = 0; i < ActiveObjectCount; ++i) {
				const Object &object = Objects[ActiveObjects[i]];
				const bool match = std::string_view(review) == "sarc" ? object._otype == OBJ_SARC || object._otype == OBJ_L5SARC : object._oDoorFlag;
				if (match && (DiagnosticStandNear(object.position, 3) || DiagnosticStandNear(object.position, 2) || DiagnosticStandNear(object.position))) {
					Log("First person: geometry review at native object {},{}", object.position.x, object.position.y);
					break;
				}
			}
			DiagnosticObjectMap = map;
		}
	}
	if (DiagnosticGameplay && !DiagnosticGameplayTick()) return;
	if (!DiagnosticAdvance)
		return;
	DiagnosticAdvance = false;
	if (DiagnosticQuest != 0 && setlevel) {
		Log("First person: native quest map {} rendered in four directions", DiagnosticQuest);
		gbRunGame = false;
		gbRunGameResult = false;
		return;
	}
	if (currlevel >= DiagnosticEndLevel) {
		if (DiagnosticEndLevel < 16) Log("First person: visual check completed through level {}", currlevel);
		else Log(DiagnosticTour ? "First person: representative campaign render tour completed" : "First person: all 17 campaign levels rendered successfully");
		gbRunGame = false;
		gbRunGameResult = false;
		return;
	}
	const int next = DiagnosticTour
	    ? (currlevel == 0 ? 1 : currlevel == 1 ? 5 : currlevel == 5 ? 9 : currlevel == 9 ? 13 : 16)
	    : currlevel + 1;
	DungeonSeeds[next] = 0xD1AB1000U + next * 7919;
	LevelSeeds[next].reset();
	StartNewLvl(*MyPlayer, WM_DIABNEXTLVL, next);
}

void FirstPersonDiagnosticFrame(const Surface &out)
{
#ifdef __ANDROID__
    // Capture the composed logical game surface, HUD and GPU inset at the
    // exact pending camera sample. SDL's separate touch overlay is excluded.
    if(AutoQaSession&&AutoQaGpu&&AutoQaPending&&!AutoQaShotName.empty()) {
        const std::string path=AutoQaEvidenceDir+AutoQaShotName;
        DrawHalfTransparentRectTo(out,8,150,std::max(0,out.w()-16),24);
        DrawString(out,VkWorldLabel+" "+VkWorldPreview.detail,
            Rectangle{{10,150},{std::max(0,out.w()-20),24}},
            {.flags=UiFlags::ColorWhite|UiFlags::VerticalCenter});
#ifdef USE_SDL3
        const bool saved=SDL_SaveBMP(out.surface,path.c_str());
#else
        const bool saved=SDL_SaveBMP(out.surface,path.c_str())==0;
#endif
        if(!saved)std::remove(path.c_str());
        AutoQaLog(std::string(saved?"SHOT OK ":"SHOT ERR ")+AutoQaShotName
            +(saved?std::string():" "+std::string(SDL_GetError())));
        AutoQaShotName.clear();
    }
#endif
	if (DiagnosticDirectory.empty() || MyPlayer == nullptr || MyPlayer->_pLvlChanging)
		return;
	const int diagnosticMap = currlevel + (setlevel ? 100 * static_cast<int>(setlvlnum) : 0);
	if (GeometryReview())
		DrawString(out, "DEVELOPER GEOMETRY REVIEW - ACTORS HIDDEN", Rectangle { { 12, 12 }, { out.w() - 24, 25 } }, { .flags = UiFlags::ColorGold });
	if (DiagnosticGameplay) {
		DrawString(out, "DEVELOPER GAMEPLAY CHECK", Rectangle { { 12, 12 }, { out.w() - 24, 25 } }, { .flags = UiFlags::ColorGold });
		if (!GameplayShot.empty()) {
			SDL_SaveBMP(out.surface, (DiagnosticDirectory + "/" + GameplayShot + ".bmp").c_str());
			GameplayShot.clear();
		}
		if (leveltype == DTYPE_TOWN ? !GameplayTownDone : !GameplayDungeonDone) return;
	}
	if (DiagnosticLevel != diagnosticMap) {
		DiagnosticLevel = diagnosticMap;
		DiagnosticFrame = 0;
		DiagnosticStart = SDL_GetTicks();
		DiagnosticStageTime = DiagnosticStart;
		DiagnosticEntryYaw = Yaw;
		FindTerrainDefaults();
		for (int x = 0; x < MAXDUNX; ++x)
			for (int y = 0; y < MAXDUNY; ++y)
				if (dPiece[x][y] > 0) GetTexture(dPiece[x][y]);
	}
	if (DiagnosticAdvance)
		return;
	const uint32_t now = SDL_GetTicks();
	const uint32_t dwell = DiagnosticTour ? DiagnosticTourDwell : 750;
	if (DiagnosticFrame < 4) {
		if (now - DiagnosticStart < dwell) {
			if (DiagnosticTour) {
				Yaw = DiagnosticEntryYaw + (now - DiagnosticStart) * (Pi / 2) / dwell;
				DrawString(out, "DEVELOPER RENDER TOUR", Rectangle { { 12, 12 }, { out.w() - 24, 25 } }, { .flags = UiFlags::ColorGold });
			}
			return;
		}
		if (leveltype == DTYPE_TOWN && !DiagnosticTour && !DiagnosticMovementChecked) {
			if (!DiagnosticMovementStarted) {
				for (int direction = 0; direction < 8; ++direction) {
					const double angle = direction * Pi / 4;
					const Vec2 forward = Forward(angle);
					const Point destination = MyPlayer->position.future + Displacement { StepComponent(forward.x), StepComponent(forward.y) };
					if (!InDungeonBounds(destination) || !CanStep(MyPlayer->position.future, destination) || !PosOkPlayer(*MyPlayer, destination))
						continue;
					Yaw = angle;
					DiagnosticMovementDestination = destination;
					Log("First person: movement start at {},{} toward {},{}; capture={}, modal={}, action={}, changing={}", MyPlayer->position.tile.x, MyPlayer->position.tile.y, destination.x, destination.y, Captured, Modal(), MyPlayer->CanChangeAction(), MyPlayer->_pLvlChanging);
					SDL_Event input {};
#if defined(USE_SDL3)
					input.key.key = SDLK_w;
#else
					input.key.keysym.sym = SDLK_w;
#endif
					input.type = SDL_EVENT_KEY_DOWN;
					FirstPersonHandleEvent(input);
					input.type = SDL_EVENT_KEY_UP;
					FirstPersonHandleEvent(input);
					DiagnosticMovementStarted = true;
					DiagnosticStart = now;
					return;
				}
				LogError("First person: no walkable diagnostic movement destination");
				DiagnosticMovementChecked = true;
				return;
			} else {
				if (now - DiagnosticStart < 1000 || (MyPlayer->isWalking() && now - DiagnosticStart < 5000))
					return;
				if (MyPlayer->position.tile == DiagnosticMovementDestination)
					Log("First person: W key down/up completed one native tile step");
				else
					LogError("First person: native keyboard movement check failed; ended at {},{}; capture={}, modal={}, held={}, pending={}", MyPlayer->position.tile.x, MyPlayer->position.tile.y, Captured, Modal(), Keys[0], PendingSteps[0]);
				DiagnosticMovementChecked = true;
				return; // Render the restored facing before exporting the viewport.
			}
		}
		DiagnosticFrame = 4;
	} else {
		if (now - DiagnosticStageTime < (DiagnosticTour ? 2000U : 500U))
			return;
		++DiagnosticFrame;
	}
	DiagnosticStageTime = now;
	if (DiagnosticFrame == 4 && !DiagnosticTour)
		ExportTerrainAtlas();
	std::string label = "level-" + std::to_string(currlevel);
	if (setlevel) label = "quest-" + std::to_string(static_cast<int>(setlvlnum));
	if (leveltype == DTYPE_TOWN && DiagnosticFrame > 4) {
		constexpr const char *Panels[] = { "town-inventory", "town-character", "town-spells", "town-isometric" };
		label = Panels[std::min(DiagnosticFrame - 5, 3)];
	}
	if (leveltype != DTYPE_TOWN && !DiagnosticTour && DiagnosticFrame > 4)
		label += DiagnosticFrame == 8 ? "-isometric" : "-view-" + std::to_string(DiagnosticFrame - 4);
	const std::string name = DiagnosticDirectory + "/" + label + ".bmp";
	LogVerbose("First person: capture {} camera {},{} yaw {} tile {} properties {} stairs {}", label, Camera.x, Camera.y, Yaw, dPiece[Tile(Camera.x)][Tile(Camera.y)], static_cast<int>(SOLData[dPiece[Tile(Camera.x)][Tile(Camera.y)]]), StairTiles[Tile(Camera.x)][Tile(Camera.y)]);
	if (SDL_SaveBMP(out.surface, name.c_str()) != 0)
		LogError("First person: screenshot export failed: {}", SDL_GetError());
	Log("First person: campaign level {} rendered; {} terrain textures decoded", currlevel, TileTextures.size());
	if (DiagnosticFrame == 4 && !DiagnosticTour) {
		DrawAutomap(out);
		SDL_SaveBMP(out.surface, (DiagnosticDirectory + "/" + label + "-navigation.bmp").c_str());
	}
	if (leveltype == DTYPE_TOWN) {
		switch (DiagnosticFrame) {
		case 4: ProcessGameAction(GameAction { GameActionType_TOGGLE_INVENTORY }); return;
		case 5:
			if (!invflag) LogError("First person: inventory check failed");
			ProcessGameAction(GameAction { GameActionType_TOGGLE_INVENTORY });
			ProcessGameAction(GameAction { GameActionType_TOGGLE_CHARACTER_INFO }); return;
		case 6:
			if (!CharFlag) LogError("First person: character panel check failed");
			ProcessGameAction(GameAction { GameActionType_TOGGLE_CHARACTER_INFO });
			ProcessGameAction(GameAction { GameActionType_TOGGLE_QUICK_SPELL_MENU }); return;
		case 7:
			if (!SpellSelectFlag) LogError("First person: spell menu check failed");
			ProcessGameAction(GameAction { GameActionType_TOGGLE_QUICK_SPELL_MENU });
			Enabled = false; return;
		case 8:
			Enabled = true;
			Log("First person: inventory, character, spell menu, and isometric view checks passed");
			break;
		default: break;
		}
	}
	if (leveltype != DTYPE_TOWN && !DiagnosticTour) {
		if (DiagnosticFrame < 7) { Yaw += Pi / 2; return; }
		if (DiagnosticFrame == 7) { Enabled = false; return; }
		Enabled = true;
	}
	DiagnosticAdvance = true;
}

namespace {
fp::ViewState HelysKayoViewState()
{
    return {float(Camera.x),float(Camera.y),float(Yaw),float(std::tan(Pitch))};
}
fp::Camera HelysKayoCamera()
{
    return {{float(Camera.x),float(Camera.y)},float(ViewEyeHeight()),0};
}
}
namespace fp {
const ViewState &GetViewState() { static ViewState state{};state=HelysKayoViewState();return state; }
const Camera &GetCamera() { static Camera camera{};camera=HelysKayoCamera();return camera; }
const Stride &GetStride() { static const Stride stride{};return stride; }
bool IsFirstPersonActive() { return FirstPersonEnabled(); }
bool IsThirdPerson() { return false; } // Helys supports FPS and iso, not upstream third person.
}

void FirstPersonSetKayoSceneProvider(first_person::KayoSceneProvider provider)
{
    if(KayoProvider==provider)return;
    KayoProvider=provider;
    TerrainProps.clear();TerrainPropsReady=false;KayoWholeWorld=false;KayoSourceTerrain=false;KayoSourceStructures=false;KayoSourceAttempted=false;KayoTownTerrain=false;KayoTownGroundBatches.clear();
    LastScene.reset();
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    InvalidateVulkanDirectScene();
#endif
    RedrawEverything();
}

void FirstPersonSetKayoCleanGridProvider(first_person::KayoCleanGridProvider provider)
{
    if(KayoGridProvider==provider)return;
    KayoGridProvider=provider;
    TerrainProps.clear();TerrainPropsReady=false;KayoWholeWorld=false;KayoSourceTerrain=false;KayoSourceStructures=false;KayoSourceAttempted=false;KayoTownTerrain=false;KayoTownGroundBatches.clear();
    LastScene.reset();
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    InvalidateVulkanDirectScene();
#endif
    RedrawEverything();
}

void FirstPersonRequestSceneCapture(bool continuous)
{
    CaptureEveryFrame=continuous;
    CaptureNextFrame=true;
    CaptureFailed=false;
}
std::shared_ptr<const first_person::SceneFrame> FirstPersonLastScene()
{
    return LastScene;
}

namespace {
void VisitSceneObjects(const Surface &out,std::vector<float> &pixelDepths,double horizon,double focal,int height)
{
    const int width=out.w();
    const Vec2 forward=Forward(Yaw);
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    const auto staticStart = LiveProfileClock::now();
#endif
	DrawTerrainProps(out, pixelDepths, horizon, focal, height);
	if(!ArchitectureBlankActive()&&!KayoWholeWorldActive())DrawStairways(out, pixelDepths, horizon, focal, height);
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    const double staticMs = LiveElapsed(staticStart);
    if (PassiveFrameActive && LiveGpuCapture && staticMs >= 15) {
        char event[120];
        std::snprintf(event, sizeof(event), "STATIC OBJECT CAPTURE %.2f ms (stairs/native props)", staticMs);
        PassiveDiagnostics.Event(SDL_GetTicks(), currlevel, PassiveUiMask(), event);
    }
#endif

	static std::vector<Billboard> sprites;
	sprites.clear();
    ReliefEvidence={};
    ReliefEvidence.captured=true;ReliefEvidence.iso=IsoCapture;ReliefEvidence.mode=ReliefMode;
	if (leveltype == DTYPE_TOWN) {
		for (const Towner &towner : Towners) {
			if (towner.anim)
				AddSprite(sprites, towner.position, towner.currentSprite(), 1.8, 0, nullptr, true,
                    { SceneEntityKind::Towner, unsigned(&towner - &Towners[0]) });
		}
		if (pSpecialCels&&!ArchitectureBlankActive()&&!KayoWholeWorldActive()) {
			for (int x = std::max(0, Tile(Camera.x) - 20); x < std::min(MAXDUNX, Tile(Camera.x) + 21); ++x) {
				for (int y = std::max(0, Tile(Camera.y) - 20); y < std::min(MAXDUNY, Tile(Camera.y) + 21); ++y) {
					const int frame = dSpecial[x][y] - 1;
                    if(frame>=0&&TownVegetationSpecialClaimed[size_t(x)*MAXDUNY+y]==uint8_t(dSpecial[x][y]))continue;
					if (frame >= 0 && frame < static_cast<int>(pSpecialCels->numSprites()))
						AddSprite(sprites, { x, y }, (*pSpecialCels)[frame], 2.6, 0.6, nullptr, false,
                            { SceneEntityKind::Scenery, unsigned(x * MAXDUNY + y), uint64_t(frame) });
				}
			}
		}
	} else {
		for (size_t i = 0; !GeometryReview() && i < ActiveMonsterCount; ++i) {
			const Monster &monster = Monsters[ActiveMonsters[i]];
            if(NativeBenchActive()&&!NativeBenchContains(ActiveMonsters[i]))continue;
			if (!monster.animInfo.sprites || (monster.flags & MFLAG_HIDDEN) || (!NativeBenchActive()&&!IsTileLit(monster.position.tile)))
				continue;
			const Vec2 position = ActorLocation(monster.position.tile, monster.animInfo, monster.direction, monster.isWalking(),!FirstPersonQaSandboxActorsFrozen());
			const Projection p = Project(Camera, Yaw, position, width);
			if (IsoCapture?!IsoCaptureNear(position,3):CollectOnly?std::hypot(position.x-Camera.x,position.y-Camera.y)>FarPlane+3:(p.depth < 0.05 || p.depth > FarPlane))
				continue;
			const uint8_t *trn = monster.mode == MonsterMode::Petrified ? StoneTable.data() : monster.uniqueMonsterTRN.get();
            const bool requestWarp=ActorMakerEnabled&&!NativeBenchActive()&&!IsoCapture&&ActorWarpEnabled&&ReliefMode!=ActorReliefMode::Off;
            std::optional<ClxSprite> neighbor;double weight=0;
            const auto sprite=IsoCapture?(*monster.animInfo.sprites)[monster.animInfo.getFrameToUseForRendering(!FirstPersonQaSandboxActorsFrozen())]:MonsterSprite(monster,position,requestWarp,&neighbor,&weight);
            sprites.push_back({position,sprite,trn,NativeBenchActive()?0:LightAt(monster.position.tile.x,monster.position.tile.y,p.depth),1.8,0,false,
                {SceneEntityKind::Monster,unsigned(ActiveMonsters[i])},requestWarp,neighbor,weight});
		}
		for (int i = 0; !NativeBenchActive()&&i < ActiveObjectCount; ++i) {
			const Object &object = Objects[ActiveObjects[i]];
			if (!object._oAnimData || object._oDelFlag) continue;
            if(const auto* meshes=KayoObjectGeometry(object,unsigned(ActiveObjects[i]))) {
                const SoftwareMeshView view{Camera,Yaw,ViewEyeHeight(),horizon,focal,height};
                for(const auto& mesh:*meshes) {
                    const auto projection=Project(Camera,Yaw,mesh.center,width);
                    if(IsoCapture?!IsoCaptureNear(mesh.center,mesh.radius):CollectOnly?std::hypot(mesh.center.x-Camera.x,mesh.center.y-Camera.y)>FarPlane+mesh.radius:!mesh.Visible(projection,PlaneScale,FarPlane))continue;
                    const int light=LightAt(Tile(mesh.center.x),Tile(mesh.center.y),std::max(0.,projection.depth));
                    for(const auto& face:mesh.faces)SubmitSceneTriangle(out,pixelDepths,view,{face.vertices,KayoMeshMaterial(mesh,face,light)});
                }
                continue;
            }
            AddSprite(sprites, object.position, object.currentSprite(), object._oDoorFlag ? 2.5 : 1.7, 0, nullptr,
                object._oDoorFlag || object.IsChest() || object.IsBarrel() || object._otype == OBJ_SARC || object._otype == OBJ_L5SARC,
                { SceneEntityKind::Object, unsigned(ActiveObjects[i]), uint64_t(object._otype) });
		}
		for (int x = std::max(0, Tile(Camera.x) - 16); !NativeBenchActive()&&x < std::min(MAXDUNX, Tile(Camera.x) + 17); ++x) {
			for (int y = std::max(0, Tile(Camera.y) - 16); y < std::min(MAXDUNY, Tile(Camera.y) + 17); ++y) {
				const uint8_t data = static_cast<uint8_t>(dCorpse[x][y]);
				if ((data & 31) == 0 || !IsTileLit({ x, y }))
					continue;
				const Corpse &corpse = Corpses[(data & 31) - 1];
				if (corpse.sprites)
					AddSprite(sprites, { x, y }, corpse.spritesForDirection(static_cast<Direction>(data >> 5))[corpse.frame], 1.1, 0, nullptr, true,
                        { SceneEntityKind::Corpse, unsigned(x * MAXDUNY + y), data });
			}
		}
	}
	for (const Player &player : Players) {
		if (!NativeBenchActive()&&(&player != MyPlayer || IsoCapture) && player.plractive && player.isOnActiveLevel() && player.AnimInfo.sprites) {
            const bool eternal=player.EquippedDefense(INVLOC_CHEST)==two_fronts::DefenseKind::Eternal&&!player.hasNoLife()&&!player.IsTwoFrontsMarine();
            const auto *tint=eternal?GetHelysArmorTint():nullptr;
            const auto body=player.equipmentRenderSprite();
            const auto position=ActorLocation(player.position.tile,player.AnimInfo,player._pdir,player.isWalking());
            if(IsoCapture||eternal) {
                const double feet=&player==MyPlayer?CameraFeetHeight:ArchitectureFootHeight(position);
                sprites.push_back({position,body,tint,LightAt(player.position.tile.x,player.position.tile.y,0),
                    1.8,feet,false,{SceneEntityKind::Player,unsigned(&player-&Players[0])}});
                if(eternal) {
                    // Match the direction of the actual native body frame.
                    // A view-relative pack on a world-direction body was mismatched.
                    auto& actor=sprites.back();
                    actor.thrusterBack=GetHelysThrusters(unsigned(player._pdir),false);
                    actor.thrusterFront=GetHelysThrusters(unsigned(player._pdir),true);
                }
            } else AddSprite(sprites, player.position.tile,body,1.8,0,tint,false,
                {SceneEntityKind::Player,unsigned(&player-&Players[0])});
            if (player.HasHorizon() && !player.hasNoLife()) {
                const double pose=two_fronts::HorizonGuardPhase(two_fronts::HorizonBlockPose(player._pmode==PM_BLOCK,double(player.AnimInfo.getAnimationProgress())/AnimationInfo::baseValueFraction));
                const auto position=ActorLocation(player.position.tile,player.AnimInfo,player._pdir,player.isWalking());
                const auto direction=IsoCapture?player._pdir:ViewDirection(player._pdir,position);
                const auto field=GetHorizonPoseSprite(pose,unsigned(direction),player.EquippedHorizonVariant()==two_fronts::HorizonVariant::Event);
                const Displacement facing(player._pdir);
                const double len=std::max(1.,std::hypot(double(facing.deltaX),double(facing.deltaY)));
                const Vec2 front{facing.deltaX/len,facing.deltaY/len};
                const Vec2 left{front.y,-front.x};
                const auto attach=two_fronts::HorizonAttach(pose);
                const Vec2 anchor=position+front*attach.forward+left*attach.left;
                const double feet=&player==MyPlayer?CameraFeetHeight:ArchitectureFootHeight(position);
                if(player._pmode==PM_BLOCK) {
                    const bool gold=player.EquippedHorizonVariant()==two_fronts::HorizonVariant::Event;
                    const auto rig=two_fronts::HorizonGuardRig(pose,player.equipmentRenderSprite().height()*1.8/96.,field.height()*1.18/96.);
                    const SoftwareMeshView view{Camera,Yaw,ViewEyeHeight(),horizon,focal,height};
                    two_fronts::EmitHorizonGuard(rig,[&](const two_fronts::HorizonGuardFace& face){
                        std::array<MeshVertex,3> vertices;
                        for(size_t i=0;i<3;++i) {
                            const auto& p=face.points[i];
                            vertices[i]={position+front*p.forward+left*p.left,feet+p.z,0,0};
                        }
                        const uint8_t color=two_fronts::HorizonGuardColor(face.material,gold);
                        SubmitSceneTriangle(out,pixelDepths,view,{vertices,{&color,1,1,0}});
                    });
                }
                sprites.push_back({anchor,field,nullptr,0,1.18,feet+attach.elevation,false,{},false,{},0,true});
            }
        }
	}
	for (int i = 0; !NativeBenchActive()&&i < ActiveItemCount; ++i) {
		const Item &item = Items[ActiveItems[i]];
		if (item.AnimInfo.sprites)
			AddSprite(sprites, item.position, two_fronts::IsHorizonItem(item.IDidx)?GetHorizonFieldSprite(false):item.AnimInfo.currentSprite(), 0.85, 0, nullptr, true,
                { SceneEntityKind::Item, unsigned(ActiveItems[i]), item._iSeed });
	}
	for (const Missile &missile : Missiles) {
        if(NativeBenchActive()&&(missile._micaster!=TARGET_PLAYERS||missile._misource<0||!NativeBenchContains(size_t(missile._misource))))continue;
		if (!missile._miDrawFlag || !missile._miAnimData || missile._miAnimFrame < 1 || missile._miAnimFrame > static_cast<int>(missile._miAnimData->numSprites()))
			continue;
		const Vec2 position = Vec2 { missile.position.tile.x + 0.5, missile.position.tile.y + 0.5 }
		    + FromScreenOffset(missile.position.offset.deltaX, missile.position.offset.deltaY);
		const Projection p = Project(Camera, Yaw, position, width);
		const bool portal = missile._mitype == MissileID::TownPortal || missile._mitype == MissileID::RedPortal;
		// Guardian is a stationary creature rooted in its native spawn tile.
		// Its visible base belongs on the floor, unlike airborne projectiles.
		const bool guardian = missile._mitype == MissileID::Guardian;
		ClxSprite frame = (*missile._miAnimData)[missile._miAnimFrame - 1];
		const auto &data = GetMissileSpriteData(missile._miAnimType);
		if (!IsoCapture && !portal && data.animFAmt == 16 && missile.position.velocity != Displacement {}) {
			const Vec2 velocity = FromScreenOffset(missile.position.velocity.deltaX, missile.position.velocity.deltaY);
			const double angle = std::atan2(velocity.y, velocity.x) - std::atan2(Camera.y - position.y, Camera.x - position.x);
			const int group = (static_cast<int>(std::lround(angle / (Pi / 8))) % 16 + 16) % 16;
			const auto list = data.spritesForDirection(static_cast<Direction16>(group));
			if (list && missile._miAnimFrame <= static_cast<int>(list->numSprites())) frame = (*list)[missile._miAnimFrame - 1];
		}
		const bool tf = missile._mitype >= MissileID::TfLaser && missile._mitype <= MissileID::TfConventional;
        // FPS-only anchored impact: native tile position is retained for 2D/ISO
        // and animation lifetime; both Vulkan capture and CPU fallback use this
        // same camera-facing world-space sprite with its CENTER on the hit ray.
        Vec2 visualPosition=position;
        double bulletElevation=1.0;
        if(tf&&!IsoCapture&&missile.var7==two_fronts::ImpactAnchorMarker){
            visualPosition={two_fronts::DecodeImpactCoordinate(missile.var1),two_fronts::DecodeImpactCoordinate(missile.var2)};
            const double z=two_fronts::DecodeImpactCoordinate(missile.var3);
            bulletElevation=two_fronts::ImpactSpriteBase(z,frame.height(),.8/96.);
            ++two_fronts::PreciseImpactCollections;
        }
        sprites.push_back({ visualPosition, frame, nullptr, missile._miLightFlag ? LightAt(missile.position.tile.x, missile.position.tile.y, p.depth) : 0, portal ? 2.0 : guardian ? 1.1 : tf ? 0.8 : 0.55, portal || guardian ? 0.0 : bulletElevation, guardian,
            { SceneEntityKind::Missile, reinterpret_cast<uintptr_t>(&missile), uint64_t(missile._mitype) } });
	}
	std::sort(sprites.begin(), sprites.end(), [&](const Billboard &a, const Billboard &b) {
		const Vec2 da = a.position - Camera;
		const Vec2 db = b.position - Camera;
		return da.x * forward.x + da.y * forward.y > db.x * forward.x + db.y * forward.y;
	});
	for (const Billboard &billboard : sprites)
		DrawBillboard(out, billboard, pixelDepths, horizon, focal);
    RecordScene("actor relief evidence",[](SceneFrame &scene){scene.reliefEvidence=ReliefEvidence;});
}
bool DrawCpuPitchWorld(const Surface& out,std::vector<float>& depths,double horizon,double focal,int height)
{
    // At nonzero pitch the column raycaster cannot cover the full frustum.
    // Collect the same model-space scene as Vulkan; no duplicated world.
    if(std::abs(Pitch)<1e-8&&!KayoTerrainOwnedActive()&&!KayoSurfaceMaterials.valid&&!KayoHellSky.Valid())return false;
    const auto prior=SceneSequence;
    struct CaptureGuard {
        CaptureGuard(){CollectOnly=true;}
        ~CaptureGuard(){CollectOnly=false;}
    };
    try {
        CaptureNextFrame=true;
        {
            CaptureGuard guard;
            BeginSceneCapture(out.w(),height,focal,horizon);
            VisitSceneObjects(out,depths,horizon,focal,height);
            FinishSceneCapture();
        }
        if(CaptureFailed||!LastScene||LastScene->sequence<=prior||!LastScene->Complete())return false;
        const auto& scene=*LastScene;
        depths.assign(size_t(out.w())*out.h(),FarPlane);
        if(scene.skyImage!=NoMaterial) {
            const auto& sky=scene.materials.Get(scene.skyImage);
            for(int y=0;y<out.h();++y)for(int x=0;x<out.w();++x) {
                const auto uv=KayoPanoramaUv(scene.view,x+.5,y+.5);
                const int u=std::clamp(int((uv.x-std::floor(uv.x))*sky.width),0,sky.width-1);
                const int v=std::clamp(int(uv.y*sky.height),0,sky.height-1);
                out[{x,y}]=sky.pixels[size_t(v)*sky.width+u];
            }
        } else for(int y=0;y<out.h();++y)for(int x=0;x<out.w();++x)out[{x,y}]=scene.town?scene.skyColor:0;
        const SoftwareMeshView view{Camera,Yaw,ViewEyeHeight(),horizon-Pitch*focal,focal,height,Pitch};
        const auto shade=[](uint8_t c,int light){return Shade(c,light);};
        EmitSceneWorld(scene,[&](const WorldSurfaceTriangle& face){
            const auto& im=scene.materials.Get(face.image);
            const auto light=face.kind==WorldSurfaceKind::Mesh?face.light:
                LightAt(face.lightX,face.lightY,std::hypot(face.lightX-Camera.x,face.lightY-Camera.y),face.side)
                +(face.kind==WorldSurfaceKind::Ceiling?1:0);
            IndexedMaterialView fallback{};
            if(face.fallback!=NoMaterial){const auto& f=scene.materials.Get(face.fallback);fallback={f.pixels.data(),f.width,f.height,light};}
            IndexedMaterialView material{im.pixels.data(),im.width,im.height,light,face.kayoFiltered};
            if(face.sourceLit&&scene.sourceLight.Valid()) {
                material.sourceLight=&scene.sourceLight;material.sourceLiquid=face.sourceLiquid;material.sourceShore=face.sourceShore;
                if(face.sourceRowSet!=NoMaterial) {
                    const auto& rows=scene.sourceRowSets.at(face.sourceRowSet);
                    material.sourceRowCount=uint8_t(rows.size());
                    for(size_t i=0;i<rows.size();++i)material.sourceRows[i]=scene.materials.Get(rows[i]).pixels.data();
                }
            }
            RasterizeWorldTriangle(out,depths,view,{face.vertices,material},shade,
                face.fallback==NoMaterial?nullptr:&fallback,nullptr,false,false,face.kayoFiltered||(face.kind!=WorldSurfaceKind::Mesh&&scene.IsKayoFiltered(face.image)));
        },[](const ScenePanel&){return true;});
        const auto right=Right(Yaw);
        for(const auto& b:scene.billboards) {
            const auto& im=scene.materials.Get(b.image);
            const double base=b.elevation-b.basePadding,top=base+b.worldHeight;
            const auto l=b.position-right*(b.worldWidth*.5),r=b.position+right*(b.worldWidth*.5);
            const IndexedMaterialView material{im.pixels.data(),im.width,im.height,b.light};
            const std::array<MeshVertex,4> v{{{l,top,0,0},{r,top,1,0},{r,base,1,1},{l,base,0,1}}};
            const auto* trn=b.translation==NoMaterial?nullptr:scene.materials.Get(b.translation).pixels.data();
            EmitWorldQuad({v,material},[&](const WorldTriangle& t){
                RasterizeWorldTriangle(out,depths,view,t,shade,nullptr,trn,true,b.energyField);
            });
        }
        return true;
    } catch(const std::exception&){return false;}
}
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
bool DrawLiveVulkanWorld(const Surface &out,double horizon,double focal,int height)
{
    if(!LiveGpuRequested()||AutoQaSession||!gbActive)return false;
    const auto ticks=SDL_GetTicks();
    if (GeometryLabLoad.valid()
        && GeometryLabLoad.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
        try {
            auto geometry=GeometryLabLoad.get();
            if (QaSandboxSession && GeometryLabMenu && GeometryLabPending) {
                GeometryLabMesh=std::move(geometry);
                GeometryLabStart=ticks;
                GeometryLabRunning=true;
                QaSandboxMenuOpen=false;
            }
        } catch (const std::exception &error) {
            if (QaSandboxSession && GeometryLabMenu && GeometryLabPending) {
                FinishGeometryLab("Geometry Lab partial: import or allocation failed");
                QaSandboxMessage=error.what();
            }
        }
        GeometryLabPending=false;
    }
    if (GeometryLabRunning && ticks-GeometryLabLastPressure>=500) {
        GeometryLabLastPressure=ticks;
        ReadGeometryLabPressure();
    }
    if ((GeometryLabRunning || GeometryLabPending) && !QaSandboxSession)
        FinishGeometryLab("Geometry Lab partial: sandbox exited");
    if ((GeometryLabRunning || GeometryLabPending) && !GeometryLabClockStarted && ticks-GeometryLabRequestedAt>=15000)
        FinishGeometryLab("Geometry Lab partial: startup timeout");
    if (GeometryLabRunning && GeometryLabThermal>=3)
        FinishGeometryLab(GeometryLabThermal==7?"Geometry Lab partial: memory pressure":"Geometry Lab partial: thermal status");
    if (GeometryLabRunning && GeometryLabClockStarted && ticks-GeometryLabStart>=GeometryLabWarmupMs+GeometryLabDurationMs)
        FinishGeometryLab("Geometry Lab complete");
    if (!LiveGpuRequested()) { StopDirectPresentation();return false; }
    const auto worldStart=LiveProfileClock::now();
    LiveFrameProfile profile{};
    const auto priorSequence=SceneSequence;
    struct Guard {
        Guard(){CollectOnly=true;LiveGpuCapture=true;}
        ~Guard(){CollectOnly=false;LiveGpuCapture=false;}
    };
    try {
        // Check the Android window before collecting an expensive GPU scene.
        // An unavailable window cannot reliably retain a presented image.
        // While waiting, draw a complete native CPU frame on SDL instead of
        // rendering on the GPU only to read it back through the bridge.
        const bool explicitBridge=!DiagnosticDirectory.empty();
        const bool directEligible=PalSurface&&!RenderDirectlyToOutputSurface&&PalSurface->w==out.w();
        const bool unported=!explicitBridge && !directEligible;
        if (RenderState.Failed() || unported) {
            if (unported && !RenderState.Failed() && !DirectUnportedReported)
                PassiveDiagnostics.Event(ticks,currlevel,PassiveUiMask(),"Vulkan target unsupported; hold frame");
            DirectUnportedReported=unported;
            if (FirstPersonVulkanOwnsOutput()) {
                HoldGameplayFrame(unported?RenderRoute::VulkanUnported:RenderRoute::VulkanRetry);
                return true;
            }
            return false;
        }
        DirectUnportedReported=false;
        if (directEligible && !explicitBridge) {
            const auto surfaceStart=LiveProfileClock::now();
            if (PassiveLevelChangeStart != LiveProfileClock::time_point {} && PassiveLevelSurfaceRequested == LiveProfileClock::time_point {})
                PassiveLevelSurfaceRequested=surfaceStart;
            if (!DirectInput.window) DirectInput.window=PrepareDirectWindow();
            profile.surfaceMs=LiveElapsed(surfaceStart);
            if (PassiveLevelChangeStart != LiveProfileClock::time_point {} && PassiveLevelSurfaceReady == LiveProfileClock::time_point {}) {
                if (DirectInput.window) PassiveLevelSurfaceReady=LiveProfileClock::now();
                else ++PassiveLevelSurfaceMisses;
            }
        }
        const auto surfaceDecision=RenderState.Observe(RenderRequest::Vulkan,directEligible,DirectInput.window!=nullptr,explicitBridge);
        if (surfaceDecision.route==RenderRoute::VulkanSurfaceWait) {
            if (PassiveFrameActive) PassiveFrame.v79.surfaceMs=profile.surfaceMs;
            if (surfaceDecision.startedWait)
                PassiveDiagnostics.Event(ticks,currlevel,PassiveUiMask(),"SURFACE: waiting; Vulkan frame held");
            HoldGameplayFrame(RenderRoute::VulkanSurfaceWait);
            return true;
        }
        if (surfaceDecision.resumedDirect)
            PassiveDiagnostics.Event(ticks,currlevel,PassiveUiMask(),"SURFACE: window ready, retrying Vulkan Direct");
        const auto sceneStart=LiveProfileClock::now();
        CaptureNextFrame=true;
        {
            Guard guard;
            auto stage=LiveProfileClock::now();
            BeginSceneCapture(out.w(),height,focal,horizon);
            profile.setup=LiveElapsed(stage);
            stage=LiveProfileClock::now();
            std::vector<float> unused;
            VisitSceneObjects(out,unused,horizon,focal,height);
            profile.objects=LiveElapsed(stage);
            stage=LiveProfileClock::now();
            if (QaSandboxSession && GeometryLabRunning)
                RecordScene("geometry lab",[](SceneFrame &scene) {
                    scene.lab=MakeNativeGeometryLabScene(GeometryLabModeIndex==2 ? nullptr : GeometryLabMesh,
                        GeometryLabCounts[GeometryLabCountIndex],GeometryLabCaps[GeometryLabCapIndex],
                        GeometryLabModeIndex==0,GeometryLabCull,GeometryLabSustained,GeometryLabThermal);
                });
            FinishSceneCapture();
            profile.terrain=LiveElapsed(stage);
        }
        profile.scene=LiveElapsed(sceneStart);
        if(CaptureFailed||!LastScene||LastScene->sequence<=priorSequence||!LastScene->Complete())
            throw std::runtime_error("Incomplete live Vulkan scene");
        // All ordinary in-game native UI shares the indexed GPU command path.
        // Explicit QA/evidence capture retains the exact v66 CPU-visible bridge.
        if(surfaceDecision.route==RenderRoute::VulkanDirect) {
            DirectInput.width=unsigned(PalSurface->w);DirectInput.height=unsigned(PalSurface->h);
            DirectInput.vsync=FirstPersonGeometryLabFrameCap()<0 && *GetOptions().Graphics.frameRateControl==FrameRateControl::VerticalSync;
            DirectInput.integerScale=*GetOptions().Graphics.integerScaling;
            NativeUiCapture.Begin(PalSurface,DirectInput.width,DirectInput.height);
            DirectPrepared=true;
            profile.sequence=LastScene->sequence;profile.level=currlevel;
            profile.world=LiveElapsed(worldStart);profile.valid=true;
            profile.gpu.direct=true;LiveProfileCurrent=profile;
            LiveGpuShown=DirectShown;
            return true;
        } else {
            PassiveBridgeReason="BRIDGE: explicit legacy evidence";
            StopDirectPresentation();
        }
        LiveGpuFrame=RunVulkanWorldFrame(*LastScene);
        if(!LiveGpuFrame.passed)throw std::runtime_error(LiveGpuFrame.detail);
        profile.gpu=LiveGpuFrame.timing;
        profile.sequence=LastScene->sequence;profile.level=currlevel;
        const auto copyStart=LiveProfileClock::now();
        const auto w=LiveGpuFrame.width,h=LiveGpuFrame.height;
        if(!w||!h||LiveGpuFrame.indexedPixels.size()!=size_t(w)*h||
            LiveGpuFrame.depth16.size()!=size_t(w)*h)throw std::runtime_error("Invalid live Vulkan frame");
        for(int y=0;y<out.h();++y) {
            const auto *row=LiveGpuFrame.indexedPixels.data()+size_t(y)*h/out.h()*w;
            auto *dst=out.at(0,y);
            if(w==unsigned(out.w()))std::memcpy(dst,row,w);
            else for(int x=0;x<out.w();++x)dst[x]=row[size_t(x)*w/out.w()];
        }
        profile.copy=LiveElapsed(copyStart);
        profile.world=LiveElapsed(worldStart);
        profile.valid=true;
        LiveProfileCurrent=profile;
        LiveGpuShown=true;
        return true;
    } catch(const std::exception &e) {
        LiveGpuError=e.what();
    } catch(...) {
        LiveGpuError="Unknown live Vulkan error";
    }
    const std::string reason=LiveGpuError;
    AbortSceneCapture("live Vulkan",reason.c_str());
    RetryDirectAfterError(reason);
    FinishGeometryLab("Geometry Lab partial: renderer failure");
    if (FirstPersonVulkanOwnsOutput()) {
        HoldGameplayFrame(RenderRoute::VulkanRetry);
        return true;
    }
    return false;
}

void QueueDirectLabel(const Surface &out,int x,int y,double depth,std::string_view text,UiFlags flags)
{
    // Same native font/CLX command capture; only the projection depth differs.
    const double d=std::max(.04,depth-.2);
    NativeUiCapture.depth=float(std::clamp(FarPlane/(FarPlane-.04)*(d-.04)/d,0.0,1.0));
    DrawString(out,text,Rectangle{{x-90,y},{180,16}},{.flags=flags});
    NativeUiCapture.depth=-1;
}

bool LiveVulkanLabelVisible(const Surface &out,int x,int y,double depth)
{
    if(!LiveGpuShown||!LiveGpuFrame.width||!LiveGpuFrame.height)return false;
    const size_t i=(size_t(y)*LiveGpuFrame.height/out.h())*LiveGpuFrame.width+
        size_t(x)*LiveGpuFrame.width/out.w();
    const double d=std::max(.04,depth-.2);
    const double z=FarPlane/(FarPlane-.04)*(d-.04)/d;
    return z<=double(LiveGpuFrame.depth16.at(i))/65535.0+1.0/65535.0;
}

void TestWorldSnapshot(const Surface &out,double horizon,double focal,int height)
{
    VkWorldPending=false;
    VkWorldPreview={};
    const auto priorSequence=SceneSequence;
    CaptureNextFrame=true;
    BeginSceneCapture(out.w(),height,focal,horizon);
    // Exception-safe guard; no CPU depth buffer is allocated or indexed.
    struct Guard { Guard(){CollectOnly=true;} ~Guard(){CollectOnly=false;} };
    try {
        std::vector<float> unused;
        { Guard guard; VisitSceneObjects(out,unused,horizon,focal,height); }
        FinishSceneCapture();
        if(CaptureFailed||!LastScene||LastScene->sequence<=priorSequence)
            VkWorldPreview={false,"Independent CAP failed",0,0,{}};
        else {
            VkWorldView=LastScene->view;
            if(AutoQaSession&&!LastScene->Complete())VkWorldPreview={false,"CAP partial; Vulkan skipped",0,0,{}};
            else VkWorldPreview=RunVulkanWorldProbe(*LastScene);
        }
    } catch(const std::exception &e) {
        AbortSceneCapture("collector",e.what());VkWorldPreview={false,e.what(),0,0,{}};
    } catch(...) {
        AbortSceneCapture("collector","unknown");VkWorldPreview={false,"Collector failure",0,0,{}};
    }
    VkWorldLabel=VkWorldPreview.passed?"WORLD OK":"WORLD ERR";
    Log("Core3.5 {}: {}",VkWorldLabel,VkWorldPreview.detail);
}
void DrawWorldPreview(const Surface &out,int viewHeight)
{
    if(!VkWorldPreview.passed||VkWorldPreview.pixels.empty()||!VkWorldPreview.width||!VkWorldPreview.height)return;
    // Letterbox the inset using one uniform scale, preserving the captured
    // scene's aspect ratio. Mark stale camera poses rather than imply parity.
    const double scale=std::min(double(std::min(384,out.w()/2))/VkWorldPreview.width,
        double(viewHeight/3)/VkWorldPreview.height);
    const int w=int(VkWorldPreview.width*scale),h=int(VkWorldPreview.height*scale);
    if(w<32||h<18)return;
    const int left=out.w()-w-8,top=std::max(0,std::min(110,viewHeight-h-20));
    // Exact readback category mapped onto the native indexed surface only for
    // presentation; this is not CPU rasterization of world geometry.
    constexpr uint8_t colors[]{0,PAL16_GRAY+5,PAL16_GRAY+9,PAL16_BLUE+7,PAL16_BEIGE+5,PAL16_GRAY+15,PAL16_BEIGE+12,PAL16_GRAY+12};
    for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
        const size_t i=size_t(y)*VkWorldPreview.height/h*VkWorldPreview.width+size_t(x)*VkWorldPreview.width/w;
        const uint8_t k=VkWorldPreview.pixels[i];
        out[{left+x,top+y}]=VkWorldPreview.indexedPixels.size()==VkWorldPreview.pixels.size()
            ?VkWorldPreview.indexedPixels[i]:colors[k];
    }
    const bool stale=std::hypot(Camera.x-VkWorldView.camera.x,Camera.y-VkWorldView.camera.y)>.025
        || std::abs(std::remainder(Yaw-VkWorldView.yaw,2*Pi))>.01
        || std::abs(Pitch-VkWorldView.pitch)>.01 || std::abs(PlaneScale-VkWorldView.planeScale)>.001
        || out.w()!=VkWorldView.width || out.h()!=VkWorldView.height;
    if(top+h+16<=out.h()) {
        DrawHalfTransparentRectTo(out,left,top+h,w,16);
        DrawString(out,stale?"GPU TEXTURED (old pose)":"GPU TEXTURED (same pose)",
            Rectangle{{left,top+h},{w,16}},{.flags=UiFlags::ColorWhite|UiFlags::AlignCenter});
    }
}
#endif
} // namespace

bool DrawFirstPersonIsoWorld(const Surface &output)
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if(!FirstPersonIsoWorldEnabled())return false;
    const auto out=output.subregionY(0,std::min(output.h(),static_cast<int>(GetViewportHeight())));
    FindTerrainDefaults();
    if((!TerrainPropsReady||KayoSourceAttempted||leveltype==DTYPE_TOWN)&&!ArchitectureBlankActive())BuildTerrainProps();
    if(MyPlayer!=nullptr)
        UpdatePresentedFootHeight(ActorLocation(MyPlayer->position.tile,MyPlayer->AnimInfo,MyPlayer->_pdir,MyPlayer->isWalking()));
    else ResetPresentedFootHeight();
    const auto v=CurrentIsoAnchor(out.w(),out.h());
    // Reuse FPS scene capture and resident geometry. Do not change aim, input,
    // simulation or the persistent FPS camera position.
    struct CameraGuard {
        Vec2 camera=Camera;double yaw=Yaw,pitch=Pitch;
        ~CameraGuard(){Camera=camera;Yaw=yaw;Pitch=pitch;IsoCapture=false;}
    } guard;
    Camera=v.world;Yaw=IsoYaw;Pitch=0;IsoCapture=true;IsoScreenOriginX=v.screen.x;
    LiveGpuShown=false;
    if(DrawLiveVulkanWorld(out,v.screen.y,v.focal,out.h()))return true;
    // Explicit, honest fallback: legacy indexed isometric presentation.
    PrepareIsometricPresentation(output);
#else
    (void)output;
#endif
    return false;
}

void DrawFirstPerson(const Surface &output)
{
	UpdateCamera();
#ifdef __ANDROID__
    // Only the render camera moves; no occupancy, vision or path mutations.
    if (AutoQaRunning && AutoQaPending && AutoQaLevel == currlevel) {
        Camera = AutoQaCamera;
        Yaw = AutoQaYaw;
        Pitch = 0;
    }
#endif
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    const auto staticStart = LiveProfileClock::now();
#endif
	FindTerrainDefaults();
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    const double staticMs = LiveElapsed(staticStart);
    if (PassiveFrameActive && staticMs >= 15) {
        char event[120];
        std::snprintf(event, sizeof(event), "LAZY STATIC PREP %.2f ms (defaults)", staticMs);
        PassiveDiagnostics.Event(SDL_GetTicks(), currlevel, PassiveUiMask(), event);
    }
#endif
	if (!DiagnosticDirectory.empty() && leveltype == DTYPE_TOWN && DiagnosticMovementChecked && !DiagnosticGameplay) {
		const char *view = std::getenv("DEVILUTIONX_FP_TOWN_VIEW");
		if (view != nullptr) DiagnosticTownView = std::clamp(std::atoi(view), 0, 7);
		if (DiagnosticTownView >= 0) {
			constexpr std::array<std::array<Vec2, 2>, 8> views {{
				{{ { 78, 69 }, { 60, 62 } }}, {{ { 64, 68 }, { 66, 60 } }},
				{{ { 60, 66 }, { 51, 58 } }}, {{ { 59, 84 }, { 51, 78 } }},
				{{ { 83, 24 }, { 76, 18 } }}, {{ { 26, 36 }, { 33, 26 } }},
				{{ { 43.5, 71.5 }, { 40, 66 } }}, {{ { 74.5, 85.5 }, { 71.5, 84.5 } }},
			}};
			Camera = views[DiagnosticTownView][0];
			const Vec2 goal = views[DiagnosticTownView][1];
			Yaw = std::atan2(goal.y - Camera.y, goal.x - Camera.x);
		} else if (DiagnosticMovementChecked) {
			Yaw = DiagnosticEntryYaw;
		}
	}
    if((!TerrainPropsReady||KayoSourceAttempted||leveltype==DTYPE_TOWN)&&!ArchitectureBlankActive())BuildTerrainProps();
    UpdatePresentedFootHeight(Camera);
	const Surface out = output.subregionY(0, std::min(output.h(), static_cast<int>(GetViewportHeight())));
	const int width = out.w();
	const int viewHeight = WorldHeight();
	const int height = out.h(); // Render around both sides of the centered native HUD.
	const double focal = width / (2 * PlaneScale);
	const double horizon = viewHeight * 0.5 + Pitch * focal;
	const Vec2 forward = Forward(Yaw);
	const Vec2 right = Right(Yaw) * PlaneScale;
	// Reuse frame storage; every depth entry is overwritten or reset each frame.
	static std::vector<double> depths;
	static std::vector<float> pixelDepths;
	bool gpuWorld=false;
#ifdef __ANDROID__
    if(AutoQaSession&&AutoQaRunning&&AutoQaPending&&AutoQaGpu&&!AutoQaGpuAttempted&&currlevel==AutoQaLevel) {
        AutoQaGpuAttempted=true;
        AutoQaLog("BEGIN VK L"+std::to_string(AutoQaLevel)+" X"+std::to_string(Tile(AutoQaCamera.x))
            +" Y"+std::to_string(Tile(AutoQaCamera.y))+" V"+std::to_string(AutoQaView+1));
        TestWorldSnapshot(out,horizon,focal,height);
        QueueAutoVkEvidence();
    } else if(VkWorldPending&&!AutoQaSession)TestWorldSnapshot(out,horizon,focal,height);
#endif
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    LiveGpuShown=false;
    gpuWorld=DrawLiveVulkanWorld(out,horizon,focal,height);
    if (PassiveFrameDropped && FirstPersonVulkanOwnsOutput()) return;
#endif
    const bool cpuPitch=!gpuWorld&&DrawCpuPitchWorld(out,pixelDepths,horizon,focal,height);
    if(cpuPitch)depths.assign(width,FarPlane);
    if(!gpuWorld&&!cpuPitch) {
    depths.assign(width,FarPlane);
    pixelDepths.resize(static_cast<size_t>(width)*out.h());
    BeginSceneCapture(width,height,focal,horizon);
    const bool blank=ArchitectureBlankActive();
    const bool openSky=leveltype==DTYPE_TOWN||NativeBenchActive()||KayoHellSky.Valid();
    const uint8_t fallbackSky=KayoHellSky.Valid()?KayoHellSky.pixels[KayoHellSky.pixels.size()/2]:PAL16_BLUE+15;

    if(KayoTerrainOwnedActive()) {
        std::fill(pixelDepths.begin(),pixelDepths.end(),FarPlane);
        for(int y=0;y<out.h();++y)for(int x=0;x<out.w();++x)out[{x,y}]=openSky?fallbackSky:0;
    } else {
	// Floor and ceiling casting: square textures recovered directly from every active Diablo tileset.
	for (int y = 0; y < out.h(); ++y) {
		const bool floor = y > horizon;
		const double distance = (floor ? ViewEyeHeight() : RoomHeight - ViewEyeHeight()) * focal / std::max(1.0, std::abs(y - horizon));
		const Vec2 leftRay = forward - right;
		Vec2 point = Camera + leftRay * distance;
		const Vec2 step = right * (2 * distance / width);
		// Adjacent pixels often sample the same map cell. Cache its material,
		// stair mask and light for this scanline only (distance is constant).
		int lastX = -100000, lastY = -100000, cellLight = 0;
		bool stairHole = false;
        SurfaceType cellSurface=SurfaceType::Native;
		const Texture *cellTexture = nullptr;
		const Texture *fallback = nullptr;
		for (int x = 0; x < width; ++x, point = point + step) {
			pixelDepths[y * width + x] = static_cast<float>(!floor && openSky ? FarPlane : distance);
			if (distance >= FarPlane || (!floor && openSky)) {
				out[{ x, y }] = openSky && !floor ? fallbackSky : 0;
				continue;
			}
			const int tx = Tile(point.x);
			const int ty = Tile(point.y);
			if (cellTexture == nullptr || tx != lastX || ty != lastY) {
				lastX = tx;
				lastY = ty;
				stairHole = floor && !blank && HasFloorHole(tx,ty);
                cellSurface=floor?TownSurfaceAt(tx,ty):SurfaceType::Native;
				cellTexture = &GetTexture(floor?ResolveFloorArt(tx,ty):FloorPiece);
				cellLight = LightAt(tx, ty, distance) + (floor ? 0 : 1);
			}
			if (stairHole) {
				out[{ x, y }] = 0;
				pixelDepths[y * width + x] = static_cast<float>(FarPlane);
				continue;
			}
			const int u = std::clamp(static_cast<int>((point.x - tx) * 64), 0, 63);
			const int v = std::clamp(static_cast<int>((point.y - ty) * 64), 0, 63);
			uint8_t color = floor ? (ActorCanvasGridActive()?ActorWorkshopFloor[v*64+u]:cellTexture->floor[v * 64 + u]) : CeilingMaterial[v * 64 + u];
            if(!ActorCanvasGridActive()&&(cellSurface==SurfaceType::Water||cellSurface==SurfaceType::Bridge))
                color=SurfaceMaterial(cellSurface)[v*64+u];
			if (color == 0) {
				if (fallback == nullptr) fallback = &GetTexture(FloorPiece);
				color = fallback->floor[v * 64 + u];
			}
			out[{ x, y }] = Shade(color, ActorCanvasGridActive()?0:cellLight);
		}
	}
	if(!blank)for (int x = 0; x < width; ++x) {
		const double planeX = (2.0 * x + 1) / width - 1;
		const Vec2 ray = forward + right * planeX;
		DrawArchitectureColumn(out, pixelDepths, x, ray, { Tile(Camera.x), Tile(Camera.y) }, horizon, focal, height);
		const RayHit hit = CastRay(Camera, ray, [&](int tx, int ty) {
			if (VisualWallAt(tx, ty)) return true;
			DrawArchitectureColumn(out, pixelDepths, x, ray, { tx, ty }, horizon, focal, height);
			return false;
		});
		if (!hit.hit)
			continue;
		depths[x] = hit.distance;
		const double distance = std::max(0.08, hit.distance);
		const int top = static_cast<int>(horizon - (RoomHeight - ViewEyeHeight()) * focal / distance);
		const int bottom = static_cast<int>(horizon + ViewEyeHeight() * focal / distance);
		const int face = hit.side ? 1 : 0;
		const Texture &wallTexture = GetTexture(ResolveWallPiece(hit.x,hit.y));
		const bool useNativeWall = UseNativeWall(wallTexture,face);

		const int u = std::clamp(static_cast<int>(hit.u * 64), 0, 63);
		// Solid cells often have no native light. Bleed the visible room's light
		// onto the wall face, as the original isometric renderer does.
		const int roomX = hit.x - (!hit.side ? (ray.x > 0 ? 1 : -1) : 0);
		const int roomY = hit.y - (hit.side ? (ray.y > 0 ? 1 : -1) : 0);
		const int light = LightAt(roomX, roomY, distance, hit.side);
		for (int y = std::max(0, top); y < std::min(height, bottom); ++y) {
			if (distance > pixelDepths[y * width + x])
				continue;
			const int v = 12 + std::clamp((y - top) * 116 / std::max(1, bottom - top), 0, 115);
			// A solid cell stays opaque. Prefer the actual rectified face when
			// it has adequate support; leave incomplete fragments to the fallback.
			// Open architecture retains its independent alpha-tested pass.
			const uint8_t color = SampleSolidWall(wallTexture.wall[face], PlainWallMaterial, useNativeWall, u, v);
			out[{ x, y }] = Shade(color, light);
			pixelDepths[y * width + x] = static_cast<float>(distance);
		}
	}
    } // native terrain fallback
    VisitSceneObjects(out,pixelDepths,horizon,focal,height);
    FinishSceneCapture();
    }
#ifdef __ANDROID__
    if(!gpuWorld&&(!AutoQaSession||(AutoQaGpu&&AutoQaPending&&AutoQaGpuAttempted)))DrawWorldPreview(out,viewHeight);
#endif

	// Always-visible ground labels use the same projection and occlusion as the world.
	if (!Modal()) {
		for (int i = 0; i < ActiveItemCount; ++i) {
			const Item &item = Items[ActiveItems[i]];
			auto p = Project(Camera, Yaw, { item.position.x + 0.5, item.position.y + 0.5 }, width);
            double labelY=horizon+focal*ViewEyeHeight()/std::max(.04,p.depth);
            if(gpuWorld||cpuPitch) {
                const auto basis=PerspectiveBasis::FromSlope(Pitch);
                const double flat=p.depth;
                p.depth=basis.Depth(flat,ViewEyeHeight());
                if(p.depth<.25)continue;
                p.screenX=width*.5+focal*p.lateral/p.depth;
                labelY=viewHeight*.5+focal*basis.Down(flat,ViewEyeHeight())/p.depth;
            }
            if(!std::isfinite(labelY)||labelY<0||labelY>=viewHeight)continue;
            const int x=static_cast<int>(p.screenX);
			if (p.depth < 0.25 || p.depth > 10 || x < 0 || x >= width || (!gpuWorld&&p.depth > depths[x] + 0.1))
				continue;
			const int y = std::clamp(static_cast<int>(labelY) - 18, 0, viewHeight - 16);
			if(!gpuWorld&&p.depth > pixelDepths[y * width + x] + 0.2) continue;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
            if(gpuWorld&&DirectPrepared) {
                QueueDirectLabel(out,x,y,p.depth,std::string_view(item._iIdentified ? item._iIName : item._iName),
                    item._iMagical == ITEM_QUALITY_MAGIC ? UiFlags::ColorBlue | UiFlags::AlignCenter : UiFlags::ColorWhite | UiFlags::AlignCenter);
                continue;
            }
            if(gpuWorld&&!LiveVulkanLabelVisible(out,x,y,p.depth))continue;
#endif
			DrawString(out, std::string_view(item._iIdentified ? item._iIName : item._iName),
			    Rectangle { { x - 90, y }, { 180, 16 } }, { .flags = item._iMagical == ITEM_QUALITY_MAGIC ? UiFlags::ColorBlue | UiFlags::AlignCenter : UiFlags::ColorWhite | UiFlags::AlignCenter });
		}
	}
    // Touch mode draws the status with its controls, after the world pass.
    // Other control modes must show it even when mouse look is released.
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if (EffectiveDiagnosticsOverlay()==DiagnosticsOverlay::Debug
        && (ControlDevice != ControlTypes::VirtualGamepad || Modal()))
#endif
        DrawSceneCaptureStatus(out);
	DrawViewWeapon(out, viewHeight, !FirstPersonMouseLook());
	if (!FirstPersonMouseLook())
		return;
	const uint32_t now = SDL_GetTicks();
	const Point center { width / 2, viewHeight / 2 };
	const bool attackable = leveltype != DTYPE_TOWN && pcursmonst >= 0
	    && (MyPlayer->UsesRangedWeapon() || MyPlayer->position.future.WalkingDistance(Monsters[pcursmonst].position.tile) < 2);
	const uint8_t color = attackable ? PAL8_RED + 1 : PAL16_GRAY + 2;
	DrawHorizontalLine(out, center + Displacement { -7, 0 }, 4, color);
	DrawHorizontalLine(out, center + Displacement { 4, 0 }, 4, color);
	DrawVerticalLine(out, center + Displacement { 0, -7 }, 4, color);
	DrawVerticalLine(out, center + Displacement { 0, 4 }, 4, color);
	if (pcursmonst >= 0 && leveltype != DTYPE_TOWN) {
		const int hp = Monsters[pcursmonst].hitPoints;
		if (pcursmonst == PreviousTarget && hp < TargetHP)
			HitTime = now;
		PreviousTarget = pcursmonst;
		TargetHP = hp;
	} else {
		PreviousTarget = -1;
	}
	if (now - HitTime < 160 && HitTime != 0) {
		for (int i = 5; i < 11; ++i) {
			out.SetPixel(center + Displacement { i, i }, PAL16_GRAY);
			out.SetPixel(center + Displacement { -i, i }, PAL16_GRAY);
			out.SetPixel(center + Displacement { i, -i }, PAL16_GRAY);
			out.SetPixel(center + Displacement { -i, -i }, PAL16_GRAY);
		}
	}
	if (pcursitem >= 0 || ObjectUnderCursor != nullptr || pcursmissile != nullptr || pcurstrig >= 0
	    || pcursquest != Q_INVALID || (leveltype == DTYPE_TOWN && pcursmonst >= 0))
		DrawString(out, "E - " + std::string(InfoString.str()), Rectangle { { width / 2 - 185, viewHeight - 42 }, { 370, 22 } }, { .flags = UiFlags::ColorWhite | UiFlags::AlignCenter });
	if (leveltype == DTYPE_TOWN && !Modal()&&!ArchitectureBlankActive()) {
		const Vec2 delta = Vec2 { 25.5, 29.5 } - Camera;
		const double bearing = std::remainder(std::atan2(delta.y, delta.x) - Yaw, 2 * Pi);
		const char *turn = std::abs(bearing) < 0.25 ? "ahead" : std::abs(bearing) > Pi * 0.75 ? "behind" : bearing < 0 ? "left" : "right";
		DrawHalfTransparentRectTo(out, width / 2 - 190, 24, 380, 22);
		DrawString(out, "Cathedral: " + std::to_string(static_cast<int>(std::hypot(delta.x, delta.y))) + " tiles " + turn + "  -  TAB map", Rectangle { { width / 2 - 190, 27 }, { 380, 18 } }, { .flags = UiFlags::ColorGold | UiFlags::AlignCenter });
	}
    // The native F1 help and included controls document carry the key guide.
	// Keep the dungeon view clear during play.
}

} // namespace devilution
