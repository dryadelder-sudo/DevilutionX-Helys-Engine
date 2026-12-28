// Standalone host regression: shipped fan-made mesh packs and a synthetic grid.
#include <fstream>
#include <iostream>
#include "engine/render/first_person_kayo_house_formats.hpp"
#ifndef HELYS_PORTABLE_PACK_CONTRACT
#include "fp/fp_helys_bridge.hpp"
#endif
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
#ifndef HELYS_PORTABLE_PACK_CONTRACT
    std::vector<fp::BuildingFootprintCell> grid(112*112,{true,true,false});
    std::vector<KayoWorldInstance> instances;
    std::vector<Point> cells;
    KayoTownReport report;
    if(!BuildKayoTownLandmarks(grid,112,112,landmarks,palette,instances,cells,nullptr,&report)
        ||instances.size()!=13||report.decorations!=2||report.landmarkModels!=11) {
        std::cerr<<"Placement contract failed: "<<instances.size()<<'\n';return 2;
    }
    size_t filteredFaces=0;
    for(const auto& instance:instances) {
        if(instance.mesh.faces.empty())return 3;
        for(const auto& face:instance.mesh.faces)if(face.kayoFiltered) {
            const auto view=instance.mesh.MaterialForFace(face,4);
            if(!view.kayoFiltered||!IsKayoMipAtlas(view.width,view.height))return 4;
            ++filteredFaces;
        }
    }
    if(!filteredFaces)return 5;
    // Simulate an existing edit/placement using one previously accepted cell,
    // with an otherwise valid synthetic map. A conflicting landmark may not
    // publish geometry or claims; unrelated decoration and houses remain.
    std::vector<uint8_t> prior(grid.size());
    const auto reserved=cells.front();
    prior[size_t(reserved.x)*112+reserved.y]=1;
    grid[size_t(reserved.x)*112+reserved.y].excluded=true;
    std::vector<KayoWorldInstance> remaining;
    std::vector<Point> remainingCells;
    KayoTownReport remainingReport;
    if(!BuildKayoTownLandmarks(grid,112,112,landmarks,palette,remaining,remainingCells,&prior,&remainingReport)
        ||remaining.size()!=12||remainingReport.decorations!=2||remainingReport.landmarkModels!=10)return 6;
    std::vector<uint8_t> seen(grid.size());
    for(const auto p:remainingCells) {
        const auto i=size_t(p.x)*112+p.y;
        if(prior[i]||seen[i]++)return 7;
    }
    std::cout<<"Filtered landmark faces: "<<filteredFaces<<'\n';
    std::cout<<"Four packs accepted; 13 landmark transforms accepted; "<<cells.size()<<" synthetic cells claimed.\n";
#else
    std::cout<<"Four packs accepted (portable binary contract).\n";
#endif
}
