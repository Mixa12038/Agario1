#pragma once

#include "entity.hpp"

#include <cstdint>

class Player final : public Entity
{
public:
    Player(std::uint32_t id, Vector2 pos, float radius)
        : id_(id), pos_(pos), radius_(radius) {}

    void update(float dt) override
    {
        const float speed = 160.f / (1.f + radius_ * 0.02f);
        pos_ = pos_ + dir_.normalized() * (speed * dt);
    }

    float radius() const override { return radius_; }
    Vector2 position() const override { return pos_; }

    std::uint32_t id() const noexcept { return id_; }

    void set_direction(Vector2 dir) { dir_ = dir; }
    void set_position(Vector2 pos) { pos_ = pos; }
    void grow(float amount) { radius_ += amount; }

private:
    std::uint32_t id_ = 0;
    Vector2 pos_{};
    Vector2 dir_{};
    float radius_ = 16.f;
};