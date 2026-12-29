#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
// Regression gate: the shared headers must compile after the real Windows SDK.
#include <windows.h>
#endif
#include "engine/render/first_person_world_probe.hpp"
#include "engine/render/first_person_architecture_collision.hpp"
#include "engine/render/first_person_surface.hpp"
#include "engine/render/first_person_free_motion.hpp"
#include "engine/render/first_person_view_controls.hpp"
#include "engine/render/first_person_glb.hpp"
#include "engine/render/first_person_readback.hpp"
#include "engine/render/first_person_direct_contract.hpp"
#include "engine/render/first_person_visual_hull.hpp"
#include "engine/render/first_person_actor_workshop.hpp"
#include "engine/render/first_person_workshop_cache.hpp"
#include "engine/render/first_person_workshop_texture.hpp"
#include "engine/render/first_person_native_ui.hpp"
#include "engine/render/first_person_indexed_ui_reference.hpp"
#include "engine/render/indexed_video_frame.hpp"
#include "engine/render/dun_tile_runs.hpp"
#include "engine/render/first_person_geometry_lab.hpp"
#include "engine/render/first_person_auto_diagnostics.hpp"
#include <sstream>
#include <filesystem>
#include <memory>
#include <chrono>
#include <cassert>
#include <cmath>
using namespace devilution::first_person;

// Keep independent synthetic fixture families in separate stack frames.
#if defined(_MSC_VER)
#define FP_PROBE_NOINLINE __declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
#define FP_PROBE_NOINLINE __attribute__((noinline))
#else
#define FP_PROBE_NOINLINE
#endif

