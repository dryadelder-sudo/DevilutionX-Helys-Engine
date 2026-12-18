#pragma once

// Read-only compatibility IDs derived from Douglas Pan's SUL-1.0
// town_prop_stencils.hpp, revision 1e0fcf3855a566a32b15391402fc0b4f3652eb60.
// Only input token -> semantic family and required token count. No offsets,
// native placements, source stencils, model designs, textures or map assets.
// The running engine supplies all actual positions and collision state.
#include "first_person_prop_layout.hpp"

namespace devilution::first_person {

enum class IdentifiedKind : uint8_t { Rock, Marker, Barrier };
struct PropIdentity {
    unsigned token, family, count;
    IdentifiedKind kind;
    bool upright;
};

inline constexpr std::array<PropIdentity,163> PropIdentities {{
    {219,1,2,IdentifiedKind::Rock,true},
    {220,1,2,IdentifiedKind::Rock,true},
    {221,2,1,IdentifiedKind::Rock,true},
    {222,3,1,IdentifiedKind::Rock,true},
    {223,4,3,IdentifiedKind::Rock,true},
    {224,4,3,IdentifiedKind::Rock,true},
    {225,4,3,IdentifiedKind::Rock,true},
    {226,5,4,IdentifiedKind::Rock,true},
    {227,5,4,IdentifiedKind::Rock,true},
    {228,5,4,IdentifiedKind::Rock,true},
    {229,5,4,IdentifiedKind::Rock,true},
    {230,6,4,IdentifiedKind::Rock,true},
    {231,6,4,IdentifiedKind::Rock,true},
    {232,6,4,IdentifiedKind::Rock,true},
    {233,6,4,IdentifiedKind::Rock,true},
    {961,7,4,IdentifiedKind::Marker,true},
    {962,7,4,IdentifiedKind::Marker,true},
    {963,7,4,IdentifiedKind::Marker,true},
    {964,7,4,IdentifiedKind::Marker,true},
    {965,8,4,IdentifiedKind::Marker,true},
    {966,8,4,IdentifiedKind::Marker,true},
    {967,8,4,IdentifiedKind::Marker,true},
    {968,8,4,IdentifiedKind::Marker,true},
    {969,9,4,IdentifiedKind::Marker,true},
    {970,9,4,IdentifiedKind::Marker,true},
    {971,9,4,IdentifiedKind::Marker,true},
    {972,9,4,IdentifiedKind::Marker,true},
    {973,10,4,IdentifiedKind::Marker,true},
    {974,10,4,IdentifiedKind::Marker,true},
    {975,10,4,IdentifiedKind::Marker,true},
    {976,10,4,IdentifiedKind::Marker,true},
    {977,11,4,IdentifiedKind::Marker,true},
    {978,11,4,IdentifiedKind::Marker,true},
    {979,11,4,IdentifiedKind::Marker,true},
    {980,11,4,IdentifiedKind::Marker,true},
    {981,12,4,IdentifiedKind::Marker,true},
    {982,12,4,IdentifiedKind::Marker,true},
    {983,12,4,IdentifiedKind::Marker,true},
    {984,12,4,IdentifiedKind::Marker,true},
    {985,13,4,IdentifiedKind::Marker,true},
    {986,13,4,IdentifiedKind::Marker,true},
    {987,13,4,IdentifiedKind::Marker,true},
    {988,13,4,IdentifiedKind::Marker,true},
    {989,14,4,IdentifiedKind::Marker,true},
    {990,14,4,IdentifiedKind::Marker,true},
    {991,14,4,IdentifiedKind::Marker,true},
    {992,14,4,IdentifiedKind::Marker,true},
    {993,15,4,IdentifiedKind::Marker,true},
    {994,15,4,IdentifiedKind::Marker,true},
    {995,15,4,IdentifiedKind::Marker,true},
    {996,15,4,IdentifiedKind::Marker,true},
    {997,16,4,IdentifiedKind::Marker,true},
    {998,16,4,IdentifiedKind::Marker,true},
    {999,16,4,IdentifiedKind::Marker,true},
    {1000,16,4,IdentifiedKind::Marker,true},
    {1001,17,4,IdentifiedKind::Marker,true},
    {1002,17,4,IdentifiedKind::Marker,true},
    {1003,17,4,IdentifiedKind::Marker,true},
    {1004,17,4,IdentifiedKind::Marker,true},
    {1005,18,4,IdentifiedKind::Marker,true},
    {1006,18,4,IdentifiedKind::Marker,true},
    {1007,18,4,IdentifiedKind::Marker,true},
    {1008,18,4,IdentifiedKind::Marker,true},
    {1009,19,4,IdentifiedKind::Marker,true},
    {1010,19,4,IdentifiedKind::Marker,true},
    {1011,19,4,IdentifiedKind::Marker,true},
    {1012,19,4,IdentifiedKind::Marker,true},
    {1013,20,4,IdentifiedKind::Marker,true},
    {1014,20,4,IdentifiedKind::Marker,true},
    {1015,20,4,IdentifiedKind::Marker,true},
    {1016,20,4,IdentifiedKind::Marker,true},
    {1017,21,4,IdentifiedKind::Marker,true},
    {1018,21,4,IdentifiedKind::Marker,true},
    {1019,21,4,IdentifiedKind::Marker,true},
    {1020,21,4,IdentifiedKind::Marker,true},
    {1025,22,4,IdentifiedKind::Marker,true},
    {1026,22,4,IdentifiedKind::Marker,true},
    {1027,22,4,IdentifiedKind::Marker,true},
    {1028,22,4,IdentifiedKind::Marker,true},
    {1029,23,4,IdentifiedKind::Marker,true},
    {1030,23,4,IdentifiedKind::Marker,true},
    {1031,23,4,IdentifiedKind::Marker,true},
    {1032,23,4,IdentifiedKind::Marker,true},
    {1033,24,4,IdentifiedKind::Marker,true},
    {1034,24,4,IdentifiedKind::Marker,true},
    {1035,24,4,IdentifiedKind::Marker,true},
    {1036,24,4,IdentifiedKind::Marker,true},
    {1037,25,4,IdentifiedKind::Marker,true},
    {1038,25,4,IdentifiedKind::Marker,true},
    {1039,25,4,IdentifiedKind::Marker,true},
    {1040,25,4,IdentifiedKind::Marker,true},
    {1041,26,4,IdentifiedKind::Marker,true},
    {1042,26,4,IdentifiedKind::Marker,true},
    {1043,26,4,IdentifiedKind::Marker,true},
    {1044,26,4,IdentifiedKind::Marker,true},
    {1045,27,4,IdentifiedKind::Marker,true},
    {1046,27,4,IdentifiedKind::Marker,true},
    {1047,27,4,IdentifiedKind::Marker,true},
    {1048,27,4,IdentifiedKind::Marker,true},
    {1049,28,2,IdentifiedKind::Barrier,true},
    {1050,28,2,IdentifiedKind::Barrier,true},
    {1051,29,2,IdentifiedKind::Barrier,true},
    {1052,29,2,IdentifiedKind::Barrier,true},
    {1053,30,2,IdentifiedKind::Barrier,true},
    {1054,30,2,IdentifiedKind::Barrier,true},
    {1055,31,2,IdentifiedKind::Barrier,true},
    {1056,31,2,IdentifiedKind::Barrier,true},
    {1057,32,2,IdentifiedKind::Barrier,true},
    {1058,32,2,IdentifiedKind::Barrier,true},
    {1059,33,2,IdentifiedKind::Barrier,true},
    {1060,33,2,IdentifiedKind::Barrier,true},
    {1061,34,2,IdentifiedKind::Barrier,true},
    {1062,34,2,IdentifiedKind::Barrier,true},
    {1064,35,2,IdentifiedKind::Barrier,true},
    {1065,35,2,IdentifiedKind::Barrier,true},
    {1066,36,2,IdentifiedKind::Barrier,true},
    {1067,36,2,IdentifiedKind::Barrier,true},
    {1068,37,2,IdentifiedKind::Barrier,true},
    {1069,37,2,IdentifiedKind::Barrier,true},
    {1070,38,1,IdentifiedKind::Barrier,true},
    {1071,39,2,IdentifiedKind::Barrier,true},
    {1072,39,2,IdentifiedKind::Barrier,true},
    {1073,40,3,IdentifiedKind::Barrier,true},
    {1074,40,3,IdentifiedKind::Barrier,true},
    {1075,40,3,IdentifiedKind::Barrier,true},
    {1076,41,2,IdentifiedKind::Barrier,true},
    {1077,41,2,IdentifiedKind::Barrier,true},
    {1078,42,2,IdentifiedKind::Barrier,true},
    {1079,42,2,IdentifiedKind::Barrier,true},
    {1080,43,1,IdentifiedKind::Barrier,true},
    {1081,44,2,IdentifiedKind::Barrier,true},
    {1082,44,2,IdentifiedKind::Barrier,true},
    {1083,45,2,IdentifiedKind::Barrier,true},
    {1084,45,2,IdentifiedKind::Barrier,true},
    {1085,46,2,IdentifiedKind::Barrier,true},
    {1086,46,2,IdentifiedKind::Barrier,true},
    {1087,47,2,IdentifiedKind::Barrier,true},
    {1088,47,2,IdentifiedKind::Barrier,true},
    {1089,48,2,IdentifiedKind::Barrier,true},
    {1090,48,2,IdentifiedKind::Barrier,true},
    {1091,49,2,IdentifiedKind::Barrier,true},
    {1092,49,2,IdentifiedKind::Barrier,true},
    {1093,50,2,IdentifiedKind::Barrier,false},
    {1094,50,2,IdentifiedKind::Barrier,false},
    {1095,51,2,IdentifiedKind::Barrier,true},
    {1096,51,2,IdentifiedKind::Barrier,false},
    {1097,52,2,IdentifiedKind::Barrier,true},
    {1098,52,2,IdentifiedKind::Barrier,true},
    {1099,53,3,IdentifiedKind::Barrier,true},
    {1100,53,3,IdentifiedKind::Barrier,true},
    {1101,53,3,IdentifiedKind::Barrier,false},
    {1102,54,2,IdentifiedKind::Barrier,true},
    {1103,54,2,IdentifiedKind::Barrier,true},
    {1104,55,2,IdentifiedKind::Barrier,true},
    {1105,55,2,IdentifiedKind::Barrier,true},
    {1106,56,4,IdentifiedKind::Barrier,true},
    {1107,56,4,IdentifiedKind::Barrier,false},
    {1108,56,4,IdentifiedKind::Barrier,true},
    {1109,56,4,IdentifiedKind::Barrier,false},
    {1110,57,4,IdentifiedKind::Barrier,true},
    {1111,57,4,IdentifiedKind::Barrier,false},
    {1112,57,4,IdentifiedKind::Barrier,true},
    {1113,57,4,IdentifiedKind::Barrier,false},
}};

inline const PropIdentity *FindPropIdentity(unsigned token)
{
    const auto it=std::lower_bound(PropIdentities.begin(),PropIdentities.end(),token,
        [](const PropIdentity &v,unsigned id){return v.token<id;});
    return it!=PropIdentities.end()&&it->token==token?&*it:nullptr;
}

// Recover touching copies of the same semantic family without assuming a
// native stencil. Claim only a unique exact partition into connected, complete
// bounded instances. Ambiguous or partial groups remain native.
inline std::vector<PropOwnership> PartitionPropIdentity(const PropOwnership &c,
    const std::vector<PropOwnershipCell> &grid,int height)
{
    if(height<=0||c.cells.empty()||c.cells.size()>256||c.special||c.structural)return {};
    if(!c.semantic||c.cells.front()>=grid.size())return {};
    const auto *tag=FindPropIdentity(grid[c.cells.front()].token);
    if(!tag||tag->family!=c.semantic||!tag->count||c.cells.size()%tag->count)return {};
    std::vector<size_t> ordered=c.cells;
    std::sort(ordered.begin(),ordered.end());
    if(std::adjacent_find(ordered.begin(),ordered.end())!=ordered.end())return {};
    for(auto idx:ordered) {
        if(idx>=grid.size())return {};
        const auto *t=FindPropIdentity(grid[idx].token);
        if(!t||t->family!=c.semantic||t->count!=tag->count||grid[idx].special||grid[idx].structural)return {};
    }
    std::vector<uint8_t> used(ordered.size());
    std::vector<PropOwnership> working,result;
    unsigned solutions=0,steps=0;
    const auto search=[&](auto &&self)->void {
        if(solutions>1||++steps>100000)return;
        const auto it=std::find(used.begin(),used.end(),0);
        if(it==used.end()) {++solutions;if(solutions==1)result=working;return;}
        const size_t first=size_t(it-used.begin()),idx=ordered[first];
        const int ax=int(idx/height),ay=int(idx%height);
        std::vector<std::vector<size_t>> candidates;
        for(int x=ax-1;x<=ax;++x)for(int y=ay-1;y<=ay;++y) {
            if(x<0)continue;
            for(unsigned mask=1;mask<16;++mask) {
                if(PropPopcount(mask)!=int(tag->count))continue;
                // The four cells form a square; opposite corners alone are disconnected.
                if(mask==6||mask==9)continue;
                std::vector<size_t> members;
                std::array<unsigned,4> tokens{};
                bool ok=true;
                for(int bit=0;bit<4&&ok;++bit)if(mask&(1U<<bit)) {
                    const int cy=y+bit%2;
                    if(cy<0||cy>=height){ok=false;break;}
                    const size_t k=size_t(x+bit/2)*height+cy;
                    auto found=std::lower_bound(ordered.begin(),ordered.end(),k);
                    if(found==ordered.end()||*found!=k||used[size_t(found-ordered.begin())]) {ok=false;break;}
                    const auto token=grid[k].token;
                    if(std::find(tokens.begin(),tokens.begin()+members.size(),token)!=tokens.begin()+members.size()) {ok=false;break;}
                    tokens[members.size()]=token;
                    members.push_back(size_t(found-ordered.begin()));
                }
                if(!ok||std::find(members.begin(),members.end(),first)==members.end())continue;
                if(std::find(candidates.begin(),candidates.end(),members)==candidates.end())
                    candidates.push_back(std::move(members));
            }
        }
        // A one-cell group can occur at a grid edge with no enclosing 2x2.
        if(tag->count==1&&candidates.empty())candidates.push_back({first});
        for(const auto &members:candidates) {
            PropOwnership group;group.semantic=c.semantic;
            group.minX=group.maxX=ax;group.minY=group.maxY=ay;
            for(auto i:members) {
                used[i]=1;const auto k=ordered[i];group.cells.push_back(k);
                group.minX=std::min(group.minX,int(k/height));group.maxX=std::max(group.maxX,int(k/height));
                group.minY=std::min(group.minY,int(k%height));group.maxY=std::max(group.maxY,int(k%height));
            }
            for(auto k:group.cells)if(grid[k].solid)
                group.solidMask|=1U<<((int(k/height)-group.minX)*2+int(k%height)-group.minY);
            working.push_back(std::move(group));self(self);working.pop_back();
            for(auto i:members)used[i]=0;
            if(solutions>1||steps>100000)break;
        }
    };
    search(search);
    return solutions==1&&steps<=100000?result:std::vector<PropOwnership>{};
}

enum class IdentityReason : uint8_t { Accepted, Incomplete, Protected, Mesh, Count };

inline PropVolume GenerateIdentifiedProp(const PropOwnership &c,
    const std::vector<PropOwnershipCell> &grid,int gridHeight,
    unsigned palette,IdentityReason &reason,bool allowPartial=false)
{
    reason=IdentityReason::Incomplete;
    if(gridHeight<=0||c.cells.empty()||c.cells.size()>4||!c.semantic||!c.Bounded())return {};
    if(c.special||c.structural){reason=IdentityReason::Protected;return {};}
    const PropIdentity *first=nullptr;
    std::array<unsigned,4> seen{};
    size_t n=0;
    bool allUpright=true,visibleOrSolid=false;
    for(const auto idx:c.cells) {
        if(idx>=grid.size())return {};
        const auto &cell=grid[idx];
        if(cell.special||cell.structural){reason=IdentityReason::Protected;return {};}
        const auto *tag=FindPropIdentity(cell.token);
        if(!tag||tag->family!=c.semantic||(allowPartial?tag->count<=c.cells.size():tag->count!=c.cells.size())
            ||std::find(seen.begin(),seen.begin()+n,tag->token)!=seen.begin()+n)return {};
        seen[n++]=tag->token;
        if(!first)first=tag;
        allUpright &= tag->upright && cell.solid;
        visibleOrSolid |= cell.contributes || cell.solid;
    }
    // Partial typed components must have a real visible or solid contributor.
    // Distinct exact type IDs are still mandatory; no guesses from pixels.
    if(allowPartial&&!visibleOrSolid)return {};
    // Complete or explicitly partial ID membership, not a copied layout.
    // Generic shape and size tiers are independent of any upstream model.
    LayoutRecipe recipe{};
    const double sx=1+c.maxX-c.minX,sy=1+c.maxY-c.minY;
    recipe.palette=recipe.foliage=palette;
    PropPrimitive kind;
    switch(first->kind) {
    case IdentifiedKind::Rock:
        recipe.shape=LayoutShape::Rock;
        recipe.rx=sx>1?.72:.34;recipe.ry=sy>1?.72:.34;
        recipe.height=c.cells.size()>1?.75:.45;
        kind=PropPrimitive::Rock;break;
    case IdentifiedKind::Marker:
        recipe.shape=LayoutShape::Block;
        recipe.rx=recipe.ry=c.cells.size()>1?.35:.23;
        recipe.height=.95;
        kind=PropPrimitive::Block;break;
    case IdentifiedKind::Barrier:
        recipe.shape=LayoutShape::Linear;
        recipe.rx=sx>1?.85:.30;recipe.ry=sy>1?.85:.30;
        if(sx==1&&sy==1)recipe.ry=.17;
        else if(sx>sy)recipe.ry=.17;
        else if(sy>sx)recipe.rx=.17;
        recipe.height=allUpright?.95:.24;
        kind=PropPrimitive::Linear;break;
    default:return {};
    }
    const Vec2 root{(c.minX+c.maxX+1)*.5,(c.minY+c.maxY+1)*.5};
    auto volume=GenerateLayoutVolume(recipe,root,uint32_t(c.cells.front()));
    if(volume.kind==PropPrimitive::Native){reason=IdentityReason::Mesh;return {};}
    volume.kind=kind;
    reason=IdentityReason::Accepted;
    return volume;
}

} // namespace devilution::first_person
