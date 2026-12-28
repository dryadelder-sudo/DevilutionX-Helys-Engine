#pragma once
#include "two_fronts/firearm_trace.hpp"
#include <array>

#include <memory>
#include <cstdint>
#include <vector>

#include "engine/surface.hpp"
#include "engine/point.hpp"
#include "engine/render/presentation_io.hpp"
#include "utils/sdl_compat.h"

namespace devilution {

namespace first_person {
struct SceneFrame;
struct KayoDirectScene;
struct KayoCleanGrid;
using KayoCleanGridProvider=bool (*)(int,int,uint64_t,const std::array<std::array<uint8_t,3>,256>&,KayoCleanGrid&);
using KayoSceneProvider=bool (*)(int,int,uint64_t,const std::array<std::array<uint8_t,3>,256>&,KayoDirectScene&);
}
// Game-thread interface. Retained snapshots own all their image bytes.
// Game-thread registration, before level load. No stock provider ships.
void FirstPersonSetKayoSceneProvider(first_person::KayoSceneProvider provider);
// Author-owned semantic geometry input; no bundled game-specific grid.
void FirstPersonSetKayoCleanGridProvider(first_person::KayoCleanGridProvider provider);
void FirstPersonRequestSceneCapture(bool continuous=false);
std::shared_ptr<const first_person::SceneFrame> FirstPersonLastScene();

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
void FirstPersonCycleRenderer();
bool PresentIndexedVideoFrame(const uint8_t *indices, unsigned width, unsigned height, const SDL_Color *palette);
void EndIndexedVideoPresentation();
bool PresentIndexedMenuFrame(const Surface &surface, void (*draw)(void *), void *context, bool loading = false,
    bool screenshot=false, std::vector<uint32_t> *shot=nullptr, int *shotWidth=nullptr, int *shotHeight=nullptr);
void EndIndexedMenuPresentation();
#endif

void FirstPersonToggleView();
void FirstPersonToggleLegacyView();
bool FirstPersonControllerLookWanted();
void FirstPersonResetDeviceInput();
bool FirstPersonEnabled();
bool FirstPersonArchitectureMovementActive();
int FirstPersonArchitectureCollision(Point position);
bool FirstPersonArchitectureStep(Point a,Point b);
bool FirstPersonIsoWorldEnabled();
bool DrawFirstPersonIsoWorld(const Surface &out);
bool FirstPersonMouseLook();
bool FirstPersonQaEnabled();
bool FirstPersonAutoQaSession();
// Interactive isolated QA lab only; never true in multiplayer or normal saves.
bool FirstPersonQaSandboxUnlimited();
bool FirstPersonQaSandboxAllowTick();
bool FirstPersonQaSandboxAllowActorTick();
bool FirstPersonQaSandboxActorsFrozen();
int FirstPersonMeleeTarget();
two_fronts::AimRay FirstPersonFirearmAim();
bool FirstPersonHandleEvent(const SDL_Event &event);
struct GameAction;
bool FirstPersonHandleTouchEvent(const SDL_Event &event);
bool FirstPersonHandleGameAction(const GameAction &action);
void FirstPersonDrawTouchToggle(const Surface &out);
// Render-thread timing boundary, no-op outside the Android live GPU path.
void FirstPersonBeginFrameProfile();
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
bool FirstPersonVulkanOwnsOutput();
bool FirstPersonGameplayFrameDropped();
bool FirstPersonCanDrawGameplayFrame();
void PrepareIsometricPresentation(const Surface &out);
#endif
void FirstPersonRecordFramePacing(double milliseconds);
bool FirstPersonDirectFramePrepared();
int FirstPersonGeometryLabFrameCap();
void FirstPersonStopDirectPresentation();
bool FirstPersonPresentDirect(bool screenshot,std::vector<uint32_t> &argb,int &width,int &height);
void FirstPersonFinishFrameProfile(double drawMs,double viewMs,double blitMs,double presentMs);
void FirstPersonUpdateInput();
void FirstPersonUpdateTarget();
void FirstPersonGameTick();
void FirstPersonSetDiagnostics(const char *directory, bool tour = false);
bool FirstPersonDiagnosticsEnabled();
void FirstPersonDiagnosticTick();
void FirstPersonDiagnosticFrame(const Surface &out);
void FirstPersonReleaseMouse();
void FirstPersonResetLevel();
void FirstPersonLevelLoadCompleted();
void DrawFirstPerson(const Surface &out);

} // namespace devilution
