#pragma once

// Generic authored scenery recipes; exact complete-layout matching adapted
// from Douglas Pan's town_prop_stencils.hpp, revision 1e0fcf3855a566a32b15391402fc0b4f3652eb60
// (Sustainable Use License 1.0). No upstream IDs, layouts, coordinates or assets.
// Authors supply original scene tokens, dimensions, material and ownership.
#include "first_person_procedural_props.hpp"
#include <sstream>
#include <string>

namespace devilution::first_person {

enum class LayoutShape { Tree, Rock, Linear, Post, Block, Box, Ring, Gable, Hip, Relief, Ellipsoid };
struct LayoutCell {
    int dx, dy, token;
    bool owns;
};
struct LayoutRecipe {
    int sceneType, sceneIndex;
    LayoutShape shape;
    double rx, ry, height;
    unsigned palette, foliage;
    std::vector<LayoutCell> cells;
    std::vector<uint8_t> mask;
    int maskWidth=0, maskHeight=0;
};
struct LayoutSceneCell {
    int token=0;
    bool art=false, special=false, structural=false;
};
struct LayoutMatch {
    size_t recipe;
    int x,y;
    std::vector<size_t> owned, witnesses;
};

// Entire catalog is rejected atomically on invalid input. No file means no
// authored replacements; there is deliberately no built-in game-piece table.
inline bool ParseLayoutCatalog(const std::string &text,std::vector<LayoutRecipe> &out)
{
    if(text.size()>65536)return false;
    std::istringstream in(text);
    std::string magic;
    int version;
    if(!(in>>magic>>version)||magic!="FP_LAYOUTS"||version!=1)return false;
    std::vector<LayoutRecipe> catalog;
    std::string name;
    while(in>>name) {
        if(name!="layout"||catalog.size()>=128)return false;
        LayoutRecipe r{};
        std::string kind;
        int n;
        if(!(in>>r.sceneType>>r.sceneIndex>>kind>>r.rx>>r.ry>>r.height>>r.palette>>r.foliage>>n))return false;
        const std::array<std::string,11> names{{"tree","rock","linear","post","block","box","ring","gable","hip","relief","ellipsoid"}};
        const auto it=std::find(names.begin(),names.end(),kind);
        if(it==names.end()||r.sceneType<0||r.sceneIndex<0||n<1||n>16
            ||!DouglasDimension(r.rx)||!DouglasDimension(r.ry)||!DouglasDimension(r.height)
            ||r.rx>1.25||r.ry>1.25||r.height>5.6||r.palette<32||r.palette>255||r.foliage<32||r.foliage>255)return false;
        r.shape=static_cast<LayoutShape>(it-names.begin());
        for(int i=0;i<n;++i) {
            LayoutCell c{};int owns;
            if(!(in>>c.dx>>c.dy>>c.token>>owns)||c.dx< -3||c.dx>3||c.dy< -3||c.dy>3
                ||c.token<=0||(owns!=0&&owns!=1))return false;
            c.owns=owns!=0;
            if(i==0&&(c.dx!=0||c.dy!=0||!c.owns))return false;
            if(std::any_of(r.cells.begin(),r.cells.end(),[&](const auto &other){return other.dx==c.dx&&other.dy==c.dy;}))return false;
            r.cells.push_back(c);
        }
        if(r.shape==LayoutShape::Relief) {
            std::string bits;
            if(!(in>>r.maskWidth>>r.maskHeight>>bits)||r.maskWidth<1||r.maskWidth>6||r.maskHeight<1||r.maskHeight>6
                ||bits.size()!=size_t(r.maskWidth*r.maskHeight))return false;
            for(char b:bits) {if(b!='0'&&b!='1')return false;r.mask.push_back(b=='1');}
            if(std::none_of(r.mask.begin(),r.mask.end(),[](auto b){return b!=0;}))return false;
        }
        catalog.push_back(std::move(r));
    }
    out=std::move(catalog);
    return true;
}

inline std::vector<LayoutMatch> MatchLayoutCatalog(const std::vector<LayoutRecipe> &recipes,
    const std::vector<LayoutSceneCell> &grid,int w,int h,int sceneType,int sceneIndex)
{
    std::vector<LayoutMatch> matches;
    if(w<=0||h<=0||size_t(w)*h!=grid.size())return matches;
    const auto index=[h](int x,int y){return size_t(x)*h+y;};
    std::vector<unsigned> claims(grid.size()), witnesses(grid.size());
    for(size_t ri=0;ri<recipes.size();++ri) {
        const auto &r=recipes[ri];
        if(r.sceneType!=sceneType||r.sceneIndex!=sceneIndex||r.cells.empty()||r.cells.size()>16)continue;
        for(int x=0;x<w;++x)for(int y=0;y<h;++y) {
            if(grid[index(x,y)].token!=r.cells.front().token)continue;
            LayoutMatch m{ri,x,y,{},{}};
            bool valid=true;
            for(const auto &c:r.cells) {
                const int64_t xx=int64_t(x)+c.dx,yy=int64_t(y)+c.dy;
                if(xx<0||xx>=w||yy<0||yy>=h){valid=false;break;}
                const auto idx=index(int(xx),int(yy));const auto &cell=grid[idx];
                if(cell.token!=c.token||cell.special||(c.owns&&(!cell.art||cell.structural))){valid=false;break;}
                if(!c.owns){m.witnesses.push_back(idx);continue;} // never suppress context
                constexpr int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
                for(int d=0;d<4;++d) {
                    const int nx=int(xx)+dx[d],ny=int(yy)+dy[d];
                    if(nx>=0&&nx<w&&ny>=0&&ny<h&&grid[index(nx,ny)].structural)valid=false;
                }
                if(std::find(m.owned.begin(),m.owned.end(),idx)!=m.owned.end())valid=false;
                m.owned.push_back(idx);
            }
            if(!valid||m.owned.empty())continue;
            // Fail closed rather than retain unbounded ambiguous matches.
            if(matches.size()>=16384)return {};
            for(auto idx:m.owned)++claims[idx];
            for(auto idx:m.witnesses)++witnesses[idx];
            matches.push_back(std::move(m));
        }
    }
    // Never let file order settle overlapping semantic ownership.
    matches.erase(std::remove_if(matches.begin(),matches.end(),[&](const auto &m){
        return std::any_of(m.owned.begin(),m.owned.end(),[&](auto idx){return claims[idx]!=1||witnesses[idx]!=0;})
            ||std::any_of(m.witnesses.begin(),m.witnesses.end(),[&](auto idx){return claims[idx]!=0;});
    }),matches.end());
    return matches;
}

inline PropVolume GenerateLayoutVolume(const LayoutRecipe &r,Vec2 root,uint32_t seed)
{
    PropVolume out;
    if(!DouglasRoot(root)||!DouglasDimension(r.rx)||!DouglasDimension(r.ry)||!DouglasDimension(r.height)
        ||r.rx>(r.shape==LayoutShape::Linear?1.5:1.25)||r.ry>(r.shape==LayoutShape::Linear?1.5:1.25)||r.height>5.6||r.palette<32||r.palette>255||r.foliage<32||r.foliage>255)return out;
    out.center=root;
    out.patches[0].fill(uint8_t(r.palette));out.patches[1].fill(uint8_t(r.foliage));
    auto &f=out.faces;
    switch(r.shape) {
    case LayoutShape::Tree: PropTree(f,root,r.height,r.rx,true,seed);break;
    case LayoutShape::Rock: AppendDouglasRock(f,root,r.rx,r.ry,r.height,seed);break;
    case LayoutShape::Linear:
    case LayoutShape::Box: AppendDouglasRectUnion(f,root,{{-r.rx,-r.ry,r.rx,r.ry}},r.height);break;
    case LayoutShape::Post: PropPost(f,root,r.rx,r.height);break;
    case LayoutShape::Block: PropBlock(f,root,r.rx,r.height);break;
    case LayoutShape::Ring: AppendDouglasAnnulus(f,root,r.rx*.65,r.rx,r.height,12);break;
    case LayoutShape::Gable:
    case LayoutShape::Hip: AppendDouglasRoof(f,root,r.rx,r.ry,0,r.height,r.shape==LayoutShape::Hip?r.ry*.4:0);break;
    case LayoutShape::Relief: AppendDouglasRelief(f,root,r.mask,r.maskWidth,r.maskHeight,2*r.rx,r.height,r.ry);break;
    case LayoutShape::Ellipsoid: AppendDouglasEllipsoid(f,{root.x,root.y,r.height*.5},{r.rx,r.ry,r.height*.5},12,6,false);break;
    }
    if(f.empty()||f.size()>448)return {};
    for(auto &face:f)for(auto &p:face.vertices) {
        if(!std::isfinite(p.position.x)||!std::isfinite(p.position.y)||!std::isfinite(p.height)||p.height<-.1||p.height>6.5)return {};
        out.radius=std::max(out.radius,std::hypot(p.position.x-root.x,p.position.y-root.y));
        p.u=(p.position.x-root.x+p.position.y-root.y)*1.5;
        p.v=p.height*1.5+(p.position.y-root.y)*.45;
    }
    if(out.radius>1.8)return {};
    out.kind=PropPrimitive::Authored;
    return out;
}

} // namespace devilution::first_person
