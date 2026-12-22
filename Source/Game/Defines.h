#pragma once


enum PhysicsCategory : unsigned
{
    PhysicsCategory_Static = 1 << 0,
    PhysicsCategory_Player = 1 << 1,
    PhysicsCategory_Enemy = 1 << 2,
    PhysicsCategory_Projectile = 1 << 3,
    PhysicsCategory_Pickup = 1 << 4,
};