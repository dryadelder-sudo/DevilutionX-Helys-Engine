#include "engine/render/first_person_weapon_model.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <string>
using namespace devilution::first_person;
struct PixelPoint { int x,y; };
struct TestSurface {
    mutable std::vector<uint8_t> pixels=std::vector<uint8_t>(640*360);
    int w()const{return 640;}
    int h()const{return 360;}
    uint8_t &operator[](PixelPoint p)const{
        assert(p.x>=0&&p.x<w()&&p.y>=0&&p.y<h());
        return pixels[p.y*w()+p.x];
    }
};
int main(){
    const std::array<std::string,3> names{"pistol","sniper","minigun"};
    for(unsigned i=0;i<names.size();++i){
        std::ifstream in("assets/two_fronts/models/"+names[i]+".hwm",std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
        WeaponModel model;
        assert(ParseWeaponModel(bytes.data(),bytes.size(),model));
        assert(model.faces.size()>500&&model.faces.size()<=2200);
        const auto rotor=std::count_if(model.faces.begin(),model.faces.end(),[](auto &f){return f.role==1;});
        assert((i==2)==(rotor>0));
        auto faces=ProjectWeaponModel(model,i,640,360,0,0,false);
        assert(faces.size()>100);
        for(size_t j=1;j<faces.size();++j)assert(faces[j-1].depth>=faces[j].depth);
        TestSurface surface;
        for(auto &face:faces)RasterWeaponFace(surface,face,uint8_t(100+face.shade));
        const auto painted=std::count_if(surface.pixels.begin(),surface.pixels.end(),[](uint8_t v){return v!=0;});
        assert(painted>1000&&painted<640*360/3);
        if(i==2){
            const auto spun=ProjectWeaponModel(model,i,640,360,0,1.234,false);
            assert(!spun.empty());
            auto rotorFace=std::find_if(model.faces.begin(),model.faces.end(),[](auto &f){return f.role==1;});
            const auto p=rotorFace->points[0],q=SpinWeaponPoint(p,model.pivot,1.234);
            assert(std::abs(p.y-q.y)<1e-9);
            assert(std::abs(std::hypot(p.x-model.pivot.x,p.z-model.pivot.z)-std::hypot(q.x-model.pivot.x,q.z-model.pivot.z))<1e-9);
        }
        assert(!ParseWeaponModel(bytes.data(),bytes.size()-1,model));
        bytes[12]=9;assert(!ParseWeaponModel(bytes.data(),bytes.size(),model));
        assert(!model.faces.empty());
    }
}
