#include "two_fronts/class_menu.hpp"
#include "two_fronts/movement_diagnostics.hpp"
#include <cassert>
#include <sstream>
using namespace devilution::two_fronts;
int main()
{
    for(size_t i=0;i<7;++i) {
        assert(GroupForClass(i)==(i<3?ClassGroup::Diablo:i<6?ClassGroup::Hellfire:ClassGroup::Helys));
        assert(ClassAvailable(i,true,false,false,false));
        assert(ClassAvailable(i,false,false,false,false)==(i<3||i==6));
        assert(ClassAvailable(i,true,false,true,false)==(i<6));
        assert(ClassAvailable(i,true,true,false,false)==(i<3));
    }
    assert(!ClassAvailable(6,true,false,false,true));
    MovementDiagnostics d;
    d.Add(6,0,true,false,false,true,false,false,true);
    d.Add(6,0,true,true,true,true,true,true,false);
    d.Add(0,1,false,true,true,false,false,false,false);
    d.Add(255,255,true,true,true,true,true,true,true);
    std::ostringstream o;d.Write(o);
    assert(o.str().find("MOVEMENT class=6 view=2D samples=2 input=2 path=1 walking=1 inactive=0 progress=1 animation_changes=1 suspected_stalls=1")!=std::string::npos);
    assert(o.str().find("MOVEMENT class=0 view=ISO3D samples=1")!=std::string::npos);
}
