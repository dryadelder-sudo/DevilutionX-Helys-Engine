#pragma once

namespace devilution::first_person {

// Fractional movement remains a local FPS feature. In native/iso views,
// multiplayer, town and non-ranged animation states, native scheduling wins.
constexpr bool FpsRangedMovementAllowed(bool fps,bool multiplayer,bool town,bool rangedAttack,bool rangedWeapon)
{
    return fps&&!multiplayer&&!town&&rangedAttack&&rangedWeapon;
}

} // namespace devilution::first_person
