#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <ostream>
#include <string_view>

namespace devilution::first_person {

// Process-local totals survive rollover of the shared event ring. No paths,
// image bytes, recipe contents, or user filenames are recorded.
enum class WorkshopAction : unsigned {
    Enter, Exit, Catalog, Select, ImportPicker, ImportRecipePicker, ImportRecipe,
    ExportRecipe, Generate, NewBase, Mesh, Edit, Undo, Redo, Load, Save,
    Reset, Quality, Focus, Tool, Size, Strength, Grid, Report, Shot, Back, Texture, NativeEnter, NativeSelect, NativeSpawn, NativeFocus,
    NativeReport, NativeShot, NativePlayback, NativeLevel, NativeExit, Count
};
inline constexpr std::array<const char *, unsigned(WorkshopAction::Count)> WorkshopActionNames {
    "enter","exit","catalog","select","input_picker","recipe_picker","recipe_import",
    "recipe_export","generate","new_base","mesh","edit","undo","redo","load","save",
    "reset","quality","focus","tool","size","strength","grid","report","shot","back","texture",
    "native_enter","native_select","native_spawn","native_focus","native_report","native_shot","native_playback","native_level","native_exit"
};
enum class WorkshopOutcome : unsigned { Ok, Rejected, Deferred, Partial, Count };
inline constexpr std::array<const char *, unsigned(WorkshopOutcome::Count)> WorkshopOutcomeNames {
    "ok","rejected","deferred","partial"
};
struct WorkshopMeasurement {
    WorkshopAction action;
    WorkshopOutcome outcome;
    uint64_t elapsedUs=0, bytes=0, cells=0, faces=0, strokes=0;
    unsigned resolution=0;
};
struct WorkshopOperationTotals {
    std::array<uint64_t,unsigned(WorkshopOutcome::Count)> results{};
    uint64_t elapsedUs=0, maxUs=0, bytes=0, peakCells=0, peakFaces=0, peakStrokes=0;
    unsigned lastResolution=0;
    void Add(const WorkshopMeasurement &m)
    {
        ++results[unsigned(m.outcome)];
        elapsedUs+=m.elapsedUs; maxUs=std::max(maxUs,m.elapsedUs); bytes+=m.bytes;
        peakCells=std::max(peakCells,m.cells); peakFaces=std::max(peakFaces,m.faces);
        peakStrokes=std::max(peakStrokes,m.strokes);
        if(m.resolution)lastResolution=m.resolution;
    }
};
struct WorkshopDiagnostics {
    std::array<WorkshopOperationTotals,unsigned(WorkshopAction::Count)> ops{};
    void Add(const WorkshopMeasurement &m)
    {
        if(unsigned(m.action)<ops.size()&&unsigned(m.outcome)<unsigned(WorkshopOutcome::Count))
            ops[unsigned(m.action)].Add(m);
    }
    void Write(std::ostream &o)const
    {
        for(unsigned i=0;i<ops.size();++i){
            const auto &v=ops[i];
            o<<"ACTOR_WORKSHOP_OP action="<<WorkshopActionNames[i];
            for(unsigned j=0;j<v.results.size();++j)o<<' '<<WorkshopOutcomeNames[j]<<'='<<v.results[j];
            o<<" total_us="<<v.elapsedUs<<" max_us="<<v.maxUs<<" bytes="<<v.bytes
             <<" peak_cells="<<v.peakCells<<" peak_faces="<<v.peakFaces
             <<" peak_strokes="<<v.peakStrokes<<" last_resolution="<<v.lastResolution<<'\n';
        }
    }
};
}
