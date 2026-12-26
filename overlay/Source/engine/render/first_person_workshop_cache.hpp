#pragma once
#include "first_person_actor_workshop.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace devilution::first_person {

// Cache contains generated geometry only, private to this installation.
// Recipes contain no mesh/texture bytes. Cache identity excludes filenames.
inline constexpr unsigned WorkshopCacheVersion=1;
inline constexpr size_t WorkshopCacheMaxBytes=WorkshopMaxFaces*13+256;
inline constexpr size_t WorkshopCacheMaxFiles=64;
inline std::string WorkshopCacheKey(const WorkshopSeed &seed,const WorkshopRecipe &recipe,int resolution)
{
    const auto text=EncodeWorkshopRecipe(recipe,seed);
    if(!text||!WorkshopResolutionValid(resolution))return {};
    return picosha2::hash256_hex_string("AWCACHE1:"+std::to_string(resolution)+":"+*text);
}
inline std::optional<std::string> WorkshopEncodeCache(const std::string &key,const VisualHull &mesh)
{
    if(key.size()!=64||!WorkshopResolutionValid(mesh.resolution)||mesh.faces.size()>WorkshopMaxFaces)return std::nullopt;
    std::string payload;payload.reserve(mesh.faces.size()*13);
    for(const auto &f:mesh.faces){
        if(f.direction>=6)return std::nullopt;
        payload.push_back(char(f.direction));
        for(const auto &v:f.vertices)for(unsigned j=0;j<3;++j){
            const float q=(v[j]+(j<2?.5f:0.f))*mesh.resolution;
            if(!std::isfinite(q)||q<0||q>mesh.resolution||q!=std::floor(q))return std::nullopt;
            payload.push_back(char(unsigned(q)));
        }
    }
    const auto digest=picosha2::hash256_hex_string(payload);
    return "AWCACHE1 "+key+" "+std::to_string(mesh.resolution)+" "+std::to_string(mesh.cells)+" "+std::to_string(mesh.faces.size())+" "+digest+"\n"+payload;
}
inline std::optional<VisualHull> WorkshopDecodeCache(std::string_view bytes,const std::string &key,int resolution,size_t expectedCells)
{
    if(bytes.size()>WorkshopCacheMaxBytes||!WorkshopResolutionValid(resolution))return std::nullopt;
    const auto nl=bytes.find('\n');
    if(nl==std::string_view::npos||nl>255)return std::nullopt;
    std::istringstream head{std::string(bytes.substr(0,nl))};
    std::string magic,actual,digest,extra;unsigned n=0;size_t cells=0,faces=0;
    if(!(head>>magic>>actual>>n>>cells>>faces>>digest)||head>>extra||magic!="AWCACHE1"||actual!=key
        ||n!=unsigned(resolution)||cells!=expectedCells||faces>WorkshopMaxFaces||cells>size_t(n)*n*n)return std::nullopt;
    bytes.remove_prefix(nl+1);
    if(bytes.size()!=faces*13||digest!=picosha2::hash256_hex_string(std::string(bytes)))return std::nullopt;
    if((cells==0)!=(faces==0))return std::nullopt;
    VisualHull mesh;mesh.resolution=resolution;mesh.cells=cells;mesh.faces.reserve(faces);
    for(size_t i=0;i<faces;++i){
        HullFace f{};f.direction=uint8_t(bytes[i*13]);
        if(f.direction>=6)return std::nullopt;
        unsigned grid[4][3]{};
        for(unsigned v=0;v<4;++v)for(unsigned j=0;j<3;++j){
            const auto q=uint8_t(bytes[i*13+1+v*3+j]);
            if(q>n)return std::nullopt;
            grid[v][j]=q;f.vertices[v][j]=float(q)/n-(j<2?.5f:0.f);
        }
        // Every cached quad must be an axis-aligned non-degenerate rectangle
        // of the expected face orientation. The renderer never sees bad floats.
        const unsigned axis=f.direction/2,u=(axis+1)%3,v=(axis+2)%3;
        unsigned loU=n,hiU=0,loV=n,hiV=0,seen=0;
        for(auto &q:grid){
            if(q[axis]!=grid[0][axis])return std::nullopt;
            loU=std::min(loU,q[u]);hiU=std::max(hiU,q[u]);loV=std::min(loV,q[v]);hiV=std::max(hiV,q[v]);
        }
        if(loU==hiU||loV==hiV)return std::nullopt;
        for(auto &q:grid){
            if((q[u]!=loU&&q[u]!=hiU)||(q[v]!=loV&&q[v]!=hiV))return std::nullopt;
            const unsigned bit=1u<<((q[u]==hiU?1:0)+(q[v]==hiV?2:0));
            if(seen&bit)return std::nullopt;
            seen|=bit;
        }
        const int winding=(int(grid[1][u])-int(grid[0][u]))*(int(grid[2][v])-int(grid[0][v]))
            -(int(grid[1][v])-int(grid[0][v]))*(int(grid[2][u])-int(grid[0][u]));
        if((f.direction%2?winding<=0:winding>=0))return std::nullopt;
        mesh.faces.push_back(f);
    }
    return mesh;
}
// Conservative benchmark policy, 256 deliberately disabled pending device
// evidence. Thermal/memory pressure wins over measured throughput.
inline int WorkshopAutoProfile(uint64_t ms32,uint64_t ms64,int pressure)
{
    if(pressure>=3||ms32>70||ms64>200)return 32;
    if(pressure>=0&&pressure<=1&&ms32<=15&&ms64<=40)return 128;
    return 64;
}
struct WorkshopJobResult {
    std::optional<WorkshopHistory> history;
    std::optional<VisualHull> mesh;
    std::string reason="uncompleted",cache="off";
    int resolution=0;
    uint64_t elapsedUs=0,cacheBytes=0,bench32Ms=0,bench64Ms=0;
};
// Called only on a worker; no game state or renderer/JNI calls.
inline WorkshopJobResult WorkshopRunJob(WorkshopSeed seed,WorkshopRecipe recipe,int resolution,int pressure,
    const std::filesystem::path &directory)
{
    using namespace std::chrono;
    namespace fs=std::filesystem;
    const auto begin=steady_clock::now();
    WorkshopJobResult result;
    const auto finish=[&](){result.elapsedUs=duration_cast<microseconds>(steady_clock::now()-begin).count();return std::move(result);};
    if(resolution==0){
        const auto measure=[](int n){
            const auto start=steady_clock::now();
            WorkshopVolume volume(n,WorkshopTestSeed());
            const auto mesh=WorkshopMesh(volume);
            return mesh?uint64_t(duration_cast<milliseconds>(steady_clock::now()-start).count()):UINT64_MAX;
        };
        result.bench32Ms=measure(32);
        if(pressure>=3||result.bench32Ms>70)resolution=32;
        else {result.bench64Ms=measure(64);resolution=WorkshopAutoProfile(result.bench32Ms,result.bench64Ms,pressure);}
    }
    result.resolution=resolution;
    const auto key=WorkshopCacheKey(seed,recipe,resolution);
    if(key.empty()){result.reason="invalid_seed_recipe_profile";return finish();}
    WorkshopHistory history(resolution,std::move(seed));
    if((!recipe.empty()&&!history.Load(recipe))||std::none_of(history.Volume().Cells().begin(),history.Volume().Cells().end(),[](uint8_t v){return v>=128;})){
        result.reason="empty_or_invalid_hull";return finish();
    }
    const auto cells=std::count_if(history.Volume().Cells().begin(),history.Volume().Cells().end(),[](uint8_t v){return v>=128;});
    std::error_code ec;
    fs::path path;
    if(!directory.empty()){
        fs::create_directories(directory,ec);
        if(!ec){
            path=directory/(key+".awcache");
            result.cache="miss";
            if(fs::is_regular_file(path,ec)&&!fs::is_symlink(path,ec)){
                std::ifstream in(path,std::ios::binary);
                std::string data(WorkshopCacheMaxBytes+1,'\0');
                in.read(data.data(),static_cast<std::streamsize>(data.size()));data.resize(size_t(in.gcount()));
                auto mesh=in.bad()?std::optional<VisualHull>{}:WorkshopDecodeCache(data,key,resolution,size_t(cells));
                if(mesh){
                    result.cache="hit";result.cacheBytes=data.size();result.mesh=std::move(mesh);
                    result.history=std::move(history);result.reason="ok";return finish();
                }
                result.cache="invalid";
            }
        }else result.cache="directory_error";
    }
    auto mesh=WorkshopMesh(history.Volume());
    if(!mesh){result.reason="mesh_limit";return finish();}
    if(!path.empty()){
        auto bytes=WorkshopEncodeCache(key,*mesh);
        if(bytes){
            // One worker owns writes. At most 64 cache files; evict oldest by
            // write time, and never touch a non-cache filename or symlink.
            std::vector<std::pair<fs::file_time_type,fs::path>> files;
            ec.clear();
            for(fs::directory_iterator it(directory,ec),end;!ec&&it!=end;it.increment(ec))
                if(it->path().extension()==".awcache"&&it->is_regular_file(ec)&&!it->is_symlink(ec)&&it->path()!=path){
                    const auto time=it->last_write_time(ec);if(!ec)files.emplace_back(time,it->path());
                }
            std::sort(files.begin(),files.end());
            bool room=!ec;
            while(room&&files.size()>=WorkshopCacheMaxFiles){
                if(!fs::remove(files.front().second,ec)||ec)room=false;
                else files.erase(files.begin());
            }
            if(room){
                const auto temp=path.string()+".tmp";
                std::ofstream out(temp,std::ios::binary|std::ios::trunc);
                out.write(bytes->data(),static_cast<std::streamsize>(bytes->size()));out.close();
                ec.clear();
                if(out){fs::rename(temp,path,ec);if(!ec){result.cacheBytes=bytes->size();result.cache+="_saved";}}
                if(!out||ec){result.cache+="_write_error";std::error_code ignored;fs::remove(temp,ignored);}
            }else result.cache+="_capacity_error";
        }else result.cache+="_encode_error";
    }
    result.mesh=std::move(*mesh);result.history=std::move(history);result.reason="ok";return finish();
}
}
