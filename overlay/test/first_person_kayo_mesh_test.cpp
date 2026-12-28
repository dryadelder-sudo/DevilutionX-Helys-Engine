#include "engine/render/first_person_kayo_direct.hpp"
#include "engine/render/first_person_kayo_surfaces.hpp"
#include <fstream>
#include "engine/render/first_person_math.hpp"
#include "engine/render/first_person_world_probe.hpp"
#include <cassert>
using namespace devilution::first_person;
static void u(std::vector<uint8_t>& o,uint32_t x,unsigned n=4){for(unsigned i=0;i<n;++i)o.push_back(uint8_t(x>>(8*i)));}
static void f(std::vector<uint8_t>& o,float x){uint32_t bits;std::memcpy(&bits,&x,4);u(o,bits);}
int main(){
    TownVolumePalette palette{};palette[5]={255,0,0};palette[6]={0,255,0};palette[7]={0,0,255};palette[8]={255,255,255};palette[112]={255,0,0};ArchitectureModel model{};std::string error;
    {
        // Independent synthetic model inputs: FPM triangles and FPH voxels.
        std::vector<uint8_t> fpm{'F','P','M','1'};u(fpm,1);fpm.insert(fpm.end(),{1,'m'});u(fpm,1);
        for(float x:{0.f,0.f,0.f,1.f,0.f,0.f,0.f,1.f,1.f})f(fpm,x);
        fpm.push_back(2);
        ArchitectureCatalog catalog;
        assert(ParseKayoModelPack(fpm,palette,catalog,error)&&catalog.size()==1);
        assert(catalog[0].faces.size()==1&&catalog[0].faces[0].material==2);
        auto malformed=fpm;malformed.pop_back();
        assert(!ParseKayoModelPack(malformed,palette,catalog,error)&&catalog.size()==1);
        std::vector<uint8_t> fph{'F','P','H','1'};u(fph,1);fph.insert(fph.end(),{1,'v'});
        for(float x:{1.f,2.f,1.f})f(fph,x);
        for(unsigned x:{2,1,1})u(fph,x,2);
        u(fph,2);fph.insert(fph.end(),{0,0,0,0,144,1,0,0,0,144});
        assert(ParseKayoModelPack(fph,palette,catalog,error)&&catalog.size()==1);
        assert(catalog[0].faces.size()==12); // merged cuboid with no interior faces
        assert(catalog[0].meshTextures&&catalog[0].meshTextures->size()==32);
        std::vector<std::vector<uint8_t>> split;
        assert(SplitKayoModelPacks(fph,split)&&split.size()==1);
        assert(ParseKayoMesh(split[0],palette,model,error)&&model.faces.size()==12);
        malformed=fph;malformed[malformed.size()-5]=0; // duplicate voxel
        assert(!ParseKayoModelPack(malformed,palette,catalog,error)&&catalog.size()==1);
        for(const auto& input:{fpm,fph}) {
            const std::string rules="KWKIT1 1\n11 0 0 0 0 0 1 1 1\n";
            std::vector<uint8_t> pack{'K','W','K','1'};
            u(pack,1);u(pack,uint32_t(input.size()));u(pack,uint32_t(rules.size()));
            pack.insert(pack.end(),input.begin(),input.end());pack.insert(pack.end(),rules.begin(),rules.end());
            std::vector<KayoWorldInstance> instances;
            assert(ParseKayoTileKit(pack,1,2,2,palette,[](int x,int y){return x==y?11:0;},instances));
            assert(instances.size()==2&&instances[0].mesh.faces.size()==(input[2]=='H'?12:1));
        }
    }
    for(bool textured:{false,true}){
        std::vector<uint8_t> b{'F','P','L',uint8_t(textured?'2':'1')};
        if(textured){u(b,1);u(b,2,2);u(b,2,2);b.insert(b.end(),{255,0,0,0,255,0,0,0,255,255,255,255});}
        u(b,1);b.insert(b.end(),{1,'x'});f(b,1);u(b,1);
        for(float value:{0.f,0.f,0.f,1.f,0.f,0.f,0.f,1.f,1.f})f(b,value);
        if(textured)for(float value:{0.f,0.f,1.f,0.f,0.f,1.f})f(b,value);
        b.push_back(textured?0x81:1);if(textured)u(b,0,2);
        assert(ParseKayoMesh(b,palette,model,error));assert(model.custom&&model.vertices.size()==3&&model.faces.size()==1&&model.height==1);
        assert(model.faces[0].material==1&&model.customMaterials);
        std::vector<std::vector<uint8_t>> split;
        assert(SplitKayoMeshes(b,split)&&split.size()==1);
        assert(ParseKayoMesh(split[0],palette,model,error));
        if(textured){
            assert(split[0]==b);
            assert(model.meshTextures&&model.meshTextures->size()==1&&model.faces[0].texture==0);
            const auto& tex=(*model.meshTextures)[0];
            assert(tex.width==2&&tex.height==2&&(tex.pixels==std::vector<uint8_t>{5,6,7,8}));
            assert(model.uv[2].y==-1);
            ArchitectureCatalog catalog{model};
            auto mesh=InstantiateArchitectureTransform(catalog,0,{4,5},0,90,{2,2,2},PropPrimitive::Authored,model.customMaterials);
            auto view=mesh.MaterialForFace(mesh.faces[0],3);
            assert(view.width==2&&view.height==2&&view.light==3&&view.pixels[2]==7);
            SceneMaterials mats;const auto first=mats.Intern(view.pixels,view.width,view.height,true);
            assert(mats.Intern(view.pixels,view.width,view.height,true)==first);
            // Real multi-mesh format, shared table and art-colour policy.
            auto multi=b;const size_t countOffset=4+4+4+12;
            multi[countOffset]=2;
            multi.insert(multi.end(),b.begin()+countOffset+4,b.end());
            ArchitectureCatalog parsed;assert(ParseKayoPack(multi,palette,parsed,error)&&parsed.size()==2);
            assert(parsed[0].meshTextures==parsed[1].meshTextures);
            assert(SplitKayoMeshes(multi,split)&&split.size()==2&&split[0]==b&&split[1]==b);
            // Negative signed texture ref means explicit fallback, out-of-range positive rejects.
            auto bad=b;bad[bad.size()-2]=1;
            assert(!ParseKayoMesh(bad,palette,model,error)&&!SplitKayoMeshes(bad,split));
            bad=b;bad[bad.size()-2]=255;bad.back()=255;
            assert(ParseKayoMesh(bad,palette,model,error)&&model.faces[0].texture==KayoNoTexture);
        }
        auto worldPack=[&](const std::string& placements){
            std::vector<uint8_t> result{'K','W','P','1'};
            u(result,0);u(result,0);u(result,uint32_t(b.size()));u(result,uint32_t(placements.size()));
            result.insert(result.end(),b.begin(),b.end());
            result.insert(result.end(),placements.begin(),placements.end());return result;
        };
        std::vector<KayoWorldInstance> world;
        const auto pack=worldPack("KWPLAC1 1\n0 4 5 0 90 2 2 2 1 43\n");
        assert(ParseKayoWorld(pack,0,0,10,10,palette,world));
        assert(world.size()==1&&world[0].mesh.faces.size()==1&&world[0].cells[0]==43);
        assert(world[0].mesh.center.x==4&&world[0].mesh.center.y==5);
        if(textured) {
            const auto material=world[0].mesh.MaterialForFace(world[0].mesh.faces[0],0);
            assert(material.width==2&&material.height==2&&material.pixels[0]==5);
        }
        assert(!ParseKayoWorld(pack,0,1,10,10,palette,world));
        assert(!ParseKayoWorld(worldPack("KWPLAC1 1\n0 4 5 0 90 2 2 2 2 43 43\n"),0,0,10,10,palette,world));
        assert(!ParseKayoWorld(worldPack("KWPLAC1 1\n1 4 5 0 90 2 2 2 0\n"),0,0,10,10,palette,world));
        assert(world.size()==1); // transactional failure
        // Whole worlds are strictly bound to the exact layout, with no cell claims.
        const auto signature=KayoLayoutSignature(10,10,[](int x,int y){return x+y;});
        const auto other=KayoLayoutSignature(10,10,[](int x,int y){return x+y+1;});
        assert(signature&&signature!=other);
        auto full=worldPack("KWPLAC1 1\n0 4 5 0 90 2 2 2 0\n");
        full[3]='2';
        std::vector<uint8_t> key;u(key,uint32_t(signature));u(key,uint32_t(signature>>32));
        full.insert(full.begin()+20,key.begin(),key.end());
        bool isFull=false;
        assert(!ParseKayoWorld(full,0,0,10,10,palette,world,other,&isFull)&&!isFull);
        assert(ParseKayoWorld(full,0,0,10,10,palette,world,signature,&isFull)&&isFull);
        const auto& mesh=world.front().mesh;
        SceneFrame scene;
        scene.view.camera={0,0};scene.view.yaw=0;scene.view.focal=100;scene.view.width=160;scene.view.height=120;
        scene.view.horizon=60;scene.view.eyeHeight=1;scene.view.roomHeight=3;scene.view.farPlane=24;
        scene.palette=palette;scene.lighting.resize(1);
        for(unsigned i=0;i<256;++i)scene.lighting[0][i]=uint8_t(i);
        scene.terrainRevision=scene.lightRevision=1;
        for(const auto& face:mesh.faces)scene.AddTriangle({face.vertices,mesh.MaterialForFace(face,0)});
        size_t triangles=0;
        EmitSceneWorld(scene,[&](const WorldSurfaceTriangle& face){assert(face.kind==WorldSurfaceKind::Mesh);++triangles;},[](const ScenePanel&){return true;});
        assert(triangles==1);
        ResidentTerrain terrain;
        auto gpu=BuildWorldProbeGeometry(scene,true,true,nullptr,nullptr,true,nullptr,&terrain);
        assert(terrain.ChunkCount()==0&&gpu.terrain==0);
        // The same mesh kit places into two different arbitrary local grids
        // without hand-placing objects or generating a substitute solid.
        auto kitPack=[&](const std::string& rules){
            std::vector<uint8_t> v{'K','W','K','1'};
            u(v,1);u(v,uint32_t(b.size()));u(v,uint32_t(rules.size()));
            v.insert(v.end(),b.begin(),b.end());v.insert(v.end(),rules.begin(),rules.end());return v;
        };
        auto kit=kitPack("KWKIT1 2\n11 0 0 0 0 90 2 2 2\n12 -1 0 0 0 0 1 1 1\n");
        assert(ParseKayoTileKit(kit,1,3,3,palette,[](int x,int y){return x==y?11:12;},world));
        assert(world.size()==3&&world[1].mesh.center.x==1.5&&world[1].mesh.center.y==1.5);
        assert(ParseKayoTileKit(kit,1,3,3,palette,[](int x,int y){return x==0&&y==2?11:0;},world));
        assert(world.size()==1&&world[0].mesh.center.y==2.5);
        assert(!ParseKayoTileKit(kit,1,3,3,palette,[](int,int){return 13;},world)&&world.size()==1);
        assert(!ParseKayoTileKit(kit,0,3,3,palette,[](int,int){return 11;},world));


        b.pop_back();assert(!ParseKayoMesh(b,palette,model,error));assert(!SplitKayoMeshes(b,split));
    }
    {
        // Original synthetic provider input, already in world-space.
        struct SampleQuad { std::array<std::array<float,3>,4> p;std::array<std::array<float,2>,4> uv;float darkness;bool triangle; };
        SampleQuad q{{{{10,20,1},{11,20,1},{11,21,1},{10,21,1}}},{{{0,0},{2,0},{2,4},{0,4}}},2,false};
        std::array<std::vector<uint8_t>,2> light{{{5,6,7,8},{8,7,6,5}}};
        struct Sampler { decltype(light)* lit;int maskU,maskV;float scaleU,scaleV; } sampler{&light,1,1,1,.5F};
        KayoDirectMaterial material;
        assert(AdaptKayoSampler(sampler,material)&&material.tilesAcross==2&&material.tilesDown==4);
        KayoDirectScene direct;direct.materials.push_back(material);direct.quads.push_back(AdaptKayoQuad(q,0));
        auto sky=direct.quads.front();sky.sky=true;sky.material=1;
        direct.materials.push_back({}); // deliberately invalid sky-only texture must not be copied
        direct.quads.push_back(sky);
        std::vector<KayoWorldInstance> world;
        assert(BuildKayoDirectScene(direct,world)&&world.size()==1&&world[0].mesh.faces.size()==2);
        const auto& mesh=world.front().mesh;assert(mesh.directWorld&&mesh.meshTextures->size()==2);
        const auto& face=mesh.faces.front();
        assert(face.vertices[0].position.x==10&&face.vertices[0].position.y==20&&face.vertices[0].height==1);
        assert(face.vertices[2].u==1&&face.vertices[2].v==1&&face.lightBias==2);
        const auto m=mesh.MaterialForFace(face,1);
        assert(m.light==0&&m.pixels[0]==8&&m.width==2&&m.height==2);
        direct.quads.front().material=7;
        assert(!BuildKayoDirectScene(direct,world)&&world.size()==1);
    }
    {
        // Check the actual shipped generic FPT1 records and procedural sky.
        KayoFptMaterials materials;
        const auto read=[](const std::string& path){
            std::ifstream in(path,std::ios::binary);assert(in);
            return std::vector<uint8_t>(std::istreambuf_iterator<char>(in),{});
        };
        const auto pack=read("assets/kayo/dungeontex.bin");
        assert(ParseKayoFpt(pack,palette,materials));
        KayoFptMaterials filtered;
        assert(ParseKayoFpt(pack,palette,filtered,"crypt")&&filtered.size()==7);
        auto bad=pack;bad.pop_back();
        assert(!ParseKayoFpt(bad,palette,filtered,"caves")&&filtered.size()==7);
        assert(materials.size()==33);
        assert(materials.at("caves/floor").indexed.width==512&&materials.at("caves/floor").across==2);
        for(const auto* theme:{"cathedral","crypt","caves"}) {
            auto surfaces=BakeKayoSurfaceTiles(materials,theme,2.6);
            assert(surfaces.valid&&surfaces.floor[3].Valid()&&surfaces.wall[1].Valid());
            const auto base=surfaces.floor[3].pixels;
            FilterKayoSurfaceTiles(surfaces,palette);
            const auto& mip=surfaces.floor[3];
            assert(mip.Valid()&&mip.width==256&&mip.height==508);
            assert(std::equal(base.begin(),base.end(),mip.pixels.begin()));
            for(int l=0;l<=KayoMipMax;++l) {
                const int n=256>>l,offset=KayoMipOffset(l);
                for(int y=0;y<n;++y)for(int x=0;x<n;++x)assert(mip.pixels[size_t(offset+y)*256+x]!=0);
            }
            assert(SampleKayoMip(mip.pixels.data(),.25,.25,1.,0,0)==base[64*256+64]);
            assert(SampleKayoMip(mip.pixels.data(),.25,.25,2.,0,0)==mip.pixels[(256+32)*256+32]);
        }
        assert(KayoMipLevel(.99)==0&&KayoMipLevel(1.499)==0&&KayoMipLevel(1.5)==1&&KayoMipLevel(3.)==2&&KayoMipLevel(48.)==6);
        assert(KayoMipOffset(6)==504);
        {
            // Dynamic packed source-mip atlas ID is per triangle, so an
            // identical unfiltered image cannot inherit the filter flag.
            std::vector<uint8_t> dynamic(16*28,5);
            SceneFrame witness;witness.view.width=160;witness.view.height=120;witness.view.focal=100;
            witness.view.horizon=60;witness.view.eyeHeight=1;witness.view.roomHeight=3;witness.view.farPlane=24;
            witness.palette=palette;witness.lighting.resize(1);
            for(unsigned i=0;i<256;++i)witness.lighting[0][i]=uint8_t(i);
            const std::array<MeshVertex,3> verts{{{{2,0},0,0,0},{{2,1},0,1,0},{{2,0},1,0,1}}};
            witness.AddTriangle({verts,{dynamic.data(),16,28,0,true}});
            witness.AddTriangle({verts,{dynamic.data(),16,28,0,false}});
            assert(witness.triangles[0].image==witness.triangles[1].image);
            assert(witness.triangles[0].kayoFiltered&&!witness.triangles[1].kayoFiltered);
            const auto render=BuildWorldProbeGeometry(witness,true,true,nullptr,nullptr,true);
            assert(render.vertices.size()==6);
            assert((render.vertices[0].flags&KayoFilteredFlag)!=0&&(render.vertices[3].flags&KayoFilteredFlag)==0);
        }

        PropMaterialAtlas sky;
        const auto cube=read("assets/kayo/hellsky.bin");
        assert(ParseKayoSky(cube,sky)&&sky.width==1024&&sky.height==256);
        auto broken=cube;broken.pop_back();
        assert(!ParseKayoSky(broken,sky)&&sky.Valid());
        assert(std::find(sky.pixels.begin(),sky.pixels.end(),0)==sky.pixels.end());
        SceneFrame scene;scene.view.camera={0,0};scene.view.yaw=0;scene.view.width=160;scene.view.height=120;
        scene.view.focal=100;scene.view.horizon=60;scene.view.eyeHeight=1;scene.view.roomHeight=3;scene.view.farPlane=24;
        scene.view.perspectivePitch=true;
        const auto uv=KayoPanoramaUv(scene.view,80,60);assert(std::abs(uv.x)<1e-8);
        scene.view.yaw=Pi/2;assert(std::abs(KayoPanoramaUv(scene.view,80,60).x-.25)<1e-8);
        scene.palette=palette;scene.lighting.resize(1);
        for(unsigned i=0;i<256;++i)scene.lighting[0][i]=uint8_t(i);
        scene.skyImage=scene.materials.Intern(sky.pixels.data(),sky.width,sky.height,true);
        const uint8_t c=5;scene.floorFallback=scene.ceiling=scene.wallFallback=scene.materials.Intern(&c,1,1);
        scene.x0=0;scene.x1=1;scene.y0=0;scene.y1=1;
        scene.cells.push_back({0,0,scene.floorFallback,{scene.wallFallback,scene.wallFallback},0,false,false});
        auto tiles=BakeKayoSurfaceTiles(materials,"cathedral",2.6);
        FilterKayoSurfaceTiles(tiles,palette);
        const auto& mip=tiles.floor[0];
        scene.cells.front().floor=scene.materials.Intern(mip.pixels.data(),mip.width,mip.height);
        scene.kayoFilteredMaterials.push_back(scene.cells.front().floor);
        unsigned floors=0,ceilings=0;
        EmitSceneTerrain(scene,[&](const TerrainFace& f){floors+=f.kind==TerrainKind::Floor;ceilings+=f.kind==TerrainKind::Ceiling;});
        assert(floors==1&&ceilings==0);
        const auto gpu=BuildWorldProbeGeometry(scene,true,true,nullptr,nullptr,true);
        assert(gpu.skyVertices==32*24*6&&gpu.vertices.front().flags==4&&gpu.vertices.front().light==0);
        assert(std::any_of(gpu.vertices.begin()+gpu.skyVertices,gpu.vertices.end(),[](const auto& v){return (v.flags&KayoFilteredFlag)!=0;}));
        ResidentTerrain terrain;
        auto resident=BuildWorldProbeGeometry(scene,true,true,nullptr,nullptr,true,nullptr,&terrain);
        assert(resident.residentTerrain&&std::any_of(terrain.Vertices().begin(),terrain.Vertices().end(),[](const auto& v){return (v.flags&KayoFilteredFlag)!=0;}));
    }
    assert(ClampLookPitch(2)==2&&ClampLookPitch(-2)==-2);
    assert(ClampLookPitch(100)==MaxLookPitch&&ClampLookPitch(-100)==-MaxLookPitch);
    assert(TouchLookPitch(1.2,-1)>1.25);
    assert(std::abs(AddLookPitch(0,Pi/4)-1)<1e-8);
}
