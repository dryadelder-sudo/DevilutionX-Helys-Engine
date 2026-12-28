#include "fp/fp_helys_bridge.hpp"

#include "levels/gendung.h"

namespace devilution::first_person {

bool BuildUpstreamKayoArchitecture(float targetCeiling,
    std::vector<KayoWorldInstance>& output, std::vector<Point>& pillarCells)
{
    // Use Kayo's actual generic masonry generator. The distinct cave,
    // catacomb, hell and town pipelines are not silently represented as this
    // slice (they have more than masonry plus a common base).
    if(leveltype!=DTYPE_CATHEDRAL && leveltype!=DTYPE_CRYPT) return false;
    fp::PrepareCleanDungeon();
    std::vector<fp::CleanQuad> quads;
    std::vector<Point> stands;
    std::vector<std::array<float,4>> holes;
    fp::HelysArchitectureSlice slice;
    fp::BuildCleanGeometry(quads,stands,holes,&slice);
    KayoDirectScene scene;
    if(!AdaptKayoArchitecture(quads,slice.quadCount,fp::CleanCeiling(),
        targetCeiling,fp::PrepareCleanSampler,scene)) return false;
    std::vector<KayoWorldInstance> batches;
    if(!BuildKayoDirectScene(scene,batches))return false;
    output=std::move(batches);
    pillarCells=std::move(slice.pillarCells);
    return true;
}
} // namespace devilution::first_person
