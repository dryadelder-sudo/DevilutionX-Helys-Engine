#pragma once

// Original generic automatic scenery proxy mapping. No named game assets,
// tile identifiers, authored map layouts or sprite-to-model reconstruction.
// Infer only a broad generic primitive from static ownership and coarse
// dimensions/opacity. Ambiguous, structural and interactive art stays native.
#include "first_person_prop_layout.hpp"

namespace devilution::first_person {

// An oversized component is eligible only as ONE full, straight, 3-cell
// static obstacle. Never carve a large component into smaller replacements.
struct AutoPropLine {
    int length=0;
    bool alongX=false;
};
inline AutoPropLine FindAutoPropLine(const PropOwnership &c,
    const std::vector<PropOwnershipCell> &grid,int gridHeight)
{
    if(gridHeight<=0||c.special||c.structural||c.cells.size()!=3)return {};
    const bool x=c.maxX-c.minX==2&&c.maxY==c.minY;
    const bool y=c.maxY-c.minY==2&&c.maxX==c.minX;
    if(!x&&!y)return {};
    unsigned seen=0;
    for(auto idx:c.cells) {
        if(idx>=grid.size())return {};
        const int xx=int(idx/gridHeight),yy=int(idx%gridHeight);
        const int offset=x?xx-c.minX:yy-c.minY;
        if(offset<0||offset>2||(x?yy!=c.minY:xx!=c.minX)||(seen&(1U<<offset)))return {};
        seen|=1U<<offset;
        const auto &cell=grid[idx];
        if(!cell.contributes||!cell.solid||cell.special||cell.structural)return {};
    }
    return {3,x};
}

enum class AutoPropReason : uint8_t { Accepted, Owner, Bounds, Ground, Sparse, Profile, Material, Mesh, Count };
struct AutoPropPlan {
    PropPrimitive kind=PropPrimitive::Native;
    LayoutRecipe recipe{};
};

inline AutoPropPlan PlanAutoProp(const PropCandidate &a,AutoPropLine line,
    AutoPropReason &reason)
{
    auto reject=[&](AutoPropReason why)->AutoPropPlan{reason=why;return {};};
    reason=AutoPropReason::Accepted;
    const bool extended=line.length==3;
    const bool paired=a.solidMask==3||a.solidMask==12||a.solidMask==5||a.solidMask==10;
    // BuildTerrainProps has already established complete contributor ownership.
    // SOL is a gameplay collision flag, not a second ownership classification.
    // Preserve the actual structural/special veto and require a real anchor,
    // but do not reject bounded owners for their neighbors or SOL population.
    if(a.dynamicOrSpecial||a.adjacentSolid||a.solidMask>15
        ||(line.length!=0&&!extended)
        ||(extended?a.solidMask!=0:(!a.solidMask&&!(a.town&&a.artAnchor))))
        return reject(AutoPropReason::Owner);
    if(!std::isfinite(a.elevation)||a.elevation<-.75||a.elevation>.75)
        return reject(AutoPropReason::Ground);
    if(!a.pixels||a.width<8||a.height<8||a.width>(extended?192:128)||a.height>128)
        return reject(AutoPropReason::Bounds);

    // Abstract density and support only, not a reconstruction of any
    // individual sprite outline or material pattern. Require real support
    // in the bottom zone and several occupied rows of substantial width.
    int opaque=0,bottom=0,bottomRows=0,denseRows=0,bodyRows=0;
    std::array<unsigned,256> histogram{};
    const int bottomStart=a.height-std::max(2,a.height/5);
    for(int y=0;y<a.height;++y) {
        int row=0;
        for(int x=0;x<a.width;++x) {
            const auto p=a.pixels[y*a.width+x];
            if(!p)continue;
            ++row;++opaque;
            if(p>=32)++histogram[p];
        }
        if(row>=std::max(2,a.width/4))++bodyRows;
        if(row*5>=a.width*3)++denseRows;
        if(y>=bottomStart) {bottom+=row;bottomRows+=row>=std::max(2,a.width/5);}
    }
    if(opaque*100<a.width*a.height*42||bodyRows*5<a.height*3||bottomRows<2
        ||bottom*5<(a.height-bottomStart)*a.width)return reject(AutoPropReason::Sparse);

    // Prefer a small number of intentionally generic physical size tiers
    // over a fit to the original silhouette. All meshes remain in the
    // current renderer's bounded radius, height and face budget.
    const int h=extended?std::max(0,a.height-32):a.height;
    AutoPropPlan plan;
    auto &r=plan.recipe;
    if((paired||extended)&&h>=8&&h<=64&&a.width>=h*2
        &&denseRows*3>=a.height) {
        plan.kind=PropPrimitive::Linear;r.shape=LayoutShape::Linear;
        const bool alongX=extended?line.alongX:(a.solidMask==5||a.solidMask==10);
        const double half=extended?1.38:.88;
        r.rx=alongX?half:.19;r.ry=alongX?.19:half;
        r.height=h<=16?.25:h<=32?.5:h<=48?1.:1.5;
    } else if(!extended&&h>=24&&h<=104&&a.width*2<=h
        &&denseRows*2>=a.height) {
        plan.kind=PropPrimitive::Post;r.shape=LayoutShape::Post;
        r.rx=r.ry=a.width<16?.11:.19;
        r.height=h<=40?1.:h<=72?1.75:2.75;
    } else if(!extended&&h<=48&&a.width*2>=h&&a.width<=h*3) {
        plan.kind=PropPrimitive::Rock;r.shape=LayoutShape::Rock;
        r.rx=a.width<=16?.18:a.width<=32?.3:.43;r.ry=r.rx*.85;
        r.height=h<=12?.25:h<=24?.5:h<=36?.85:1.2;
    } else if(!extended&&h<=104&&a.width*2>=h&&a.width<=h*2
        &&denseRows*2>=a.height) {
        plan.kind=PropPrimitive::Block;r.shape=LayoutShape::Block;
        r.rx=r.ry=a.width<=24?.2:a.width<=48?.3:.4;
        r.height=h<=32?.75:h<=56?1.25:h<=80?2.:2.75;
    } else return reject(AutoPropReason::Profile);

    // Choose a single stable color index, never copy a native art patch.
    const auto index=std::max_element(histogram.begin()+32,histogram.end());
    unsigned stable=0;
    for(size_t i=32;i<histogram.size();++i)stable+=histogram[i];
    if(stable*4<unsigned(opaque)*3||*index<4)return reject(AutoPropReason::Material);
    r.palette=r.foliage=unsigned(index-histogram.begin());
    return plan;
}

inline PropVolume GenerateAutoProp(const PropCandidate &a,AutoPropLine line,
    Vec2 root,uint32_t seed,AutoPropReason &reason)
{
    auto plan=PlanAutoProp(a,line,reason);
    if(plan.kind==PropPrimitive::Native)return {};
    auto volume=GenerateLayoutVolume(plan.recipe,root,seed);
    if(volume.kind==PropPrimitive::Native){reason=AutoPropReason::Mesh;return {};}
    volume.kind=plan.kind;
    return volume;
}

} // namespace devilution::first_person
