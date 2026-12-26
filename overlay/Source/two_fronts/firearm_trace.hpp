#pragma once
#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <ostream>
#include <array>
namespace devilution::two_fronts {
enum class TraceResult { Clear, Blocked, Hit };
template<class Blocked, class Hit>
TraceResult TraceShot(int x, int y, int endX, int endY, Blocked blocked, Hit hit)
{
    const int dx = std::abs(endX - x), dy = std::abs(endY - y);
    const int sx = x < endX ? 1 : -1, sy = y < endY ? 1 : -1;
    int err = dx - dy;
    while (x != endX || y != endY) {
        const int e2 = 2 * err;
        const int oldX = x, oldY = y;
        if (e2 > -dy) { err -= dy; x += sx; }
        if (e2 < dx) { err += dx; y += sy; }
        // Diagonal corner blocking: two orthogonal walls cannot be shot through.
        if (x != oldX && y != oldY && blocked(x, oldY) && blocked(oldX, y))
            return TraceResult::Blocked;
        if (blocked(x, y)) return TraceResult::Blocked;
        if (hit(x, y)) return TraceResult::Hit;
    }
    return TraceResult::Clear;
}
struct SonoShotTotals {
    uint64_t attempts=0, fired=0, range=0, blocked=0, mana=0, cooldown=0, invalid=0,
        hits=0, misses=0, damage=0, manaSpent=0;
};
inline std::array<SonoShotTotals, 3> SonoShots{};
inline std::array<uint64_t, 6> MarineVisualChanges{};
inline uint64_t MarineStarterInventories = 0;
inline void WriteSonoShots(std::ostream &o)
{
    o << "MARINE_SCALE source=32x40 rendered=64x80 nearest=2 starter_inventories=" << MarineStarterInventories << '\n';
    for (size_t i=0;i<MarineVisualChanges.size();++i)
        o << "MARINE_VISUAL id=" << i << " changes=" << MarineVisualChanges[i] << '\n';
    for (size_t i=0;i<SonoShots.size();++i) {
        const auto &s=SonoShots[i];
        o<<"SONO weapon="<<i<<" attempts="<<s.attempts<<" fired="<<s.fired
         <<" range="<<s.range<<" blocked="<<s.blocked<<" mana="<<s.mana
         <<" cooldown="<<s.cooldown<<" invalid="<<s.invalid<<" hits="<<s.hits
         <<" misses="<<s.misses<<" damage="<<s.damage<<" mana_spent="<<s.manaSpent<<'\n';
    }
}
}
