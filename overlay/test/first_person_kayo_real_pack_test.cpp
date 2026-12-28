// Standalone host regression: shipped fan-made mesh packs and a synthetic grid.
#include <fstream>
#include <iostream>
#include "engine/render/first_person_kayo_house_formats.hpp"
#include "fp/fp_helys_bridge.hpp"
using namespace devilution;
using namespace devilution::first_person;
int main(int argc,char** argv)
{
    const std::string root=argc>1?argv[1]:"assets/kayo";
    const auto read=[&](const char* name){
        std::ifstream in(root+"/"+name,std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(in),{});
    };
    TownVolumePalette palette{};
    for(size_t i=0;i<palette.size();++i)palette[i]={uint8_t(i),uint8_t(i),uint8_t(i)};
    const auto voxels=read("houses.bin"),triangles=read("housemesh.bin");
    ArchitectureCatalog voxel,mesh,merged,landmarks,kit;
    std::string error;
    if(!ParseKayoModelPack(voxels,palette,voxel,error)||voxel.size()!=6
        ||!ParseKayoModelPack(triangles,palette,mesh,error)||mesh.size()!=6
        ||!MergeKayoHouseCatalogs(voxels,triangles,palette,merged,error)||merged.size()<6
        ||!MergeKayoHouseCatalogs({1,2,3},triangles,palette,merged,error)||merged.size()!=6
        ||!ParseKayoModelPack(read("landmarks.bin"),palette,landmarks,error)||landmarks.size()!=13
        ||!ParseKayoModelPack(read("dungeonkit.bin"),palette,kit,error)||kit.size()!=12) {
        std::cerr<<"Pack contract failed: "<<error<<'\n';return 1;
    }
    std::vector<fp::BuildingFootprintCell> grid(112*112,{true,true,false});
    std::vector<KayoWorldInstance> instances;
    std::vector<Point> cells;
    if(!BuildKayoTownLandmarks(grid,112,112,landmarks,palette,instances,cells)||instances.size()!=13) {
        std::cerr<<"Placement contract failed: "<<instances.size()<<'\n';return 2;
    }
    for(const auto& instance:instances)if(instance.mesh.faces.empty())return 3;
    std::cout<<"Four packs accepted; 13 landmark transforms accepted; "<<cells.size()<<" synthetic cells claimed.\n";
}
