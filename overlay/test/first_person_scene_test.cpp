#include "engine/render/first_person_scene.hpp"
#include "engine/render/first_person_procedural_props.hpp"
#include "engine/render/first_person_prop_layout.hpp"
#include "engine/render/first_person_auto_props.hpp"
#include "engine/render/first_person_douglas_identity.hpp"
#include "engine/render/first_person_douglas_vegetation.hpp"
#include "engine/render/first_person_prop_material.hpp"
#include "engine/render/first_person_architecture_catalog.hpp"
// Check legacy Windows SDK identifiers even on non-Windows test hosts.
#pragma push_macro("near")
#pragma push_macro("far")
#undef near
#undef far
#define near
#define far
#include "engine/render/first_person_architecture_editor.hpp"
#pragma pop_macro("far")
#pragma pop_macro("near")
#include <fstream>
#include <iterator>
#include "engine/render/first_person_indexed_material.hpp"
#include "engine/render/first_person_software_mesh.hpp"
#include "engine/render/first_person_scene_world.hpp"
#include "engine/render/first_person_world_probe.hpp"
#include "two_fronts/thruster_visual.hpp"
#include <cstdio>
#include "engine/render/first_person_capture_material.hpp"
#include "engine/render/first_person_retro_material.hpp"
#include "engine/render/first_person_town_volume.hpp"
#include "engine/render/first_person_model.hpp"
#include "engine/render/first_person_town_mesh.hpp"
#include <cassert>
#include <cmath>

using namespace devilution::first_person;
// Independently authored image fixture, no game art or level data.
static PropSourceImage TestMaterialInput()
{
    std::array<uint8_t,16*20> colors{},coverage{};
    for(int y=2;y<19;++y)for(int x=1;x<15;++x) {
        if(x>=6&&x<10&&y>=7&&y<11)continue; // actual hole in source
        const size_t k=size_t(y)*16+x;
        colors[k]=uint8_t(y<10?100+(x+y)%7:60+(x+y)%5);
        coverage[k]=1;
    }
    const std::array<uint8_t,4> over{{0,121,122,123}},mask{{1,0,1,1}};
    auto src=ComposePropSource({{-8,-20,16,20,colors.data(),coverage.data(),16},
        {-7,-18,2,2,over.data(),mask.data(),2}});
    assert(src.Valid()&&src.left==-7&&src.top==-18);
    assert(src.pixels.front()==0&&src.coverage.front()==1);
    assert(src.pixels[1]!=121); // untouched transparent layer must not overwrite
    assert(src.pixels[size_t(src.width)]==122);
    return src;
}

static void VerifyGeneratedMaterial(PropVolume &mesh,const PropSourceImage &source)
{
    const auto original=mesh.faces;
    PropMaterialStats stats;
    assert(GeneratePropMaterial(mesh,source,33,&stats));
    assert(mesh.material.Valid()&&stats.colors>3&&stats.sourcePixels==source.pixels.size());
    assert(stats.coveredPixels<stats.sourcePixels&&stats.coveredPixels>0);
    assert(stats.projected+stats.surface==mesh.faces.size()&&stats.surface>0);
    assert(std::find(mesh.material.pixels.begin(),mesh.material.pixels.end(),0)==mesh.material.pixels.end());
    assert(std::find(mesh.material.pixels.begin(),mesh.material.pixels.end(),122)!=mesh.material.pixels.end());
    std::array<bool,256> observed{};observed[33]=true;
    for(size_t i=0;i<source.pixels.size();++i)if(source.coverage[i])observed[source.pixels[i]]=true;
    for(auto c:mesh.material.pixels)assert(observed[c]);
    assert(original.size()==mesh.faces.size());
    for(size_t i=0;i<mesh.faces.size();++i)for(size_t j=0;j<3;++j) {
        const auto &a=original[i].vertices[j],&b=mesh.faces[i].vertices[j];
        assert(a.position.x==b.position.x&&a.position.y==b.position.y&&a.height==b.height);
        assert(b.u>0&&b.u<1&&b.v>0&&b.v<1);
    }
    assert(!GeneratePropMaterial(mesh,{},33));
    assert(mesh.material.Valid());
}

// Keep independent fixtures in separate, non-inlined stack frames.
// MSVC may reserve every aggregate temporary in a monolithic main at entry.
#if defined(_MSC_VER)
#define FP_SCENE_NOINLINE __declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
#define FP_SCENE_NOINLINE __attribute__((noinline))
#else
#define FP_SCENE_NOINLINE
#endif

FP_SCENE_NOINLINE static void TestFragmentLighting()
{
    { // Shared live fragment light: a triangle spans multiple light cells.
        SourceLightField f;f.width=3;f.height=3;f.levels=3;
        f.grid={0,0,0,1,1,1,2,2,2};
        assert(f.Valid()&&f.Sample(1.5,.5,1)==0&&f.Sample(1.5,2.5,1)==2);
        assert(std::abs(f.Sample(1.5,1.,1)-.5)<1e-8);
        assert(f.Sample(-10.,-10.,1)==2);
        const uint8_t a=10,b=20,c=0;
        IndexedMaterialView m{&a,1,1,0};m.sourceLight=&f;m.sourceRowCount=3;
        m.sourceRows[0]=&a;m.sourceRows[1]=&b;m.sourceRows[2]=&c;
        const WorldTriangle t{{{{{1.5,.5},1.75,0,0},{{1.5,2.5},1.75,1,0},{{1.5,2.5},.25,1,1}}},m};
        struct Target {
            mutable std::vector<uint8_t> pixels=std::vector<uint8_t>(64*64,255);
            int w()const{return 64;}
            uint8_t& operator[](std::array<int,2> p)const{return pixels[size_t(p[1])*64+p[0]];}
        } target;
        std::vector<float> depths(64*64,1000.f);
        RasterizeWorldTriangle(target,depths,{{0,1.5},0,1,32,40,64},t,[](uint8_t v,int){return v;});
        assert(std::count(target.pixels.begin(),target.pixels.end(),a)>0);
        assert(std::count(target.pixels.begin(),target.pixels.end(),b)>0);
        assert(std::count(target.pixels.begin(),target.pixels.end(),c)>0);
        for(size_t i=0;i<depths.size();++i)if(target.pixels[i]==0)assert(depths[i]<1000.f); // opaque black
        SceneFrame scene;scene.sourceLight=f;scene.lighting.resize(3);
        scene.AddTriangle(t);scene.AddTriangle(t);
        assert(scene.sourceRowSets.size()==1&&scene.triangles[0].sourceLit);
        WorldMaterialData material;material.Init(scene);
        const auto address=material.AddSourceRows(scene,0);
        assert(address==material.AddSourceRows(scene,0)&&material.words[address]==3);
        assert(material.Texel(material.words[address+1],0,0)==a);
        assert(material.Texel(material.words[address+2],0,0)==b);
        assert(material.Texel(material.words[address+3],0,0)==c);
        const auto base=material.words[1]-SourceLightWords;
        assert(material.words[base]==3&&material.words[base+SourceLightHeader+6]==2);
        ResidentWorldMaterials atlas;WorldMaterialData resident;resident.Init(scene,&atlas);
        const auto ra=resident.AddSourceRows(scene,0);resident.FinishResident();
        assert(atlas.raw[ra-ResidentWorldMaterials::RawBase]==3);
        assert(resident.Texel(atlas.raw[ra-ResidentWorldMaterials::RawBase+2],0,0)==b);
        scene.view={{0,1.5},0,0,1,3,1,40,32,32,64,64};
        const auto gpu=BuildWorldProbeGeometry(scene,true);
        assert(gpu.meshes==2);
        assert((gpu.vertices[0].flags&(SourceLightFlag|SourceRowsFlag))==(SourceLightFlag|SourceRowsFlag));
        assert(gpu.vertices[0].r==1.5f&&gpu.vertices[0].g==.5f);
        assert(gpu.material.words[gpu.vertices[0].fallback]==3);
        ResidentWorldMaterials liveAtlas;ResidentMeshes meshes;
        auto live=BuildWorldProbeGeometry(scene,true,true,nullptr,nullptr,true,&liveAtlas,nullptr,nullptr,&meshes);
        assert(live.meshes==2&&meshes.revised==2);
        assert((live.vertices[0].flags&(SourceLightFlag|SourceRowsFlag|ModelSpaceTerrain))==(SourceLightFlag|SourceRowsFlag|ModelSpaceTerrain));
        scene.sourceLight.grid[0]=2;
        live=BuildWorldProbeGeometry(scene,true,true,nullptr,nullptr,true,&liveAtlas,nullptr,nullptr,&meshes);
        assert(meshes.reused==2); // lighting changes do not rebuild geometry
        assert(live.material.words[live.material.words[1]-SourceLightWords+SourceLightHeader]==2);

        assert(SourceLightLevel(.5,3,0,0)==0&&SourceLightLevel(.5,3,1,0)==1);
        assert(SourceLiquidUv({0,0},{3,2},0).x!=SourceLiquidUv({0,0},{3,2},1).x);
        assert(SourceShoreDarkness(0,0,-.065,0)!=SourceShoreDarkness(0,0,-.065,1));
        f.town=true;f.lamps.push_back({1,1,1,3,2});f.IndexTownLamps();
        assert(f.Sample(1,1,1)==0&&f.Sample(1,1,4)==2&&f.Sample(1,1,2)>0);
        // A self-contained room fixture, not a game building or map.
        PropVolume room;room.townLampAnchor=true;
        const auto v=[](double x,double y,double z){return MeshVertex{{x,y},z,0,0};};
        const auto wall=[&](MeshVertex a,MeshVertex b,MeshVertex c,MeshVertex d) {
            room.faces.push_back({{a,b,c},0,false});
            room.faces.push_back({{a,c,d},0,false});
        };
        wall(v(0,0,0),v(0,2,0),v(0,2,3),v(0,0,3));
        wall(v(2,0,0),v(2,2,0),v(2,2,3),v(2,0,3));
        wall(v(0,0,0),v(2,0,0),v(2,0,3),v(0,0,3));
        wall(v(0,2,0),v(2,2,0),v(2,2,3),v(0,2,3));
        BuildTownLampProbes(room);assert(room.townLampProbes.size()==1);
        const auto closed=room.townLampProbes.front();
        assert(closed.visibilityReady&&closed.Transmission(.6,0,0)>.9);
        assert(closed.Transmission(1.2,0,0)<.01); // solid wall blocks the ray
        room.faces.resize(6);BuildTownLampProbes(room);assert(room.townLampProbes.size()==2);
        const auto spill=room.townLampProbes.back();
        assert(spill.normalY==1&&spill.Transmission(0,1,0)>.9&&spill.Transmission(0,-1,0)<.01);
        SceneFrame town;town.lighting.resize(16);town.sourceLight=f;
        town.sourceLight.lamps=room.townLampProbes;town.sourceLight.IndexTownLamps();
        WorldMaterialData packed;packed.Init(town);
        const auto lampAddr=packed.words[1]-SourceLightWords+SourceLightHeader+SourceLightGridWords;
        assert(packed.words[lampAddr+7]!=0&&packed.words[lampAddr+8]!=0);
        static_assert(SourceLampStride==128&&SourceLightWords==20486);
    }
}

