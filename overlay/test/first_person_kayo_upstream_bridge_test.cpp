// Standalone host test; synthetic geometry and palette only.
#include <cstdio>
#include <cstdlib>
#include "fp/fp_helys_bridge.hpp"

// The engine appfat header overrides assert in Release. These regression
// checks must evaluate their expressions in every build configuration.
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr,"CHECK failed at %s:%d: %s\n",__FILE__,__LINE__,#expr); std::abort(); } } while(false)

using namespace devilution;
using namespace devilution::first_person;
int main()
{
    fp::CleanQuad q{};
    q.p={{{0,0,0},{1,0,0},{1,0,2},{0,0,2}}};
    q.uv={{{0,0},{2,0},{2,1},{0,1}}};
    q.surface=static_cast<fp::CleanSurface>(0);
    q.darkness=2;
    std::array<std::vector<uint8_t>,NumLightingLevels> light;
    for(size_t i=0;i<light.size();++i)light[i].assign(16,uint8_t(i+1));
    auto prepare=[&](fp::CleanSampler& s,fp::CleanSurface,float){
        s.lit=&light;s.maskU=3;s.maskV=3;s.shift=2;s.scaleU=2;s.scaleV=4;
    };
    KayoDirectScene scene;
    CHECK(AdaptKayoArchitecture({q,q},2,2,3,prepare,scene));
    CHECK(scene.materials.size()==1 && scene.quads.size()==2);
    CHECK(scene.materials[0].tilesAcross==2 && scene.materials[0].tilesDown==1);
    CHECK(scene.materials[0].lightRows.size()==light.size());
    CHECK(scene.quads[0].p[2][2]==3 && scene.quads[0].uv==q.uv);
    std::vector<KayoWorldInstance> batches;
    CHECK(BuildKayoDirectScene(scene,batches));
    CHECK(batches.size()==1 && batches[0].mesh.faces.size()==4);
    {
        std::array<std::array<std::vector<uint8_t>,NumLightingLevels>,3> mips;
        for(unsigned l=0;l<3;++l)for(size_t row=0;row<NumLightingLevels;++row)
            mips[l][row].assign(size_t(16>>l)*(8>>l),uint8_t(10+l*20+row));
        auto source=[&](fp::CleanSampler& s,fp::CleanSurface,float footprint) {
            unsigned l=footprint*16<1.5?0:footprint*16<3?1:2;
            s.lit=&mips[l];s.maskU=(16>>l)-1;s.maskV=(8>>l)-1;s.scaleU=16.f/(1<<l);s.scaleV=8.f/(1<<l);
        };
        KayoDirectScene dynamic;
        CHECK(AdaptKayoArchitecture({q},1,2,2,source,dynamic));
        const auto& mat=dynamic.materials.front();
        CHECK(mat.filtered&&mat.indexed.width==16&&mat.indexed.height==28&&mat.tilesAcross==1&&mat.tilesDown==1);
        CHECK(SampleKayoMip(mat.lightRows[4].pixels.data(),.25,.25,1,0,0,16,true)==14);
        CHECK(SampleKayoMip(mat.lightRows[4].pixels.data(),2.25,-.75,2,0,0,16,true)==34);
        CHECK(SampleKayoMip(mat.lightRows[4].pixels.data(),.25,.25,4,0,0,16,true)==54);
        std::vector<KayoWorldInstance> direct;
        CHECK(BuildKayoDirectScene(dynamic,direct));
        const auto& mesh=direct.front().mesh;const auto view=mesh.MaterialForFace(mesh.faces.front(),4);
        CHECK(view.kayoFiltered&&view.light==0&&view.width==16&&view.height==28);
    }
    q.sprite=0;
    CHECK(!AdaptKayoArchitecture({q},1,2,3,prepare,scene));
    CHECK(scene.quads.size()==2);
    CHECK(!AdaptKayoArchitecture({q},2,2,3,prepare,scene));
    q.sprite=-1;
    auto bad=[](fp::CleanSampler&,fp::CleanSurface,float){};
    CHECK(!AdaptKayoArchitecture({q},1,2,3,bad,scene));
    CHECK(scene.quads.size()==2);
    q.runtimeMaterial=17;
    CHECK(!AdaptKayoArchitecture({q},1,1,1,prepare,scene));
    const auto runtime=[](int key) -> PropMaterialAtlas {
        return key==17?PropMaterialAtlas{2,2,{1,2,3,4}}:PropMaterialAtlas{};
    };
    std::map<int,std::vector<fp::CleanQuad>> groups{{17,{q,q}}};
    CHECK(BuildKayoRuntimeBatches(groups,runtime,batches));
    CHECK(batches.size()==1&&batches[0].mesh.faces.size()==4);
    groups.emplace(99,std::vector<fp::CleanQuad>{q});
    CHECK(!BuildKayoRuntimeBatches(groups,runtime,batches));
    CHECK(batches.size()==1&&batches[0].mesh.faces.size()==4);
    groups.clear();
    groups[17].assign(32001,q);
    CHECK(BuildKayoRuntimeBatches(groups,runtime,batches));
    CHECK(batches.size()==2);
    size_t faces=0;
    for(const auto& batch:batches)faces+=batch.mesh.faces.size();
    CHECK(faces==64002); // split rather than drop geometry at one-batch limit
    groups[17].assign(65001,q);
    CHECK(BuildKayoRuntimeBatches(groups,runtime,batches));
    faces=0;
    for(const auto& batch:batches)faces+=batch.mesh.faces.size();
    CHECK(faces==130002&&batches.size()==3);
    // Runtime liquid bias and object/transition light resolve through the
    // same signed source lighting path as the direct mesh adapter.
    q.darkness=-3;
    groups.clear();groups[17]={q};
    CHECK(BuildKayoRuntimeBatches(groups,runtime,batches));
    const auto& face=batches[0].mesh.faces[0];
    CHECK(face.lightBias==-3);
    CHECK(KayoFaceLight(face,16,[](double,double){return 6.4;})==3);
    CHECK(KayoFaceLight(face,16,[](double,double){return 1.;})==0);
    CHECK(KayoFaceLight(face,16,[](double,double){return 30.;})==15);
    q.darkness=-9;groups[17]={q};
    CHECK(!BuildKayoRuntimeBatches(groups,runtime,batches));
    CHECK(batches[0].mesh.faces[0].lightBias==-3);
}
