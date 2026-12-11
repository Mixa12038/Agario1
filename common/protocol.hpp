#pragma once

#include "vector2d.hpp"
#include "world.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

namespace protocol
{
    enum class TcpMsgType : std::uint8_t
    {
        Join = 0,
        Input = 1,
        Leave = 2,
        Welcome = 3,
    };

    constexpr std::size_t kHeaderSize = 3;
    constexpr std::size_t kWelcomeSize = 4;
    constexpr std::size_t kInputSize = 8;
    constexpr std::size_t kMaxBody = 512;
    constexpr std::size_t kMaxNameLen = 32; // имя игрока

    constexpr std::uint8_t kKindPlayer = 1;
    constexpr std::uint8_t kKindFood = 2;

    inline void append_header(std::vector<std::uint8_t>& out, TcpMsgType type, std::uint16_t len)
    {
        out.push_back(static_cast<std::uint8_t>(type));
        out.push_back(static_cast<std::uint8_t>(len & 0xff));
        out.push_back(static_cast<std::uint8_t>((len >> 8) & 0xff));
    }

    inline std::vector<std::uint8_t> frame(TcpMsgType type, const std::uint8_t* body, std::uint16_t len)
    {
        std::vector<std::uint8_t> out;
        out.reserve(kHeaderSize + len);
        append_header(out, type, len);
        if (len != 0 && body != nullptr)
            out.insert(out.end(), body, body + len);
        return out;
    }

    // ---- Join: [nameLen:1][name bytes] ----
    inline std::vector<std::uint8_t> make_join(const std::string& name)
    {
        std::string trimmed = name.substr(0, kMaxNameLen);
        std::uint8_t len = static_cast<std::uint8_t>(trimmed.size());
        std::vector<std::uint8_t> body;
        body.push_back(len);
        body.insert(body.end(), trimmed.begin(), trimmed.end());
        return frame(TcpMsgType::Join, body.data(), static_cast<std::uint16_t>(body.size()));
    }

    inline std::optional<std::string> read_join(const std::vector<std::uint8_t>& body)
    {
        if (body.empty()) return std::nullopt;
        std::uint8_t len = body[0];
        if (len > kMaxNameLen) return std::nullopt;
        if (body.size() < 1 + len) return std::nullopt;
        return std::string(body.begin() + 1, body.begin() + 1 + len);
    }

    inline std::vector<std::uint8_t> make_leave()
    {
        return frame(TcpMsgType::Leave, nullptr, 0);
    }

    inline std::vector<std::uint8_t> make_welcome(std::uint32_t id)
    {
        std::uint8_t body[4] = {
            static_cast<std::uint8_t>(id & 0xff),
            static_cast<std::uint8_t>((id >> 8) & 0xff),
            static_cast<std::uint8_t>((id >> 16) & 0xff),
            static_cast<std::uint8_t>((id >> 24) & 0xff),
        };
        return frame(TcpMsgType::Welcome, body, 4);
    }

    inline std::vector<std::uint8_t> make_input(Vector2 dir)
    {
        float coords[2] = { dir.x(), dir.y() };
        auto* bytes = reinterpret_cast<const std::uint8_t*>(coords);
        return frame(TcpMsgType::Input, bytes, static_cast<std::uint16_t>(sizeof(coords)));
    }

    inline std::optional<std::uint32_t> read_welcome(const std::vector<std::uint8_t>& body)
    {
        if (body.size() < kWelcomeSize) return std::nullopt;
        return static_cast<std::uint32_t>(body[0]) |
            (static_cast<std::uint32_t>(body[1]) << 8) |
            (static_cast<std::uint32_t>(body[2]) << 16) |
            (static_cast<std::uint32_t>(body[3]) << 24);
    }

    inline std::optional<Vector2> read_input(const std::vector<std::uint8_t>& body)
    {
        if (body.size() < kInputSize) return std::nullopt;
        float x = 0.f, y = 0.f;
        std::memcpy(&x, body.data(), sizeof(float));
        std::memcpy(&y, body.data() + sizeof(float), sizeof(float));
        return Vector2{ x, y };
    }

    // ---- Snapshot ----
    // [count:2]
    // для каждой клетки:
    //   [id:4][x:4][y:4][radius:4][kind:1]
    //   если kind == kKindPlayer: [nameLen:1][name bytes]
    inline std::vector<std::uint8_t> make_snapshot(const std::vector<CellView>& cells)
    {
        const std::uint16_t count = static_cast<std::uint16_t>(
            std::min<std::size_t>(cells.size(), 200));

        std::vector<std::uint8_t> out;
        out.push_back(static_cast<std::uint8_t>(count & 0xff));
        out.push_back(static_cast<std::uint8_t>((count >> 8) & 0xff));

        for (std::uint16_t i = 0; i < count; ++i)
        {
            const CellView& cell = cells[i];
            std::uint32_t id = cell.id;
            out.push_back(static_cast<std::uint8_t>(id & 0xff));
            out.push_back(static_cast<std::uint8_t>((id >> 8) & 0xff));
            out.push_back(static_cast<std::uint8_t>((id >> 16) & 0xff));
            out.push_back(static_cast<std::uint8_t>((id >> 24) & 0xff));

            float parts[3] = { cell.x, cell.y, cell.radius };
            auto* bytes = reinterpret_cast<const std::uint8_t*>(parts);
            out.insert(out.end(), bytes, bytes + sizeof(parts));
            out.push_back(cell.kind);

            if (cell.kind == kKindPlayer)
            {
                std::string name = cell.name.substr(0, kMaxNameLen);
                out.push_back(static_cast<std::uint8_t>(name.size()));
                out.insert(out.end(), name.begin(), name.end());
            }
        }
        return out;
    }

    inline std::optional<std::vector<CellView>> read_snapshot(const std::uint8_t* data, std::size_t n)
    {
        if (n < 2) return std::nullopt;
        const std::uint16_t count = static_cast<std::uint16_t>(data[0] | (data[1] << 8));
        std::size_t p = 2;

        std::vector<CellView> cells;
        cells.reserve(count);

        for (std::uint16_t i = 0; i < count; ++i)
        {
            // базовая часть: id(4) + x,y,r(12) + kind(1) = 17
            if (p + 17 > n) return std::nullopt;
            CellView cell;
            cell.id = static_cast<std::uint32_t>(data[p]) |
                (static_cast<std::uint32_t>(data[p + 1]) << 8) |
                (static_cast<std::uint32_t>(data[p + 2]) << 16) |
                (static_cast<std::uint32_t>(data[p + 3]) << 24);
            p += 4;

            float parts[3] = {};
            std::memcpy(parts, data + p, sizeof(parts));
            p += sizeof(parts);
            cell.x = parts[0];
            cell.y = parts[1];
            cell.radius = parts[2];
            cell.kind = data[p++];

            if (cell.kind == kKindPlayer)
            {
                if (p + 1 > n) return std::nullopt;
                std::uint8_t nameLen = data[p++];
                if (p + nameLen > n) return std::nullopt;
                cell.name.assign(reinterpret_cast<const char*>(data + p), nameLen);
                p += nameLen;
            }
            cells.push_back(std::move(cell));
        }
        return cells;
    }
}