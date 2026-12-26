#pragma once
#include "two_fronts/movement_diagnostics.hpp"
#include "two_fronts/firearm_trace.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstddef>
#include <iomanip>
#include <cstdio>
#include <fstream>
#include <string>
#include <ostream>
#include <string_view>
#if defined(_WIN32)
#include <filesystem>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif
#include "engine/render/first_person_visual_replacement.hpp"
#include "engine/render/first_person_actor_presentation.hpp"
#include "engine/render/first_person_workshop_diagnostics.hpp"

#include "engine/render/first_person_direct_contract.hpp"
#include "engine/render/presentation_io.hpp"

namespace devilution::first_person {

#ifdef FP_ANDROID_VERSION_CODE
inline constexpr unsigned DiagnosticsBuildVersion = FP_ANDROID_VERSION_CODE;
#elif defined(FP_WINDOWS_BUILD_VERSION)
inline constexpr unsigned DiagnosticsBuildVersion = FP_WINDOWS_BUILD_VERSION;
#else
inline constexpr unsigned DiagnosticsBuildVersion = 0;
#endif

inline bool ReplaceDiagnosticFile(const std::string &from,const std::string &to)
{
#if defined(_WIN32)
    return MoveFileExW(std::filesystem::u8path(from).c_str(), std::filesystem::u8path(to).c_str(),
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return std::rename(from.c_str(),to.c_str())==0;
#endif
}

// Serialize only on the report worker. The caller serializes access to each
// destination, and readers see either the previous report or the new one.
template<class Write> bool WriteDiagnosticReportAtomically(const std::string &path, Write write)
{
    const auto temp=path+".tmp";
    std::ofstream out(temp,std::ios::trunc);
    if (!out) return false;
    try {
        write(out);
        out.close();
    } catch (...) {
        out.close();
        std::remove(temp.c_str());
        throw;
    }
    if (out && ReplaceDiagnosticFile(temp,path)) return true;
    std::remove(temp.c_str());
    return false;
}

// Process-local, single render-thread counters. Count submitted image copies,
// not the allocation of a readback buffer or the duration of a host map.
enum class ReadbackKind : unsigned { Bridge, Shot, ExplicitProbe, Count };
struct ReadbackTotals {
    std::array<uint64_t,3> count{},bytes{};
    void Add(ReadbackKind kind,uint64_t size) {
        const auto i=unsigned(kind); if(i>=count.size())return;
        ++count[i];bytes[i]+=size;
    }
    ReadbackTotals Since(const ReadbackTotals &base)const {
        ReadbackTotals out;
        for(unsigned i=0;i<count.size();++i){
            out.count[i]=count[i]-base.count[i];out.bytes[i]=bytes[i]-base.bytes[i];
        }
        return out;
    }
};
inline ReadbackTotals RenderReadbacks;

// The actual completed rendering path, not the requested backend.
enum class DiagBackend : unsigned { Cpu2D,Cpu3D,Direct,Bridge,Dropped,Count };
inline constexpr std::array<const char *,5> DiagBackendNames{"CPU_2D","CPU_3D","VK_DIRECT","GPU_BRIDGE","DROPPED"};
inline constexpr std::array<const char *,21> DiagUiNames{
    "gameplay","inventory","character","spellbook","quest_log","spell_select",
    "stash","visual_store","native_store","dialog","menu","pause","automap",
    "held_item","drop_gold","withdraw_gold","help","chat","doom","qa_lab","actor_live_bench"};
struct DiagResidency {
    uint64_t terrainUploaded=0,dynamicUploaded=0,uiVertexUploaded=0;
    uint64_t geometryChunks=0,lightChunks=0,terrainUploadRanges=0,boundsChanges=0,compactions=0;
    uint64_t uiExactHits=0,uiLayoutHits=0,uiLayoutMisses=0,uiResidentBytes=0,transitions=0,levelResumes=0;
    double uiAssetMs=0,uiLayoutMs=0,surfaceMs=0,levelResumeMs=0;

    uint32_t uiMissMask=0;
    std::array<uint64_t, 8> uiMissReasons {};
    uint64_t uiDirtyTiles=0,uiTileRefs=0,uiPeakOccupancy=0,drawCalls=0,visibleVertices=0;
    uint64_t uiClxHits=0,uiClxDecodes=0,levelLoadSamples=0;
    double acquireMs=0,uiClxMs=0,gpuRenderMs=0,gpuPostRenderMs=0,pipelineMs=0,allocationMs=0,pacingMs=0;
    double levelResetMs=0,levelLoadMs=0,levelPostLoadMs=0;
    uint64_t billboardUploaded=0,billboardOrderUploaded=0,gpuPreviousSamples=0;
    uint64_t surfaceMisses=0,surfaceWaitSamples=0;
    double surfaceWaitMs=0,surfaceToDirectMs=0;
    uint64_t labUnique=0,labSubmitted=0,labCulled=0,labInstances=0,labClusters=0,labUploadBytes=0,labFrames=0;
    unsigned labMode=0,labCap=0;
    bool labFrustum=false,labSustained=false,labTimed=false;
    int labThermal=-1;
    uint32_t labElapsedMs=0;
    VisualReplacementStats clay;
    std::array<uint64_t,5> claySubmittedTotal{},clayCulledTotal{};
    uint64_t clayReplacedTotal=0,clayUnmatchedTotal=0,clayUnmatchedScenery=0;

    void Add(const DiagResidency &frame)
    {
        terrainUploaded+=frame.terrainUploaded; dynamicUploaded+=frame.dynamicUploaded;
        uiVertexUploaded+=frame.uiVertexUploaded; geometryChunks+=frame.geometryChunks;
        lightChunks+=frame.lightChunks; terrainUploadRanges+=frame.terrainUploadRanges;
        boundsChanges+=frame.boundsChanges; compactions+=frame.compactions;
        uiExactHits+=frame.uiExactHits; uiLayoutHits+=frame.uiLayoutHits;
        uiLayoutMisses+=frame.uiLayoutMisses; uiResidentBytes+=frame.uiResidentBytes;
        transitions+=frame.transitions; uiAssetMs+=frame.uiAssetMs;
        uiLayoutMs+=frame.uiLayoutMs; surfaceMs+=frame.surfaceMs;
        levelResumeMs+=frame.levelResumeMs; levelResumes+=frame.levelResumes;
        for (size_t i = 0; i < uiMissReasons.size(); ++i)
            uiMissReasons[i] += (frame.uiMissMask >> i) & 1;
        uiDirtyTiles+=frame.uiDirtyTiles; uiTileRefs+=frame.uiTileRefs;
        uiPeakOccupancy=std::max(uiPeakOccupancy,frame.uiPeakOccupancy);
        drawCalls+=frame.drawCalls; visibleVertices+=frame.visibleVertices;
        uiClxHits+=frame.uiClxHits; uiClxDecodes+=frame.uiClxDecodes;
        acquireMs+=frame.acquireMs; uiClxMs+=frame.uiClxMs;
        gpuRenderMs+=frame.gpuRenderMs; gpuPostRenderMs+=frame.gpuPostRenderMs; pipelineMs+=frame.pipelineMs; allocationMs+=frame.allocationMs; pacingMs+=frame.pacingMs;
        levelLoadSamples+=frame.levelLoadSamples; levelResetMs+=frame.levelResetMs;
        levelLoadMs+=frame.levelLoadMs; levelPostLoadMs+=frame.levelPostLoadMs;
        billboardUploaded+=frame.billboardUploaded; billboardOrderUploaded+=frame.billboardOrderUploaded;
        gpuPreviousSamples+=frame.gpuPreviousSamples;
        surfaceMisses+=frame.surfaceMisses; surfaceWaitSamples+=frame.surfaceWaitSamples;
        surfaceWaitMs+=frame.surfaceWaitMs; surfaceToDirectMs+=frame.surfaceToDirectMs;
        labUnique=std::max(labUnique,frame.labUnique);
        labSubmitted+=frame.labSubmitted; labCulled+=frame.labCulled;
        labInstances+=frame.labInstances; labClusters+=frame.labClusters;
        labUploadBytes+=frame.labUploadBytes; labFrames+=frame.labFrames;
        labThermal=std::max(labThermal,frame.labThermal);
        for (size_t i=0;i<clay.imported.size();++i) {
            clay.imported[i]=std::max(clay.imported[i],frame.clay.imported[i]);
            claySubmittedTotal[i]+=frame.clay.rendered[i];
            clayCulledTotal[i]+=frame.clay.culled[i];
        }
        clayReplacedTotal+=frame.clay.replacedBuildings;
        clayUnmatchedTotal+=frame.clay.unmatchedBuildings;
        clayUnmatchedScenery+=frame.clay.unmatchedScenery;
    }
    void Write(std::ostream &o) const
    {
        o << " terrain_vertex_uploaded=" << terrainUploaded << " dynamic_vertex_uploaded=" << dynamicUploaded
          << " ui_vertex_uploaded=" << uiVertexUploaded << " chunk_geometry_rebuilds=" << geometryChunks
          << " chunk_light_revisions=" << lightChunks << " terrain_upload_ranges=" << terrainUploadRanges
          << " terrain_bounds_changes=" << boundsChanges << " terrain_compactions=" << compactions
          << " ui_exact_hits=" << uiExactHits << " ui_layout_hits=" << uiLayoutHits
          << " ui_layout_misses=" << uiLayoutMisses << " ui_resident_bytes_referenced=" << uiResidentBytes
          << " gpu_transitions=" << transitions << " ui_asset_ms_total=" << uiAssetMs
          << " ui_layout_ms_total=" << uiLayoutMs << " surface_lookup_ms_total=" << surfaceMs
          << " level_resumes=" << levelResumes << " level_reset_to_direct_ms_total=" << levelResumeMs
          << " ui_dirty_tiles=" << uiDirtyTiles << " ui_tile_refs=" << uiTileRefs << " ui_peak_occupancy=" << uiPeakOccupancy
          << " draw_calls=" << drawCalls << " visible_vertices=" << visibleVertices
          << " ui_clx_hits=" << uiClxHits << " ui_clx_decodes=" << uiClxDecodes << " ui_clx_ms_total=" << uiClxMs
          << " acquire_ms_total=" << acquireMs << " gpu_render_ms_total=" << gpuRenderMs
          << " gpu_post_render_ms_total=" << gpuPostRenderMs << " pipeline_ms_total=" << pipelineMs
          << " cpu_pacing_sleep_ms_total=" << pacingMs << " allocation_ms_total=" << allocationMs << " level_load_samples=" << levelLoadSamples << " level_reset_ms_total=" << levelResetMs
          << " level_native_load_ms_total=" << levelLoadMs << " level_post_load_ms_total=" << levelPostLoadMs
          << " billboard_records_uploaded=" << billboardUploaded << " billboard_order_uploaded=" << billboardOrderUploaded
          << " gpu_previous_samples=" << gpuPreviousSamples << " level_surface_misses=" << surfaceMisses
          << " level_surface_wait_samples=" << surfaceWaitSamples << " level_surface_wait_ms_total=" << surfaceWaitMs
          << " level_surface_to_direct_ms_total=" << surfaceToDirectMs
          << " lab_frames=" << labFrames << " lab_resident_triangles_peak=" << labUnique
          << " lab_triangles_submitted=" << labSubmitted << " lab_triangles_culled=" << labCulled
          << " lab_draw_instances=" << labInstances << " lab_clusters_submitted=" << labClusters
          << " lab_upload_bytes=" << labUploadBytes << " lab_thermal_max=" << labThermal
          << " clay_buildings_replaced=" << clayReplacedTotal << " clay_buildings_unmatched=" << clayUnmatchedTotal
          << " clay_unbound_scenery_candidates=" << clayUnmatchedScenery;
        constexpr const char *categories[]={"ground","architecture","trees","rocks","other"};
        for (size_t i=0;i<clay.imported.size();++i)
            o<<" clay_"<<categories[i]<<"_imported_peak="<<clay.imported[i]
             <<" clay_"<<categories[i]<<"_submitted="<<claySubmittedTotal[i]
             <<" clay_"<<categories[i]<<"_culled="<<clayCulledTotal[i];
        constexpr const char *names[] = {"cold","viewport","base","payload_size","command_count","rect","residency","budget"};
        for (size_t i = 0; i < uiMissReasons.size(); ++i)
            o << " ui_layout_change_" << names[i] << '=' << uiMissReasons[i];
    }
};

struct DiagFrame {
    uint64_t tick=0,mask=0;
    int level=0;
    DiagBackend backend=DiagBackend::Cpu2D;
    RenderRoute renderRoute=RenderRoute::CpuManual;
    bool requested=false,recreated=false,shot=false;
    ReadbackTotals rb;
    double draw=0,interval=0,view=0,blit=0,present=0;
    double scene=0,geometry=0,resources=0,upload=0,record=0,submit=0,wait=0,readback=0,uiPrep=0,gpuPresent=0;
    uint64_t vertexBytes=0,materialBytes=0,vertexCapacity=0,materialCapacity=0;
    uint64_t allocationBytes=0,uiBytes=0,uiCommands=0,labels=0;
    uint64_t vertexUploaded=0, materialUploaded=0, materialHits=0, materialMisses=0;
    double gpuMs=0, captureSetup=0, captureObjects=0, captureTerrain=0, sceneGeometry=0, uiPacket=0;
    uint64_t entityReused=0, entityRevised=0, entityCreated=0, entityRemoved=0;
    uint64_t meshReused=0, meshRevised=0, atlasUploaded=0, rawUploaded=0, uiUploaded=0;
    bool captureRetained=false;
    DiagResidency v79;
    bool gpuTimed=false, bufferGrowth=false, terrainReused=false;
    uint64_t terrainChunks=0, culledChunks=0, residentMaterials=0, residentBytes=0;
    unsigned width=0,height=0,overlayMode=1;
};
struct DiagAggregate {
    uint64_t frames=0,transitions=0,recreated=0,shots=0,requested=0;
    ReadbackTotals rb;
    std::array<uint64_t,5> backends{};
    double sum=0,min=0,max=0,intervalSum=0,intervalMin=0,intervalMax=0;
    uint64_t intervals=0, gpuSamples=0;
    uint64_t vertexUploaded=0, materialUploaded=0, materialHits=0, materialMisses=0;
    uint64_t bufferGrowth=0, terrainReused=0, terrainChunks=0, culledChunks=0, residentMaterials=0, residentBytes=0;
    double gpuSum=0;
    uint64_t entityReused=0, entityRevised=0, entityCreated=0, entityRemoved=0;
    uint64_t meshReused=0, meshRevised=0, atlasUploaded=0, rawUploaded=0, uiUploaded=0, captureRetained=0;
    std::array<uint64_t, 256> frameTimeMs {};

    unsigned FrameTimePercentile(unsigned percentile) const
    {
        if (intervals == 0)
            return 0;
        const auto rank = (intervals * percentile + 99) / 100;
        uint64_t cumulative = 0;
        for (unsigned i = 0; i < frameTimeMs.size(); ++i) {
            cumulative += frameTimeMs[i];
            if (cumulative >= rank)
                return i;
        }
        return frameTimeMs.size() - 1;
    }
    DiagResidency v79;
    void Add(const DiagFrame &f) {
        v79.Add(f.v79);
        if(!frames)min=max=f.draw;
        ++frames;++backends[unsigned(f.backend)];sum+=f.draw;
        min=std::min(min,f.draw);max=std::max(max,f.draw);
        if(f.interval>0){
            if(!intervals)intervalMin=intervalMax=f.interval;
            intervalMin=std::min(intervalMin,f.interval);intervalMax=std::max(intervalMax,f.interval);
            intervalSum+=f.interval;++intervals;
            const auto bucket = static_cast<unsigned>(std::min(f.interval + .999, double(frameTimeMs.size() - 1)));
            ++frameTimeMs[bucket];
        }
        vertexUploaded += f.vertexUploaded;
        materialUploaded += f.materialUploaded;
        materialHits += f.materialHits;
        materialMisses += f.materialMisses;
        bufferGrowth += f.bufferGrowth;
        terrainReused += f.terrainReused;
        captureRetained += f.captureRetained;
        entityReused += f.entityReused; entityRevised += f.entityRevised;
        entityCreated += f.entityCreated; entityRemoved += f.entityRemoved;
        meshReused += f.meshReused; meshRevised += f.meshRevised;
        atlasUploaded += f.atlasUploaded; rawUploaded += f.rawUploaded; uiUploaded += f.uiUploaded;
        terrainChunks += f.terrainChunks;
        culledChunks += f.culledChunks;
        residentMaterials = std::max(residentMaterials, f.residentMaterials);
        residentBytes = std::max(residentBytes, f.residentBytes);
        if (f.gpuTimed) {
            gpuSum += f.gpuMs;
            ++gpuSamples;
        }
        recreated+=f.recreated;shots+=f.shot;requested+=f.requested;
        for(unsigned i=0;i<rb.count.size();++i){rb.count[i]+=f.rb.count[i];rb.bytes[i]+=f.rb.bytes[i];}
    }
    void Write(std::ostream &o)const {
        o<<" frames="<<frames<<" requested_gpu="<<requested;
        for(unsigned i=0;i<backends.size();++i)o<<" "<<DiagBackendNames[i]<<"="<<backends[i];
        o<<" draw_min_ms="<<min<<" draw_avg_ms="<<(frames?sum/frames:0)<<" draw_max_ms="<<max
         <<" avg_fps_from_intervals="<<(intervalSum>0?1000*intervals/intervalSum:0)
         <<" min_fps="<<(intervalMax>0?1000/intervalMax:0)
         <<" max_fps="<<(intervalMin>0?1000/intervalMin:0)
         <<" frametime_p50_ms="<<FrameTimePercentile(50)<<" frametime_p95_ms="<<FrameTimePercentile(95)
         <<" frametime_p99_ms="<<FrameTimePercentile(99)
         <<" gpu_timestamp_samples="<<gpuSamples<<" gpu_timestamp_avg_ms="<<(gpuSamples?gpuSum/gpuSamples:0)
         <<" vertex_uploaded="<<vertexUploaded<<" material_uploaded="<<materialUploaded
         <<" material_cache_hits="<<materialHits<<" material_cache_misses="<<materialMisses
         <<" buffer_growth="<<bufferGrowth<<" terrain_reused_frames="<<terrainReused
         <<" terrain_chunks="<<terrainChunks<<" culled_chunks="<<culledChunks
         <<" resident_materials_peak="<<residentMaterials<<" resident_texel_bytes_peak="<<residentBytes
         <<" capture_retained_frames="<<captureRetained<<" entity_reused="<<entityReused
         <<" entity_revised="<<entityRevised<<" entity_created="<<entityCreated<<" entity_removed="<<entityRemoved
         <<" mesh_reused="<<meshReused<<" mesh_revised="<<meshRevised
         <<" atlas_uploaded="<<atlasUploaded<<" raw_asset_uploaded="<<rawUploaded<<" ui_packet_uploaded="<<uiUploaded
         <<" intervals="<<intervals<<" recreations="<<recreated<<" shot_frames="<<shots
         <<" bridge_copies="<<rb.count[0]<<" bridge_bytes="<<rb.bytes[0]
         <<" shot_copies="<<rb.count[1]<<" shot_bytes="<<rb.bytes[1]
         <<" probe_copies="<<rb.count[2]<<" probe_bytes="<<rb.bytes[2];
        v79.Write(o);
    }
};
struct DiagEvent {
    uint64_t tick=0,frame=0,mask=0;
    int level=0;
    std::array<char,240> message{};
};
enum class FrameProducer : uint8_t { Isometric, FirstPerson, Menu, Loading, Video, Isometric3D };

inline constexpr std::array<const char *, 6> FrameProducerNames {
    "isometric", "first_person", "menu", "loading", "video", "isometric_3d"
};

class AutoDiagnostics {
    static constexpr size_t SampleCapacity=600,EventCapacity=256;
    std::array<DiagFrame,SampleCapacity> samples{};
    std::array<DiagEvent,EventCapacity> events{};
    uint64_t sampleCount=0,eventCount=0,lastSample=0;
    DiagFrame previous{};
    bool hasPrevious=false;
public:
    double LatestIntervalForMask(uint64_t mask)const {
        return hasPrevious&&(previous.mask&mask)==mask?previous.interval:0;
    }
    struct ReliefTotals {
        uint64_t frames=0,eligible=0,accepted=0,invalid=0,budget=0,submitted=0,triangles=0,gpuBudget=0,culled=0;
        uint64_t warpEligible=0,warpAccepted=0,warpRejected=0,warpSubmitted=0;
        void Add(const ActorReliefEvidence &e) {
            ++frames;eligible+=e.eligible;accepted+=e.accepted;invalid+=e.invalid;budget+=e.budget;
            submitted+=e.submitted;triangles+=e.triangles;gpuBudget+=e.gpuBudget;culled+=e.culled;
            warpEligible+=e.warpEligible;warpAccepted+=e.warpAccepted;warpRejected+=e.warpRejected;warpSubmitted+=e.warpSubmitted;
        }
    };
    std::array<ReliefTotals,8> reliefTotals {};
    void RecordActorRelief(const ActorReliefEvidence &e) {
        if(e.captured&&unsigned(e.mode)<4)reliefTotals[unsigned(e.mode)+4*unsigned(e.iso)].Add(e);
    }
    WorkshopDiagnostics workshop;
    two_fronts::MovementDiagnostics movement;
    std::string workshopAndroidIo;
    DiagAggregate total{};
    std::array<DiagAggregate,DiagUiNames.size()> ui{};
    std::array<DiagAggregate,DiagBackendNames.size()> backend{};
    std::array<DiagAggregate,8> lab{};
    uint64_t peakVertex=0,peakMaterial=0,peakAllocation=0,peakUi=0;
    uint64_t Fallbacks=0;
    PresentationIoTotals presentationIo{};
    uint64_t VulkanErrors=0;
    std::array<uint64_t,unsigned(RenderRoute::Count)> renderRoutes{};
    std::array<std::array<uint64_t, unsigned(RenderRoute::Count)>, FrameProducerNames.size()> producerRoutes{};

    void Presentation(FrameProducer producer, RenderRoute route)
    {
        ++producerRoutes[unsigned(producer)][unsigned(route)];
    }
    std::array<uint64_t,3> overlayFrames{};
    void Event(uint64_t tick,int level,uint64_t mask,std::string_view message) {
        auto &e=events[eventCount++%events.size()];e={};e.tick=tick;e.level=level;e.mask=mask;e.frame=total.frames;
        const size_t n=std::min(message.size(),e.message.size()-1);
        for(size_t i=0;i<n;++i){const char c=message[i];e.message[i]=(c=='\n'||c=='\r'||c=='\t')?' ':c;}
    }
    void Failure(uint64_t tick,int level,uint64_t mask,std::string_view message) {
        ++Fallbacks;Event(tick,level,mask,message);
    }
    void Frame(const DiagFrame &f) {
        const bool changed=!hasPrevious||f.backend!=previous.backend||f.mask!=previous.mask||
            f.level!=previous.level||f.requested!=previous.requested;
        if(changed)++total.transitions;
        total.Add(f);
        ++renderRoutes[unsigned(f.renderRoute)];
        if (f.overlayMode<overlayFrames.size()) ++overlayFrames[f.overlayMode];
        auto backendFrame = f;
        if (!hasPrevious || f.backend != previous.backend)
            backendFrame.interval = 0;
        backend[unsigned(f.backend)].Add(backendFrame);
        if (f.v79.labMode>0 && f.v79.labMode<=4 && f.v79.labTimed) {
            auto measured = f;
            if (!hasPrevious || previous.v79.labMode!=f.v79.labMode || !previous.v79.labTimed) {
                measured.interval=0;
                if (f.v79.gpuPreviousSamples) measured.gpuTimed=false;
            }
            lab[f.v79.labMode-1+unsigned(f.v79.labSustained)*4].Add(measured);
        }
        for(unsigned i=0;i<ui.size();++i)if(f.mask&(uint64_t(1)<<i)) {
            if(!hasPrevious||!(previous.mask&(uint64_t(1)<<i)))++ui[i].transitions;
            ui[i].Add(f);
        }
        peakVertex=std::max(peakVertex,f.vertexCapacity);peakMaterial=std::max(peakMaterial,f.materialCapacity);
        peakAllocation=std::max(peakAllocation,f.allocationBytes);peakUi=std::max(peakUi,f.uiBytes);
        // All frames contribute to totals; retain bounded recent samples plus
        // every state change, resource recreation, readback, dropped frame or
        // slow frame. A periodic sample alone can miss short-lived stutters.
        if(changed||f.recreated||f.draw>=25.0||f.interval>=25.0||f.rb.count[0]||f.rb.count[1]||f.rb.count[2]||
            f.backend==DiagBackend::Dropped||f.v79.levelResumes||f.v79.labMode!=previous.v79.labMode||f.tick-lastSample>=1000) {
            samples[sampleCount++%samples.size()]=f;lastSample=f.tick;
        }
        previous=f;hasPrevious=true;
    }
    void Write(std::ostream &o,const ReadbackTotals &process)const {
        o<<std::fixed<<std::setprecision(3);
        o<<"HELYS AUTODIAGNOSTICS schema=14 version="<<DiagnosticsBuildVersion<<"\n"
         <<"V86.1 samples include all observed draw/interval stutters >=25 ms until bounded retention rolls over; STATIC PREWARM events measure load-time cache preparation.\n"
         <<"Local process report. UI coverage means observed flags, not visual parity.\n"
         <<"Readbacks count submitted Vulkan image-to-host-buffer copies (not SDL screenshots).\n"
         <<"Frame timing is host wall time including pacing; GPU wait is not a GPU timestamp.\n"
         <<"Intervals above 2 seconds excluded from FPS; sampled records are bounded, totals are not sampled.\n"
         <<"UI layout change bits: 1 cold, 2 viewport, 4 base, 8 payload size, 16 command count, 32 rect, 64 residency, 128 budget.\n"
         <<"GPU markers are queue intervals, including dependencies and scheduling. gpu_previous=1 attributes the sample to the previous direct submission.\n"
         <<"Lab mode: 1 raw, 2 persistent, 3 Clay, 4 native. Lab durations: configured in the run start event, up to 60 s; thermal -1 unavailable, 7 memory stop.\n"
         <<"Clay geometry totals count source mesh submissions, not distinct trees, visibility or pixels. Unmatched native building sightings are potential overlap candidates.\n"
         <<"Frame percentiles use 1 ms buckets capped at 255 ms. GPU samples can describe the preceding queued frame.\n"
         <<"Allocations are probe-owned Vulkan memory, not total process or swapchain memory.\n"
         <<"TOTAL";total.Write(o);o<<" transitions="<<total.transitions<<" fallback_events="<<Fallbacks<<"\n";
        for(unsigned i=0;i<reliefTotals.size();++i) {
            const auto &r=reliefTotals[i];
            o<<"ACTOR_RELIEF view="<<(i<4?"FPS3D":"ISO3D")<<" mode="<<(i%4)
             <<" presented_frames="<<r.frames<<" eligible="<<r.eligible<<" accepted="<<r.accepted
             <<" invalid="<<r.invalid<<" capture_budget="<<r.budget<<" submitted_actors="<<r.submitted
             <<" submitted_triangles="<<r.triangles<<" gpu_budget="<<r.gpuBudget<<" culled="<<r.culled
             <<" warp_eligible="<<r.warpEligible<<" warp_accepted="<<r.warpAccepted<<" warp_rejected="<<r.warpRejected<<" warp_submitted="<<r.warpSubmitted<<"\n";
        }
        workshop.Write(o);
        movement.Write(o);
        two_fronts::WriteSonoShots(o);
        if(!workshopAndroidIo.empty())o<<"ACTOR_WORKSHOP_ANDROID "<<workshopAndroidIo<<'\n';
        o<<"OVERLAY_FRAMES off="<<overlayFrames[0]<<" minimal="<<overlayFrames[1]<<" debug="<<overlayFrames[2]<<"\n";
        o<<"VULKAN_RETRY errors="<<VulkanErrors<<"\n";
        o<<"RENDER_ROUTE cpu_manual="<<renderRoutes[0]<<" cpu_unported="<<renderRoutes[1]
         <<" cpu_surface_wait="<<renderRoutes[2]<<" cpu_vulkan_failed="<<renderRoutes[3]
         <<" vulkan_direct="<<renderRoutes[4]<<" explicit_bridge="<<renderRoutes[5]
         <<" vk_surface_wait="<<renderRoutes[6]<<" vk_retry="<<renderRoutes[7]<<" vk_unported="<<renderRoutes[8]<<"\n";
        for (size_t i = 0; i < producerRoutes.size(); ++i) {
            const auto &routes = producerRoutes[i];
            o << "PRESENT_DECISION producer=" << FrameProducerNames[i]
              << " cpu_manual=" << routes[0] << " cpu_unported=" << routes[1]
              << " cpu_surface_wait=" << routes[2] << " cpu_vulkan_failed=" << routes[3]
              << " vulkan_direct=" << routes[4] << " explicit_bridge=" << routes[5]
              << " vk_surface_wait=" << routes[6] << " vk_retry=" << routes[7] << " vk_unported=" << routes[8] << "\n";
        }
        o << "Presentation IO counts observed call sites by requested backend; payload bytes are logical sizes, not measured bus traffic. Vulkan Direct counts successful results.\n";
        presentationIo.Write(o);
        o<<"PROCESS_READBACK bridge="<<process.count[0]<<" bytes="<<process.bytes[0]
         <<" shot="<<process.count[1]<<" bytes="<<process.bytes[1]
         <<" explicit_probe="<<process.count[2]<<" bytes="<<process.bytes[2]<<"\n";
        o<<"RESOURCE_PEAK vertex_capacity="<<peakVertex<<" material_capacity="<<peakMaterial
         <<" probe_owned_allocated_bytes="<<peakAllocation<<" ui_packet="<<peakUi<<"\n";
        for (size_t i = 0; i < backend.size(); ++i) {
            o << "BACKEND " << DiagBackendNames[i];
            backend[i].Write(o);
            o << '\n';
        }
        constexpr const char *labNames[]={"RAW","PERSISTENT","CLAY","NATIVE"};
        for (size_t i=0;i<lab.size();++i) if (lab[i].frames!=0) {
            o<<"GEOMETRY_LAB "<<labNames[i%4]<<(i>=4?" SUSTAINED":" BURST");
            lab[i].Write(o);o<<"\n";
        }
        for(unsigned i=0;i<ui.size();++i){o<<"UI "<<DiagUiNames[i];ui[i].Write(o);o<<" entries="<<ui[i].transitions<<"\n";}
        o<<"EVENTS total="<<eventCount<<" retained="<<std::min<uint64_t>(eventCount,events.size())<<"\n";
        for(uint64_t i=eventCount-std::min<uint64_t>(eventCount,events.size());i<eventCount;++i){
            const auto &e=events[i%events.size()];o<<e.tick<<" frame="<<e.frame<<" level="<<e.level<<" mask="<<e.mask<<" "<<e.message.data()<<"\n";
        }
        o<<"SAMPLES total="<<sampleCount<<" retained="<<std::min<uint64_t>(sampleCount,samples.size())<<"\n";
        o<<"tick,level,mask,backend,requested,bridge_copies,bridge_bytes,shot_copies,shot_bytes,probe_copies,probe_bytes,draw_ms,interval_ms,view_ms,blit_ms,present_ms,scene_ms,geometry_ms,resources_ms,upload_ms,record_ms,submit_ms,wait_ms,readback_ms,ui_prep_ms,gpu_present_ms,width,height,vertex_bytes,material_bytes,vertex_capacity,material_capacity,allocated_bytes,ui_bytes,ui_commands,labels,recreated,vertex_uploaded,material_uploaded,material_hits,material_misses,gpu_timed,gpu_ms,capture_setup_ms,capture_objects_ms,capture_terrain_ms,scene_geometry_ms,ui_packet_ms,capture_retained,entity_reused,entity_revised,entity_created,entity_removed,mesh_reused,mesh_revised,atlas_uploaded,raw_asset_uploaded,ui_packet_uploaded,terrain_vertex_uploaded,dynamic_vertex_uploaded,ui_vertex_uploaded,chunk_geometry_rebuilds,chunk_light_revisions,terrain_upload_ranges,terrain_bounds_changed,terrain_compacted,ui_exact_hits,ui_layout_hits,ui_layout_misses,ui_resident_bytes_referenced,gpu_transition,ui_asset_ms,ui_layout_ms,surface_lookup_ms,level_reset_to_direct_ms,ui_layout_change_mask,ui_dirty_tiles,ui_tile_refs,ui_peak_occupancy,draw_calls,visible_vertices,ui_clx_hits,ui_clx_decodes,ui_clx_ms,acquire_ms,gpu_render_ms,gpu_post_render_ms,pipeline_ms,allocation_ms,cpu_pacing_sleep_ms,level_load_measured,level_reset_ms,level_native_load_ms,level_post_load_ms,billboard_records_uploaded,billboard_order_uploaded,gpu_previous,level_surface_misses,level_surface_wait_measured,level_surface_wait_ms,level_surface_to_direct_ms,lab_mode,lab_fps_cap,lab_frustum,lab_sustained,lab_thermal,lab_elapsed_ms,lab_unique,lab_submitted,lab_culled,lab_draw_instances,lab_clusters_submitted,lab_upload_bytes,overlay_mode,lab_timed\n";
        for(uint64_t i=sampleCount-std::min<uint64_t>(sampleCount,samples.size());i<sampleCount;++i){
            const auto &f=samples[i%samples.size()];
            o<<f.tick<<','<<f.level<<','<<f.mask<<','<<DiagBackendNames[unsigned(f.backend)]<<','<<f.requested;
            for(unsigned j=0;j<3;++j)o<<','<<f.rb.count[j]<<','<<f.rb.bytes[j];
            o<<','<<f.draw<<','<<f.interval<<','<<f.view<<','<<f.blit<<','<<f.present<<','<<f.scene<<','<<f.geometry
             <<','<<f.resources<<','<<f.upload<<','<<f.record<<','<<f.submit<<','<<f.wait<<','<<f.readback<<','<<f.uiPrep<<','<<f.gpuPresent
             <<','<<f.width<<','<<f.height<<','<<f.vertexBytes<<','<<f.materialBytes<<','<<f.vertexCapacity<<','<<f.materialCapacity
             <<','<<f.allocationBytes<<','<<f.uiBytes<<','<<f.uiCommands<<','<<f.labels<<','<<f.recreated
             <<','<<f.vertexUploaded<<','<<f.materialUploaded<<','<<f.materialHits<<','<<f.materialMisses
             <<','<<f.gpuTimed<<','<<f.gpuMs<<','<<f.captureSetup<<','<<f.captureObjects<<','<<f.captureTerrain
             <<','<<f.sceneGeometry<<','<<f.uiPacket<<','<<f.captureRetained<<','<<f.entityReused<<','<<f.entityRevised
             <<','<<f.entityCreated<<','<<f.entityRemoved<<','<<f.meshReused<<','<<f.meshRevised
             <<','<<f.atlasUploaded<<','<<f.rawUploaded<<','<<f.uiUploaded;
            const auto &v=f.v79;
            o << ',' << v.terrainUploaded << ',' << v.dynamicUploaded << ',' << v.uiVertexUploaded
              << ',' << v.geometryChunks << ',' << v.lightChunks << ',' << v.terrainUploadRanges
              << ',' << v.boundsChanges << ',' << v.compactions << ',' << v.uiExactHits << ',' << v.uiLayoutHits
              << ',' << v.uiLayoutMisses << ',' << v.uiResidentBytes << ',' << v.transitions
              << ',' << v.uiAssetMs << ',' << v.uiLayoutMs << ',' << v.surfaceMs << ',' << v.levelResumeMs
              << ',' << v.uiMissMask << ',' << v.uiDirtyTiles << ',' << v.uiTileRefs << ',' << v.uiPeakOccupancy
              << ',' << v.drawCalls << ',' << v.visibleVertices << ',' << v.uiClxHits << ',' << v.uiClxDecodes
              << ',' << v.uiClxMs << ',' << v.acquireMs << ',' << v.gpuRenderMs << ',' << v.gpuPostRenderMs << ',' << v.pipelineMs << ',' << v.allocationMs << ',' << v.pacingMs
              << ',' << v.levelLoadSamples << ',' << v.levelResetMs << ',' << v.levelLoadMs << ',' << v.levelPostLoadMs
              << ',' << v.billboardUploaded << ',' << v.billboardOrderUploaded << ',' << v.gpuPreviousSamples
              << ',' << v.surfaceMisses << ',' << v.surfaceWaitSamples << ',' << v.surfaceWaitMs << ',' << v.surfaceToDirectMs
              << ',' << v.labMode << ',' << v.labCap << ',' << v.labFrustum << ',' << v.labSustained << ',' << v.labThermal << ',' << v.labElapsedMs
              << ',' << v.labUnique << ',' << v.labSubmitted << ',' << v.labCulled << ',' << v.labInstances
              << ',' << v.labClusters << ',' << v.labUploadBytes << ',' << f.overlayMode << ',' << v.labTimed << "\n";
        }
    }
};
} // namespace devilution::first_person