FP_SCENE_NOINLINE static void TestThrusterLayers()
{
    using namespace devilution::two_fronts;
    for(unsigned direction=0;direction<8;++direction) {
        assert(HelysThrusterFrame(direction,false)==direction*2);
        assert(HelysThrusterFrame(direction,true)==direction*2+1);
    }
    const std::array<uint8_t,16> body{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
    std::array<uint8_t,12> back{},front{};
    back[0]=10; back[1]=10; back[2]=10; // hidden where body overlaps
    front[3]=20;front[4]=20; // near hardware over the body
    std::array<uint8_t,256> tint{};tint[1]=42;
    const auto combined=ComposeHelysThrusters({body.data(),4,4},{back.data(),6,2},{front.data(),6,2},tint.data());
    assert(combined.width==6&&combined.height==4);
    assert(combined.pixels[6]==10&&combined.pixels[7]==42&&combined.pixels[8]==42);
    assert(combined.pixels[9]==20&&combined.pixels[10]==20);
    assert(combined.pixels[19]==42); // feet and tint are unchanged
    assert(!ComposeHelysThrusters({}, {back.data(),6,2},{front.data(),6,2},nullptr).width);
}

FP_SCENE_NOINLINE static void TestArchitectureCatalog()
{
    {
        // Original synthetic standalone prism triangle fixture; parser does not
        // trust input counts, coordinates, indices, world position or material.
        std::vector<uint8_t> bytes{'A','R','C','1'};
        const auto append=[&](uint32_t v,unsigned n){for(unsigned j=0;j<n;++j)bytes.push_back(uint8_t(v>>(8*j)));};
        append(1,4);append(1,1);append(0,3);append(2000,2);append(2000,2);append(2000,2);
        append(3,4);append(1,4);
        for(int p:{-1000,-1000,0,1000,1000,0,0,0,2000})append(uint16_t(p),2);
        append(0,2);append(1,2);append(2,2);append(0,1);
        ArchitectureCatalog catalog;assert(ParseArchitectureCatalog(bytes,catalog));
        assert(catalog.size()==1&&catalog[0].faces.size()==1);
        auto bad=bytes;bad.pop_back();ArchitectureCatalog rejected;assert(!ParseArchitectureCatalog(bad,rejected));
        bad=bytes;bad.back()=7;assert(!ParseArchitectureCatalog(bad,rejected));
        bad=bytes;bad[bad.size()-3]=99;assert(!ParseArchitectureCatalog(bad,rejected));
        TownVolumePalette palette{};for(size_t i=0;i<256;++i)palette[i]={uint8_t(i),uint8_t(i),uint8_t(i)};
        auto materials=MakeArchitectureMaterials(palette);
        auto fit=SelectArchitectureModel(catalog,ArchitectureKind::Building,2,2,2);
        assert(fit.valid&&!SelectArchitectureModel(catalog,ArchitectureKind::Hall,2,2,2).valid);
        auto mesh=InstantiateArchitecture(catalog,fit,{17,23},2,2,2,PropPrimitive::Authored,materials);
        assert(mesh.kind==PropPrimitive::Authored&&mesh.faces.size()==1&&mesh.sharedMaterials==materials);
        assert(mesh.faces[0].vertices[0].position.x==16&&mesh.faces[0].vertices[0].position.y==22);
        assert(mesh.MaterialForFace(mesh.faces[0],0).width==128);
        assert(!InstantiateArchitecture(catalog,fit,{17,23},100,2,2,PropPrimitive::Authored,materials).faces.size());
        // User-authored transform: rotation, scale and elevation are consumed
        // by the very same model instantiator as the automatic placement.
        ArchitectureEdit edit{1,ArchitectureOwner({12,4,91}),0,{17.125,23.25},.375,90,{2,.5,1.25}};
        assert(ArchitectureEditValid(edit,catalog.size(),100,100));
        assert(edit.owner==ArchitectureOwner({91,12,4}));
        auto transformed=InstantiateArchitectureTransform(catalog,edit.model,edit.root,edit.z,edit.yaw,
            edit.scale,PropPrimitive::Authored,materials);
        assert(transformed.faces.size()==1&&transformed.architectureYaw==90);
        const auto v=transformed.faces[0].vertices[0];
        assert(std::abs(v.position.x-17.625)<1e-10&&std::abs(v.position.y-21.25)<1e-10&&v.height==.375);
        assert(ArchitecturePickDistance(edit,catalog[0],{17.125,18},Pi/2)<10);
        assert(ArchitecturePickDistance(edit,catalog[0],{2,2},0)>100);
        // The authoring pin represents an absolute world position in every
        // viewport, and footprint rotation matches the model instantiator.
        for(double zoom:{1.,4.,32.})for(int width:{320,960}) {
            auto map=MakeArchitectureMapView({20.25,24.5},width,400,112,112,zoom);
            const auto back=map.World(map.Screen(edit.root));
            assert(std::abs(back.x-edit.root.x)<1e-10&&std::abs(back.y-edit.root.y)<1e-10);
        }
        const auto corners=ArchitectureFootprintCorners(edit,catalog[0]);
        for(auto corner:corners)assert(ArchitecturePointInFootprint(edit,catalog[0],corner,1e-8));
        assert(ArchitecturePointInFootprint(edit,catalog[0],{17.125,25.15}));
        assert(!ArchitecturePointInFootprint(edit,catalog[0],{18.125,23.25}));
        assert(std::abs(ArchitectureRotate(359.95,.1)-.05)<1e-9);
        assert(std::abs(ArchitectureRotate(.05,-.1)-359.95)<1e-9);
        const auto clamped=ClampArchitecturePoint({-5,200},112,112);
        assert(clamped.x==0&&clamped.y<112&&clamped.y>111);
        assert(ArchitectureRotationSteps.back()==.1&&ArchitecturePositionSteps.back()==.005);
        Vec2 freeCamera{10.5,10.5};
        // A hypothetical native solid occupies [11,12); no collision grid is
        // consulted by this authoring step and the native player stays put.
        const Vec2 nativePlayer=freeCamera;
        for(int i=0;i<10;++i)freeCamera=ArchitectureFreeCameraStep(freeCamera,{1,0},112,112);
        assert(freeCamera.x>12&&freeCamera.y==10.5&&nativePlayer.x==10.5);
        freeCamera=ArchitectureFreeCameraStep({111.9,10},{1,0},112,112);
        assert(freeCamera.x<112&&freeCamera.x>111.9);
        assert(ArchitectureEditsJson({edit}).find("\"scene\":\"generated\"")!=std::string::npos);
        auto local=edit;local.owner=0;local.root={5.125,6.875};
        assert(ArchitectureEditsJson({local},true).find("\"scene\":\"blank\"")!=std::string::npos);
        std::stringstream blankSaved;
        WriteArchitectureEdits(blankSaved,{local});
        std::vector<ArchitectureEdit> blankLoaded;
        assert(ReadArchitectureEdits(blankSaved,blankLoaded,catalog.size(),100,100));
        assert(blankLoaded.size()==1&&blankLoaded[0].owner==0&&blankLoaded[0].root.x==5.125);
        std::stringstream saved;
        WriteArchitectureEdits(saved,{edit});
        std::vector<ArchitectureEdit> loaded;
        assert(ReadArchitectureEdits(saved,loaded,catalog.size(),100,100));
        assert(loaded.size()==1&&loaded[0].owner==edit.owner&&loaded[0].root.x==edit.root.x
            &&loaded[0].scale==edit.scale&&loaded[0].yaw==edit.yaw);
        assert(ArchitectureEditsJson(loaded).find("\"position\":[17.125,23.25,0.375]")!=std::string::npos);
        // Migration and persisted hidden auto instance, no ownerless hide.
        assert(ArchitectureEditVisible(edit,false)&&!ArchitectureEditVisible(edit,true));
        assert(ArchitectureEditVisible(local,true));
        auto hidden=edit;hidden.hidden=true;
        assert(ArchitectureEditValid(hidden,catalog.size(),100,100));
        assert(!ArchitectureEditVisible(hidden,false)&&!ArchitectureEditVisible(hidden,true));
        std::stringstream hiddenSaved;WriteArchitectureEdits(hiddenSaved,{hidden});
        std::vector<ArchitectureEdit> hiddenLoaded;
        assert(ReadArchitectureEdits(hiddenSaved,hiddenLoaded,catalog.size(),100,100));
        assert(hiddenLoaded.size()==1&&hiddenLoaded[0].hidden&&hiddenLoaded[0].owner==edit.owner);
        assert(ArchitectureEditsJson(hiddenLoaded).find("\"hidden\":true")!=std::string::npos);
        hiddenLoaded[0].hidden=false;
        assert(ArchitectureEditVisible(hiddenLoaded[0],false));
        hidden.owner=0;assert(!ArchitectureEditValid(hidden,catalog.size(),100,100));
        std::stringstream legacy("ARCEDIT1 1\n1 123 0 17.125 23.25 .375 90 2 .5 1.25\n");
        assert(ReadArchitectureEdits(legacy,hiddenLoaded,catalog.size(),100,100));
        assert(hiddenLoaded.size()==1&&!hiddenLoaded[0].hidden&&hiddenLoaded[0].owner==123);
        std::stringstream invalidHidden("ARCEDIT2 1\n1 123 0 17 23 0 90 1 1 1 7\n");
        assert(!ReadArchitectureEdits(invalidHidden,hiddenLoaded,catalog.size(),100,100));
        // A map deletion survives reload of independent native/transform saves.
        std::vector<ArchitectureDeletion> deleted;
        assert(AddArchitectureDeletion(deleted,edit.owner,{91,4,12},100));
        assert(deleted.size()==1&&ArchitectureOriginDeleted(deleted,edit.owner));
        assert(AddArchitectureDeletion(deleted,edit.owner,{12,91,4},100)&&deleted.size()==1);
        assert(!ArchitectureOriginDeleted(deleted,0));
        assert(!AddArchitectureDeletion(deleted,edit.owner,{12,4,4,91},100));
        assert(!AddArchitectureDeletion(deleted,edit.owner,{12,4,100},100));
        assert(!AddArchitectureDeletion(deleted,0,{4},100));
        std::stringstream deletionFile;
        WriteArchitectureDeletions(deletionFile,deleted);
        std::vector<ArchitectureDeletion> reloaded;
        assert(ReadArchitectureDeletions(deletionFile,reloaded,100));
        assert(reloaded.size()==1&&reloaded[0].owner==edit.owner&&reloaded[0].cells==deleted[0].cells);
        const auto reserved=ArchitectureDeletionMask(reloaded,100);
        assert(reserved[4]&&reserved[12]&&reserved[91]&&std::count(reserved.begin(),reserved.end(),1)==3);
        std::vector<PropOwnershipCell> source(100);
        for(size_t cell:{4,12,91,55})source[cell]={true,true,false,false,0,0};
        for(size_t i=0;i<source.size();++i)if(reserved[i]){source[i].contributes=false;source[i].semantic=0;}
        auto surviving=FindPropOwnership(source,10,10);
        assert(surviving.size()==1&&surviving[0].cells==std::vector<size_t>{55});
        std::stringstream invalidDeletion("ARCDELETE1 1\n123 1 101\n");
        assert(!ReadArchitectureDeletions(invalidDeletion,reloaded,100)&&reloaded.size()==1);
        std::stringstream duplicateDeletion;WriteArchitectureDeletions(duplicateDeletion,{deleted[0],deleted[0]});
        assert(!ReadArchitectureDeletions(duplicateDeletion,reloaded,100)&&reloaded.size()==1);
        auto replacement=edit;replacement.owner=0;replacement.id=2;
        assert(ArchitectureEditValid(replacement,catalog.size(),100,100));
        assert(InstantiateArchitectureTransform(catalog,replacement.model,replacement.root,replacement.z,
            replacement.yaw,replacement.scale,PropPrimitive::Authored,materials).faces.size()==1);
        const auto deletedJson=ArchitectureEditsJson({edit,replacement},false,reloaded);
        assert(deletedJson.find("\"id\":1")==std::string::npos&&deletedJson.find("\"id\":2")!=std::string::npos);
        assert(deletedJson.find("\"source_cells\":3")!=std::string::npos);
        assert(ArchitectureEditsJson({replacement},true,reloaded).find("\"deleted_origins\":[]")!=std::string::npos);
        assert(catalog.size()==1&&ArchitectureBrowse(catalog,0,ArchitectureCategory::Buildings,1)==0);
        auto tagged=catalog;
        tagged.push_back(tagged.front());tagged.back().kind=ArchitectureKind::Hall;
        tagged.push_back(tagged.front());tagged.back().kind=ArchitectureKind::Wall;
        tagged.push_back(tagged.front());
        assert(ArchitectureBrowse(tagged,0,ArchitectureCategory::Buildings,1)==3);
        assert(ArchitectureBrowse(tagged,3,ArchitectureCategory::Buildings,1)==0);
        assert(ArchitectureBrowse(tagged,0,ArchitectureCategory::Buildings,-1)==3);
        assert(ArchitectureBrowse(tagged,3,ArchitectureCategory::Halls,1)==1);
        assert(ArchitectureBrowse(tagged,1,ArchitectureCategory::Walls,1)==2);
        assert(ArchitectureBrowse(tagged,1,ArchitectureCategory::All,1)==2);
        assert(ArchitectureCategoryMatches(ArchitectureCategory::All,ArchitectureKind::Hall));
        assert(!ArchitectureCategoryMatches(ArchitectureCategory::Walls,ArchitectureKind::Hall));

        std::stringstream duplicate;
        WriteArchitectureEdits(duplicate,{edit,edit});
        assert(!ReadArchitectureEdits(duplicate,loaded,catalog.size(),100,100));
        std::stringstream corrupt("ARCEDIT1 65");
        assert(!ReadArchitectureEdits(corrupt,loaded,catalog.size(),100,100));
        edit.scale[0]=0;
        assert(!ArchitectureEditValid(edit,catalog.size(),100,100));
        std::vector<PropOwnershipCell> grid(100);
        for(int x=2;x<6;++x)for(int y=3;y<6;++y)grid[x*10+y]={true,true,false,true,0,0};
        auto comps=FindPropOwnership(grid,10,10);
        assert(comps.size()==1);
        const auto footprint=FindArchitectureFootprint(comps[0],grid,10,10);
        assert(footprint.valid&&footprint.kind==ArchitectureKind::Building&&footprint.width==4&&footprint.depth==3);
        std::vector<uint8_t> alreadyClaimed(grid.size());alreadyClaimed[3*10+4]=1;
        assert(!FindArchitectureFootprint(comps[0],grid,10,10,&alreadyClaimed).valid);
        grid[3*10+4].special=true;
        assert(!FindArchitectureFootprint(FindPropOwnership(grid,10,10)[0],grid,10,10).valid);
        // Clay is deliberately not distributed. Synthetic catalog exercises
        // above retain coverage without depending on retired bundled assets.
        std::ifstream pack("android-project/app/src/main/static-assets/architecture/local-models.arc",std::ios::binary);
        assert(!pack && "Retired architecture must not ship");
        std::puts("ARC1 bounds and validation, shared indexed material, same-scene ownership and protected-cell fallback.");
    }
}

FP_SCENE_NOINLINE static void TestNativeMaterials(const PropSourceImage &materialSource)
{
    {
        const std::array<uint8_t,4> opaqueBlack{{0,0,0,0}},allWritten{{1,1,1,1}},emptyMask{};
        auto black=ComposePropSource({{0,0,2,2,opaqueBlack.data(),allWritten.data(),2}});
        assert(black.Valid()&&black.coverage[0]&&black.pixels[0]==0);
        assert(!ComposePropSource({{0,0,2,2,opaqueBlack.data(),emptyMask.data(),2}}).Valid());
        PropMaterialAtlas atlas{8,8,std::vector<uint8_t>(64)};
        assert(PaintPropRegion(atlas,{0,0,8,8},black,{0,0,2,2},33));
        assert(std::all_of(atlas.pixels.begin(),atlas.pixels.end(),[](auto p){return p==33;}));
        // Existing shared material packing keeps every indexed byte and
        // reuses the same resident ID; no separate renderer path.
        LayoutRecipe r{};r.shape=LayoutShape::Rock;r.rx=r.ry=.4;r.height=.8;r.palette=r.foliage=68;
        auto mesh=GenerateLayoutVolume(r,{1,1},99);
        assert(mesh.MaterialForFace(mesh.faces.front(),3).width==8);
        VerifyGeneratedMaterial(mesh,materialSource);
        auto scene=std::make_unique<SceneFrame>();
        scene->lighting.resize(1);scene->materialGeneration=1;
        for(auto &face:mesh.faces)
            scene->AddTriangle({face.vertices,mesh.MaterialForFace(face,0)});
        assert(scene->materials.Images().size()==1&&scene->triangles.size()==mesh.faces.size());
        ResidentWorldMaterials resident;WorldMaterialData packed;
        packed.Init(*scene,&resident);
        const auto id=packed.Add(*scene,scene->triangles.front().image);
        packed.FinishResident();
        for(int y=0;y<mesh.material.height;++y)for(int x=0;x<mesh.material.width;++x)
            assert(packed.Texel(id,x,y)==mesh.material.pixels[size_t(y)*mesh.material.width+x]);
        assert(packed.Add(*scene,scene->triangles.front().image)==id&&resident.records.size()==1);
        std::puts("Native material: compositing, opaque zero, transparent masks, source palette, UV, full packed resident byte equality.");
    }
}

FP_SCENE_NOINLINE static void TestIdentityCompatibility(const PropSourceImage &materialSource)
{
    {
        // Use the entire real compatibility ID dictionary, placed on an
        // independently authored test grid (no source map or stencil offsets).
        unsigned families=0,built=0,tokens=0;
        for(unsigned family=1;family<=57;++family) {
            std::vector<PropOwnershipCell> cells(36);
            auto at=[&](int x,int y)->PropOwnershipCell&{return cells[size_t(x)*6+y];};
            unsigned n=0;
            for(const auto &tag:PropIdentities) if(tag.family==family) {
                auto &cell=at(2+int(n/2),2+int(n%2));
                cell.semantic=tag.family;cell.token=tag.token;
                cell.solid=tag.upright;
                assert(tag.count>=1&&tag.count<=4);
                assert(FindPropIdentity(tag.token)==&tag);
                ++n;++tokens;
            }
            assert(n>0&&n<=4);++families;
            at(1,2).contributes=true;at(1,2).structural=true; // unrelated context
            auto typed=FindPropOwnership(cells,6,6,true);
            assert(typed.size()==1&&typed.front().cells.size()==n);
            IdentityReason why;
            auto mesh=GenerateIdentifiedProp(typed.front(),cells,6,68,why);
            assert(why==IdentityReason::Accepted&&mesh.kind!=PropPrimitive::Native);
            assert(!mesh.faces.empty()&&mesh.faces.size()<=448&&mesh.radius<=1.8);
            VerifyGeneratedMaterial(mesh,materialSource);
            ++built;
            at(2,2).special=true;
            typed=FindPropOwnership(cells,6,6,true);
            assert(GenerateIdentifiedProp(typed.front(),cells,6,68,why).kind==PropPrimitive::Native&&why==IdentityReason::Protected);
            at(2,2).special=false;at(2,2).structural=true;
            typed=FindPropOwnership(cells,6,6,true);
            assert(GenerateIdentifiedProp(typed.front(),cells,6,68,why).kind==PropPrimitive::Native&&why==IdentityReason::Protected);
            at(2,2).structural=false;
            if(n>1) {
                auto &last=at(2+int((n-1)/2),2+int((n-1)%2));
                const auto original=last;
                last.token=at(2,2).token;
                typed=FindPropOwnership(cells,6,6,true);
                assert(GenerateIdentifiedProp(typed.front(),cells,6,68,why).kind==PropPrimitive::Native&&why==IdentityReason::Incomplete);
                last=original;last.semantic=0;
                typed=FindPropOwnership(cells,6,6,true);
                assert(GenerateIdentifiedProp(typed.front(),cells,6,68,why).kind==PropPrimitive::Native&&why==IdentityReason::Incomplete);
            }
        }
        assert(families==57&&built==57&&tokens==163&&!FindPropIdentity(0));
        std::printf("Identity compatibility: %u/%u families, %u actual token IDs mapped via the generic mesh path\n",built,families,tokens);
    }
}

FP_SCENE_NOINLINE static void TestIdentityPartition()
{
    {
        std::vector<PropOwnershipCell> grid(36);
        auto set=[&](int x,int y,unsigned token) {
            const auto *tag=FindPropIdentity(token);assert(tag);
            grid[size_t(x)*6+y]={true,true,false,false,tag->family,token};
        };
        // Unique adjacent two-token instances, and an ambiguous checkerboard.
        set(2,1,219);set(2,2,220);set(2,3,219);set(2,4,220);
        auto comp=FindPropOwnership(grid,6,6,true);
        assert(comp.size()==1);
        auto split=PartitionPropIdentity(comp.front(),grid,6);
        assert(split.size()==2);
        for(const auto &g:split) {
            IdentityReason why;
            assert(GenerateIdentifiedProp(g,grid,6,68,why).kind==PropPrimitive::Rock);
        }
        grid.assign(36,{});
        set(2,2,219);set(2,3,220);set(3,2,220);set(3,3,219);
        comp=FindPropOwnership(grid,6,6,true);
        assert(comp.size()==1&&PartitionPropIdentity(comp.front(),grid,6).empty());
        grid.assign(36,{});
        set(0,5,221);set(1,5,221);set(2,5,221);
        comp=FindPropOwnership(grid,6,6,true);
        assert(comp.size()==1&&PartitionPropIdentity(comp.front(),grid,6).size()==3);
        grid[5].special=true;
        comp=FindPropOwnership(grid,6,6,true);
        assert(PartitionPropIdentity(comp.front(),grid,6).empty());
        grid.assign(36,{});
        set(2,2,219);
        comp=FindPropOwnership(grid,6,6,true);
        IdentityReason why;
        assert(GenerateIdentifiedProp(comp.front(),grid,6,68,why).kind==PropPrimitive::Native);
        assert(GenerateIdentifiedProp(comp.front(),grid,6,68,why,true).kind==PropPrimitive::Rock);
        grid[2*6+2].contributes=false;grid[2*6+2].solid=false;
        comp=FindPropOwnership(grid,6,6,true);
        assert(GenerateIdentifiedProp(comp.front(),grid,6,68,why,true).kind==PropPrimitive::Native);
        grid.assign(36,{});
        set(2,2,223);set(2,3,223);
        comp=FindPropOwnership(grid,6,6,true);
        assert(GenerateIdentifiedProp(comp.front(),grid,6,68,why,true).kind==PropPrimitive::Native);
        std::puts("Identity partition: adjacent exact instances recovered; ambiguous/protected groups retained.");
    }
}

FP_SCENE_NOINLINE static void TestVegetation(const PropSourceImage &materialSource)
{
    {
        // Original test grid, not a native layout. Six technical anchor
        // families and independent adjacent support tokens.
        constexpr unsigned anchors[]={127,155,211,357,167,179};
        constexpr unsigned supports[]={123,131,187,313,163,183};
        for(unsigned f=0;f<6;++f) {
            std::vector<VegetationCell> grid(64);
            grid[3*8+3]={anchors[f],VegetationSpecial(anchors[f]),false,false};
            grid[4*8+3]={supports[f],VegetationSpecial(supports[f]),true,false};
            auto v=IdentifyVegetation(grid,8,8);
            assert(v.groups.size()==1&&v.groups.front().family==(1U<<f));
            assert(v.groups.front().grounded&&v.groups.front().cells.size()==2);
            auto mesh=GenerateVegetationVolume(v.groups.front(),68,90);
            assert(mesh.kind==PropPrimitive::Tree&&!mesh.faces.empty()&&mesh.faces.size()<=448&&mesh.radius<=1.8);
            VerifyGeneratedMaterial(mesh,materialSource);
            const bool leafy=f==1||f==2||f==3;
            assert(std::any_of(mesh.faces.begin(),mesh.faces.end(),[](auto &face){return face.foliage;})==leafy);
            grid[4*8+3].protectedCell=true;
            v=IdentifyVegetation(grid,8,8);
            assert(v.groups.size()==1&&!v.groups.front().grounded&&v.unowned==1);
            grid[3*8+3].special=99;
            assert(IdentifyVegetation(grid,8,8).groups.empty());
        }
        // Shared compatible token is equidistant, never double claimed.
        std::vector<VegetationCell> grid(64);
        grid[2*8+2]={167,0,true,false};
        grid[2*8+3]={171,0,false,false};
        grid[2*8+4]={179,0,true,false};
        grid[3*8+2]={163,0,true,false};
        grid[3*8+4]={183,0,true,false};
        auto v=IdentifyVegetation(grid,8,8);
        assert(v.groups.size()==2&&v.ambiguous==1&&v.unowned==0);
        for(const auto &g:v.groups)assert(g.grounded&&g.cells.size()==2);
        grid.assign(64,{});
        grid[2*8+2]={128,6,false,false};
        grid[3*8+2]={123,0,true,false};
        v=IdentifyVegetation(grid,8,8);
        assert(v.orphanRecovered==1&&v.groups.size()==1&&v.groups.front().grounded);
        grid[3*8+3]={123,0,true,false};
        assert(IdentifyVegetation(grid,8,8).groups.empty());
        grid.assign(64,{});
        grid[2*8+2]={167,0,true,false};
        grid[2*8+3]={163,0,false,false};
        grid[2*8+5]={164,0,true,false};
        v=IdentifyVegetation(grid,8,8);
        assert(v.groups.size()==1&&v.groups.front().cells.size()==3&&v.attached==1&&v.unowned==0);
        assert(v.groups.front().root.x==2.5&&v.groups.front().root.y==2.5);
        grid[2*8+5]={163,0,true,false}; // duplicate token cannot be attached
        v=IdentifyVegetation(grid,8,8);
        assert(v.attached==0&&v.unowned==1&&v.groups.size()==1);
        grid.assign(64,{});
        grid[2*8+2]={163,0,true,false};
        grid[2*8+3]={164,0,false,false};
        grid[2*8+4]={165,0,false,false};
        v=IdentifyVegetation(grid,8,8);
        assert(v.fragmentGroups==1&&v.groups.size()==1&&v.groups.front().grounded);
        grid[2*8+2].protectedCell=true;
        v=IdentifyVegetation(grid,8,8);
        assert(v.groups.empty()&&v.unownedProtected==1);
        std::puts("Vegetation: 6/6 input families, exact special flags, independent roots and ambiguity protection.");
    }
}

FP_SCENE_NOINLINE static void TestAutomaticMapping()
{
    {
        // Original synthetic scene: independently owned obstacles with
        // varying dimensions. Compare the same inputs before/after mapping.
        struct Sample { int w,h;unsigned mask;AutoPropLine line;PropPrimitive expected;bool protectedOwner;bool artAnchor=false; };
        const std::array<Sample,13> samples{{
            {32,24,1,{},PropPrimitive::Rock,false}, // legacy
            {10,10,1,{},PropPrimitive::Rock,false}, // small rooted proxy
            {16,16,1,{},PropPrimitive::Rock,false},
            {10,40,1,{},PropPrimitive::Post,false},
            {48,86,1,{},PropPrimitive::Block,false},
            {126,60,5,{},PropPrimitive::Linear,false},
            {120,45,0,{3,true},PropPrimitive::Linear,false},
            {120,45,0,{3,false},PropPrimitive::Linear,false},
            {10,10,1,{},PropPrimitive::Native,true},
            {10,10,0,{},PropPrimitive::Native,false}, // no proven anchor
            {10,10,0,{},PropPrimitive::Rock,false,true}, // actual visual anchor
            {10,40,0,{},PropPrimitive::Post,false,true},
            {48,86,15,{},PropPrimitive::Block,false} // whole bounded multi-solid owner
        }};
        unsigned before=0,after=0,additional=0;
        for(const auto &s:samples) {
            std::vector<uint8_t> pixels(size_t(s.w)*s.h,68);
            PropCandidate c{pixels.data(),s.w,s.h,s.mask,false,s.protectedOwner,true,0,s.artAnchor};
            const auto prior=GeneratePropVolume(c,{3.5,3.5},42);
            PropVolume volume=prior;
            if(prior.kind!=PropPrimitive::Native)++before;
            else {
                AutoPropReason reason;
                volume=GenerateAutoProp(c,s.line,{3.5,3.5},42,reason);
                if(volume.kind!=PropPrimitive::Native) {++additional;assert(reason==AutoPropReason::Accepted);}
            }
            assert(volume.kind==s.expected);
            if(volume.kind!=PropPrimitive::Native) {
                ++after;
                assert(volume.faces.size()<=448&&volume.radius>0&&volume.radius<=1.8);
                for(const auto &patch:volume.patches)for(auto px:patch)assert(px==68);
            }
        }
        assert(before==1&&after==11&&additional==10);
        std::printf("Synthetic automatic mapping: %u/%zu -> %u/%zu (+%u), protected/unknown remain native\n",before,samples.size(),after,samples.size(),additional);
        std::vector<uint8_t> tiny(10*10,68);
        PropCandidate c{tiny.data(),10,10,1,false,false,true,0};
        AutoPropReason reason;
        auto native=[&](PropCandidate a){
            return GenerateAutoProp(a,{},{0,0},42,reason).kind==PropPrimitive::Native;
        };
        auto unanchored=c;unanchored.solidMask=0;
        assert(native(unanchored)&&reason==AutoPropReason::Owner);
        auto visual=unanchored;visual.artAnchor=true;
        assert(!native(visual)&&reason==AutoPropReason::Accepted);
        visual.town=false;
        assert(native(visual)&&reason==AutoPropReason::Owner);
        auto special=c;special.dynamicOrSpecial=true;
        assert(native(special)&&reason==AutoPropReason::Owner);
        auto structure=c;structure.adjacentSolid=true;
        assert(native(structure)&&reason==AutoPropReason::Owner);
        auto floating=c;floating.elevation=1.;
        assert(native(floating)&&reason==AutoPropReason::Ground);
        auto strip=c;strip.height=3;
        assert(native(strip)&&reason==AutoPropReason::Bounds);
        std::fill(tiny.begin(),tiny.end(),1);
        assert(native(c)&&reason==AutoPropReason::Material);
        std::fill(tiny.begin(),tiny.end(),0);
        tiny[0]=68;
        assert(native(c)&&reason==AutoPropReason::Sparse);
        std::vector<PropOwnershipCell> grid(7*7);
        auto at=[&](int x,int y)->PropOwnershipCell&{return grid[size_t(x)*7+y];};
        at(2,3)={true,true,false,false};at(3,3)={true,true,false,false};at(4,3)={true,true,false,false};
        auto comps=FindPropOwnership(grid,7,7);
        assert(comps.size()==1&&EvaluatePropOwnership(comps[0],true)==PropOwnershipGate::Oversized);
        const auto line=FindAutoPropLine(comps[0],grid,7);
        assert(line.length==3&&line.alongX);
        // Artless SOL/special neighbors own none of the complete line.
        // They must not block a mesh or become part of the claimed component.
        std::vector<uint8_t> lineArt(120*45,68);
        PropCandidate lineCandidate{lineArt.data(),120,45,0,false,false,true,0};
        auto checkLine=[&] {
            auto components=FindPropOwnership(grid,7,7);
            assert(components.size()==1&&components[0].cells.size()==3);
            const auto route=FindAutoPropLine(components[0],grid,7);
            assert(route.length==3);
            auto mesh=GenerateAutoProp(lineCandidate,route,{3.5,3.5},42,reason);
            assert(mesh.kind==PropPrimitive::Linear&&reason==AutoPropReason::Accepted);
        };
        at(1,3).special=true;checkLine();
        at(1,3).special=false;at(1,3).solid=true;checkLine();
        at(1,3).structural=true;
        comps=FindPropOwnership(grid,7,7);
        assert(EvaluatePropOwnership(comps[0],true)==PropOwnershipGate::Structural);
        assert(!FindAutoPropLine(comps[0],grid,7).length);
        at(1,3).structural=false;at(1,3).solid=false;at(4,3).solid=false;
        comps=FindPropOwnership(grid,7,7);
        assert(!FindAutoPropLine(comps[0],grid,7).length);
        at(4,3).solid=true;at(4,4)={true,true,false,false};
        comps=FindPropOwnership(grid,7,7);
        assert(!FindAutoPropLine(comps[0],grid,7).length);
        // Bounded owner remains independent beside an unrelated collision
        // neighbor; only its own contributor is eligible for suppression.
        grid.assign(49,{});
        at(3,3)={true,false,false,false};at(3,4)={false,true,false,false};
        comps=FindPropOwnership(grid,7,7);
        assert(comps.size()==1&&comps[0].cells.size()==1&&comps[0].ArtAnchor());
        assert(EvaluatePropOwnership(comps[0],true)==PropOwnershipGate::Eligible);
        std::fill(tiny.begin(),tiny.end(),68);
        PropCandidate anchored{tiny.data(),10,10,comps[0].solidMask,comps[0].structural,comps[0].special,true,0,comps[0].ArtAnchor()};
        assert(GenerateAutoProp(anchored,{},{3.5,3.5},42,reason).kind==PropPrimitive::Rock);
        at(3,3).special=true;
        comps=FindPropOwnership(grid,7,7);
        assert(EvaluatePropOwnership(comps[0],true)==PropOwnershipGate::Special);
    }
}

FP_SCENE_NOINLINE static void TestLayoutRecipes()
{
    {
        // Original synthetic catalog: exact owner + non-owning floor witness,
        // edge clipping, semantic scope, special/structural and overlap veto.
        std::vector<LayoutRecipe> recipes;
        const std::string example="FP_LAYOUTS 1 layout 77 9 rock .3 .2 .4 70 71 3 0 0 9001 1 1 0 9002 1 0 1 9003 0";
        assert(ParseLayoutCatalog(example,recipes)&&recipes.size()==1);
        std::vector<LayoutSceneCell> cells(25);
        auto at=[&](int x,int y)->LayoutSceneCell & {return cells[size_t(x)*5+y];};
        at(1,1)={9001,true,false,false};at(2,1)={9002,true,false,false};at(1,2)={9003,false,false,false};
        at(4,4)={9001,true,false,false};
        auto matches=MatchLayoutCatalog(recipes,cells,5,5,77,9);
        assert(matches.size()==1&&matches[0].owned.size()==2&&matches[0].x==1&&matches[0].y==1);
        assert(MatchLayoutCatalog(recipes,cells,5,5,77,8).empty());
        auto mesh=GenerateLayoutVolume(recipes[0],{1.5,1.5},42);
        assert(mesh.kind==PropPrimitive::Authored&&!mesh.faces.empty()&&mesh.patches[0][0]==70);
        at(1,2).special=true;
        assert(MatchLayoutCatalog(recipes,cells,5,5,77,9).empty());
        at(1,2).special=false;at(0,1).structural=true;
        assert(MatchLayoutCatalog(recipes,cells,5,5,77,9).empty());
        at(0,1).structural=false;at(2,1).art=false;
        assert(MatchLayoutCatalog(recipes,cells,5,5,77,9).empty());
        at(2,1).art=true;
        auto duplicates=recipes;duplicates.push_back(recipes[0]);
        assert(MatchLayoutCatalog(duplicates,cells,5,5,77,9).empty());
        assert(!ParseLayoutCatalog(example+" broken",recipes)&&recipes.size()==1);
        assert(!ParseLayoutCatalog("FP_LAYOUTS 1 layout 77 9 rock .3 .2 .4 70 71 2 0 0 9001 1 0 0 9001 1",recipes));
        const std::array<std::string,11> kinds{{"tree","rock","linear","post","block","box","ring","gable","hip","relief","ellipsoid"}};
        for(const auto &kind:kinds) {
            const auto cfg="FP_LAYOUTS 1 layout 77 9 "+kind+" .3 .2 .6 70 71 1 0 0 9001 1"+(kind=="relief"?" 2 2 1111":"");
            assert(ParseLayoutCatalog(cfg,recipes));
            auto v=GenerateLayoutVolume(recipes[0],{0,0},123);
            assert(v.kind==PropPrimitive::Authored&&!v.faces.empty()&&v.faces.size()<=448&&v.radius<=1.8);
        }
    }
}

FP_SCENE_NOINLINE static void TestGenericPropVolumes()
{
    {
    // Stage-2 generic generators: classify only an isolated rooted or
    // compact native group, preserve native fallback and sampled indexes.
    std::array<uint8_t,64*96> treePixels{};
    for(int y=0;y<96;++y)for(int x=0;x<64;++x) {
        if((y>=8&&y<55&&x>=8&&x<56&&((x+y)%5)!=0)
            ||(y>=35&&x>=28&&x<36))
            treePixels[y*64+x]=uint8_t(36+(x+y)%8);
    }
    const PropCandidate tree{treePixels.data(),64,96,1,false,false,true,0};
    PropShapeReason shapeReason=PropShapeReason::UnsupportedProfile;
    assert(PlanProceduralProp(tree,&shapeReason).kind==PropPrimitive::Tree);
    assert(shapeReason==PropShapeReason::Accepted);
    auto invalidBounds=tree; invalidBounds.width=1;
    assert(PlanProceduralProp(invalidBounds,&shapeReason).kind==PropPrimitive::Native && shapeReason==PropShapeReason::InputOrBounds);
    auto invalidGround=tree; invalidGround.elevation=2;
    assert(PlanProceduralProp(invalidGround,&shapeReason).kind==PropPrimitive::Native && shapeReason==PropShapeReason::Grounding);
    auto invalidOwner=tree; invalidOwner.dynamicOrSpecial=true;
    assert(PlanProceduralProp(invalidOwner,&shapeReason).kind==PropPrimitive::Native && shapeReason==PropShapeReason::Ownership);
    std::array<uint8_t,64*96> blank{};
    auto sparse=tree; sparse.pixels=blank.data();
    assert(PlanProceduralProp(sparse,&shapeReason).kind==PropPrimitive::Native && shapeReason==PropShapeReason::SparseOrUngrounded);
    auto unsupported=tree; unsupported.town=false;
    assert(PlanProceduralProp(unsupported,&shapeReason).kind==PropPrimitive::Native && shapeReason==PropShapeReason::UnsupportedProfile);
    // Ownership is independent of the old even-aligned 2x2 groups. A pair
    // spanning x=1 and x=2 is one component; artless collision flags neither
    // join it nor veto it. Structural neighbors and special owners still do.
    std::vector<PropOwnershipCell> grid(6*6);
    auto cell=[&](int x,int y)->PropOwnershipCell & {return grid[size_t(x)*6+y];};
    cell(1,2)={true,true,false,false};
    cell(2,2)={true,true,false,false};
    cell(0,2)={false,true,false,false};
    cell(4,4)={true,false,false,false};
    auto components=FindPropOwnership(grid,6,6);
    assert(components.size()==2);
    const auto &pair=components[0];
    assert(pair.Bounded() && pair.cells.size()==2 && pair.minX==1 && pair.maxX==2 && pair.solidMask==5 && !pair.structural);
    assert(components[1].ArtAnchor() && components[1].Bounded());
    assert(EvaluatePropOwnership(pair,true)==PropOwnershipGate::Eligible);
    assert(EvaluatePropOwnership(components[1],true)==PropOwnershipGate::Eligible);
    assert(EvaluatePropOwnership(components[1],false)==PropOwnershipGate::NoAnchor);
    // Identical root-relative elevation regardless of block parity.
    assert(PropAnchorElevation({1.5,2.5},1,2,223)==PropAnchorElevation({2.5,2.5},2,2,223));
    assert(PropAnchorElevation({2.5,2.5},1,2,239)==PropAnchorElevation({1.5,2.5},1,2,223));
    cell(0,2).structural=true;
    assert(EvaluatePropOwnership(FindPropOwnership(grid,6,6)[0],true)==PropOwnershipGate::Structural);
    cell(0,2).structural=false;cell(2,2).special=true;
    assert(EvaluatePropOwnership(FindPropOwnership(grid,6,6)[0],true)==PropOwnershipGate::Special);
    cell(2,2).special=false;cell(3,2)={true,false,false,false};
    components=FindPropOwnership(grid,6,6);
    assert(components.size()==2 && components[0].cells.size()==3 && !components[0].Bounded());
    assert(EvaluatePropOwnership(components[0],true)==PropOwnershipGate::Oversized);
    assert(FindPropOwnership(grid,5,6).empty());
    // A single art-only tree may be visual scenery even with no SOL flag.
    // No collision is created; structural, special and dungeon cases stay native.
    const PropCandidate visualTree{treePixels.data(),64,96,0,false,false,true,0,true};
    assert(PlanProceduralProp(visualTree).kind==PropPrimitive::Tree);
    assert(GeneratePropVolume(visualTree,{4.5,4.5},42).kind==PropPrimitive::Tree);
    for(auto invalid:{PropCandidate{treePixels.data(),64,96,0,true,false,true,0,true},
        PropCandidate{treePixels.data(),64,96,0,false,true,true,0,true},
        PropCandidate{treePixels.data(),64,96,0,false,false,false,0,true}})
        assert(PlanProceduralProp(invalid).kind==PropPrimitive::Native);
    const auto tm=GeneratePropVolume(tree,{8.5,9.5},42);
    const auto tm2=GeneratePropVolume(tree,{8.5,9.5},42);
    assert(tm.kind==PropPrimitive::Tree&&!tm.faces.empty()&&tm.faces.size()<=448&&tm.faces.size()==tm2.faces.size());
    assert(tm.radius>0&&tm.radius<1.8&&tm.Visible({2,0,0},1,30));
    assert(!tm.Visible({2,10,0},1,30)&&!tm.Visible({-10,0,0},1,30));
    for(size_t i=0;i<tm.faces.size();++i) {
        const auto &f=tm.faces[i], &g=tm2.faces[i];
        for(size_t j=0;j<3;++j) {
            assert(f.vertices[j].position.x==g.vertices[j].position.x&&f.vertices[j].position.y==g.vertices[j].position.y);
            assert(f.vertices[j].height==g.vertices[j].height);
            assert(std::isfinite(f.vertices[j].u)&&std::isfinite(f.vertices[j].v));
        }
    }
    for(const auto &patch:tm.patches)for(auto px:patch)assert(px>=36&&px<=43);
    for(auto invalid:{PropCandidate{treePixels.data(),64,96,1,true,false,true,0},
        PropCandidate{treePixels.data(),64,96,1,false,true,true,0},
        PropCandidate{treePixels.data(),64,96,0,false,false,true,0},
        PropCandidate{treePixels.data(),64,96,15,false,false,true,0},
        PropCandidate{treePixels.data(),64,96,1,false,false,true,2.0},
        PropCandidate{treePixels.data(),64,96,1,false,false,false,0}}) {
        assert(PlanProceduralProp(invalid).kind==PropPrimitive::Native);
        assert(GeneratePropVolume(invalid,{8.5,9.5},42).faces.empty());
    }
    std::array<uint8_t,32*24> rockPixels{};
    for(int y=0;y<24;++y)for(int x=0;x<32;++x)
        if(x>=3&&x<29&&y>=1)rockPixels[y*32+x]=68+(x+y)%3;
    const PropCandidate rock{rockPixels.data(),32,24,1,false,false,false,0};
    const PropCandidate visualRock{rockPixels.data(),32,24,0,false,false,true,0,true};
    assert(PlanProceduralProp(visualRock).kind==PropPrimitive::Native);
    const auto rm=GeneratePropVolume(rock,{4.5,5.5},5);
    assert(PlanProceduralProp(rock).kind==PropPrimitive::Rock);
    assert(rm.kind==PropPrimitive::Rock&&rm.faces.size()==60&&rm.radius<=.5);
    std::array<uint8_t,80*24> linePixels{};
    for(int y=0;y<24;++y)for(int x=0;x<80;++x)
        if(x>=2&&x<78&&y>=1)linePixels[y*80+x]=70;
    const PropCandidate line{linePixels.data(),80,24,5,false,false,true,0};
    const auto lm=GeneratePropVolume(line,{4,5.5},6);
    assert(PlanProceduralProp(line).kind==PropPrimitive::Linear&&PlanProceduralProp(line).alongX);
    assert(lm.kind==PropPrimitive::Linear&&lm.faces.size()==12);
    // Additive original static post/block shapes, not an exact asset match.
    std::array<uint8_t,20*72> postPixels{};
    postPixels.fill(75);
    const PropCandidate post{postPixels.data(),20,72,1,false,false,true,0};
    assert(PlanProceduralProp(post).kind==PropPrimitive::Post);
    std::array<uint8_t,48*60> blockPixels{};
    blockPixels.fill(81);
    const PropCandidate block{blockPixels.data(),48,60,1,false,false,true,0};
    assert(PlanProceduralProp(block).kind==PropPrimitive::Block);
    const auto pm=GeneratePropVolume(post,{4.5,5.5},11);
    const auto bm=GeneratePropVolume(block,{4.5,5.5},12);
    assert(pm.kind==PropPrimitive::Post && bm.kind==PropPrimitive::Block);
    for(const auto *mesh:{&pm,&bm}) {
        assert(mesh->faces.size()==(mesh==&pm?64:28) && mesh->radius>0 && mesh->radius<.5);
        for(const auto &face:mesh->faces)for(const auto &v:face.vertices) {
            assert(v.height>=0 && v.height<=3.2);
            assert(std::isfinite(v.u) && std::isfinite(v.v));
        }
        // A closed manifold has exactly two incident triangle edges per shared edge.
        const auto same=[](const auto &a,const auto &b) {
            return a.position.x==b.position.x && a.position.y==b.position.y && a.height==b.height;
        };
        for(const auto &face:mesh->faces)for(size_t i=0;i<3;++i) {
            const auto &a=face.vertices[i],&b=face.vertices[(i+1)%3];
            unsigned incidence=0;
            for(const auto &other:mesh->faces)for(size_t j=0;j<3;++j) {
                const auto &c=other.vertices[j],&d=other.vertices[(j+1)%3];
                incidence += (same(a,c)&&same(b,d)) || (same(a,d)&&same(b,c));
            }
            assert(incidence==2);
        }
    }
    for(auto invalid:{post,block}) {
        invalid.dynamicOrSpecial=true;
        assert(GeneratePropVolume(invalid,{4.5,5.5},1).kind==PropPrimitive::Native);
        invalid.dynamicOrSpecial=false;invalid.adjacentSolid=true;
        assert(GeneratePropVolume(invalid,{4.5,5.5},1).kind==PropPrimitive::Native);
        invalid.adjacentSolid=false;invalid.solidMask=0;invalid.artAnchor=true;
        assert(GeneratePropVolume(invalid,{4.5,5.5},1).kind==PropPrimitive::Native);
    }
    auto cyclingPost=postPixels;cyclingPost.fill(1);
    auto noMaterial=post;noMaterial.pixels=cyclingPost.data();
    assert(PlanProceduralProp(noMaterial).kind==PropPrimitive::Post);
    assert(GeneratePropVolume(noMaterial,{4.5,5.5},1).kind==PropPrimitive::Native);
    std::vector<TownVolumeFace> unionFaces,concaveFaces,latheFaces,ellipsoidFaces,reliefFaces,annularFaces,roofFaces;
    assert(AppendDouglasRectUnion(unionFaces,{0,0},{{0,0,2,1},{0,1,1,2}},1));
    assert(unionFaces.size()==28); // 3 cells: 12 cap + 16 exterior triangles
    assert(!AppendDouglasRectUnion(unionFaces,{0,0},{{0,0,1,1},{1,1,2,2}},1));
    assert(AppendDouglasExtrusion(concaveFaces,{0,0},{{0,0},{2,0},{2,1},{1,1},{1,2},{0,2}},.2));
    assert(concaveFaces.size()==20);
    assert(!AppendDouglasExtrusion(concaveFaces,{0,0},{{0,0},{2,2},{0,2},{2,0}},.2));
    assert(AppendDouglasLathe(latheFaces,{0,0},{{0,.4},{.5,.2},{1,.4}},8));
    assert(latheFaces.size()==48);
    assert(!AppendDouglasLathe(latheFaces,{0,0},{{0,.4},{0,.2}},8));
    assert(AppendDouglasEllipsoid(ellipsoidFaces,{0,0,1},{.2,.3,.4},6,2,true));
    assert(ellipsoidFaces.size()==24);
    assert(AppendDouglasRelief(reliefFaces,{0,0},{1,0,0,1},2,2,1,1,.2));
    assert(reliefFaces.size()==28);
    assert(!AppendDouglasRelief(reliefFaces,{0,0},{},2,2,1,1,.2));
    assert(AppendDouglasAnnulus(annularFaces,{0,0},.2,.4,.5,8));
    assert(annularFaces.size()==64);
    assert(AppendDouglasRoof(roofFaces,{0,0},1,2,1,2,0));
    assert(AppendDouglasRoof(roofFaces,{0,0},1,2,1,2,.5));
    assert(roofFaces.size()==16);
    assert(!AppendDouglasRoof(roofFaces,{0,0},1,2,1,2,2));
    assert(!AppendDouglasAnnulus(annularFaces,{0,0},.5,.4,.5,8));
    for(const auto *faces:{&unionFaces,&concaveFaces,&latheFaces,&ellipsoidFaces,&reliefFaces,&annularFaces,&roofFaces})for(const auto &f:*faces){
        const auto &a=f.vertices[0],&b=f.vertices[1],&c=f.vertices[2];
        const TownVolumePoint u{b.position.x-a.position.x,b.position.y-a.position.y,b.height-a.height};
        const TownVolumePoint v{c.position.x-a.position.x,c.position.y-a.position.y,c.height-a.height};
        assert(VolumeDot(VolumeCross(u,v),VolumeCross(u,v))>1e-14);
    }
    SceneFrame generatedScene;
    for(const auto *volume:{&tm,&rm,&lm,&pm,&bm})for(const auto &face:volume->faces) {
        const auto &patch=volume->patches[face.foliage?1:0];
        const TownVolumePoint a{face.vertices[0].position.x,face.vertices[0].position.y,face.vertices[0].height};
        const TownVolumePoint b{face.vertices[1].position.x,face.vertices[1].position.y,face.vertices[1].height};
        const TownVolumePoint c{face.vertices[2].position.x,face.vertices[2].position.y,face.vertices[2].height};
        const auto cross=VolumeCross(b-a,c-a);
        assert(VolumeDot(cross,cross)>1e-14);
        generatedScene.AddTriangle({face.vertices,{patch.data(),8,8,0}});
    }
    assert(generatedScene.Complete()&&generatedScene.triangles.size()==tm.faces.size()+rm.faces.size()+lm.faces.size()+pm.faces.size()+bm.faces.size());
    auto unusable=rockPixels;
    for(auto &px:unusable)if(px)px=1;
    const PropCandidate opaqueButCycling{unusable.data(),32,24,1,false,false,true,0};
    assert(PlanProceduralProp(opaqueButCycling).kind==PropPrimitive::Rock);
    assert(GeneratePropVolume(opaqueButCycling,{4.5,5.5},5).kind==PropPrimitive::Native);

    }
}

FP_SCENE_NOINLINE static void TestTownAndModelMaterials()
{
    const std::vector<TownRect> apertures{{1,2,0,2},{3,4,.8,1.8}};
    const auto solid=TownWallCells(5,3,apertures);
    const auto reliefs=TownLegacyReliefs(solid,{apertures[1]},5,3);
    std::array<bool,4> found{};
    for(const auto &detail:reliefs) {
        found[static_cast<size_t>(detail.kind)]=true;
        const auto &r=detail.rect;
        assert(r.lo>=0&&r.hi<=5&&r.bottom>=0&&r.top<=3);
        assert(detail.depth>0&&detail.depth<=.09&&r.lo<r.hi&&r.bottom<r.top);
        for(const auto &opening:apertures)
            assert(std::min(r.hi,opening.hi)<=std::max(r.lo,opening.lo)+1e-9
                ||std::min(r.top,opening.top)<=std::max(r.bottom,opening.bottom)+1e-9);
    }
    assert(std::all_of(found.begin(),found.end(),[](bool yes){return yes;}));
    const auto gx=TownExtendedRidge({1,3},{5,3},TownRoof::Gable,.25);
    const auto gy=TownExtendedRidge({3,1},{3,5},TownRoof::Gable,.25);
    assert(gx[0].x==.75&&gx[1].x==5.25&&gx[0].y==3&&gx[1].y==3);
    assert(gy[0].y==.75&&gy[1].y==5.25&&gy[0].x==3&&gy[1].x==3);
    const auto hip=TownExtendedRidge({1,3},{5,3},TownRoof::Hip,.25);
    assert(hip[0].x==1&&hip[1].x==5);

    // Generic town volume adapter: conservative classification, deterministic
    // bounded ground-rooted triangulation, and opaque CPU/GPU indexed materials.
    TownVolumePalette townPalette {};
    townPalette[32]={90,65,41};townPalette[33]={39,78,32};townPalette[34]={90,90,90};
    std::array<uint8_t,32*64> townArt {};
    for(int y=0;y<64;++y)for(int x=0;x<32;++x) {
        if(y<48&&x>=4&&x<28)townArt[y*32+x]=33;
        if(y>=48&&x>=13&&x<19)townArt[y*32+x]=32;
    }
    assert(ClassifyTownVolume(townArt.data(),32,64,townPalette)==TownVolumeKind::Leafy);
    for(auto &c:townArt)if(c==33)c=32;
    assert(ClassifyTownVolume(townArt.data(),32,64,townPalette)==TownVolumeKind::Bare);
    for(auto &c:townArt)if(c)c=34;
    assert(ClassifyTownVolume(townArt.data(),32,64,townPalette)==TownVolumeKind::None);
    assert(ClassifyTownVolume(nullptr,32,64,townPalette)==TownVolumeKind::None);
    assert(BuildTownVolume({3,4},TownVolumeKind::None,4,1,7).empty());
    for(auto kind:{TownVolumeKind::Bare,TownVolumeKind::Leafy}) {
        const auto mesh=BuildTownVolume({3,4},kind,4,1,7);
        const auto again=BuildTownVolume({3,4},kind,4,1,7);
        assert(!mesh.empty()&&mesh.size()<=288&&again.size()==mesh.size());
        SceneFrame townScene;
        bool foundFoliage=false,grounded=false;
        for(size_t i=0;i<mesh.size();++i) {
            const auto &face=mesh[i]; const auto &other=again[i];
            assert(face.shade<4&&face.shade==other.shade&&face.foliage==other.foliage);
            foundFoliage|=face.foliage;
            const uint8_t c=TownVolumeColor(townPalette,face.foliage,face.shade);
            assert(c>=32);
            for(size_t j=0;j<3;++j) {
                const auto &v=face.vertices[j];const auto &w=other.vertices[j];
                assert(v.position.x==w.position.x&&v.position.y==w.position.y&&v.height==w.height);
                assert(std::hypot(v.position.x-3,v.position.y-4)<1.1);
                assert(v.height>-.05&&v.height<4.2);
                grounded|=std::abs(v.height)<.05;
            }
            const auto asPoint=[](MeshVertex v){return TownVolumePoint{v.position.x,v.position.y,v.height};};
            const auto normal=VolumeCross(asPoint(face.vertices[1])-asPoint(face.vertices[0]),asPoint(face.vertices[2])-asPoint(face.vertices[0]));
            assert(VolumeDot(normal,normal)>1e-14);
            townScene.AddTriangle({face.vertices,{&c,1,1,0}});
        }
        assert(grounded&&foundFoliage==(kind==TownVolumeKind::Leafy));
        assert(townScene.Complete()&&townScene.triangles.size()==mesh.size());
        for(const auto &image:townScene.materials.Images())assert(image.pixels.size()==1&&image.pixels[0]!=0);
    }

    // Unified generated models: geometry validation, material binding,
    // radius/frustum culling, ordinary primitive contracts and stable indexed
    // textures. Never use palette index zero nor animated town indexes.
    TownVolumePalette modelPalette {};
    for(unsigned i=32;i<256;++i) {
        modelPalette[i]={uint8_t(i),uint8_t((i*3)%256),uint8_t((i*7)%256)};
    }
    const auto modelMaterials=MakeModelTextures(modelPalette);
    const auto repeatMaterials=MakeModelTextures(modelPalette);
    assert(modelMaterials==repeatMaterials);
    for(const auto &m:modelMaterials) {
        for(auto c:m)assert(c>=32);
        assert(std::adjacent_find(m.begin(),m.end(),std::not_equal_to<uint8_t>())!=m.end());
    }
    assert(modelMaterials[size_t(ModelFinish::Stone)]!=modelMaterials[size_t(ModelFinish::Timber)]);
    assert(modelMaterials[size_t(ModelFinish::Slate)]!=modelMaterials[size_t(ModelFinish::Straw)]);
    assert(modelMaterials[size_t(ModelFinish::Door)]!=modelMaterials[size_t(ModelFinish::Window)]);
    std::array<uint8_t,16*16> modelSample{};
    modelSample.fill(34);
    assert(ClassifySceneryFinish(modelSample.data(),16,16,townPalette)==SceneryFinish::Stone);
    modelSample.fill(32);
    assert(ClassifySceneryFinish(modelSample.data(),16,16,townPalette)==SceneryFinish::Timber);
    modelSample.fill(33);
    assert(ClassifySceneryFinish(modelSample.data(),16,16,townPalette)==SceneryFinish::Unknown);
    const IndexedMaterialView modelMat{modelMaterials[size_t(ModelFinish::Stone)].data(),128,128,0};
    GeneratedModel boxModel{{2,3}};
    AddModelBox(boxModel,{1.5,2.5},{2.5,3.5},0,1.3,modelMat);
    assert(boxModel.triangles.size()==12&&boxModel.radius>.7&&boxModel.radius<.72);
    assert(boxModel.Visible({4,0,0},1.0,32));
    assert(!boxModel.Visible({4,100,0},1.0,32));
    assert(!boxModel.Visible({34,0,0},1.0,32));
    assert(!boxModel.AddTriangle({MeshVertex{{0,0},0,0,0},MeshVertex{{0,0},0,0,0},MeshVertex{{0,0},0,0,0}},modelMat));
    assert(!boxModel.AddTriangle({MeshVertex{{0,0},0,0,0},MeshVertex{{1,0},0,0,0},MeshVertex{{0,1},0,0,0}},{nullptr,128,128,0}));
    const auto rock=BuildRockModel({2,3},1.2,.9,123,modelMat);
    const auto stoneRail=BuildLinearModel({2,3},TownPropLayout::LinearX,2,.8,SceneryFinish::Stone,modelMat);
    const auto woodRail=BuildLinearModel({2,3},TownPropLayout::LinearY,2,.8,SceneryFinish::Timber,modelMat);
    assert(rock.triangles.size()==32&&rock.radius<.7);
    assert(stoneRail.triangles.size()==24&&stoneRail.radius<1.1);
    assert(woodRail.triangles.size()==48&&woodRail.radius<1.1);
    assert(BuildLinearModel({2,3},TownPropLayout::Billboard,2,.8,SceneryFinish::Stone,modelMat).triangles.empty());
    SceneFrame modelScene;
    for(const auto *m:std::array<const GeneratedModel*,4>{&boxModel,&rock,&stoneRail,&woodRail})for(const auto &t:m->triangles) {
        modelScene.AddTriangle(t);
        for(const auto &v:t.vertices)assert(v.height>=0&&v.height<=1.3&&std::isfinite(v.u)&&std::isfinite(v.v));
    }
    assert(modelScene.Complete()&&modelScene.triangles.size()==116&&modelScene.materials.Images().size()==1);
}

FP_SCENE_NOINLINE static void TestSceneAndTerrain()
{
    // Cold-cache CEL validation: accept complete raw frames and exactly
    // bounded RLE rows, reject bad lengths before invoking the old decoder.
    std::array<uint8_t, 512> raw {};
    assert(CaptureFrameReadable(raw.data(),raw.size(),512,0));
    assert(!CaptureFrameReadable(raw.data(),511,512,0));
    std::array<uint8_t, 528> foliage {};
    std::fill(foliage.begin()+512,foliage.end(),uint8_t(224)); // -32
    assert(CaptureFrameReadable(foliage.data(),foliage.size(),512,16));
    assert(!CaptureFrameReadable(foliage.data(),527,512,16));
    uint8_t row[] = {2,7,9,226}; // two opaque + thirty transparent
    assert(CaptureFrameReadable(row,sizeof(row),0,1));
    assert(!CaptureFrameReadable(row,2,0,1));
    row[3]=225; // -31 crosses row boundary
    assert(!CaptureFrameReadable(row,sizeof(row),0,1));
    row[0]=0;
    assert(!CaptureFrameReadable(row,sizeof(row),0,1));
    assert(!CaptureFrameReadable(nullptr,0,0,0));

    // Town roof slope orientation correction must not replace the material
    // aggregate or zero its dimensions. Both emitted triangles stay valid.
    std::array<uint8_t, 128 * 128> roofPixels {};
    roofPixels.fill(42);
    WorldQuad roof{{MeshVertex{{0,0},2,0,0},MeshVertex{{1,0},2,1,0},
        MeshVertex{{1,1},3,1,1},MeshVertex{{0,1},3,0,1}},
        {roofPixels.data(),128,128,0}};
    roof.vertices = {MeshVertex{{0,0},2,0,0},MeshVertex{{0,1},2,0,1},
        MeshVertex{{1,1},3,1,1},MeshVertex{{1,0},3,1,0}};
    SceneFrame roofScene;
    EmitWorldQuad(roof,[&](const WorldTriangle &t){
        assert(t.material.pixels == roofPixels.data());
        assert(t.material.width == 128 && t.material.height == 128);
        roofScene.AddTriangle(t);
    });
    assert(roofScene.Complete() && roofScene.triangles.size() == 2);
    assert(roofScene.materials.Images().size() == 1);
    assert(roofScene.materials.Images()[0].pixels.size() == roofPixels.size());

    SceneFrame frame;
    assert(frame.Complete());
    ++frame.missingTerrainMaterials;
    assert(!frame.Complete());
    frame.missingTerrainMaterials=0;
    ++frame.missingPanelMaterials;
    assert(!frame.Complete());
    frame.missingPanelMaterials=0;
    ++frame.invalidTiles;
    assert(!frame.Complete());
    frame.invalidTiles=0;
    assert(frame.Complete());
    uint8_t bytes[]={0,7,9,10};
    const auto id=frame.materials.Intern(bytes,2,2);
    assert(frame.materials.Intern(bytes,2,2)==id);
    uint8_t copy[]={0,7,9,10};
    assert(frame.materials.Intern(copy,2,2)==id);
    assert(frame.materials.Intern(copy,4,1)!=id);
    bytes[1]=42;
    const auto modified=frame.materials.Intern(bytes,2,2);
    assert(modified!=id&&frame.materials.Get(id).pixels[1]==7);
    assert(frame.materials.Get(modified).pixels[1]==42);
    uint8_t transient=11;
    WorldTriangle tri{{MeshVertex{{0,0},0,0,0},MeshVertex{{1,0},0,1,0},
        MeshVertex{{0,1},1,0,1}},{&transient,1,1,3}};
    frame.AddTriangle(tri);
    auto invalid = tri;
    invalid.material.pixels = nullptr;
    frame.AddTriangle(invalid);
    invalid = tri;
    invalid.material.width = 0;
    frame.AddTriangle(invalid);
    invalid.material.width = 8193;
    frame.AddTriangle(invalid);
    assert(frame.invalidMeshTriangles == 3 && !frame.Complete());
    assert(frame.triangles.size() == 1 && frame.draws.size() == 1);
    transient=12;
    frame.AddTriangle(tri);
    assert(frame.triangles[0].image!=frame.triangles[1].image);
    assert(frame.materials.Get(frame.triangles[0].image).pixels[0]==11);
    assert(frame.materials.Get(frame.triangles[1].image).pixels[0]==12);
    frame.AddBillboard({{2,3},0,1,2,.1,id,NoMaterial,4,0,0,10,20});
    assert(frame.draws.size()==3&&frame.draws.back().kind==SceneDrawKind::Billboard);
    frame.materials.Seal();
    copy[1]=99;
    assert(frame.materials.Get(id).pixels[1]==7);

    frame.view.roomHeight=2.6;
    frame.floorFallback=frame.ceiling=frame.wallFallback=id;
    frame.x0=frame.y0=0;frame.x1=frame.y1=3;
    for(int x=0;x<3;++x)for(int y=0;y<3;++y)
        frame.cells.push_back({x,y,id,{id,id},5,x==1&&y==1,x==0&&y==0});
    assert(frame.Cell(1,1)->solidWall&&frame.Cell(0,0)->floorHole);
    assert(!frame.Cell(-1,0)&&!frame.Cell(3,3));
    int floor=0,ceil=0,wall=0;
    bool negX=false,posX=false,negY=false,posY=false;
    EmitSceneTerrain(frame,[&](const TerrainFace&f){
        if(f.kind==TerrainKind::Floor){++floor;assert(f.vertices[0].height==0);}
        if(f.kind==TerrainKind::Ceiling){++ceil;assert(f.vertices[0].height==2.6);}
        if(f.kind==TerrainKind::Wall){
            ++wall;
            assert(f.vertices[2].v==12.0/128);
            assert(f.vertices[0].u==0&&f.vertices[1].u==1);
            if(f.lightX==0){negX=true;assert(f.vertices[0].position.y==2&&f.vertices[1].position.y==1&&!f.side);}
            if(f.lightX==2){posX=true;assert(f.vertices[0].position.y==1&&f.vertices[1].position.y==2&&!f.side);}
            if(f.lightY==0){negY=true;assert(f.vertices[0].position.x==1&&f.vertices[1].position.x==2&&f.side);}
            if(f.lightY==2){posY=true;assert(f.vertices[0].position.x==2&&f.vertices[1].position.x==1&&f.side);}
        }
    });
    assert(floor==8&&ceil==9&&wall==4&&negX&&posX&&negY&&posY);
    frame.town=true;ceil=0;
    EmitSceneTerrain(frame,[&](const TerrainFace&f){ceil+=f.kind==TerrainKind::Ceiling;});
    assert(ceil==0);
    assert(SceneLight(false,-1,1,false,16)==15);
    assert(SceneLight(false,10,2,false,16)==2);
    assert(SceneLight(false,10,2,true,16)==3);
    assert(SceneLight(true,0,24,true,16)==3);
    assert(SceneLight(false,0,6,false,16)==0);
    assert(SceneLight(false,0,10,false,16)==0);
    assert(SceneLight(false,0,18,false,16)==0);
    assert(SceneLight(false,15,30,true,16)==15);
    // New pattern is deterministic, uses only palette frequencies (not
    // protected pixel layouts) and never punches transparent holes.
    std::array<uint8_t,64*128> sample {};
    for(size_t i=0;i<sample.size();++i) sample[i]=uint8_t(i%7 ? 40 : 42);
    const auto shade=[](uint8_t c,int n){return uint8_t(c-n);};
    const auto retro=MakeRetroMasonry(sample,shade);
    std::reverse(sample.begin(),sample.end());
    const auto reordered=MakeRetroMasonry(sample,shade);
    assert(retro.wall==reordered.wall && retro.ceiling==reordered.ceiling);
    assert(retro.wall[0]<retro.wall[64*3+3]);
    assert(!std::equal(retro.ceiling.begin(),retro.ceiling.end(),retro.wall.begin()));
    assert(std::all_of(retro.wall.begin(),retro.wall.end(),[](uint8_t c){return c!=0;}));
    sample.fill(0);
    const auto empty=MakeRetroMasonry(sample,[](uint8_t,int){return uint8_t(0);});
    assert(std::all_of(empty.ceiling.begin(),empty.ceiling.end(),[](uint8_t c){return c==1;}));
    const auto band=RetroArchBandRadius(.8,.9,1.4,.8,2.6);
    assert(band>.8 && band<=.9 && 1.4+.8*band/.8<=2.6);
    assert(RetroArchBandRadius(.8,.9,1.4,1.2,2.6)==.8);
}

int main()
{
    const auto materialSource=TestMaterialInput();
    TestFragmentLighting();
    TestThrusterLayers();
    TestArchitectureCatalog();
    TestNativeMaterials(materialSource);
    TestIdentityCompatibility(materialSource);
    TestIdentityPartition();
    TestVegetation(materialSource);
    TestAutomaticMapping();
    TestLayoutRecipes();
    TestGenericPropVolumes();
    TestTownAndModelMaterials();
    TestSceneAndTerrain();
}

#undef FP_SCENE_NOINLINE
