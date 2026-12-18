#pragma once

// Technical input identities only, from Douglas Pan's town_vegetation.cpp
// (SUL-1.0, revision 1e0fcf3855a566a32b15391402fc0b4f3652eb60).
// No source placements, stencils, trunk offsets, silhouettes or assets.
// The live grid and collision flags determine ownership and root position.
#include "first_person_procedural_props.hpp"

namespace devilution::first_person {

inline unsigned VegetationFamilies(unsigned piece)
{
    if(piece>=115&&piece<=130)return 1U;
    if(piece>=131&&piece<=162)return 2U;
    if(piece>=187&&piece<=216)return 4U;
    if(piece>=313&&piece<=364)return 8U;
    if(piece>=163&&piece<=170)return 16U;
    if(piece>=171&&piece<=178)return 16U|32U;
    if(piece>=179&&piece<=186)return 32U;
    return 0;
}
inline unsigned VegetationSpecial(unsigned piece)
{
    switch(piece) {
    case 359:return 1;case 357:return 2;
    case 128:return 6;case 129:return 7;case 127:return 8;case 116:return 9;
    case 156:return 10;case 157:return 11;case 155:return 12;
    case 161:return 13;case 159:return 14;
    case 213:return 15;case 211:return 16;case 216:return 17;case 215:return 18;
    default:return 0;
    }
}
inline unsigned VegetationAnchor(unsigned piece,unsigned special)
{
    switch(piece) {
    case 127:case 155:case 211:case 357:
        return special==VegetationSpecial(piece)?VegetationFamilies(piece):0;
    case 167:return special==0?16U:0;
    case 179:return special==0?32U:0;
    default:return 0;
    }
}

struct VegetationCell {
    unsigned token=0,special=0;
    bool solid=false,protectedCell=false;
};
struct VegetationGroup {
    size_t anchor=0;
    unsigned family=0;
    std::vector<size_t> cells;
    Vec2 root{};
    bool grounded=false;
};
struct VegetationOwnership {
    std::vector<VegetationGroup> groups;
    unsigned tagged=0,ambiguous=0,unowned=0,orphanRecovered=0;
    unsigned attached=0,fragmentGroups=0,unownedProtected=0;
};

inline VegetationOwnership IdentifyVegetation(const std::vector<VegetationCell>& grid,int width,int height)
{
    VegetationOwnership out;
    if(width<=0||height<=0||size_t(width)*height!=grid.size())return out;
    const auto eligible=[](const VegetationCell& c) {
        return !c.protectedCell&&VegetationFamilies(c.token)
            &&(c.special==0||VegetationSpecial(c.token)==c.special);
    };
    std::vector<int> best(grid.size(),100000),owner(grid.size(),-1);
    // Each verified anchor walks only connected, compatible technical tokens.
    // Equal-distance ownership is unresolved rather than assigned arbitrarily.
    constexpr int Reach=10;
    for(size_t anchor=0;anchor<grid.size();++anchor) {
        const auto &a=grid[anchor];
        if(!eligible(a))continue;
        const unsigned family=VegetationAnchor(a.token,a.special);
        if(!family)continue;
        const int id=int(out.groups.size());
        out.groups.push_back({anchor,family,{}, {},false});
        std::vector<int> distance(grid.size(),-1);
        std::vector<size_t> queue{anchor};distance[anchor]=0;
        for(size_t j=0;j<queue.size();++j) {
            const size_t i=queue[j];const int d=distance[i];
            if(d<best[i]) {best[i]=d;owner[i]=id;}
            else if(d==best[i]&&owner[i]!=id)owner[i]=-2;
            if(d==Reach)continue;
            const int x=int(i/height),y=int(i%height);
            constexpr int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
            for(int k=0;k<4;++k) {
                const int nx=x+dx[k],ny=y+dy[k];
                if(nx<0||ny<0||nx>=width||ny>=height)continue;
                const size_t n=size_t(nx)*height+ny;
                if(distance[n]!=-1||!eligible(grid[n])||!(VegetationFamilies(grid[n].token)&family))continue;
                if(n!=anchor&&VegetationAnchor(grid[n].token,grid[n].special))continue;
                distance[n]=d+1;queue.push_back(n);
            }
        }
    }
    // A clipped tree may have lost its principal anchor but retained an
    // exact decoration pair. Recover only isolated, unique-token components
    // with an unambiguous single family; never spawn a second tree alongside
    // a known owner or combine duplicate instances.
    std::vector<std::array<uint8_t,365>> ownerTokens(out.groups.size());
    std::vector<uint8_t> attached(grid.size());
    for(size_t i=0;i<grid.size();++i)if(owner[i]>=0)
        ownerTokens[size_t(owner[i])][grid[i].token]=1;
    std::vector<uint8_t> visited(grid.size());
    for(size_t start=0;start<grid.size();++start) {
        if(visited[start]||owner[start]!=-1||!eligible(grid[start]))continue;
        std::vector<size_t> queue{start};
        visited[start]=1;
        unsigned families=VegetationFamilies(grid[start].token);
        bool touchesOwner=false,duplicate=false;
        size_t witness=grid.size();
        std::array<uint8_t,365> tokens{};
        for(size_t j=0;j<queue.size();++j) {
            const size_t idx=queue[j];const auto &cell=grid[idx];
            families&=VegetationFamilies(cell.token);
            if(tokens[cell.token])duplicate=true;
            tokens[cell.token]=1;
            if(cell.special&&VegetationSpecial(cell.token)==cell.special&&witness==grid.size())witness=idx;
            const int x=int(idx/height),y=int(idx%height);
            constexpr int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
            for(int k=0;k<4;++k) {
                const int nx=x+dx[k],ny=y+dy[k];
                if(nx<0||ny<0||nx>=width||ny>=height)continue;
                const size_t n=size_t(nx)*height+ny;
                if(!eligible(grid[n])||!(VegetationFamilies(grid[n].token)&VegetationFamilies(cell.token)))continue;
                if(owner[n]!=-1){touchesOwner=true;continue;}
                if(!visited[n]){visited[n]=1;queue.push_back(n);}
            }
        }
        if(duplicate||!families||(families&(families-1))||queue.size()>64)continue;
        // A disconnected strip of unique typed input may belong to a single
        // existing tree across one missing tile. Never choose between owners,
        // absorb duplicate tokens, or move an already accepted tree root.
        int candidate=-1;
        bool conflict=false;
        for(auto idx:queue) {
            const int x=int(idx/height),y=int(idx%height);
            for(int dx=-2;dx<=2;++dx)for(int dy=-2;dy<=2;++dy) {
                if(std::abs(dx)+std::abs(dy)>2)continue;
                const int nx=x+dx,ny=y+dy;
                if(nx<0||ny<0||nx>=width||ny>=height)continue;
                const auto n=size_t(nx)*height+ny;
                if(!(VegetationFamilies(grid[n].token)&families))continue;
                if(owner[n]==-2){conflict=true;continue;}
                if(owner[n]<0||out.groups[size_t(owner[n])].family!=families)continue;
                if(candidate>=0&&candidate!=owner[n])conflict=true;
                candidate=owner[n];
            }
        }
        if(candidate>=0) {
            const auto &anchor=out.groups[size_t(candidate)].anchor;
            for(auto idx:queue) {
                const int d=std::abs(int(idx/height)-int(anchor/height))
                    +std::abs(int(idx%height)-int(anchor%height));
                if(d>12||ownerTokens[size_t(candidate)][grid[idx].token])conflict=true;
            }
            if(!conflict)for(auto idx:queue) {
                owner[idx]=candidate;ownerTokens[size_t(candidate)][grid[idx].token]=1;
                attached[idx]=1;++out.attached;
            }
            continue;
        }
        if(touchesOwner||conflict)continue;
        // Isolated MIN-only remnants can have lost the anchor without ever
        // having a special sprite. Require an unambiguous singleton family,
        // at least three distinct IDs and an actual solid witness.
        const bool fragment=witness==grid.size();
        if(fragment) {
            if(!(families&(16U|32U))||queue.size()<3)continue;
            for(auto idx:queue)if(grid[idx].solid){witness=idx;break;}
            if(witness==grid.size())continue;
        }
        const int wx=int(witness/height),wy=int(witness%height);
        // Prefer a real collision support near the surviving special witness,
        // never reconstruct the missing source offset or an absent tile.
        size_t root=grid.size();int nearest=3;
        for(auto idx:queue)if(grid[idx].solid) {
            const int d=std::abs(int(idx/height)-wx)+std::abs(int(idx%height)-wy);
            if(d<nearest){nearest=d;root=idx;}
        }
        if(root==grid.size()||queue.size()<2)continue;
        const int id=int(out.groups.size());
        out.groups.push_back({root,families,{}, {},false});
        ownerTokens.emplace_back();
        for(auto idx:queue){owner[idx]=id;ownerTokens.back()[grid[idx].token]=1;}
        ++out.orphanRecovered;
        out.fragmentGroups+=fragment;
    }
    for(size_t i=0;i<grid.size();++i) if(VegetationFamilies(grid[i].token)) {
        ++out.tagged;
        if(owner[i]==-2)++out.ambiguous;
        else if(owner[i]<0){++out.unowned;out.unownedProtected+=!eligible(grid[i]);}
        else out.groups[size_t(owner[i])].cells.push_back(i);
    }
    for(auto &g:out.groups) {
        const int ax=int(g.anchor/height),ay=int(g.anchor%height);
        int nearest=3;double sx=0,sy=0;unsigned n=0;
        for(auto idx:g.cells)if(grid[idx].solid&&!attached[idx]) {
            const int x=int(idx/height),y=int(idx%height);
            const int d=std::abs(ax-x)+std::abs(ay-y);
            if(d<nearest){nearest=d;sx=sy=0;n=0;}
            if(d==nearest){sx+=x+.5;sy+=y+.5;++n;}
        }
        // Only a supported tree with independently owned neighboring cells.
        if(n&&g.cells.size()>=2) {g.grounded=true;g.root={sx/n,sy/n};}
    }
    return out;
}

inline PropVolume GenerateVegetationVolume(const VegetationGroup& group,unsigned trunk,unsigned leaves)
{
    if(!group.grounded||!DouglasRoot(group.root)||trunk<32||trunk>255||leaves<32||leaves>255)return {};
    PropVolume out;
    out.center=group.root;
    out.patches[0].fill(uint8_t(trunk));out.patches[1].fill(uint8_t(leaves));
    const bool foliage=(group.family&(2U|4U|8U))!=0;
    // Original generic size tiers, not source meshes or model parameters.
    const bool small=(group.family&(16U|32U))!=0;
    const double height=small?2.4:3.8,radius=small?.65:1.15;
    PropTree(out.faces,out.center,height,radius,foliage,uint32_t(group.anchor));
    if(out.faces.empty()||out.faces.size()>448)return {};
    for(auto &face:out.faces)for(auto &p:face.vertices) {
        if(!std::isfinite(p.position.x)||!std::isfinite(p.position.y)||!std::isfinite(p.height)||p.height<-.1||p.height>6.5)return {};
        out.radius=std::max(out.radius,std::hypot(p.position.x-out.center.x,p.position.y-out.center.y));
        p.u=(p.position.x-out.center.x+p.position.y-out.center.y)*1.5;
        p.v=p.height*1.5+(p.position.y-out.center.y)*.45;
    }
    if(out.radius>1.8)return {};
    out.kind=PropPrimitive::Tree;
    return out;
}

} // namespace devilution::first_person
