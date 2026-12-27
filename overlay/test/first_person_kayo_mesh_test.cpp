#include "engine/render/first_person_kayo_mesh.hpp"
#include "engine/render/first_person_math.hpp"
#include <cassert>
using namespace devilution::first_person;
static void u(std::vector<uint8_t>& o,uint32_t x,unsigned n=4){for(unsigned i=0;i<n;++i)o.push_back(uint8_t(x>>(8*i)));}
static void f(std::vector<uint8_t>& o,float x){uint32_t bits;std::memcpy(&bits,&x,4);u(o,bits);}
int main(){
    const TownVolumePalette palette{};ArchitectureModel model{};std::string error;
    for(bool textured:{false,true}){
        std::vector<uint8_t> b{'F','P','L',uint8_t(textured?'2':'1')};
        if(textured){u(b,1);u(b,1,2);u(b,1,2);b.insert(b.end(),{255,0,0});}
        u(b,1);b.insert(b.end(),{1,'x'});f(b,1);u(b,1);
        for(float value:{0.f,0.f,0.f,1.f,0.f,0.f,0.f,1.f,1.f})f(b,value);
        if(textured)for(float value:{0.f,0.f,1.f,0.f,0.f,1.f})f(b,value);
        b.push_back(1);if(textured)u(b,0,2);
        assert(ParseKayoMesh(b,palette,model,error));assert(model.custom&&model.vertices.size()==3&&model.faces.size()==1&&model.height==1);
        assert(model.faces[0].material==1&&model.customMaterials);
        std::vector<std::vector<uint8_t>> split;
        assert(SplitKayoMeshes(b,split)&&split.size()==1);
        assert(ParseKayoMesh(split[0],palette,model,error));
        if(textured)assert(split[0].size()==b.size()-7);
        b.pop_back();assert(!ParseKayoMesh(b,palette,model,error));assert(!SplitKayoMeshes(b,split));
    }
    assert(ClampLookPitch(2)==2&&ClampLookPitch(-2)==-2);
    assert(ClampLookPitch(100)==MaxLookPitch&&ClampLookPitch(-100)==-MaxLookPitch);
    assert(TouchLookPitch(1.2,-1)>1.25);
    assert(std::abs(AddLookPitch(0,Pi/4)-1)<1e-8);
}
