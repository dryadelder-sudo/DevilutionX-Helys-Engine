#include "engine/render/first_person_kayo_direct.hpp"
#include <cassert>
using namespace devilution::first_person;
static bool called=false;
static bool Fixture(int type,int level,uint64_t layout,const TownVolumePalette&,KayoDirectScene& out)
{
    called=true;
    if(type!=9||level!=3||layout!=123)return false;
    // This is an original synthetic quad, not a game level or an asset pack.
    out.materials.push_back({{2,2,{5,6,7,8}},1,1,{}});
    KayoDirectQuad q;
    q.p={{{0,0,0},{1,0,0},{1,1,0},{0,1,0}}};
    q.uv={{{0,0},{1,0},{1,1},{0,1}}};
    out.quads.push_back(q);
    return true;
}
#ifdef HELYS_KAYO_LINKED_PROVIDER
bool devilution::first_person::HelysProduceLocalWorld(int t,int l,uint64_t s,const TownVolumePalette& p,KayoDirectScene& out)
{
    return Fixture(t,l,s,p,out);
}
#endif
int main()
{
    const auto linked=ResolveKayoSceneProvider(nullptr);
#ifdef HELYS_KAYO_LINKED_PROVIDER
    assert(linked!=nullptr);
    KayoDirectScene scene;
    assert(linked(9,3,123,{},scene)&&called);
    std::vector<KayoWorldInstance> mesh;
    assert(BuildKayoDirectScene(scene,mesh)&&mesh.size()==1&&mesh.front().mesh.faces.size()==2);
    KayoDirectScene failed;
    assert(!linked(9,3,456,{},failed)&&failed.quads.empty());
#else
    assert(linked==nullptr);
#endif
    assert(ResolveKayoSceneProvider(&Fixture)==&Fixture);
}
