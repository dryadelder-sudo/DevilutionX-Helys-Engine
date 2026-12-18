#include "engine/render/first_person_geometry.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace devilution::first_person;
int main(){
 auto h=CastRay({2.5,2.5},{1,0},[](int x,int y){return x==4||y==4||x==0||y==0;}); assert(h.hit && h.x==4 && std::abs(h.distance-1.5)<1e-12);
 auto p=Project({2,2},0,{5,2},640); assert(p.depth==3 && p.screenX==320);
 std::array<MeshVertex,3> t{{{{-1,0},0,0,0},{{1,1},1,1,0},{{1,-1},0,0,1}}}; assert(ClipNearPlane(t,{0,0},{1,0},0.1).size()==4);
 auto m=CameraMovement(0,1,0); assert(std::abs(m.x-1)<1e-12 && std::abs(m.y)<1e-12);
 std::cout<<"4 native C++ math/geometry smoke checks passed\n";
}
