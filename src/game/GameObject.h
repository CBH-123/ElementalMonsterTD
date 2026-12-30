#pragma once

#include "GameTypes.h"

/**
 * @brief Minimal polymorphic base class for updateable world objects.
 *
 * MonsterTower derives from GameObject, and concrete elemental towers derive
 * from MonsterTower. This gives the project a clear two-level inheritance chain
 * for the object-oriented programming requirement.
 *
 * 此处应用了“抽象基类 + 虚函数”，满足课程对继承层次和运行时多态的要求：
 * derived classes must provide update(), while callers can work through the
 * GameObject interface.
 */
class GameObject {
public:
    /// World-space position shared by derived gameplay objects.
    Vec2 pos{};

    virtual ~GameObject() = default;

    /// Advance object state by elapsed seconds; implemented by concrete subclasses.
    virtual void update(float dt) = 0;
};
