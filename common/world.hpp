#pragma once

#include "food.hpp"
#include "player.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

struct CellView
{
    std::uint32_t id = 0;
    float x = 0.f;
    float y = 0.f;
    float radius = 0.f;
    std::uint8_t kind = 0;
    std::string name;
};

class World
{
public:
    static constexpr float kMap = 2000.f;

    std::uint32_t add_player(Vector2 pos, float radius = 18.f, std::string name = {});
    void remove_player(std::uint32_t id);
    void set_direction(std::uint32_t id, Vector2 dir);

    bool has_player(std::uint32_t id) const;

    void tick(float dt);

    void spawn_food_for_test(Vector2 pos);

    std::size_t size() const { return entities_.size(); }
    std::vector<CellView> snapshot() const;

private:
    void spawn_food_if_needed();
    void eat();
    Player* find_player(std::uint32_t id);

    std::vector<std::unique_ptr<Entity>> entities_;
    std::uint32_t next_id_ = 1;
    float food_accum_ = 0.f;
};