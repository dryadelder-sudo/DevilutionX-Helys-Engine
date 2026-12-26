#pragma once
#include <array>
#include <cstdint>
#include <ostream>

namespace devilution::two_fronts {
struct MovementTotals {
    uint64_t samples=0, input=0, pending=0, walking=0, inactive=0, progressed=0, animationChanged=0, stalls=0;
    void Add(bool requested,bool path,bool walk,bool active,bool moved,bool frameChanged,bool stall)
    {
        ++samples; input+=requested; pending+=path; walking+=walk; inactive+=!active;
        progressed+=moved; animationChanged+=frameChanged; stalls+=stall;
    }
};
struct MovementDiagnostics {
    std::array<std::array<MovementTotals,3>,7> totals{};
    void Add(unsigned id,unsigned view,bool input,bool path,bool walking,bool active,bool moved,bool animated,bool stall)
    {
        if(id<totals.size()&&view<3)totals[id][view].Add(input,path,walking,active,moved,animated,stall);
    }
    void Write(std::ostream &o)const
    {
        constexpr const char *views[]={ "2D","ISO3D","FPS" };
        for(unsigned id=0;id<totals.size();++id)
            for(unsigned view=0;view<3;++view) {
                const auto &t=totals[id][view];
                if(!t.samples)continue;
                o<<"MOVEMENT class="<<id<<" view="<<views[view]<<" samples="<<t.samples
                 <<" input="<<t.input<<" path="<<t.pending<<" walking="<<t.walking
                 <<" inactive="<<t.inactive<<" progress="<<t.progressed<<" animation_changes="<<t.animationChanged
                 <<" suspected_stalls="<<t.stalls<<'\n';
            }
    }
};
} // namespace devilution::two_fronts
