#pragma once
#include <array>
#include <cstdint>

namespace devilution::first_person {
constexpr int ModuleOrigin = 16;
constexpr int ModuleSize = 2;
struct ModuleCell {
    uint16_t piece;
    int special;
    bool solid;
    bool door;
};
struct DungeonModule {
    int x, y, id;
    std::array<ModuleCell, 4> cells;
    unsigned solidMask = 0, specialMask = 0, doorMask = 0;
};
template<class ReadCell>
DungeonModule ReadDungeonModule(int mx, int my, int id, ReadCell read)
{
    DungeonModule m{ModuleOrigin + ModuleSize * mx, ModuleOrigin + ModuleSize * my, id, {}};
    // Same ordering as DRLG_LPass3: micro1, micro2, micro3, micro4.
    for (unsigned i = 0; i < 4; ++i) {
        auto c = read(m.x + int(i % 2), m.y + int(i / 2));
        m.cells[i] = c;
        if (c.solid) m.solidMask |= 1U << i;
        if (c.special > 0) m.specialMask |= 1U << i;
        if (c.door) m.doorMask |= 1U << i;
    }
    return m;
}
} // namespace devilution::first_person
