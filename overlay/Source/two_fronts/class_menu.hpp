#pragma once
#include <cstddef>
#include <cstdint>

namespace devilution::two_fronts {
enum class ClassGroup : uint8_t { Diablo, Hellfire, Helys };
constexpr ClassGroup GroupForClass(size_t id)
{
    return id < 3 ? ClassGroup::Diablo : id < 6 ? ClassGroup::Hellfire : ClassGroup::Helys;
}
// Native hidden classes already have the engine's fallback graphics.
// Helys custom classes are testable only in full, non-vanilla single player.
constexpr bool ClassAvailable(size_t id, bool hellfire, bool spawn, bool multi, bool vanilla)
{
    return id < 3 || (id < 6 ? hellfire && !spawn : !spawn && !multi && !vanilla);
}
} // namespace devilution::two_fronts
