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
        auto mirrored=ProjectWeaponModel(model,i,640,360,0,0,false,0,true);
        assert(mirrored.size()==faces.size());
        for(size_t k=0;k<faces.size();++k)for(unsigned j=0;j<3;++j) {
            assert(std::abs(mirrored[k].points[j][0]+faces[k].points[j][0]-640)<.001f);
            assert(std::abs(mirrored[k].points[j][1]-faces[k].points[j][1])<.001f);
        }
        for(size_t j=1;j<faces.size();++j)assert(faces[j-1].depth>=faces[j].depth);
        TestSurface surface;
        for(auto &face:faces)RasterWeaponFace(surface,face,uint8_t(100+face.shade));
        const auto painted=std::count_if(surface.pixels.begin(),surface.pixels.end(),[](uint8_t v){return v!=0;});
        assert(painted>1000&&painted<640*360/3);
        if(i==1){
            // The former gap was at y=.069–.114 in the forward axis.
            // Verify geometry and visible raster coverage inside that gap.
            for(double y:{.075,.085,.095,.105,.113}){
                assert(std::any_of(model.faces.begin(),model.faces.end(),[&](const auto &f){
                    const auto &v=f.points;
                    return f.role==0&&std::min({v[0].y,v[1].y,v[2].y})<=y&&
                        std::max({v[0].y,v[1].y,v[2].y})>=y&&
                        std::all_of(v.begin(),v.end(),[](auto p){return std::abs(p.x)<.021&&p.z>=.005&&p.z<.05;});
                }));
                // CPU uses the same projected triangles sent to Vulkan.
                const double c=std::cos(-.12),s=std::sin(-.12);
                const double depth=.82+.93*(y*c-.0005*s);
                const int x=int(320+378*(.29+.93*(.0005*c+y*s))/depth);
                const int screenY=int(180-378*(-.31+.93*.0235)/depth);
                bool paintedGap=false;
                for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)
                    paintedGap|=surface.pixels[(screenY+dy)*640+x+dx]!=0;
                assert(paintedGap);
            }
        }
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
