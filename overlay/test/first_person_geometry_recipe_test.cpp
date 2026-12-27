#include "engine/render/first_person_geometry_recipe.hpp"
#include "engine/render/first_person_architecture_collision.hpp"
#include <cassert>
#include <iostream>

using namespace devilution::first_person;
int main()
{
    const auto material=RecipeCalibrationMaterials({1,2,3,4,5},9);
    const Vec2 root{8.5,8.5};
    const std::array<size_t,7> counts{12,8,192,96,20,18,2};
    for(size_t i=0;i<counts.size();++i){
        auto r=RecipePreset(static_cast<RecipePrimitive>(i));
        const auto mesh=GenerateGeometryRecipe(r,root,material);
        assert(mesh.faces.size()==counts[i]&&mesh.sharedMaterials==material);
        assert(mesh.radius>0);
        const auto second=GenerateGeometryRecipe(r,root,material);
        assert(second.faces.size()==mesh.faces.size());
        for(size_t j=0;j<mesh.faces.size();++j){
            assert(mesh.faces[j].shade<5);
            for(size_t k=0;k<3;++k){
                const auto &v=mesh.faces[j].vertices[k],&w=second.faces[j].vertices[k];
                assert(v.position.x==w.position.x&&v.position.y==w.position.y&&v.height==w.height);
                assert(std::isfinite(v.u)&&std::isfinite(v.v)&&v.height>=0&&v.height<=r.height);
            }
        }
        r.width=-1;assert(GenerateGeometryRecipe(r,root,material).faces.empty());
    }
    const auto ring=GenerateGeometryRecipe(RecipePreset(RecipePrimitive::Ring),root,material);
    ArchitectureCollisionGrid collision;collision.Reset(20,20);collision.Add(ring,true);
    assert(collision.Fits(root));assert(!collision.Fits({root.x+1.4,root.y}));
    assert(!collision.StepFits({root.x+2,root.y},root));
    const auto billboard=GenerateGeometryRecipe(RecipePreset(RecipePrimitive::Billboard),root,material,1.3);
    collision.Reset(20,20);collision.Add(billboard,true);assert(collision.Fits(root));
    for(const auto& f:billboard.faces)for(const auto& v:f.vertices)assert(v.u>=0&&v.u<=1&&v.v>=0&&v.v<=1);
    const RecipePlaneProjection plane{{2,3},{4,-2},{4,2}};
    const auto uv=plane.Unproject(plane.Project({.3,.7}));assert(uv&&std::abs(uv->x-.3)<1e-10&&std::abs(uv->y-.7)<1e-10);
    const RecipePlaneProjection invalid{{0,0},{1,1},{2,2}};assert(!invalid.Unproject({0,0}));
    const auto patch=RectifyRecipePlane({{0,0},{2,0},{0,2}},{0,7,8,9},{1,0,1,1},2,2,2,2);
    assert(patch.known.size()==4&&patch.known[0]==1&&patch.pixels[0]==0&&patch.known[1]==0&&patch.pixels[3]==9);
    auto invalidProfile=RecipePreset(RecipePrimitive::Extrusion);invalidProfile.profile={{0,0},{1,1},{0,1},{1,0}};
    assert(GenerateGeometryRecipe(invalidProfile,root,material).faces.empty());
    for(const auto dims:{Vec2{4,2},Vec2{2,4}}){
        auto building=GenerateRuntimeBuildingRecipe(root,dims.x,dims.y,3,material);
        assert(building.faces.size()==20);
        for(const auto& f:building.faces)for(const auto& v:f.vertices){
            assert(std::abs(v.position.x-root.x)<=dims.x*.5+1e-8);
            assert(std::abs(v.position.y-root.y)<=dims.y*.5+1e-8);
            assert(v.height>=0&&v.height<=3+1e-8);
        }
    }
    assert(GenerateRuntimeBuildingRecipe(root,-2,4,3,material).faces.empty());
    std::cout<<"geometry recipe: 7 primitives, inverse plane, collision, validation OK\n";
}
