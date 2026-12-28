#include "engine/render/first_person_kayo_clean_geometry.hpp"
#include <cassert>
using namespace devilution::first_person;
int main()
{
    using C=KayoCleanCell;
    KayoCleanGrid grid;
    grid.width=5;grid.height=3;
    grid.cells={C::Wall,C::Wall,C::Wall,C::Wall,C::Wall,
                C::Wall,C::Pillar,C::ArchX,C::Pillar,C::Wall,
                C::Wall,C::Wall,C::Wall,C::Wall,C::Wall};
    grid.materials.resize(5);
    for(auto& m:grid.materials)m.indexed={2,2,{5,6,7,8}};
    KayoDirectScene scene;
    assert(BuildKayoCleanGrid(grid,scene));
    assert(scene.quads.size()>60);
    std::vector<KayoWorldInstance> batches;
    assert(BuildKayoDirectScene(scene,batches));
    size_t faces=0;for(auto& b:batches)faces+=b.mesh.faces.size();
    assert(faces==scene.quads.size()*2);
    size_t arch=0;for(auto& q:scene.quads)if(q.material==4)++arch;
    assert(arch==12);
    auto previous=scene.quads.size();
    grid.cells[6]=C::Empty;
    assert(!BuildKayoCleanGrid(grid,scene)&&scene.quads.size()==previous);
    grid.cells[6]=C::Pillar;
    grid.ceiling=0;
    assert(!BuildKayoCleanGrid(grid,scene));
    grid.ceiling=3;
    grid.roof=false;
    assert(BuildKayoCleanGrid(grid,scene));
    for(auto& q:scene.quads)assert(q.material!=2);
}
