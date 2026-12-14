#include "world.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <utility>

namespace
{
    float rand_coord()
    {
        return static_cast<float>(std::rand() % 4000) - 2000.f;
    }
}

std::uint32_t World::add_player(Vector2 pos, float radius, std::string name)
{
    const std::uint32_t id = next_id_++;
    entities_.push_back(std::make_unique<Player>(id, pos, radius, std::move(name)));
    return id;
}

void World::remove_player(std::uint32_t id)
{
    entities_.erase(
        std::remove_if(entities_.begin(), entities_.end(),
            [id](const std::unique_ptr<Entity>& entity)
            {
                auto* player = dynamic_cast<Player*>(entity.get());
                return player != nullptr && player->id() == id;
            }),
        entities_.end());
}

Player* World::find_player(std::uint32_t id)
{
    for (auto& entity : entities_)
    {
        auto* player = dynamic_cast<Player*>(entity.get());
        if (player != nullptr && player->id() == id)
        {
            return player;
        }
    }
    return nullptr;
}

bool World::has_player(std::uint32_t id) const
{
    for (const auto& entity : entities_)
    {
        if (const auto* p = dynamic_cast<const Player*>(entity.get()))
        {
            if (p->id() == id)
                return true;
        }
    }
    return false;
}

void World::set_direction(std::uint32_t id, Vector2 dir)
{
    if (Player* player = find_player(id))
    {
        player->set_direction(dir);
    }
}

void World::spawn_food_for_test(Vector2 pos)
{
    entities_.push_back(std::make_unique<Food>(pos));
}

void World::spawn_food_if_needed()
{
    const std::size_t food_count = static_cast<std::size_t>(std::count_if(
        entities_.begin(), entities_.end(),
        [](const std::unique_ptr<Entity>& entity)
        {
            return dynamic_cast<Food*>(entity.get()) != nullptr;
        }));
    if (food_count >= 200)
    {
        return;
    }
    entities_.push_back(std::make_unique<Food>(Vector2{ rand_coord(), rand_coord() }));
}

void World::eat()
{
    std::vector<Entity*> dead;

    for (auto& entity : entities_)
    {
        auto* player = dynamic_cast<Player*>(entity.get());
        if (player == nullptr)
            continue;

        for (auto& other : entities_)
        {
            if (other.get() == player)
                continue;
            if (std::find(dead.begin(), dead.end(), other.get()) != dead.end())
                continue; // ��� ������ ���-�� ������ � ���� ����

            // --- ��� ---
            if (dynamic_cast<Food*>(other.get()) != nullptr)
            {
                if (player->intersects(*other))
                {
                    // ������� �� �������
                    const float playerArea = player->radius() * player->radius();
                    const float foodArea = other->radius() * other->radius();
                    player->grow(std::sqrt(playerArea + foodArea) - player->radius());
                    dead.push_back(other.get());
                }
                continue;
            }

            // --- ������ ����� ---
            auto* prey = dynamic_cast<Player*>(other.get());
            if (prey == nullptr)
                continue;

            // � Agar.io ������ �����, ������ ���� �� ������� ������ (15%)
            if (player->radius() <= prey->radius() * 1.15f)
                continue;

            // � ������ ���� ����� ������ ����� ������ ��������
            const float dist = (player->position() - prey->position()).length();
            if (dist >= player->radius())
                continue;

            // ������� �� �������
            const float playerArea = player->radius() * player->radius();
            const float preyArea = prey->radius() * prey->radius();
            const float newRadius = std::sqrt(playerArea + preyArea);
            player->grow(newRadius - player->radius());
            dead.push_back(prey);
        }
    }

    if (dead.empty())
        return;

    entities_.erase(
        std::remove_if(entities_.begin(), entities_.end(),
            [&dead](const std::unique_ptr<Entity>& entity)
            {
                return std::find(dead.begin(), dead.end(), entity.get()) != dead.end();
            }),
        entities_.end());
}

void World::tick(float dt)
{
    for (auto& entity : entities_)
    {
        entity->update(dt);
        if (auto* player = dynamic_cast<Player*>(entity.get()))
        {
            const float r = player->radius();
            player->set_position(Vector2{
                std::clamp(player->position().x(), -kMap + r, kMap - r),
                std::clamp(player->position().y(), -kMap + r, kMap - r),
            });
        }
    }
    eat();

    food_accum_ += dt;
    if (food_accum_ >= 0.4f)
    {
        food_accum_ = 0.f;
        spawn_food_if_needed();
    }
}
std::vector<CellView> World::snapshot() const
{
    std::vector<CellView> out;
    out.reserve(entities_.size());
    for (const auto& entity : entities_)
    {
        CellView cell;
        cell.x = entity->position().x();
        cell.y = entity->position().y();
        cell.radius = entity->radius();
        if (const auto* player = dynamic_cast<const Player*>(entity.get()))
        {
            cell.id = player->id();
            cell.kind = 1; // kKindPlayer
            cell.name = player->name();
        }
        else
        {
            cell.kind = 2; // kKindFood
        }
        out.push_back(std::move(cell));
    }
    return out;
}   

