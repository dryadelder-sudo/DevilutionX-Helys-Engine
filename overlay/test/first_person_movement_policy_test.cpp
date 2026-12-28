#include "engine/render/first_person_movement_policy.hpp"
using devilution::first_person::FpsRangedMovementAllowed;
static_assert(FpsRangedMovementAllowed(true,false,false,true,true));
static_assert(!FpsRangedMovementAllowed(false,false,false,true,true)); // iso/legacy
static_assert(!FpsRangedMovementAllowed(true,true,false,true,true)); // network authority
static_assert(!FpsRangedMovementAllowed(true,false,true,true,true)); // town
static_assert(!FpsRangedMovementAllowed(true,false,false,false,true)); // non-attack states
static_assert(!FpsRangedMovementAllowed(true,false,false,true,false)); // melee
int main() { return 0; }
