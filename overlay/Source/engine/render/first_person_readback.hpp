#pragma once

#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace devilution::first_person {

// Portable Vulkan readback memory selection contract. Upload memory has a
// different access pattern and must retain its independent selection policy.
inline uint32_t SelectReadbackMemoryType(uint32_t compatible,uint32_t count,
    const uint32_t *flags,uint32_t visible,uint32_t coherent,uint32_t cached)
{
    const uint32_t preferred[]={
        visible|cached|coherent,visible|cached,visible|coherent,visible
    };
    for(const uint32_t required:preferred)
        for(uint32_t i=0;i<std::min(count,32U);++i)
            if((compatible&(uint32_t(1)<<i))&&(flags[i]&required)==required)
                return i;
    throw std::runtime_error("No host-visible Vulkan readback memory type");
}
} // namespace devilution::first_person