FP_PROBE_NOINLINE static void TestWorkshopAndActorFixtures()
{
    { // Generic calibrated-input catalog and per-input recipe identity.
        const auto seed=WorkshopTestSeed();
        assert(seed.Valid()&&seed.id.size()==64);
        std::string input="AWINPUT1\n";
        for(auto b:seed.masks)input+=char('0'+b);
        const auto parsed=DecodeWorkshopInput(input);
        assert(parsed&&parsed->id==seed.id&&parsed->masks==seed.masks);
        assert(!DecodeWorkshopInput(input+"1"));
        assert(!DecodeWorkshopInput("AWINPUT1\n"+std::string(WorkshopMaskBytes,'0')));
        assert(!DecodeWorkshopInput(input.substr(0,input.size()-1)));
        auto different=seed;
        different.masks[0]^=1; // changed input with stale identity is rejected
        assert(!different.Valid()&&!ReplayWorkshop({},64,different));
        different.id=picosha2::hash256_hex_string(different.masks);
        assert(different.Valid());
        WorkshopHistory history(64,seed);
        const auto before=history.Volume().Cells();
        const auto pick=WorkshopPick(history.Volume(),{-.5,.5,.5},{1,0,0});
        assert(pick&&history.Edit({WorkshopOp::Carve,*pick,WorkshopRadius[2],100}));
        const auto edited=history.Volume().Cells();
        assert(edited!=before);
        const auto encoded=EncodeWorkshopRecipe(history.Recipe(),history.Seed());
        assert(encoded&&encoded->find("AW2 "+seed.id)==0);
        const auto decoded=DecodeWorkshopRecipe(*encoded,seed);
        assert(decoded&&!DecodeWorkshopRecipe(*encoded,different)&&!DecodeWorkshopRecipe(*encoded));
        assert(history.Undo()&&history.Volume().Cells()==before);
        assert(history.Redo()&&history.Volume().Cells()==edited);
        for(int n:{32,64,128}){
            const auto one=ReplayWorkshop(*decoded,n,seed),two=ReplayWorkshop(*decoded,n,seed);
            assert(one&&two&&one->Cells()==two->Cells());
            const auto mesh=WorkshopMesh(*one);
            assert(mesh&&mesh->cells>0&&!mesh->faces.empty());
            if(n==64)assert(one->Cells()==edited);
        }
        assert(history.Load(*decoded)&&history.Volume().Cells()==edited);
    }
    { // Private local cache: exact key, bounded payload, validation, replay and corruption.
        const auto seed=WorkshopTestSeed();
        const auto root=std::filesystem::temp_directory_path()/("helys-workshop-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        auto first=WorkshopRunJob(seed,{},32,0,root);
        assert(first.mesh&&first.history&&first.cache=="miss_saved");
        const auto key=WorkshopCacheKey(seed,{},32);
        assert(key.size()==64&&WorkshopCacheKey(seed,{},64)!=key);
        auto second=WorkshopRunJob(seed,{},32,0,root);
        assert(second.mesh&&second.cache=="hit");
        const auto encoded=WorkshopEncodeCache(key,*first.mesh);
        assert(encoded&&WorkshopEncodeCache(key,*second.mesh)==encoded);
        assert(!WorkshopDecodeCache(*encoded,key,64,first.mesh->cells));
        assert(!WorkshopDecodeCache(*encoded,std::string(64,'x'),32,first.mesh->cells));
        auto corrupt=*encoded;corrupt.back()^=1;
        assert(!WorkshopDecodeCache(corrupt,key,32,first.mesh->cells));
        {std::ofstream out(root/(key+".awcache"),std::ios::binary|std::ios::trunc);out<<corrupt;}
        auto repaired=WorkshopRunJob(seed,{},32,0,root);
        assert(repaired.mesh&&repaired.cache=="invalid_saved");
        assert(WorkshopRunJob(seed,{},32,0,root).cache=="hit");
        assert(WorkshopAutoProfile(5,20,0)==128&&WorkshopAutoProfile(20,50,0)==64);
        assert(WorkshopAutoProfile(5,20,3)==32&&WorkshopAutoProfile(75,50,0)==32);
        assert(WorkshopAutoProfile(5,20,-1)==64);
        std::filesystem::remove_all(root);
    }
    { // Local color sidecar: alpha identity, stable projection, opaque cut surfaces.
        auto seed=WorkshopTestSeed();
        std::string bytes="AWCOLOR1\n";
        for(uint8_t bit:seed.masks){bytes.push_back(char(255));bytes.push_back(0);bytes.push_back(0);bytes.push_back(bit?char(255):0);}
        auto rgba=WorkshopDecodeColors(bytes,seed);assert(rgba);
        WorkshopPalette palette{};palette[7]={255,0,0};
        auto tex=WorkshopBakeIndexed(*rgba,palette);
        for(const auto &view:tex)for(auto color:view)assert(color==7);
        bytes.back()^=char(255);assert(!WorkshopDecodeColors(bytes,seed));
        assert(WorkshopVerticalView(0)==6&&WorkshopVerticalView(2)==0&&WorkshopVerticalView(4)==-1);
        auto uv=WorkshopProjectedUv({.25f,0,.5f},0);assert(uv[0]==.75&&uv[1]==.5);
    }
    { // Actor Workshop: original fixture, shared recipe at independent resolutions.
        WorkshopHistory history;
        const auto initial=history.Volume().Cells();
        const auto hit=WorkshopPick(history.Volume(),{-.5,.5,.5},{1,0,0});
        assert(hit && (*hit)[0]<WorkshopUnit/2);
        assert(!WorkshopPick(history.Volume(),{-.5,.0,.95},{1,0,0}));
        assert(!WorkshopPick(history.Volume(),{.5,.5,.5},{0,0,0}));
        assert(!WorkshopPick(history.Volume(),{NAN,.5,.5},{1,0,0}));
        WorkshopStroke carve{WorkshopOp::Carve,*hit,WorkshopRadius[2],100};
        assert(history.Edit(carve)&&history.Volume().Cells()!=initial);
        const auto carved=history.Volume().Cells();
        WorkshopStroke add{WorkshopOp::Add,*hit,WorkshopRadius[1],50};
        assert(history.Edit(add)&&history.Volume().Cells()!=carved);
        const auto added=history.Volume().Cells();
        assert(history.Edit({WorkshopOp::Smooth,*hit,WorkshopRadius[2],100}));
        const auto smoothed=history.Volume().Cells();
        assert(smoothed!=added&&history.Count()==3);
        assert(history.Undo()&&history.Volume().Cells()==added);
        assert(history.Undo()&&history.Volume().Cells()==carved);
        assert(history.Redo()&&history.Volume().Cells()==added);
        assert(history.Redo()&&history.Volume().Cells()==smoothed);
        const auto text=EncodeWorkshopRecipe(history.Recipe());
        assert(text);
        const auto decoded=DecodeWorkshopRecipe(*text);
        assert(decoded&&EncodeWorkshopRecipe(*decoded)==text);
        for(int n:{32,64,128}){
            const auto one=ReplayWorkshop(*decoded,n),two=ReplayWorkshop(*decoded,n);
            assert(one&&two&&one->Cells()==two->Cells());
            const auto mesh=WorkshopMesh(*one);
            assert(mesh&&mesh->resolution==n&&mesh->cells>0&&!mesh->faces.empty());
            size_t exposed=0;
            constexpr int neighbors[6][3]={{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};
            for(int z=0;z<n;++z)for(int y=0;y<n;++y)for(int x=0;x<n;++x)
                if(one->Solid(x,y,z))for(const auto &d:neighbors)exposed+=!one->Solid(x+d[0],y+d[1],z+d[2]);
            double mergedArea=0;
            for(const auto &f:mesh->faces){
                std::array<double,3> a{},b{};
                for(int j=0;j<3;++j){
                    a[j]=(f.vertices[1][j]-f.vertices[0][j])*n;
                    b[j]=(f.vertices[3][j]-f.vertices[0][j])*n;
                }
                std::array<double,3> normal{a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
                const int axis=f.direction/2;
                assert(normal[axis]*(f.direction%2?1:-1)>0);
                mergedArea+=std::abs(normal[axis]);
            }
            assert(mergedArea==exposed); // no missing/duplicate exposed unit faces
            if(n==64)assert(one->Cells()==smoothed);
        }
        assert(history.Undo()&&history.Edit(carve)&&history.RedoCount()==0);
        const auto before=history.Volume().Cells();
        auto invalid=carve;invalid.radius=WorkshopUnit;
        assert(!history.Edit(invalid)&&history.Volume().Cells()==before);
        assert(!history.Load({invalid})&&history.Volume().Cells()==before);
        assert(!EncodeWorkshopRecipe({invalid}));
        assert(!DecodeWorkshopRecipe("AW2 abstract-calibration-v1 0"));
        assert(!DecodeWorkshopRecipe("AW1 other 0"));
        assert(!DecodeWorkshopRecipe("AW1 abstract-calibration-v1 513"));
        assert(!DecodeWorkshopRecipe("AW1 abstract-calibration-v1 1 0 0 0 0 1024 33"));
        assert(!DecodeWorkshopRecipe("AW1 abstract-calibration-v1 0 EXTRA"));
        assert(!DecodeWorkshopRecipe(std::string(WorkshopMaxRecipeBytes+1,' ')));
        assert(!ReplayWorkshop(*decoded,256)); // deferred memory/performance gate
        assert(history.Load(*decoded)&&history.Volume().Cells()==smoothed);
        // 25% edits retain partial density for later accumulation.
        WorkshopVolume v(64);
        const int x=32,y=32,z=32,center=(2*x+1)*WorkshopUnit/128;
        WorkshopStroke fine{WorkshopOp::Carve,{center,center,center},WorkshopRadius[0],25};
        assert(v.Value(x,y,z)==255&&v.Apply(fine)&&v.Value(x,y,z)==191);
        assert(v.Solid(x,y,z)&&v.Apply(fine)&&!v.Solid(x,y,z));
    }
    { // Eight abstract calibrated masks yield a stationary closed volume.
        auto views=MakeHullSampleViews(24);
        const auto hull=BuildVisualHull(views,24);
        size_t expected=0;
        for(int z=0;z<24;++z)for(int y=0;y<24;++y)for(int x=0;x<24;++x)
            expected+=HullSampleCell(x,y,z,24);
        assert(hull.resolution==24&&hull.cells>=expected&&hull.cells<24*24*24);
        assert(!hull.faces.empty()&&hull.faces.size()<6*hull.cells);
        std::array<bool,6> normals{};
        for(const auto &f:hull.faces){
            normals[f.direction]=true;
            for(const auto &v:f.vertices)assert(v[0]>=-.5f&&v[0]<=.5f&&v[1]>=-.5f&&v[1]<=.5f&&v[2]>=0&&v[2]<=1);
        }
        assert(std::all_of(normals.begin(),normals.end(),[](bool b){return b;}));
        views[3].mask.clear();
        assert(BuildVisualHull(views,24).faces.empty());
        assert(BuildVisualHull(MakeHullSampleViews(24),100).faces.empty());
    }
    { // Manual isolated QA: actor ticks and world pause are separate.
        QaPauseState qa;
        assert(qa.AllowActorTick(true,false));
        qa.ToggleActors();
        assert(qa.ActorsFrozen(true,false)&&!qa.WorldPaused(true,false));
        assert(!qa.AllowActorTick(true,false));
        assert(QaIsoAllowed(true,false,false,false));
        assert(qa.ActorsFrozen(true,false));
        qa.StepActors();
        assert(qa.AllowActorTick(true,false)&&!qa.AllowActorTick(true,false));
        qa.ToggleAll();
        assert(qa.WorldPaused(true,false)&&!qa.AllowActorTick(true,false));
        assert(!qa.WorldPaused(false,false)&&qa.AllowActorTick(false,false));
        assert(!qa.WorldPaused(true,true)&&qa.AllowActorTick(true,true));
        qa.StepActors();
        assert(!qa.WorldPaused(true,false)&&qa.AllowActorTick(true,false));
        assert(!qa.AllowActorTick(true,false));
        qa.Reset();
        assert(qa.AllowActorTick(true,false)&&!qa.ActorsFrozen(true,false));
        assert(!QaIsoAllowed(false,false,false,false));
        assert(!QaIsoAllowed(true,true,false,false));
        assert(!QaIsoAllowed(true,false,true,false));
        assert(!QaIsoAllowed(true,false,false,true));
    }
    { // Generic actor presentation: original abstract opaque test shape.
        assert(ChooseActorPresentation(true,true,true)==ActorPresentation::ReplacementMesh);
        assert(ChooseActorPresentation(false,true,true)==ActorPresentation::Relief);
        assert(ChooseActorPresentation(false,false,true)==ActorPresentation::Billboard);
        assert(ChooseActorPresentation(false,true,false)==ActorPresentation::Billboard);
        const auto wrap=ActorDirectionalNeighbors(-3.14159265358979323846/8);
        assert(wrap.first==7&&wrap.second==0&&std::abs(wrap.weight-.5)<1e-9);
        const auto mid=ActorDirectionalNeighbors(3.14159265358979323846/8);
        assert(mid.first==0&&mid.second==1&&std::abs(mid.weight-.5)<1e-9);
        std::array<uint8_t,16*16> mask{};
        for(int y=2;y<14;++y)for(int x=3;x<13;++x)mask[y*16+x]=1;
        const auto relief=BuildActorRelief(mask.data(),16,16,mask.size());
        assert(relief&&relief->depth[4*ActorReliefGrid::Side+4]>0);
        assert(!BuildActorRelief(mask.data(),16,16,mask.size()-1));
        assert(!BuildActorRelief(mask.data(),513,16,mask.size()));
        std::array<uint8_t,16*16> empty{};
        assert(!BuildActorRelief(empty.data(),16,16,empty.size()));
        unsigned count=0;bool shifted=false,foot=false;
        EmitActorReliefTriangles(*relief,{2,3},.3,1,2,{1,0},{0,1},
            [&](const std::array<MeshVertex,3> &tri){
                count+=3;
                for(const auto &v:tri){
                    assert(v.position.x>=1.85-1e-6&&v.position.x<=2);
                    assert(v.u>=0&&v.u<=1&&v.v>=0&&v.v<=1);
                    shifted|=v.position.x<1.99;
                    if(v.v==1){assert(std::abs(v.height-.3)<1e-9&&v.position.x==2);foot=true;}
                }
            });
        assert(count==ActorReliefGrid::Vertices&&shifted&&foot);
        double normal=0,deep=0;
        for(auto mode:{ActorReliefMode::Normal,ActorReliefMode::Deep}) {
            double maximum=0;
            EmitActorReliefTriangles(*relief,{2,3},.3,1,2,{1,0},{0,1},
                [&](const std::array<MeshVertex,3> &tri) {
                    for(const auto &v:tri){maximum=std::max(maximum,2-v.position.x);if(v.v==1)assert(v.position.x==2);}
                },mode);
            (mode==ActorReliefMode::Normal?normal:deep)=maximum;
        }
        assert(normal>0&&std::abs(deep-3*normal)<1e-8);
    }
    { // General silhouette correspondence with abstract shapes, not game art.
        constexpr double pi=3.14159265358979323846;
        const auto seam=ActorNearestDirectionPair(-pi/16);
        assert(seam.source==0&&seam.neighbor==7&&std::abs(seam.weight-.25)<1e-9);
        const auto other=ActorNearestDirectionPair(pi/3);
        assert(other.source==1&&other.neighbor==2&&std::abs(other.weight-1./3)<1e-9);
        std::array<uint8_t,32*32> a{},b{};
        for(int y=3;y<29;++y)for(int x=6;x<24;++x)a[y*32+x]=1;
        for(int y=3;y<29;++y)for(int x=10;x<28;++x)b[y*32+x]=2;
        const auto first=BuildActorWarpProfile(a.data(),32,32,a.size()),second=BuildActorWarpProfile(b.data(),32,32,b.size());
        assert(first&&second);
        const auto forward=BuildActorDirectionWarp(*first,*second,.5),reverse=BuildActorDirectionWarp(*second,*first,.5);
        assert(forward&&reverse);
        const auto middle=4*ActorReliefGrid::Side+4;
        assert(std::abs(forward->shift[middle]-2./31)<1e-6);
        assert(std::abs(forward->shift[middle]+reverse->shift[middle])<1e-6);
        assert(!BuildActorDirectionWarp(*first,*second,0));
        assert(!BuildActorDirectionWarp(*first,*second,.51));
        auto bad=*second;bad.height=30;assert(!BuildActorDirectionWarp(*first,bad,.5));
        bad=*second;bad.rows[4].center=.99;assert(!BuildActorDirectionWarp(*first,bad,.5));
        bad=*second;bad.rows[4].coverage=0;assert(!BuildActorDirectionWarp(*first,bad,.5));
        assert(!BuildActorWarpProfile(a.data(),32,32,a.size()-1));
        const auto relief=BuildActorRelief(a.data(),32,32,a.size());assert(relief);
        std::vector<MeshVertex> normal,warped;
        EmitActorReliefTriangles(*relief,{2,3},.3,1,2,{1,0},{0,1},[&](const auto &v){normal.insert(normal.end(),v.begin(),v.end());});
        EmitActorReliefTriangles(*relief,{2,3},.3,1,2,{1,0},{0,1},[&](const auto &v){warped.insert(warped.end(),v.begin(),v.end());},ActorReliefMode::Normal,&*forward);
        assert(normal.size()==warped.size()&&normal.size()==ActorReliefGrid::Vertices);
        bool changed=false;
        for(size_t i=0;i<normal.size();++i) {
            assert(normal[i].u==warped[i].u&&normal[i].v==warped[i].v&&normal[i].height==warped[i].height);
            if(normal[i].v==1||normal[i].v==0)assert(normal[i].position.y==warped[i].position.y);
            changed|=normal[i].position.y!=warped[i].position.y;
        }
        assert(changed);
    }
}

FP_PROBE_NOINLINE static void TestSurfaceAndIndexedFixtures()
{
    { // Render easing is independent of the authoritative support query.
        ArchitectureHeightPresentation smooth,fast,slow;
        smooth.Reset(0.);
        assert(smooth.Advance(.30,0.)==0.);
        const auto middle=smooth.Advance(.30,65.);
        assert(std::abs(middle-.15)<1e-9);
        assert(std::abs(smooth.Advance(.30,65.)-.30)<1e-9);
        assert(std::abs(smooth.Advance(0.,65.)-.15)<1e-9);
        assert(std::abs(smooth.Advance(0.,65.))<1e-9);
        fast.Reset();slow.Reset();
        for(int i=0;i<13;++i)fast.Advance(.24,5.);
        assert(std::abs(fast.Advance(.24,0.)-slow.Advance(.24,65.))<1e-9);
        const auto partial=fast.Advance(.24,20.);
        assert(std::abs(fast.Advance(0.,0.)-partial)<1e-9);
        assert(fast.Advance(0.,20.)<partial);
        assert(std::abs(fast.Advance(0.,130.))<1e-9);
        smooth.Reset(.24);
        assert(std::abs(smooth.Advance(.24,0.)-.24)<1e-9);
    }
    { // An original, generic 5x3 water-crossing fixture.
        SurfaceGrid grid; grid.Reset(5,3);
        for(int y=0;y<3;++y)assert(grid.Set(2,y,SurfaceType::Water));
        const auto blocked=[&](int x,int y){
            return ResolveSurfaceCollision(grid.At(x,y),grid.Valid(x,y),false,0,false).collision!=0;
        };
        assert(!FreeCircleFits({2.5,1.5},blocked));
        assert(grid.Set(2,1,SurfaceType::Bridge));
        assert(FreeCircleFits({2.5,1.5},blocked));
        assert(!FreeCircleFits({2.5,1.1},blocked));
        assert(FreeSlide({1.5,1.5},{2.,0.},blocked).x>3.4);
        assert(FreeSlide({1.5,.5},{2.,0.},blocked).x<2.);
        assert(ResolveSurfaceCollision(SurfaceType::Bridge,true,false,1,true).reason==SurfaceBlockReason::Mesh);
        assert(ResolveSurfaceCollision(SurfaceType::Bridge,true,true,0,true).reason==SurfaceBlockReason::Protected);
        assert(ResolveSurfaceCollision(SurfaceType::Bridge,false,false,0,false).collision==1);
        assert(ResolveSurfaceCollision(SurfaceType::Ground,true,false,-1,true).collision==0);
        assert(ResolveSurfaceCollision(SurfaceType::Native,true,false,-1,true).collision==0); // reference art only
        assert(ResolveSurfaceCollision(SurfaceType::Native,true,false,1,false).collision==1); // generated model
        assert(ResolveSurfaceCollision(SurfaceType::Native,true,true,0,true).collision==1); // transition
        assert(ResolveSurfaceCollision(SurfaceType::Water,true,true,0,true).reason==SurfaceBlockReason::Water);
        assert(ResolveSurfaceCollision(SurfaceType::Native,true,true,1,true).reason==SurfaceBlockReason::Mesh);
        // Same actor radius and continuous base-cell clearance in both views.
        const auto clearMesh=[](Vec2){return true;};
        const auto liveActor=[](int x,int y){return x==2&&y==1;};
        assert(!SceneSweepFits({1.5,1.5},{2.5,1.5},liveActor,clearMesh));
        assert(SceneSweepFits({1.5,.5},{2.5,.5},liveActor,clearMesh));
        assert(!SceneSweepFits({1.5,.5},{2.5,1.5},liveActor,clearMesh));
        assert(SceneSweepFits({1.5,1.5},{3.5,1.5},blocked,clearMesh));
        assert(!SceneSweepFits({1.5,.5},{3.5,.5},blocked,clearMesh));
        std::stringstream save;grid.Write(save);SurfaceGrid copy;copy.Reset(5,3);
        assert(copy.Read(save)&&copy.At(2,1)==SurfaceType::Bridge);
        assert(copy.Set(2,1,SurfaceType::Water));
        assert(grid.Set(2,1,SurfaceType::Water));
        assert(!FreeCircleFits({2.5,1.5},blocked));
        std::stringstream bad("SURFACES1 5 3 2 2 1 3 2 1 2");
        assert(!copy.Read(bad)&&copy.At(2,1)==SurfaceType::Water);
        assert(!copy.Set(-1,0,SurfaceType::Water));
        SceneFrame scene;scene.town=true;scene.x0=0;scene.x1=3;scene.y0=0;scene.y1=1;
        scene.cells={{0,0,0,{0,0},0,false,false,SurfaceType::Ground},
                     {1,0,0,{0,0},0,false,false,SurfaceType::Water},
                     {2,0,0,{0,0},0,false,false,SurfaceType::Bridge}};
        WorldTerrainCache cache;
        int banks=0,wet=0,deck=0;
        cache.Emit(scene,[&](TerrainFace f){
            if(f.kind==TerrainKind::Bank){++banks;assert(f.vertices[0].height==WaterSurfaceHeight&&f.vertices[2].height==0);}
            if(f.kind==TerrainKind::Floor&&f.ownerX==1){++wet;assert(f.vertices[0].height==WaterSurfaceHeight);}
            if(f.kind==TerrainKind::Floor&&f.ownerX==2){++deck;assert(f.vertices[0].height==0);}
        });
        assert(banks==2&&wet==1&&deck==1);
        scene.cells[1].surface=SurfaceType::Bridge;banks=0;
        cache.Emit(scene,[&](TerrainFace f){banks+=f.kind==TerrainKind::Bank;});
        assert(banks==0); // cached topology invalidates after an edit
    }

    {
        assert(IsoCaptureRadius(800, 400, IsoTileFocal) == 32);
        assert(IsoCaptureRadius(4000, 1600, IsoTileFocal) == 49);
        assert(IsoCaptureRadius(800, 2000, IsoTileFocal) == 49);
        const Vec2 anchor{10.5,20.5};
        SceneView view{anchor,IsoYaw,0,1.3,2.6,1,IsoTileFocal,200,32,800,400,true,400};
        for(const auto offset:std::array<Vec2,4>{{{1,0},{0,1},{-2,3},{.25,-.75}}}) {
            const auto v=WorldProbeProject(view,{anchor+offset,0,0,0},1);
            const Vec2 screen{(v.x+1)*400,(v.y+1)*200};
            assert(std::abs(screen.x-(400+32*(offset.x-offset.y)))<1e-4);
            assert(std::abs(screen.y-(200+16*(offset.x+offset.y)))<1e-4);
            const auto back=IsoGroundFromScreen(screen,{400,200},IsoTileFocal,anchor);
            assert(std::hypot(back.x-anchor.x-offset.x,back.y-anchor.y-offset.y)<1e-5);
        }
        const auto ground=WorldProbeProject(view,{anchor,0,0,0},1);
        const auto above=WorldProbeProject(view,{anchor,1,0,0},1);
        assert(ground.w==1&&above.w==1&&above.y<ground.y&&above.z<ground.z);
        const auto camera=BuildWorldCameraPush(view,.8f);
        assert(camera.projectionMode==1&&camera.originX==0&&camera.isoDepthScale>0);
        view.isometric=false;assert(BuildWorldCameraPush(view,1).projectionMode==0);
    }
    {
        ArchitectureCollisionGrid grid;
        const auto vertical=[](double x,double y,double z) {
            PropVolume mesh;TownVolumeFace f{};
            f.vertices={MeshVertex{{x,y},z,0,0},MeshVertex{{x,y+1},z,0,0},MeshVertex{{x,y},z+1,0,0}};
            mesh.faces.push_back(f);return mesh;
        };
        grid.Reset(20,20);grid.Open(5*20+5);
        assert(grid.At(5,5)==ArchitectureCollision::Open);
        grid.Add(vertical(5.5,5,0));assert(grid.At(5,5)==ArchitectureCollision::Blocked);
        assert(grid.At(6,5)==ArchitectureCollision::Native);
        grid.Open(5*20+5);assert(grid.At(5,5)==ArchitectureCollision::Blocked);
        grid.Reset(20,20);grid.Add(vertical(7.5,5,0));
        assert(grid.At(5,5)==ArchitectureCollision::Native&&grid.At(7,5)==ArchitectureCollision::Blocked);
        grid.Reset(20,20);grid.Add(vertical(7.5,5,2));assert(grid.At(7,5)==ArchitectureCollision::Native);
        // An open interior is part of model ownership but not a collision wall.
        const auto quad=[](double x,double y,double z,double w,double d) {
            PropVolume mesh;TownVolumeFace f{},g{};
            f.vertices={MeshVertex{{x,y},z,0,0},MeshVertex{{x+w,y},z,0,0},MeshVertex{{x+w,y+d},z,0,0}};
            g.vertices={MeshVertex{{x,y},z,0,0},MeshVertex{{x+w,y+d},z,0,0},MeshVertex{{x,y+d},z,0,0}};
            mesh.faces={f,g};return mesh;
        };
        auto building=quad(4,4,0,4,4);
        auto roof=quad(4,4,3,4,4);
        building.faces.insert(building.faces.end(),roof.faces.begin(),roof.faces.end());
        auto wall=vertical(4.5,4,0);
        building.faces.insert(building.faces.end(),wall.faces.begin(),wall.faces.end());
        const auto footprint=MeshFootprint(building);
        assert(footprint.Valid()&&footprint.hull.size()==4);
        assert(FootprintOwnsTile(footprint,5,5)&&!FootprintOwnsTile(footprint,8,5));
        assert(FootprintsOverlap(footprint,MeshFootprint(quad(5,5,.3,.5,.5))));
        assert(!FootprintsOverlap(footprint,MeshFootprint(quad(8.01,5,.3,.5,.5))));
        assert(!FootprintsOverlap(footprint,MeshFootprint(quad(5,5,4,.5,.5))));
        grid.Reset(20,20);
        for(int x=0;x<20;++x)for(int y=0;y<20;++y)
            if(FootprintOwnsTile(footprint,x,y))grid.Open(size_t(x)*20+y);
        grid.Add(building);
        assert(grid.At(4,4)==ArchitectureCollision::Blocked&&grid.At(6,6)==ArchitectureCollision::Open);
        auto leafy=vertical(9.5,9,0);leafy.faces.front().foliage=true;grid.Add(leafy);
        assert(grid.At(9,9)==ArchitectureCollision::Native);
        assert(ResolveSurfaceCollision(SurfaceType::Native,true,false,int(grid.GameplayAt(4,4,true)),false).collision==1);
        assert(ResolveSurfaceCollision(SurfaceType::Native,true,false,int(grid.GameplayAt(4,4,false)),false).collision==1);
        assert(ResolveSurfaceCollision(SurfaceType::Native,true,false,int(grid.GameplayAt(6,6,true)),true).collision==0);
        assert(grid.Count(ArchitectureCollision::Open)>0);
        // The old radius misses any thin wall running between the centers of
        // adjacent tiles. A shifted box with a door must block all four faces,
        // in either triangle winding, without filling its interior or opening.
        auto addWall=[](PropVolume &mesh,Vec2 a,Vec2 b,bool reverse=false) {
            TownVolumeFace f{},g{};
            f.vertices={MeshVertex{a,0,0,0},MeshVertex{b,0,0,0},MeshVertex{b,2,0,0}};
            g.vertices={MeshVertex{a,0,0,0},MeshVertex{b,2,0,0},MeshVertex{a,2,0,0}};
            if(reverse){std::swap(f.vertices[0],f.vertices[2]);std::swap(g.vertices[0],g.vertices[2]);}
            mesh.faces.push_back(f);mesh.faces.push_back(g);
        };
        PropVolume shell;
        addWall(shell,{4.05,4.05},{8.95,4.05});
        addWall(shell,{8.95,4.05},{8.95,8.95});
        addWall(shell,{8.95,8.95},{7.05,8.95});
        addWall(shell,{5.95,8.95},{4.05,8.95});
        addWall(shell,{4.05,8.95},{4.05,4.05});
        grid.Reset(20,20);grid.Add(shell);
        assert(grid.At(6,4)!=ArchitectureCollision::Blocked); // reproduced 0.3 gap
        grid.Reset(20,20);grid.Add(shell,true);
        assert(grid.ExtraWallCells()>0);
        assert(grid.At(6,4)==ArchitectureCollision::Blocked);
        assert(grid.At(8,6)==ArchitectureCollision::Blocked);
        assert(grid.At(4,6)==ArchitectureCollision::Blocked);
        assert(grid.At(7,8)==ArchitectureCollision::Blocked);
        assert(grid.At(6,8)!=ArchitectureCollision::Blocked); // door
        assert(grid.At(6,6)!=ArchitectureCollision::Blocked); // interior
        // New navigation separates coarse overlay coverage from actual
        // actor-centered occupancy and checks the traversed edge.
        assert(grid.GameplayAt(6,4,false)!=ArchitectureCollision::Blocked);
        assert(!grid.StepFits({6.5,3.5},{6.5,4.5}));
        assert(!grid.StepFits({8.5,6.5},{9.5,6.5}));
        assert(grid.StepFits({6.5,9.5},{6.5,8.5}));
        assert(grid.Fits({6.5,8.95}));
        assert(!grid.Fits({4.05,6.5}));
        // An opening with jambs in the same tile must remain usable by FPS.
        PropVolume tight;
        addWall(tight,{4.05,8.95},{6.18,8.95});
        addWall(tight,{6.82,8.95},{8.95,8.95});
        ArchitectureCollisionGrid door;door.Reset(20,20);door.Add(tight,true);
        assert(door.At(6,8)==ArchitectureCollision::Blocked);
        assert(door.StepFits({6.5,8.5},{6.5,9.5}));
        assert(door.Fits({6.5,8.95}));
        assert(!door.Fits({6.18,8.95}));
        // A low authored threshold is climbable in both directions. Its
        // actual riser remains geometry, not an unconditional ignored face.
        ArchitectureCollisionGrid stepGrid;
        PropVolume threshold=quad(5.,5.,.24,1.,1.);
        auto riser=quad(5.,5.,.24,1.,1.);
        for(auto &face:riser.faces)for(auto &v:face.vertices) {
            v.height=(v.position.x-5.)*.24;
            v.position.x=5.;
        }
        threshold.faces.insert(threshold.faces.end(),riser.faces.begin(),riser.faces.end());
        stepGrid.Reset(20,20);stepGrid.Add(threshold,true);
        assert(stepGrid.FootHeight({4.5,5.5})==0.);
        assert(std::abs(stepGrid.FootHeight({5.5,5.5})-.24)<1e-8);
        assert(stepGrid.Fits({5.,5.5}));
        assert(stepGrid.TileStepFits(4,5,5,5)&&stepGrid.TileStepFits(5,5,4,5));
        assert(stepGrid.GameplayAt(5,5,false)!=ArchitectureCollision::Blocked);
        assert(stepGrid.StepFits({5.5,5.5},{6.5,5.5}));
        // Raising the feet must not bypass a newly intersected ceiling.
        stepGrid.Add(quad(5.,5.,1.24,1.,1.),true);
        assert(!stepGrid.Fits({5.5,5.5})&&!stepGrid.TileStepFits(4,5,5,5));
        // A high platform is not a climbable threshold; a bare solid wall
        // of the same low height remains blocking without a support top.
        stepGrid.Reset(20,20);stepGrid.Add(quad(5.,5.,.55,1.,1.),true);
        assert(stepGrid.FootHeight({5.5,5.5})==0.&&!stepGrid.Fits({5.5,5.5}));
        stepGrid.Reset(20,20);stepGrid.Add(riser,true);
        assert(!stepGrid.Fits({5.,5.5}));
        // Non-authored generated props still use their original occupancy.
        stepGrid.Reset(20,20);stepGrid.Add(threshold,false);
        assert(stepGrid.GameplayAt(5,5,true)==ArchitectureCollision::Blocked);
        assert(stepGrid.FootHeight({5.5,5.5})==0.);
        stepGrid.Reset(20,20);assert(stepGrid.FootHeight({5.5,5.5})==0.);
        PropVolume reversed;
        addWall(reversed,{4.05,4.05},{8.95,4.05},true);
        addWall(reversed,{8.95,4.05},{8.95,8.95},true);
        addWall(reversed,{8.95,8.95},{7.05,8.95},true);
        addWall(reversed,{5.95,8.95},{4.05,8.95},true);
        addWall(reversed,{4.05,8.95},{4.05,4.05},true);
        ArchitectureCollisionGrid other;other.Reset(20,20);other.Add(reversed,true);
        for(int x=0;x<20;++x)for(int y=0;y<20;++y)assert(grid.At(x,y)==other.At(x,y));
        PropVolume diagonal;addWall(diagonal,{3.1,3.8},{7.9,8.6});
        grid.Reset(20,20);grid.Add(diagonal,true);
        assert(grid.At(3,3)==ArchitectureCollision::Blocked&&grid.At(4,4)==ArchitectureCollision::Blocked
            &&grid.At(7,8)==ArchitectureCollision::Blocked);
        grid.Reset(20,20);grid.Add(vertical(5.5,5,2),true);grid.Add(leafy,true);
        assert(grid.Count(ArchitectureCollision::Blocked)==0);


    }

    {
        const std::string source=R"({"asset":{"version":"2.0"},"buffers":[{"byteLength":36}],"bufferViews":[{"buffer":0,"byteLength":36}],"accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"}],"meshes":[{"primitives":[{"attributes":{"POSITION":0},"material":0}]}],"materials":[{"pbrMetallicRoughness":{"baseColorFactor":[1,0,0,1]}}],"nodes":[{"mesh":0,"translation":[2,0,3]}],"scenes":[{"nodes":[0]}],"scene":0})";
        auto make=[&](std::string json){
            std::vector<uint8_t> bytes;
            auto put=[&](uint32_t val){for(int i=0;i<4;++i)bytes.push_back(uint8_t(val>>(8*i)));};
            while(json.size()%4)json+=' ';
            put(0x46546c67);put(2);put(uint32_t(28+json.size()+36));put(uint32_t(json.size()));put(0x4e4f534a);
            bytes.insert(bytes.end(),json.begin(),json.end());
            put(36);put(0x004e4942);
            for(float f:{0.f,0.f,0.f,1.f,0.f,0.f,0.f,1.f,1.f}){uint32_t bits;std::memcpy(&bits,&f,4);put(bits);}
            return bytes;
        };
        TownVolumePalette palette{};ArchitectureModel model{ArchitectureKind::Prop,1,1,1,{},{}};
        std::string error;auto glb=make(source);
        assert(ParseGlbModel(glb,palette,{},model,error));
        assert(model.custom&&model.faces.size()==1&&model.uv.size()==3&&model.customMaterials);
        assert(model.width==1&&model.depth==1&&model.height==1);
        auto bad=glb;bad.pop_back();assert(!ParseGlbModel(bad,palette,{},model,error));
        auto external=source;external.replace(external.find("byteLength"),10,"uri");
        assert(!ParseGlbModel(make(external),palette,{},model,error));
    }
    {
        assert(NativeFacing(0)==7);
        assert(NativeFacing(23*FacingStep/45)==0);
        assert(NativeFacing(359*FacingStep/45)==7);
        for(unsigned i=0;i<8;++i)assert(NativeFacing(FacingYaw(i))==i);
        assert(FacingSector(-FacingStep/2)==0);
        ViewSelection v;
        v=Switch3DCamera(v,true);assert(!v.fps&&!v.iso&&v.preferIso);
        v=ToggleLegacyView(v,true);assert(!v.fps&&v.iso);
        v=Switch3DCamera(v,true);assert(v.fps&&!v.iso);
        v=Switch3DCamera(v,true);assert(!v.fps&&v.iso);
        v=ToggleLegacyView(v,true);assert(!v.fps&&!v.iso&&v.preferIso);
        v=ToggleLegacyView(v,true);assert(v.iso&&!v.fps);
        v=Switch3DCamera(v,false);assert(v.fps&&!v.iso);
        v=ToggleLegacyView(v,false);assert(!v.fps&&!v.iso);
        v=ToggleLegacyView(v,false);assert(v.fps&&!v.iso);
        const auto safe=EditorCutoutArea((320u<<16)|410u,1039);
        assert(safe.left==34&&safe.right==43);
        assert(EditorCutoutArea(0,1039).left==0);
    }

    {
        struct Target {
            const void *surface;
            NativeUiRect region;
            int w() const { return region.w; }
            int h() const { return region.h; }
        };
        NativeUiCaptureState capture;
        std::array<uint8_t, 65536> blend {};
        for (int height = 1; height <= 7; ++height) {
            for (int width = 1; width <= 7; ++width) {
                for (int panel : {0, 3}) {
                    constexpr int Width = 12;
                    constexpr int Height = 10;
                    const Target view {&capture, {1, 1, Width - 1, height}};
                    capture.Begin(view.surface, Width, Height);
                    std::vector<uint8_t> pixels(Width * Height);
                    for (size_t i = 0; i < pixels.size(); ++i)
                        pixels[i] = static_cast<uint8_t>(i % 39);
                    const auto source = pixels;
                    assert(capture.Zoom2x(view, panel, width, height));
                    assert(!capture.frame.failed && capture.frame.commands.size() == 1);
                    ReplayIndexedUi(capture.frame, pixels, blend.data());

                    auto expected = source;
                    // Independent bottom-right traversal, as in the CPU blit.
                    for (int dy = height - 1; dy >= 0; --dy) {
                        for (int dx = width - 1; dx >= 0; --dx) {
                            const int sx = (width - 1) / 2 - (width - 1 - dx) / 2;
                            const int sy = (height - 1) / 2 - (height - 1 - dy) / 2;
                            expected[(1 + dy) * Width + 1 + panel + dx] = source[(1 + sy) * Width + 1 + sx];
                        }
                    }
                    assert(pixels == expected);

                    std::vector<uint32_t> words;
                    const auto packet = capture.frame.Append(words, blend.data(), 65536);
                    const auto record = words[packet.header + 4];
                    assert(words[record] == 6);
                    assert(words[record + 5] == 1 && words[record + 6] == 1);
                    assert(words[record + 7] == (256U | unsigned((width & 1) | ((height & 1) << 1))));
                }
            }
        }

        const Target clipped {&capture, {0, 0, 6, 5}};
        capture.Begin(clipped.surface, 6, 5);
        assert(capture.Zoom2x(clipped, -1, 7, 5));
        assert(!capture.frame.failed && capture.frame.commands.front().arg == 1);
        assert(capture.frame.commands.front().flags == 2);
        assert(capture.Copy(clipped, 0, 0, 2, 1, 4, 0));
        assert(!capture.frame.failed);
        std::vector<uint8_t> pixels(30, 0);
        pixels[3] = 77;
        ReplayIndexedUi(capture.frame, pixels, blend.data());
        assert(pixels[0] == 77 && pixels[1] == 77);
        assert(capture.Copy(clipped, 2, 0, 2, 1, 0, 0));
        assert(!capture.frame.failed && capture.frame.commands.back().targetReadDepth == 3);
        pixels.assign(30, 0);
        pixels[3] = 77;
        ReplayIndexedUi(capture.frame, pixels, blend.data());
        assert(pixels[2] == 77 && pixels[3] == 77);
        for (unsigned depth = 4; depth <= NativeUiTargetReadLimit; ++depth) {
            assert(capture.Copy(clipped, 2, 0, 2, 1, 2, 0));
            assert(!capture.frame.failed && capture.frame.commands.back().targetReadDepth == depth);
        }
        assert(capture.Copy(clipped, 2, 0, 2, 1, 2, 0));
        assert(capture.frame.failed);
    }

    {
        using devilution::TileType;
        using devilution::VisitDunTileRuns;
        using devilution::DunFrameWidth;
        std::array<uint8_t, 1024> packed {};
        const auto checkShape = [&](TileType tile, int height, bool left, bool diamond, bool trapezoid, int size) {
            int rows = 0;
            int consumed = 0;
            assert(VisitDunTileRuns(tile, packed.data(), height, [&](int row, int x, const uint8_t *source, int width) {
                const int expected = diamond ? 2 * std::min(row + 1, height - row)
                    : trapezoid && row < 16 ? 2 * (row + 1) : DunFrameWidth;
                assert(row == rows++ && width == expected);
                assert(x == (left ? DunFrameWidth - expected : 0));
                assert(source == packed.data() + consumed);
                consumed += width;
            }));
            assert(rows == height && consumed == size);
        };
        checkShape(TileType::Square, 32, false, false, false, 1024);
        checkShape(TileType::LeftTriangle, 31, true, true, false, 512);
        checkShape(TileType::RightTriangle, 31, false, true, false, 512);
        checkShape(TileType::LeftTrapezoid, 32, true, false, true, 784);
        checkShape(TileType::RightTrapezoid, 32, false, false, true, 784);

        const uint8_t runs[] { 254, 2, 0, 7, 228, 224 };
        int count = 0;
        assert(VisitDunTileRuns(TileType::TransparentSquare, runs, 2,
            [&](int row, int x, const uint8_t *source, int width) {
                assert(row == 0 && x == 2 && width == 2 && source[0] == 0 && source[1] == 7);
                ++count;
            }));
        assert(count == 1);
        const uint8_t invalid[] { 33 };
        assert(!VisitDunTileRuns(TileType::TransparentSquare, invalid, 1,
            [](int, int, const uint8_t *, int) { assert(false); }));
    }

    {
        SceneFrame video;
        NativeUiFrame commands;
        const std::vector<uint8_t> indices { 0, 3, 255, 254, 0, 7 };
        assert(!PrepareIndexedVideoFrame(video, commands, nullptr, 3, 2));
        assert(!PrepareIndexedVideoFrame(video, commands, indices.data(), 3, 721));
        assert(PrepareIndexedVideoFrame(video, commands, indices.data(), 3, 2));
        const auto geometry = BuildWorldProbeGeometry(video, true, true);
        assert(geometry.width == 3 && geometry.height == 2);
        assert(geometry.skyVertices == 6);
        std::array<uint8_t, 65536> blend {};
        std::vector<uint8_t> output(indices.size(), 42);
        ReplayIndexedUi(commands, output, blend.data());
        assert(output == indices);
        const uint8_t next[] { 9 };
        assert(PrepareIndexedVideoFrame(video, commands, next, 1, 1));
        output.assign(1, 42);
        ReplayIndexedUi(commands, output, blend.data());
        assert(output[0] == 9 && commands.commands.size() == 1 && commands.payload.size() == 1);
    }

}

FP_PROBE_NOINLINE static void TestPresentationAndUiFixtures()
{
    // Pending direct SurfaceView must never select the legacy GPU readback.
    RendererFrameState render;
    auto route=render.Observe(RenderRequest::Vulkan,true,false);
    assert(route.route==RenderRoute::VulkanSurfaceWait && route.startedWait);
    assert(!render.Observe(RenderRequest::Vulkan,true,false).startedWait);
    route=render.Observe(RenderRequest::Vulkan,true,true);
    assert(route.route==RenderRoute::VulkanDirect && route.resumedDirect);
    assert(!render.Observe(RenderRequest::Vulkan,true,true).resumedDirect);
    assert(render.Observe(RenderRequest::Vulkan,false,true).route==RenderRoute::VulkanUnported);
    assert(render.Observe(RenderRequest::Vulkan,false,false,true).route==RenderRoute::ExplicitBridge);
    assert(render.Observe(RenderRequest::Vulkan,true,false).startedWait);
    render.ResetSurface();
    assert(!render.Observe(RenderRequest::Vulkan,true,true).resumedDirect);
    render.MarkFailed();
    render.ResetSurface();
    assert(render.Observe(RenderRequest::Vulkan,true,true).route==RenderRoute::VulkanRetry);
    assert(render.Observe(RenderRequest::Cpu,true,true).route==RenderRoute::CpuManual);
    render.Retry();
    assert(render.Observe(RenderRequest::Vulkan,true,true).route==RenderRoute::VulkanDirect);
    VisualReplacementLayer replacements;
    assert(!replacements.Contains(0) && !replacements.Add(0));
    const auto forge=TownBuildingVisualKey(0);
    assert(replacements.Add(forge) && replacements.Contains(forge));
    assert(!replacements.Add(forge) && !replacements.Contains(TownBuildingVisualKey(1)));
    assert(!VisualReplacementLayer{}.Contains(forge));
    const auto lab=LabGeometry::Synthetic();
    assert(lab->indices.size()==LabGeometry::SyntheticTriangles*3 && lab->clusters.size()==1);
    const auto nativeLab=MakeNativeGeometryLabScene(nullptr,100000,120,false,true,true,0);
    assert(nativeLab.active && !nativeLab.geometry && !nativeLab.clay && !nativeLab.worldReplacement
        && !nativeLab.raw && nativeLab.frustum && nativeLab.sustained && nativeLab.cap==120);
    const auto rawLab=MakeNativeGeometryLabScene(lab,100000,60,true,false,false,-1);
    assert(rawLab.active && rawLab.geometry==lab && rawLab.raw && !rawLab.clay && !rawLab.worldReplacement);
    const auto persistentLab=MakeNativeGeometryLabScene(lab,100000,60,false,true,false,-1);
    assert(persistentLab.active && persistentLab.geometry==lab && !persistentLab.raw
        && !persistentLab.clay && !persistentLab.worldReplacement);
    for (size_t i=0;i<lab->indices.size();i+=3) {
        const auto &a=lab->vertices.at(lab->indices[i]);
        const auto &b=lab->vertices.at(lab->indices[i+1]);
        const auto &c=lab->vertices.at(lab->indices[i+2]);
        assert((b.x-a.x)*(c.y-a.y)>0);
    }
    SceneView labView {};
    labView.width=640;labView.height=360;labView.horizon=180;labView.focal=320;
    labView.farPlane=24;
    assert(LabClusterVisible({0,3,0,{-1,-1,-1},{2,1,1}},labView));
    const auto forward=Forward(labView.yaw);
    const std::array<float,3> behind{float(-10*forward.x),float(-10*forward.y),0};
    assert(!LabClusterVisible({0,3,0,behind,behind},labView));
    std::istringstream malformed("GE82");
    try { LabGeometry::ReadClay(malformed);assert(false); } catch (const std::runtime_error &) {}
    const auto fit=DirectPresentationRect(1920,1080,1000,500,false);
    assert(fit.x==0&&fit.y==60&&fit.w==1920&&fit.h==960);
    const auto integer=DirectPresentationRect(1920,1080,1000,500,true);
    assert(integer.x==460&&integer.y==290&&integer.w==1000&&integer.h==500);
    const auto down=DirectPresentationRect(500,500,1000,500,true);
    assert(down.x==0&&down.y==125&&down.w==500&&down.h==250);
    const auto itemCorners=DirectItemCorners(100,200,20,40,2,0,40);
    assert(itemCorners[0][0]==80&&itemCorners[0][1]==120);
    assert(itemCorners[2][0]==120&&itemCorners[2][1]==200);
    const auto rotatedItem=DirectItemCorners(0,0,2,2,1,1.5707963267948966,1);
    assert(std::abs(rotatedItem[0][0]-1)<0.0001f&&std::abs(rotatedItem[0][1]+1)<0.0001f);
    assert(DirectPremultiply(255,128,64,128)==DirectRgba(128,64,32,128));
    assert(DirectPremultiply(255,255,255,0)==0);
    assert(DirectPremultiply(12,34,56,255)==DirectRgba(12,34,56,255));
    assert(DirectHalfOver(0,0,0,0)==0x80000000u);
    assert(DirectHalfOver(0x80000000u,0,0,0)==0xc0000000u);
    // Native UI preserves covered index zero and 254, and transparent CLX
    // runs crossing rows, rather than keying a composed CPU framebuffer.
    const uint8_t clx[]={0xfe,0,254,1,0xbd,7,1};
    std::vector<uint16_t> art;
    assert(DecodeNativeUiClx(clx,sizeof(clx),3,2,nullptr,art));
    assert((art==std::vector<uint16_t>{263,263,0,256,510,0}));
    // Keep this translation table separate from the later world sprite witness.
    uint8_t uiTrn[256]{};
    for(unsigned i=0;i<256;++i)uiTrn[i]=uint8_t(255-i);
    assert(DecodeNativeUiClx(clx,sizeof(clx),3,2,uiTrn,art));
    assert(art[3]==511&&art[4]==257&&art[5]==0);
    const uint8_t bad[]={0xff};
    assert(!DecodeNativeUiClx(bad,sizeof(bad),1,1,nullptr,art));
    struct TestSurface {
        const void *surface;
        NativeUiRect region;
        int w()const{return region.w;}
        int h()const{return region.h;}
    };
    NativeUiCaptureState capture;
    int target=0,other=0;
    TestSurface sub{&target,{10,20,20,20}},offscreen{&other,{0,0,16,16}};
    capture.Begin(&target,64,64);
    assert(!capture.Solid(offscreen,0,0,10,10,1));
    assert(capture.Solid(sub,-3,-4,8,8,254));
    const auto &rect=capture.frame.commands[0].rect;
    assert(rect.x==10&&rect.y==20&&rect.w==5&&rect.h==4);
    assert(capture.Pixels(sub,-1,0,3,1,false,[](int x,int){return uint16_t(256+x);}));
    assert(capture.frame.payload[0]==(257u|(258u<<16)));
    assert(capture.Map(sub,0,0,3,3,uiTrn));
    assert(capture.Solid(sub,0,0,2,2,7,true));
    assert(capture.Copy(sub,0,10,3,3,10,20));
    capture.depth=.5f;
    assert(capture.Solid(sub,2,3,4,1,0));
    capture.depth=-1;
    assert(capture.frame.labels.size()==1&&capture.frame.labels[0].depth==.5f);
    assert(capture.frame.commands.size()==5&&!capture.frame.failed);
    std::vector<uint8_t> blend(65536);
    blend[7*256+254]=42;
    std::vector<uint32_t> packetWords{123};
    const auto packet=capture.frame.Append(packetWords,blend.data(),100000);
    NativeUiPacketCache uiCache;
    for (size_t base : { 0U, 0U, 7U, 7U }) {
        std::vector<uint32_t> cached(base, 42), expected = cached;
        const auto actualUi = uiCache.Append(capture.frame, cached, blend.data(), 100000);
        const auto expectedUi = capture.frame.Append(expected, blend.data(), 100000);
        assert(cached == expected && actualUi.header == expectedUi.header && actualUi.payload == expectedUi.payload);
    }
    auto changedBlend = blend;
    changedBlend[0] ^= 1;
    std::vector<uint32_t> changedUi(7, 42), expectedUi(7, 42);
    uiCache.Append(capture.frame, changedUi, changedBlend.data(), 100000);
    capture.frame.Append(expectedUi, changedBlend.data(), 100000);
    assert(changedUi == expectedUi);
    constexpr uint32_t UiBase = ResidentWorldMaterials::UiBase;
    std::vector<uint32_t> sparseUi;
    const auto sparsePacket = uiCache.Append(capture.frame, sparseUi, blend.data(), 100000, UiBase);
    assert(sparsePacket.header == UiBase && sparsePacket.payload > UiBase + 8 + blend.size() / 4);
    assert(sparseUi[3] >= UiBase && sparseUi[4] >= UiBase && sparseUi[5] >= UiBase);
    std::vector<uint32_t> reusedUi;
    uiCache.Append(capture.frame, reusedUi, blend.data(), 100000, UiBase);
    assert(reusedUi == sparseUi);
    for (const uint32_t base : { 0U, UiBase }) {
        NativeUiFrame mutableUi = capture.frame;
        NativeUiPacketCache layoutCache;
        const auto parity = [&](size_t prefix) {
            std::vector<uint32_t> cached(prefix, 42), reference = cached;
            const auto one = layoutCache.Append(mutableUi, cached, changedBlend.data(), 100000, base);
            const auto two = mutableUi.Append(reference, changedBlend.data(), 100000, base);
            assert(cached == reference && one.header == two.header && one.payload == two.payload);
        };
        parity(5);
        parity(5);
        assert(layoutCache.exactHits == 1);
        assert(!mutableUi.commands.empty() && !mutableUi.payload.empty());
        mutableUi.payload[0] ^= 1;
        mutableUi.commands[0].op = NativeUiOp::Copy;
        mutableUi.commands[0].arg = 2;
        mutableUi.commands[0].sourceY = 3;
        mutableUi.commands[0].flags = 1;
        changedBlend[7] ^= 42;
        parity(5);
        assert(layoutCache.layoutHits == 1);
        mutableUi.commands[0].rect = { 1, 1, 2, 2 };
        parity(5);
        auto &rect = mutableUi.commands[0].rect;
        rect.w = 1;
        parity(5);
        assert(mutableUi.commands.size() > 1);
        std::swap(mutableUi.commands[0], mutableUi.commands[1]);
        parity(5);
        mutableUi.payload.push_back(1);
        parity(5);
        mutableUi.commands.pop_back();
        parity(5);
        parity(0);
        assert(layoutCache.layoutMisses == 6);
        layoutCache = {};
        parity(0);
        assert(layoutCache.layoutMisses == 1);
    }
    NativeUiFrame shared;
    shared.Reset(40, 2);
    std::array<uint8_t,65536> sharedBlend{};
    for (unsigned source=0;source<256;++source)
        for (unsigned destination=0;destination<256;++destination)
            sharedBlend[source*256+destination]=uint8_t(source+destination);
    std::array<uint8_t,256> remap{};
    for (unsigned index=0;index<256;++index) remap[index]=uint8_t(index+1);
    shared.Add({ {0,0,4,1},NativeUiOp::Solid,7 });
    shared.Pixels({0,0,4,1},NativeUiOp::Pixels,-1,[](int x,int) {
        constexpr uint16_t texels[]{0,256,510,260};
        return texels[x];
    });
    shared.Add({ {0,0,1,1},NativeUiOp::BlendSolid,8 });
    shared.Pixels({2,0,2,1},NativeUiOp::BlendPixels,-1,[](int x,int) { return x==0 ? 259 : 0; });
    shared.Map({2,0,1,1},remap.data(),-1);
    shared.AddCopy({ {32,0,4,1},NativeUiOp::Copy,0,0,1 });
    shared.Add({ {0,0,4,1},NativeUiOp::Solid,99 });
    shared.Add({ {0,1,2,1},NativeUiOp::Pixels,1000,0,0,-1,true });
    std::vector<uint8_t> indexedPixels(80,42);
    ReplayIndexedUi(shared,indexedPixels,sharedBlend.data(),{(511u<<16)|256},1000);
    assert(indexedPixels[32]==15 && indexedPixels[33]==42 && indexedPixels[34]==2 && indexedPixels[35]==4);
    assert(indexedPixels[0]==99 && indexedPixels[40]==0 && indexedPixels[41]==255);
    const auto validPixels=indexedPixels;
    shared.commands.back().arg=999;
    bool badAsset=false;
    try { ReplayIndexedUi(shared,indexedPixels,sharedBlend.data(),{256},1000); }
    catch (const std::invalid_argument &) { badAsset=true; }
    assert(badAsset && indexedPixels==validPixels);
    NativeUiFrame moving;
    moving.Reset(128, 64);
    moving.Add({ { 0, 0, 8, 8 }, NativeUiOp::Solid, 10 });
    moving.Add({ { 32, 0, 8, 8 }, NativeUiOp::BlendSolid, 20 });
    moving.AddCopy({ { 64, 0, 8, 8 }, NativeUiOp::Copy, 0, 0 });
    moving.Add({ { 0, 0, 8, 8 }, NativeUiOp::Solid, 99 });
    NativeUiPacketCache movingCache;
    const auto compareMoving = [&] {
        std::vector<uint32_t> cached, reference;
        movingCache.Append(moving, cached, blend.data(), 100000, UiBase);
        moving.Append(reference, blend.data(), 100000, UiBase);
        assert(cached == reference);
        // Independent per-pixel order witness for the solid, blend and copy
        // stream. The copy must see the earlier source, even across tiles.
        const auto resolve = [&](auto &&self, unsigned x, unsigned limit) -> unsigned {
            unsigned pixel = 2;
            const size_t table = cached[3] - UiBase + (x / NativeUiFrame::Tile) * 2;
            const unsigned count = cached[table + 1];
            for (unsigned i = 0; i < count; ++i) {
                const unsigned id = cached[cached[table] - UiBase + i];
                if (id >= limit) break;
                const size_t record = cached[4] - UiBase + id * 8;
                const unsigned left = cached[record + 1];
                const unsigned width = cached[record + 3];
                if (x < left || x >= left + width) continue;
                const auto op = NativeUiOp(cached[record]);
                const unsigned arg = cached[record + 5];
                if (op == NativeUiOp::Copy) pixel = self(self, arg + x - left, id);
                else if (op == NativeUiOp::BlendSolid) {
                    const unsigned entry = arg * 256 + pixel;
                    pixel = (cached[cached[5] - UiBase + entry / 4] >> (8 * (entry % 4))) & 255;
                } else pixel = arg;
            }
            return pixel;
        };
        std::vector<uint8_t> cpu(size_t(moving.width) * moving.height,2);
        ReplayIndexedUi(moving,cpu,blend.data());
        for (unsigned x = 0; x < moving.width; ++x)
            assert(resolve(resolve,x,unsigned(moving.commands.size()))==cpu[x]);
    };
    compareMoving();
    assert(movingCache.dirtyTiles == 8);
    moving.commands[0].rect.x = 1;
    moving.payload.push_back(42);
    compareMoving();
    assert(movingCache.dirtyTiles == 0);
    assert(movingCache.miss == (NativeUiPacketCache::Rect | NativeUiPacketCache::PayloadSize));
    moving.commands[0].rect.x = 35;
    compareMoving();
    assert(movingCache.dirtyTiles == 2 && movingCache.PeakTileOccupancy() == 2);
    moving.commands.erase(moving.commands.begin() + 1);
    compareMoving();
    assert(movingCache.TileReferences() == 3);
    NativeUiClxCache clxCache;
    std::vector<uint16_t> largeAsset;
    assert(clxCache.Decode(moving, clx, sizeof(clx), 3, 2, uiTrn, largeAsset) != nullptr);
    assert(clxCache.Decode(moving, clx, sizeof(clx), 3, 2, uiTrn, largeAsset) != nullptr);
    assert(moving.clxHits == 1 && moving.clxDecodes == 1);
    uiTrn[7] ^= 1;
    const auto *changedArt = clxCache.Decode(moving, clx, sizeof(clx), 3, 2, uiTrn, largeAsset);
    assert(changedArt != nullptr && moving.clxDecodes == 2);
    assert(DecodeNativeUiClx(clx, sizeof(clx), 3, 2, uiTrn, art) && art == *changedArt);
    NativeUiFrame sourceUi, residentUi;
    sourceUi.Reset(64, 64);
    sourceUi.Pixels({ 0, 0, 32, 16 }, NativeUiOp::BlendPixels, -1, [](int x, int y) { return x + y; });
    sourceUi.Pixels({ 4, 4, 32, 16 }, NativeUiOp::Pixels, .5f, [](int x, int y) { return x + y; });
    sourceUi.Add({ { 0, 0, 2, 2 }, NativeUiOp::Copy, 3, 5, 1, -1 });
    sourceUi.Pixels({ 0, 0, 2, 2 }, NativeUiOp::Pixels, -1, [](int x, int y) { return x + y; });
    ResidentWorldMaterials uiAtlas;
    assert(PackResidentUi(sourceUi, residentUi, [&](const uint32_t *p, size_t count) { return uiAtlas.AddRaw(p, count); }) == 512);
    assert(residentUi.payload.size() == 2 && uiAtlas.raw.size() == 256);
    assert(residentUi.commands[0].residentAsset && residentUi.labels[0].residentAsset);
    assert(residentUi.commands[0].arg == residentUi.labels[0].arg);
    assert(residentUi.commands[1].arg == 3 && residentUi.commands[1].sourceY == 5 && residentUi.commands[1].flags == 1);
    assert(NativeUiArgument(residentUi.labels[0], UiBase) < UiBase);


    assert(packet.header==1&&packetWords[packet.header]==64&&packetWords[packet.header+1]==64);
    assert(packetWords[packet.header+2]==2&&packetWords[packet.header+6]==5);
    const uint32_t lookup=packetWords[packet.header+5],index=7*256+254;
    assert(((packetWords[lookup+index/4]>>((index%4)*8))&255)==42);
    const uint32_t tile=packetWords[packet.header+3];
    assert(packetWords[tile+1]==5);
    for(unsigned i=0;i<5;++i)assert(packetWords[packetWords[tile]+i]==i);
    const uint32_t records=packetWords[packet.header+4];
    assert(packetWords[records+8]==uint32_t(NativeUiOp::Pixels));
    assert(packetWords[records+8+5]==packet.payload);
    assert(capture.Copy(sub,0,15,3,3,10,30));
    assert(!capture.frame.failed && capture.frame.commands.back().targetReadDepth == 2);
    capture.Reset();
    assert(!capture.Active());
}

FP_PROBE_NOINLINE static void TestDiagnosticsAndWorldFixtures()
{
    // Passive diagnostics counts every frame but bounds detailed records.
    // Match production ownership: the bounded diagnostic sample ring is ~850 KiB.
    // Keeping it on the heap avoids exhausting the default Windows 1 MiB stack.
    auto diagnosticStorage = std::make_unique<AutoDiagnostics>();
    auto &diag = *diagnosticStorage;
    ReadbackTotals rbBase;
    rbBase.Add(ReadbackKind::ExplicitProbe,64);
    auto rbNow=rbBase;
    rbNow.Add(ReadbackKind::Bridge,4096);rbNow.Add(ReadbackKind::Shot,2048);
    auto rbDelta=rbNow.Since(rbBase);
    assert(rbDelta.count[0]==1&&rbDelta.bytes[0]==4096);
    assert(rbDelta.count[1]==1&&rbDelta.bytes[1]==2048&&rbDelta.count[2]==0);
    DiagFrame df;
    df.tick=1;df.mask=1;df.backend=DiagBackend::Direct;df.requested=true;
    df.draw=20;df.interval=25;df.vertexCapacity=1024;
    diag.Frame(df);
    df.tick=2;df.mask=(1u<<1)|(1u<<11);df.backend=DiagBackend::Bridge;
    df.draw=50;df.interval=50;df.rb=rbDelta;df.allocationBytes=8192;
    diag.Frame(df);
    df.tick=3;df.backend=DiagBackend::Dropped;df.rb={};
    diag.Failure(df.tick,df.level,df.mask,"test\nerror");
    diag.Frame(df);
    assert(diag.total.frames==3&&diag.total.backends[2]==1&&diag.total.backends[3]==1&&diag.total.backends[4]==1);
    assert(diag.ui[1].frames==2&&diag.ui[1].transitions==1&&diag.ui[11].rb.bytes[0]==4096);
    assert(diag.total.rb.count[0]==1&&diag.total.rb.bytes[1]==2048&&diag.Fallbacks==1);
    assert(diag.total.intervalMin==25&&diag.total.intervalMax==50&&diag.peakAllocation==8192);
    df.backend=DiagBackend::Direct;df.mask=1;
    for(unsigned i=0;i<700;++i){df.tick=1000ULL*(i+1);diag.Frame(df);}
    std::ostringstream diagnosticsText;
    diag.Presentation(FrameProducer::Video, RenderRoute::VulkanSurfaceWait);
    diag.Presentation(FrameProducer::Video, RenderRoute::VulkanDirect);
    diag.Presentation(FrameProducer::Video, RenderRoute::VulkanDirect);
    diag.Presentation(FrameProducer::Menu, RenderRoute::CpuManual);
    diag.presentationIo.Add(true, PresentationIoKind::SdlFrameUpload, 4096);
    diag.presentationIo.Add(true, PresentationIoKind::SdlFrameUpload, 2048);
    diag.presentationIo.Add(false, PresentationIoKind::SdlFrameUpload, 1024);
    diag.presentationIo.Add(true, PresentationIoKind::VulkanDirect);
    assert(PresentationPayload(640, 480, 4) == 1228800);
    assert(PresentationPayload(-1, 480, 4) == 0);
    for(unsigned i=0;i<300;++i)diag.workshop.Add({WorkshopAction::Generate,WorkshopOutcome::Ok,10,20,30,40,2,64});
    diag.workshop.Add({WorkshopAction::Generate,WorkshopOutcome::Rejected,80,0,0,0,0,128});
    diag.workshopAndroidIo="seq=2 last=recipe_exported";
    diag.Write(diagnosticsText,rbNow);
    assert(diagnosticsText.str().find("ACTOR_WORKSHOP_OP action=generate ok=300 rejected=1 deferred=0 partial=0 total_us=3080 max_us=80 bytes=6000 peak_cells=30 peak_faces=40 peak_strokes=2 last_resolution=128")!=std::string::npos);
    assert(diagnosticsText.str().find("ACTOR_WORKSHOP_ANDROID seq=2 last=recipe_exported")!=std::string::npos);
    assert(diagnosticsText.str().find("PRESENT_IO requested=vulkan operation=sdl_frame_upload calls=2 payload_bytes=6144") != std::string::npos);
    assert(diagnosticsText.str().find("PRESENT_IO requested=cpu operation=sdl_frame_upload calls=1 payload_bytes=1024") != std::string::npos);
    assert(diagnosticsText.str().find("PRESENT_IO requested=vulkan operation=vulkan_direct calls=1 payload_bytes=0") != std::string::npos);
    assert(diagnosticsText.str().find("PRESENT_DECISION producer=video cpu_manual=0 cpu_unported=0 cpu_surface_wait=0 cpu_vulkan_failed=0 vulkan_direct=2 explicit_bridge=0 vk_surface_wait=1") != std::string::npos);
    assert(diagnosticsText.str().find("PRESENT_DECISION producer=menu cpu_manual=1") != std::string::npos);
    assert(diag.total.frames==703);
    assert(diagnosticsText.str().find("SAMPLES total=703 retained=600")!=std::string::npos);
    // A one-off slow frame between periodic samples is retained without
    // changing the all-frame aggregate or requiring a state transition.
    auto stutters = std::make_unique<AutoDiagnostics>();
    DiagFrame stutter;
    stutter.backend=DiagBackend::Direct;
    stutter.tick=100;stutter.draw=8;stutter.interval=9;stutters->Frame(stutter);
    stutter.tick=110;stutters->Frame(stutter);
    stutter.tick=140;stutter.draw=30;stutter.interval=30;stutters->Frame(stutter);
    stutter.tick=150;stutter.draw=8;stutter.interval=9;stutters->Frame(stutter);
    std::ostringstream stutterText;stutters->Write(stutterText,{});
    assert(stutters->total.frames==4);
    assert(stutterText.str().find("SAMPLES total=2 retained=2")!=std::string::npos);
    assert(diagnosticsText.str().find("test error")!=std::string::npos);
    assert(diagnosticsText.str().find("PROCESS_READBACK bridge=1 bytes=4096")!=std::string::npos);
    auto presentation = std::make_unique<AutoDiagnostics>();
    DiagFrame timed;
    timed.backend=DiagBackend::Direct;
    timed.interval=10;
    timed.draw=8;
    timed.gpuTimed=true;
    timed.gpuMs=2;
    timed.vertexUploaded=400;
    timed.v79.labMode=2;
    timed.v79.labSubmitted=100000;
    timed.v79.gpuPreviousSamples=1;
    presentation->Frame(timed);
    timed.v79.labTimed=true;
    for (unsigned mode=0;mode<3;++mode) {
        timed.overlayMode=mode;
        timed.tick+=10;
        presentation->Frame(timed);
    }
    assert(presentation->total.frames==4 && presentation->total.vertexUploaded==1600);
    assert(presentation->lab[1].frames==3 && presentation->lab[1].intervals==2 && presentation->lab[1].gpuSamples==2);
    assert(presentation->lab[1].v79.labSubmitted==300000 && presentation->lab[1].vertexUploaded==1200);
    const auto frozen=std::make_unique<AutoDiagnostics>(*presentation);
    presentation->Frame(timed);
    assert(frozen->total.frames==4 && presentation->total.frames==5);
    std::ostringstream snapshot;
    frozen->Write(snapshot,{});
    assert(snapshot.str().find("OVERLAY_FRAMES off=1 minimal=2 debug=1")!=std::string::npos);
    assert(snapshot.str().find("GEOMETRY_LAB PERSISTENT BURST")!=std::string::npos);
    const auto reportDirectory=std::filesystem::temp_directory_path()/
        ("helys-report-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(std::filesystem::create_directory(reportDirectory));
    const auto reportPath=(reportDirectory/"report.txt").string();
    assert(WriteDiagnosticReportAtomically(reportPath,[](std::ostream &out){out<<"valid";}));
    assert(!WriteDiagnosticReportAtomically(reportPath,[](std::ostream &out){
        out<<"incomplete";
        out.setstate(std::ios::badbit);
    }));
    {
        std::ifstream input(reportPath);
        std::string value;
        input>>value;
        assert(value=="valid");
    }
    assert(std::filesystem::remove(reportDirectory/"report.txt"));
    assert(std::filesystem::remove(reportDirectory));
    // Synthetic memory properties: prefer cached+coherent, then cached
    // noncoherent, then coherent, and never an incompatible memory type.
    constexpr uint32_t V=2,C=4,H=8;
    const uint32_t flags[]={1,V|C,V|H,V|C|H,V};
    assert(SelectReadbackMemoryType(31,5,flags,V,C,H)==3);
    assert(SelectReadbackMemoryType(23,5,flags,V,C,H)==2);
    assert(SelectReadbackMemoryType(19,5,flags,V,C,H)==1);
    assert(SelectReadbackMemoryType(17,5,flags,V,C,H)==4);
    bool noHost=false;
    try{SelectReadbackMemoryType(1,5,flags,V,C,H);}catch(const std::runtime_error&){noHost=true;}
    assert(noHost);
    uint32_t highFlags[32]{};highFlags[31]=V|H;
    assert(SelectReadbackMemoryType(uint32_t(1)<<31,32,highFlags,V,C,H)==31);
    SceneFrame scene;
    scene.view={{0,.5},0,0,1,2,1,100,50,32,200,100};
    const auto nearVertex=WorldProbeProject(scene.view,{{.04,.5},1,0,0},1);
    assert(std::abs(nearVertex.z)<1e-6&&std::abs(nearVertex.x)<1e-6&&std::abs(nearVertex.y)<1e-6);
    const auto farVertex=WorldProbeProject(scene.view,{{32,.5},1,0,0},1);
    assert(std::abs(farVertex.z-farVertex.w)<1e-5);
    const auto right=WorldProbeProject(scene.view,{{1,1.5},1,0,0},1);
    assert(std::abs(right.x-right.w)<1e-6);
    for (double yaw : { 0.0, .35, -1.2 }) {
        auto view = scene.view;
        view.yaw = yaw;
        const auto camera = BuildWorldCameraPush(view, .75f);
        for (const auto point : { Vec2 { .04, .5 }, Vec2 { 4, 2 }, Vec2 { -2, 1 } }) {
            const auto reference = WorldProbeProject(view, { point, 0, 0, 0 }, 1);
            const float dx = float(point.x) - camera.lens[0], dy = float(point.y) - camera.lens[1];
            const float depth = dx * camera.axis[0] + dy * camera.axis[1];
            const float lateral = dx * camera.axis[2] + dy * camera.axis[3];
            const float y = camera.depth[1] * depth + camera.lens[3] * camera.depth[0];
            assert(std::abs(reference.w - depth) < 1e-5);
            assert(std::abs(reference.x - lateral * camera.lens[2]) < 1e-5);
            assert(std::abs(reference.z - camera.depth[2] * (depth - .04f)) < 1e-5);
            assert(std::abs(reference.y * .75f - reference.w * .25f - (y * .75f - depth * .25f)) < 1e-5);
        }
    }
    for(double slope:{-10.,-.8,0.,.8,10.}) {
        auto view=scene.view;view.pitch=slope;view.perspectivePitch=true;
        view.horizon=view.height*.5+slope*view.focal;
        const auto camera=BuildWorldCameraPush(view,1);
        const auto basis=PerspectiveBasis::FromSlope(slope);
        const auto vertex=WorldProbeProject(view,{{2*basis.cosine,.5},1+2*basis.sine,0,0},1);
        assert(std::abs(vertex.w-2)<1e-5&&std::abs(vertex.y)<1e-5);
        assert(std::abs(camera.pitchCos-basis.cosine)<1e-6&&std::abs(camera.pitchSin-basis.sine)<1e-6);
        assert(std::abs(camera.depth[1])<1e-6);
    }
    const std::vector<uint8_t> previous(9000, 17);
    auto next = previous;
    assert(WorldDirtyRanges(next.data(), next.size(), previous).empty());
    next[4096] = 18;
    const auto dirty = WorldDirtyRanges(next.data(), next.size(), previous);
    assert(dirty.size() == 1 && dirty.front().offset == 4096 && dirty.front().size == 4096);
    const auto fine = WorldDirtyRanges(next.data(), next.size(), previous, 0, 0, 512);
    assert(fine.size() == 1 && fine.front().offset == 4096 && fine.front().size == 512);
    next.resize(9100);
    const auto grown = WorldDirtyRanges(next.data(), next.size(), previous);
    assert(grown.size() == 1 && grown.front().offset == 4096 && grown.front().size == 5004);
    assert(diag.total.FrameTimePercentile(95) == 50);
    assert(diag.backend[unsigned(DiagBackend::Direct)].frames == 701);
    assert(diagnosticsText.str().find("BACKEND VK_DIRECT") != std::string::npos);
    const auto immutable = WorldDirtyRanges(next.data(), next.size(), previous, 4096, 8192);
    assert(immutable.size() == 1 && immutable.front().offset == 8192);
    assert(diagnosticsText.str().find("schema=23 version=") != std::string::npos);
    { // Actor bench frames are separately reported; native operations survive rollover.
        auto benchStorage=std::make_unique<AutoDiagnostics>();
        auto &bench=*benchStorage;
        DiagFrame sample{};sample.mask=uint64_t(1)<<20;sample.interval=31;
        sample.backend=DiagBackend::Direct;
        bench.Frame(sample);
        bench.workshop.Add({WorkshopAction::NativeSpawn,WorkshopOutcome::Ok,100,0,0,0,0,0});
        for(unsigned i=0;i<1000;++i)bench.Event(i,1,1,"other");
        std::ostringstream report;bench.Write(report,{});
        assert(bench.ui[20].frames==1&&bench.ui[20].FrameTimePercentile(95)==31);
        assert(bench.LatestIntervalForMask(uint64_t(1)<<20)==31&&bench.LatestIntervalForMask(1)==0);
        assert(report.str().find("UI actor_live_bench")!=std::string::npos);
        assert(report.str().find("action=native_spawn ok=1")!=std::string::npos);
    }

    const auto floor=WorldProbeProject(scene.view,{{1,.5},0,0,0},1);
    assert(floor.y>0);
    std::array<WorldProbeVertex,3> clipping{nearVertex,right,farVertex};
    assert(!WorldProbeOutside(clipping));
    for(auto &p:clipping){p.x=2;p.w=1;}
    assert(WorldProbeOutside(clipping));
    assert(WorldProbeDegenerate({MeshVertex{{1,1},0,0,0},MeshVertex{{1,2},1,0,0},MeshVertex{{1,2},1,0,0}}));
    const uint8_t solid=1;
    const auto mat=scene.materials.Intern(&solid,1,1);
    scene.floorFallback=scene.ceiling=scene.wallFallback=mat;
    scene.town=true;scene.x0=1;scene.x1=2;scene.y0=0;scene.y1=1;
    scene.cells.push_back({1,0,mat,{mat,mat},0,false,false});
    WorldTerrainCache terrainCache;
    PackedImageCache imageCache;
    const auto compareWorld = [&] {
        scene.lighting.resize(1);
        const auto reference = BuildWorldProbeGeometry(scene, true, true);
        const auto cached = BuildWorldProbeGeometry(scene, true, true, &terrainCache, &imageCache);
        assert(reference.material.words == cached.material.words);
        assert(reference.vertices.size() == cached.vertices.size());
        for (size_t i = 0; i < reference.vertices.size(); ++i) {
            const auto &a = reference.vertices[i], &b = cached.vertices[i];
            assert(a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w
                && a.u == b.u && a.v == b.v && a.light == b.light && a.image == b.image);
        }
    };
    compareWorld();
    const auto terrainFront = BuildWorldProbeGeometry(scene, true, true, &terrainCache, &imageCache, true);
    scene.view.yaw = 2.8;
    const auto terrainTurned = BuildWorldProbeGeometry(scene, true, true, &terrainCache, &imageCache, true);
    assert(terrainFront.vertices.size() == terrainTurned.vertices.size() && terrainFront.terrain == 2);
    for (size_t i = 0; i < terrainFront.vertices.size(); ++i) {
        const auto &a = terrainFront.vertices[i], &b = terrainTurned.vertices[i];
        assert(a.flags == b.flags && a.x == b.x && a.y == b.y && a.z == b.z);
    }
    scene.view.yaw = 0;
    ResidentWorldMaterials atlas;
    const std::array<uint32_t, 4> raw { 1, 2, 3, 4 };
    const auto rawOffset = atlas.AddRaw(raw.data(), raw.size());
    assert(rawOffset == ResidentWorldMaterials::RawBase);
    assert(atlas.AddRaw(raw.data(), raw.size()) == rawOffset && atlas.raw.size() == raw.size());
    ResidentBillboards entities;
    const SceneEntityId itemId { SceneEntityKind::Item, 6, 123 };
    SceneBillboard item { { 1, 2 }, 0, 1, 2, 0, mat, NoMaterial, 3, 0, 0, 1, 1, itemId };
    std::vector<WorldProbeVertex> entityVertices;
    const auto emitItem = [&] {
        entityVertices.clear();
        entities.Begin();
        entities.Emit(item, item.image, item.translation, entityVertices);
        entities.End();
        assert(entityVertices.size() == 6);
    };
    emitItem();
    assert(entities.created == 1 && entities.revised == 1);
    emitItem();
    assert(entities.reused == 1 && entities.created == 0);
    item.position.x += .25;
    item.light = 6;
    item.image = mat + 1;
    emitItem();
    assert(entities.revised == 1 && entities.created == 0 && entityVertices[0].x == 1.25f
        && entityVertices[0].light == 6 && entityVertices[0].image == mat + 1);
    ++item.entity.incarnation;
    emitItem();
    assert(entities.created == 1 && entities.revised == 1);
    entities.Begin();
    entities.End();
    assert(entities.removed == 1);
    emitItem();
    assert(entities.created == 1);

    GpuBillboardSlots gpuSlots;
    auto otherItem = item;
    ++otherItem.entity.slot;
    otherItem.position.y += 2;
    gpuSlots.Begin();
    const auto itemSlot = gpuSlots.Add(item, item.image, item.translation, 0);
    const auto otherSlot = gpuSlots.Add(otherItem, otherItem.image, otherItem.translation, 1);
    gpuSlots.End();
    assert(itemSlot != otherSlot && gpuSlots.created == 2);
    const auto packedItem = gpuSlots.Records()[itemSlot];
    float model[5];
    std::memcpy(model, packedItem.data(), sizeof(model));
    assert(model[0] == entityVertices[0].x && model[1] == entityVertices[0].y);
    assert(model[2] == entityVertices[2].z && model[3] == entityVertices[0].z && -model[4] == entityVertices[0].w);
    assert(packedItem[5] == item.image && packedItem[6] == item.translation && packedItem[7] == unsigned(item.light));
    gpuSlots.Begin();
    assert(gpuSlots.Add(otherItem, otherItem.image, otherItem.translation, 0) == otherSlot);
    ++item.light;
    assert(gpuSlots.Add(item, item.image, item.translation, 1) == itemSlot);
    gpuSlots.End();
    assert(gpuSlots.reused == 1 && gpuSlots.revised == 1 && gpuSlots.Records()[itemSlot][7] == unsigned(item.light));
    gpuSlots.Begin();
    gpuSlots.Add(otherItem, otherItem.image, otherItem.translation, 0);
    gpuSlots.End();
    assert(gpuSlots.removed == 1);
    ++item.entity.incarnation;
    gpuSlots.Begin();
    assert(gpuSlots.Add(item, item.image + 1, item.translation, 0) == itemSlot);
    gpuSlots.End();
    assert(gpuSlots.created == 1 && gpuSlots.Records()[itemSlot][5] == item.image + 1);

    SceneFrame liveMaterials;
    liveMaterials.lighting.resize(1);
    liveMaterials.materialGeneration = 1;
    const auto oldId = liveMaterials.materials.Intern(&solid, 1, 1);
    WorldMaterialData livePacket;
    livePacket.Init(liveMaterials, &atlas);
    const auto oldResident = livePacket.Add(liveMaterials, oldId);
    liveMaterials.BeginLiveFrame();
    const uint8_t newPixel = 99;
    const auto newId = liveMaterials.materials.Intern(&newPixel, 1, 1);
    livePacket.Init(liveMaterials, &atlas);
    assert(livePacket.Add(liveMaterials, oldId) == oldResident);
    assert(livePacket.Add(liveMaterials, newId) != oldResident);
    SceneFrame newLevel;
    newLevel.lighting.resize(1);
    newLevel.materialGeneration = 2;
    const auto firstNewId = newLevel.materials.Intern(&newPixel, 1, 1);
    assert(firstNewId == oldId);
    livePacket.Init(newLevel, &atlas);
    assert(livePacket.Add(newLevel, firstNewId) != oldResident);
    ResidentTerrain chunks;
    const auto residentFront = BuildWorldProbeGeometry(scene, true, true, nullptr, nullptr, true, &atlas, &chunks);
    const auto firstRevision = chunks.Revision();
    assert(firstRevision && chunks.ChunkCount() == 1 && residentFront.terrain == 2);
    const auto firstMaterial = chunks.Vertices().front().image;
    const auto firstOffset = residentFront.material.words[ResidentWorldMaterials::Table + firstMaterial * 3];
    scene.view.yaw = 3.141592653589793;
    const auto residentBack = BuildWorldProbeGeometry(scene, true, true, nullptr, nullptr, true, &atlas, &chunks);
    assert(chunks.Revision() == firstRevision && residentBack.terrainReused);
    assert(residentBack.terrainDraws.empty());
    assert(residentBack.material.words[ResidentWorldMaterials::Table + firstMaterial * 3] == firstOffset);
    scene.view.yaw = .25;
    scene.cells.front().nativeLight = 3;
    const uint8_t otherPixel = 2;
    const auto otherMaterial = scene.materials.Intern(&otherPixel, 1, 1);
    scene.cells.front().floor = otherMaterial;
    const auto changedResident = BuildWorldProbeGeometry(scene, true, true, nullptr, nullptr, true, &atlas, &chunks);
    assert(chunks.Revision() > firstRevision && chunks.Vertices().front().light == 3);
    assert(changedResident.material.Texel(chunks.Vertices().front().image, 0, 0) == otherPixel);
    assert(changedResident.material.words[ResidentWorldMaterials::Table + firstMaterial * 3] == firstOffset);
    SceneFrame chunkScene;
    chunkScene.view = scene.view;
    chunkScene.town = true;
    chunkScene.lighting.resize(1);
    chunkScene.floorFallback = chunkScene.wallFallback = chunkScene.ceiling = chunkScene.materials.Intern(&solid, 1, 1);
    chunkScene.x0 = -1; chunkScene.x1 = 9; chunkScene.y0 = 0; chunkScene.y1 = 1;
    chunkScene.terrainRevision = 1; chunkScene.lightRevision = 1;
    for (int x = -1; x < 9; ++x)
        chunkScene.cells.push_back({ x, 0, chunkScene.floorFallback,
            { chunkScene.wallFallback, chunkScene.wallFallback }, 3, false, false });
    ResidentTerrain localChunks;
    ResidentWorldMaterials localAtlas;
    WorldMaterialData localPacket;
    localPacket.Init(chunkScene, &localAtlas);
    localChunks.Refresh(chunkScene, localPacket);
    assert(localChunks.ChunkCount() == 3 && localChunks.geometryChunks == 3);
    const auto revisionBeforeLight = localChunks.Revision();
    chunkScene.cells.front().nativeLight = 7;
    ++chunkScene.lightRevision;
    localChunks.Refresh(chunkScene, localPacket);
    const auto lightRanges = localChunks.DirtySince(revisionBeforeLight);
    assert(localChunks.geometryChunks == 0 && localChunks.lightChunks == 1);
    assert(lightRanges.size() == 1 && lightRanges[0].size == 6 * sizeof(WorldProbeVertex));
    assert(localChunks.Vertices().front().light == 7);
    const auto beforeWindowMove = localChunks.Revision();
    chunkScene.x0 = 0;
    chunkScene.cells.erase(chunkScene.cells.begin());
    ++chunkScene.terrainRevision;
    localChunks.Refresh(chunkScene, localPacket);
    assert(localChunks.boundsChanged && localChunks.ChunkCount() == 2);
    assert(localChunks.DirtySince(beforeWindowMove).empty());
    assert(localChunks.Vertices()[6].x == 0);
    chunkScene.cells.front().floorHole = true;
    ++chunkScene.terrainRevision;
    localChunks.Refresh(chunkScene, localPacket);
    assert(localChunks.geometryChunks == 1 && localChunks.lightChunks == 0);
    assert(localChunks.DirtySince(beforeWindowMove).size() == 1);

    compareWorld();
    scene.cells.front().floorHole = true;
    compareWorld();
    scene.cells.front().floorHole = false;
    scene.cells.front().floor = mat;
    scene.cells.front().nativeLight = 0;
    scene.view.yaw = 0;

    // Equal fingerprints still require equal dimensions and source bytes.
    std::vector<uint32_t> collision;
    imageCache.Append({ 1, 1, 42, { 11 } }, collision);
    imageCache.Append({ 1, 1, 42, { 12 } }, collision);
    imageCache.Append({ 1, 1, 42, { 11 } }, collision);
    assert((collision == std::vector<uint32_t> { 11, 12, 11 }));

    // Two separated strips: preserve hole and mirror face zero as TracePanel.
    PanelPixels pixels{};
    for(int y=16;y<112;++y) {
        for(int x=4;x<12;++x)pixels[y*64+x]=1;
        for(int x=32;x<44;++x)pixels[y*64+x]=1;
    }
    const auto panelMat=scene.materials.Intern(pixels.data(),64,128);
    scene.panels.push_back({1,0,0,.12,FindPanelBounds(pixels),panelMat,0});
    size_t panelTriangles=0;
    EmitScenePanelGeometry(scene,scene.panels[0],[&](const WorldSurfaceTriangle &tri) {
        ++panelTriangles;
        assert(tri.image==panelMat&&tri.kind==WorldSurfaceKind::Panel);
        for(const auto &v:tri.vertices) {
            assert(std::abs(v.position.y-(1-v.u))<1e-8);
            assert(v.u<=12.0/64 || v.u>=32.0/64);
            assert(v.position.x>=1&&v.position.x<=1.12+1e-8);
        }
    });
    assert(panelTriangles==24);
    auto second=scene.panels[0];second.face=1;
    EmitScenePanelGeometry(scene,second,[&](const WorldSurfaceTriangle &tri){
        for(const auto &v:tri.vertices)assert(std::abs(v.position.x-(1+v.u))<1e-8);
    });
    size_t terrain=0;
    EmitSceneWorld(scene,[&](const WorldSurfaceTriangle &tri){
        if(tri.kind==WorldSurfaceKind::Floor)++terrain;
    },[](const ScenePanel&){return false;});
    assert(terrain==2);
    auto data=BuildWorldProbeGeometry(scene);
    assert(data.terrain>0&&data.panels>0&&data.width==384&&data.height==192);
    scene.cells[0].floorHole=true;
    data=BuildWorldProbeGeometry(scene);
    assert(data.terrain==0&&data.panels>0);
    // Exposed solid wall only on the boundary toward an open tile.
    scene.town=false;scene.x1=3;
    scene.cells.push_back({2,0,mat,{mat,mat},0,true,false});
    size_t walls=0;
    EmitSceneWorld(scene,[&](const WorldSurfaceTriangle &tri){
        if(tri.kind==WorldSurfaceKind::Wall){++walls;assert(tri.lightX==1&&tri.lightY==0);}
    },[](const ScenePanel&){return false;});
    assert(walls==2);
    const auto witness=BuildWorldDepthWitness();
    assert(witness.vertices.size()==6&&witness.vertices[0].z<witness.vertices[3].z);
    // Packed bytes, row stride and palette/light data are independent of SDL.
    const auto indexed=BuildIndexedMaterialWitness();
    assert(indexed.Textured()&&indexed.material.uploaded==3&&indexed.vertices.size()==18);
    assert(indexed.material.Texel(0,0,0)==0&&indexed.material.Texel(0,1,0)==5);
    assert(indexed.material.Texel(1,1,0)==9&&indexed.material.Texel(2,0,0)==7);
    assert(indexed.material.words[WorldMaterialData::Light+256+5]==22);
    assert(indexed.material.words[WorldMaterialData::Palette+22]==(22U|(233U<<8)|(118U<<16)));
    scene.lighting.resize(1);
    for(unsigned n=0;n<256;++n)scene.lighting[0][n]=uint8_t(n);
    const auto textured=BuildWorldProbeGeometry(scene,true);
    assert(textured.Textured()&&textured.material.uploaded==2);
    assert(textured.material.Texel(panelMat,4,16)==1&&textured.material.Texel(panelMat,20,16)==0);
    const auto spriteWitness=BuildSpriteMaterialWitness();
    assert(spriteWitness.Textured()&&spriteWitness.material.uploaded==4&&spriteWitness.vertices.size()==18);
    assert(spriteWitness.material.Texel(0,0,0)==0&&spriteWitness.material.Texel(1,5,0)==33);
    assert(spriteWitness.material.Texel(1,6,0)==0&&spriteWitness.vertices[0].flags==16);
    std::array<uint8_t,256> trn{};
    trn[1]=42;
    const auto translation=scene.materials.Intern(trn.data(),256,1);
    scene.AddBillboard({{2,.5},0,1,2,.25,mat,translation,0,0,0,0,0});
    const auto withSprite=BuildWorldProbeGeometry(scene,true);
    assert(withSprite.sprites==1&&withSprite.translatedSprites==1);
    assert(withSprite.material.Texel(translation,1,0)==42);
    const auto n=withSprite.vertices.size();
    assert(n>=6);
    const auto &topLeft=withSprite.vertices[n-6],&bottomRight=withSprite.vertices[n-4];
    assert(topLeft.kind==7&&topLeft.flags==16&&topLeft.image==mat&&topLeft.fallback==translation);
    assert(topLeft.u==0&&topLeft.v==0&&bottomRight.u==1&&bottomRight.v==1);
    assert(topLeft.y<bottomRight.y&&std::abs(topLeft.w-2)<1e-6&&std::abs(bottomRight.w-2)<1e-6);
    assert(std::abs(topLeft.y+1.5)<1e-6&&std::abs(bottomRight.y-2.5)<1e-6);
    { // Relief and ordinary billboards coexist in resident GPU slots and probe paths.
        auto reliefScene=scene;
        std::array<uint8_t,16*16> mask{};
        mask.fill(1);
        auto &actor=reliefScene.billboards.front();
        actor.image=reliefScene.materials.Intern(mask.data(),16,16);
        actor.actorRelief=BuildActorRelief(mask.data(),16,16,mask.size());
        actor.entity={SceneEntityKind::Monster,1};
        auto ordinary=actor;ordinary.actorRelief.reset();ordinary.entity={SceneEntityKind::Item,2};
        reliefScene.AddBillboard(ordinary);
        const auto probe=BuildWorldProbeGeometry(reliefScene,true);
        assert(probe.sprites==2&&probe.translatedSprites==2);
        ResidentBillboards reliefEntities;
        GpuBillboardSlots reliefSlots;
        const auto resident=BuildWorldProbeGeometry(reliefScene,true,true,nullptr,nullptr,false,
            nullptr,nullptr,&reliefEntities,nullptr,&reliefSlots);
        assert(resident.sprites==2&&resident.billboardOrder.size()==1&&resident.billboards==&reliefSlots);
        assert(resident.vertices.size()>resident.billboardFirstVertex+6);
        for(size_t i=resident.billboardFirstVertex;i<resident.vertices.size();++i)
            assert(resident.vertices[i].flags==(16|ModelSpaceTerrain)&&resident.vertices[i].kind==7);
        assert(resident.reliefEvidence.submitted==1);
        assert(resident.reliefEvidence.triangles==(resident.vertices.size()-resident.billboardFirstVertex)/3);
        reliefScene.billboards.front().reliefMode=ActorReliefMode::Grid;
        reliefScene.palette[43]={0,255,255};reliefScene.palette[44]={0,75,140};
        reliefScene.reliefEvidence.captured=true;reliefScene.reliefEvidence.mode=ActorReliefMode::Grid;
        reliefScene.reliefEvidence.eligible=1;reliefScene.reliefEvidence.accepted=1;
        ActorWarpGrid warpWitness{};warpWitness.shift[4*ActorReliefGrid::Side+4]=.1f;
        reliefScene.billboards.front().actorWarp=warpWitness;
        reliefScene.reliefEvidence.warpEligible=1;reliefScene.reliefEvidence.warpAccepted=1;
        const auto grid=BuildWorldProbeGeometry(reliefScene,true,true,nullptr,nullptr,false,
            nullptr,nullptr,&reliefEntities,nullptr,&reliefSlots);
        assert(grid.reliefEvidence.submitted==1&&grid.reliefEvidence.triangles>0);
        assert(grid.reliefEvidence.eligible==1&&grid.reliefEvidence.accepted==1);
        assert(grid.reliefEvidence.warpSubmitted==1);
        assert(grid.billboardOrder.size()==1);
        for(size_t i=grid.billboardFirstVertex;i<grid.vertices.size();++i)
            assert(grid.vertices[i].flags==(16|ModelSpaceTerrain|ActorReliefGridDebug|(43U<<16)|(44U<<24)));
        auto diagnostics=std::make_unique<AutoDiagnostics>();
        diagnostics->RecordActorRelief(grid.reliefEvidence);
        auto off=grid.reliefEvidence;off.mode=ActorReliefMode::Off;off.iso=true;off.submitted=0;off.triangles=0;off.accepted=0;
        diagnostics->RecordActorRelief(off);
        assert(diagnostics->reliefTotals[3].frames==1&&diagnostics->reliefTotals[3].submitted==1);
        assert(diagnostics->reliefTotals[4].frames==1&&diagnostics->reliefTotals[4].submitted==0);

        reliefScene.view={ordinary.position,IsoYaw,0,1.3,2.6,1,16,50,32,200,100,true,100};
        const auto isoRelief=BuildWorldProbeGeometry(reliefScene,true);
        assert(isoRelief.sprites==2);
    }
    scene.AddBillboard({{-1,.5},0,1,2,0,mat,NoMaterial,0,0,0,0,0});
    assert(BuildWorldProbeGeometry(scene,true).sprites==1);
    scene.billboards[0].translation=mat;
    bool badTrn=false;try{BuildWorldProbeGeometry(scene,true);}catch(const std::runtime_error&){badTrn=true;}
    assert(badTrn);
    scene.billboards.clear();
    const auto live=BuildWorldProbeGeometry(scene,true,true);
    assert(live.width==200&&live.height==100&&live.Textured());
    assert(live.material.words[3]==0); // live backend sets the output-mode flag only for live frames
    scene.invalidTiles=1;
    bool rejected=false;try{BuildWorldProbeGeometry(scene);}catch(const std::runtime_error&){rejected=true;}
    assert(rejected);
}

int main()
{
    TestWorkshopAndActorFixtures();
    TestSurfaceAndIndexedFixtures();
    TestPresentationAndUiFixtures();
    TestDiagnosticsAndWorldFixtures();
}

#undef FP_PROBE_NOINLINE
