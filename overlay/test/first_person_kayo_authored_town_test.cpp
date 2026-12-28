// Standalone synthetic footprint; no game coordinates or images.
#include <cassert>
#include <sstream>
#include "fp/fp_helys_bridge.hpp"
using namespace devilution;
using namespace devilution::first_person;
int main()
{
    fp::AuthoredBuildingSpec spec{1,1,3,3,2,1,.25f,true};
    std::vector<fp::CleanQuad> q;
    assert(fp::BuildAuthoredBuildingGeometry(spec,q));
    bool ridge=false,wall=false,roof=false;
    for(const auto& face:q) {
        assert(face.triangle && face.sprite<0);
        wall|=face.surface==fp::CleanSurface::Wall;
        roof|=face.surface==fp::CleanSurface::Top;
        for(auto p:face.p){assert(p[2]>=-.001f&&p[2]<=3.001f);ridge|=p[2]>2.99f;}
    }
    assert(ridge&&wall&&roof);
    spec.ridgeAlongX=false;
    std::vector<fp::CleanQuad> alternate;
    assert(fp::BuildAuthoredBuildingGeometry(spec,alternate));
    assert(alternate.size()==q.size());
    spec.rise=0;
    assert(!fp::BuildAuthoredBuildingGeometry(spec,alternate));
    std::vector<KayoWorldInstance> batches;
    std::vector<Point> cells;
    std::istringstream input("KBT1 987 1\n1 1 3 3 2 1 .25 1 32 48\n");
    assert(ReadKayoAuthoredTown(input,987,8,8,batches,cells));
    assert(cells.size()==4&&!batches.empty());
    const auto oldCount=batches.size();
    std::istringstream wrong("KBT1 986 1\n1 1 3 3 2 1 .25 1 32 48\n");
    assert(!ReadKayoAuthoredTown(wrong,987,8,8,batches,cells));
    std::istringstream overlap("KBT1 987 2\n1 1 3 3 2 1 .25 1 32 48\n2 2 4 4 2 1 .25 0 32 48\n");
    assert(!ReadKayoAuthoredTown(overlap,987,8,8,batches,cells));
    assert(cells.size()==4&&batches.size()==oldCount);
}
