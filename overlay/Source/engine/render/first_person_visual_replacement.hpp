#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

namespace devilution::first_person {

// Content modules agree on static visual keys for the current map. Zero is
// reserved for simulation-owned visuals and native geometry without a binding.
class VisualReplacementLayer {
public:
    bool Add(uint32_t key)
    {
        if (key==0 || Contains(key) || used_==keys_.size()) return false;
        keys_[used_++]=key;
        return true;
    }

    bool Contains(uint32_t key) const
    {
        return key!=0 && std::find(keys_.begin(),keys_.begin()+used_,key)!=keys_.begin()+used_;
    }

private:
    std::array<uint32_t,128> keys_{};
    unsigned used_=0;
};

inline constexpr uint32_t TownBuildingVisualKey(unsigned ordinal) { return 0x10000u+ordinal; }

struct VisualReplacementStats {
    std::array<uint32_t,5> imported{}, rendered{}, culled{};
    uint32_t replacedBuildings=0, unmatchedBuildings=0, unmatchedScenery=0;
};
}
