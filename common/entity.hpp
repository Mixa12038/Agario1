#pragma once

#include "vector2d.hpp"

class Entity
{
public:
    virtual ~Entity() = default;

    virtual void update(float dt) = 0;
    virtual float radius() const = 0;
    virtual Vector2 position() const = 0;

    bool intersects(const Entity &other) const
    {
        const float reach = radius() + other.radius();
        return (position() - other.position()).length() < reach;
    }
};