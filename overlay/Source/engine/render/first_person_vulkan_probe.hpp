#pragma once
#include <string>
#include <array>
#include <vector>
#include <cstdint>
#include "engine/render/first_person_visual_replacement.hpp"
#include "engine/render/first_person_actor_presentation.hpp"
namespace devilution::first_person {
struct VulkanProbeResult {
    bool passed = false;
    std::string detail;
};
// Isolated one-shot graphics test. Does not own the SDL window or game scene.
VulkanProbeResult RunVulkanProbe();
struct SceneFrame;
struct NativeUiFrame;
// Host monotonic wall times, in milliseconds. Wait includes GPU execution,
 // transfer and driver scheduling; it is not an isolated GPU timestamp.
struct VulkanFrameTiming {
    ActorReliefEvidence reliefEvidence {};
    double witness=0,geometry=0,resources=0,upload=0,record=0,submit=0,wait=0,readback=0;
    double map=0,invalidate=0,bulkCopy=0,decode=0,unmap=0;
    uint32_t readType=0,readFlags=0;
    uint64_t readBytes=0;
    uint64_t vertexBytes=0,materialBytes=0,vertexCapacity=0,materialCapacity=0,allocationBytes=0;
    uint64_t uiBytes=0,uiCommands=0,labels=0;
    uint64_t vertexUploaded=0, materialUploaded=0, materialHits=0, materialMisses=0;
    double present=0, gpuMs=0, sceneGeometry=0, uiPacket=0;
    uint64_t entityReused=0, entityRevised=0, entityCreated=0, entityRemoved=0;
    uint64_t meshReused=0, meshRevised=0, atlasUploaded=0, rawUploaded=0, uiUploaded=0;
    bool gpuTimed=false,gpuSamplePrevious=false;
    uint64_t geometryChunks=0,lightChunks=0,terrainUploadRanges=0,terrainUploaded=0,dynamicUploaded=0,uiVertexUploaded=0;
    bool terrainBoundsChanged=false,terrainCompacted=false;
    uint64_t uiExactHits=0,uiLayoutHits=0,uiLayoutMisses=0,uiResidentBytes=0;
    double uiAssetMs=0,uiLayoutMs=0;
    uint64_t billboardUploaded=0,billboardOrderUploaded=0;
    uint64_t labUnique=0,labSubmitted=0,labCulled=0,labInstances=0,labClusters=0,labUploadBytes=0;
    unsigned labMode=0,labCap=0;
    VisualReplacementStats clay;
    int labThermal=-1;
    bool labFrustum=false,labSustained=false;
    uint32_t uiMissMask=0;
    uint64_t uiDirtyTiles=0,uiTileRefs=0,uiPeakOccupancy=0,drawCalls=0,visibleVertices=0;
    uint64_t uiClxHits=0,uiClxDecodes=0;
    double acquireMs=0,uiClxMs=0,gpuRenderMs=0,gpuPostRenderMs=0,pipelineMs=0,allocationMs=0;
    bool bufferGrowth=false, terrainReused=false;
    uint64_t terrainChunks=0, culledChunks=0, residentMaterials=0, residentBytes=0;
    bool recreated=false,direct=false;
};
struct VulkanWorldResult {
    bool passed=false;
    std::string detail;
    unsigned width=0,height=0;
    std::vector<uint8_t> pixels; // GPU surface class, retained for AUTO VK panel evidence.
    std::vector<uint8_t> indexedPixels{}; // diagnostic RGB mapping or exact live palette index.
    std::vector<uint16_t> depth16{}; // live fragment depth, normalized to 0..65535.
    VulkanFrameTiming timing{};
    std::vector<uint32_t> screenshotArgb{}; // only for explicitly requested composited SHOT.
};
// Ordered screen-space UI sprite. Asset dimensions are independent of its destination.
struct VulkanDirectUiQuad {
    int x=0,y=0;
    unsigned width=0,height=0,texWidth=0,texHeight=0;
    const std::vector<uint32_t> *source = nullptr;
    uint64_t sourceGeneration = 0;
    unsigned srcX = 0, srcY = 0, stride = 0;
};
struct VulkanDirectWeapon {
    std::array<std::array<float,2>,4> corners{};
    unsigned texWidth=0,texHeight=0,clipBottom=0;
    std::vector<uint32_t> rgba;
};
// Procedural foreground triangle, with the three native grain shades.
struct VulkanDirectWeaponTriangle {
    std::array<std::array<float,2>,3> points{};
    std::array<uint32_t,3> rgba{};
    unsigned clipBottom=0;
};
struct VulkanDirectInput {
    void *window=nullptr;
    unsigned width=0,height=0;
    bool screenshot=false,vsync=true,integerScale=false;
    const NativeUiFrame *nativeUi=nullptr;
    bool transientUiAssets=false;
    const uint8_t *blendLut=nullptr;
    std::vector<VulkanDirectUiQuad> uiQuads;
    std::vector<VulkanDirectWeapon> weapons;
    std::vector<VulkanDirectWeaponTriangle> weaponTriangles;
};
VulkanWorldResult RunVulkanDirectFrame(const SceneFrame &scene,const VulkanDirectInput &input);
void ResetVulkanDirectFrame();
void InvalidateVulkanDirectScene();
VulkanWorldResult RunVulkanWorldProbe(const SceneFrame &scene);
VulkanWorldResult RunVulkanWorldFrame(const SceneFrame &scene);
void ResetVulkanWorldFrame();
}
