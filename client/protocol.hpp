#pragma once
#include <cstdint>
#include <vector>
#include <cstring>
#include <optional>

// Если у вас на сервере этот файл уже есть — используйте его.
// Здесь — реконструкция по коду tcp_session.cpp / udp_server.cpp / main.cpp.

namespace protocol {

    // ---------- TCP ----------
    enum class TcpMsgType : std::uint8_t {
        Join = 1,
        Welcome = 2,
        Input = 3,
        Leave = 4,
    };

    constexpr std::uint16_t kMaxBody = 4096;

    // Заголовок TCP: [type:1][len:2 LE]
    inline std::vector<std::uint8_t> make_tcp_header(TcpMsgType t, std::uint16_t len) {
        return {
            static_cast<std::uint8_t>(t),
            static_cast<std::uint8_t>(len & 0xFF),
            static_cast<std::uint8_t>((len >> 8) & 0xFF)
        };
    }

    // Welcome: [player_id:4 LE]
    inline std::vector<std::uint8_t> make_welcome(std::uint32_t id) {
        std::vector<std::uint8_t> body(4);
        std::memcpy(body.data(), &id, 4);
        auto hdr = make_tcp_header(TcpMsgType::Welcome, 4);
        hdr.insert(hdr.end(), body.begin(), body.end());
        return hdr;
    }

    inline std::optional<std::uint32_t> read_welcome(const std::vector<std::uint8_t>& body) {
        if (body.size() < 4) return std::nullopt;
        std::uint32_t id = 0;
        std::memcpy(&id, body.data(), 4);
        return id;
    }

    // Input: [dirX:4 float LE][dirY:4 float LE]
    inline std::vector<std::uint8_t> make_input(float dx, float dy) {
        std::vector<std::uint8_t> body(8);
        std::memcpy(body.data(), &dx, 4);
        std::memcpy(body.data() + 4, &dy, 4);
        auto hdr = make_tcp_header(TcpMsgType::Input, 8);
        hdr.insert(hdr.end(), body.begin(), body.end());
        return hdr;
    }

    inline std::optional<std::pair<float, float>> read_input(const std::vector<std::uint8_t>& body) {
        if (body.size() < 8) return std::nullopt;
        float dx = 0, dy = 0;
        std::memcpy(&dx, body.data(), 4);
        std::memcpy(&dy, body.data() + 4, 4);
        return std::make_pair(dx, dy);
    }

    // Leave: пустое тело
    inline std::vector<std::uint8_t> make_leave() {
        return make_tcp_header(TcpMsgType::Leave, 0);
    }

    // Join: пустое тело
    inline std::vector<std::uint8_t> make_join() {
        return make_tcp_header(TcpMsgType::Join, 0);
    }

    // ---------- UDP Snapshot ----------
    // Формат (реконструкция, должна совпадать с сервером!):
    // [count:4 LE]
    // для каждой клетки:
    //   [id:4 LE][x:4 float LE][y:4 float LE][radius:4 float LE]
    // Если у вас в protocol.hpp иначе — поправьте make_snapshot/parse_snapshot.

    struct CellSnapshot {
        std::uint32_t id;
        float x;
        float y;
        float radius;
    };

    struct Snapshot {
        std::vector<CellSnapshot> cells;
    };

    inline std::vector<std::uint8_t> make_snapshot(const Snapshot& s) {
        std::vector<std::uint8_t> out;
        out.resize(4 + s.cells.size() * 16);
        std::uint32_t count = static_cast<std::uint32_t>(s.cells.size());
        std::memcpy(out.data(), &count, 4);
        std::size_t off = 4;
        for (const auto& c : s.cells) {
            std::memcpy(out.data() + off, &c.id, 4);      off += 4;
            std::memcpy(out.data() + off, &c.x, 4);      off += 4;
            std::memcpy(out.data() + off, &c.y, 4);      off += 4;
            std::memcpy(out.data() + off, &c.radius, 4);  off += 4;
        }
        return out;
    }

    inline Snapshot parse_snapshot(const std::uint8_t* data, std::size_t n) {
        Snapshot s;
        if (n < 4) return s;
        std::uint32_t count = 0;
        std::memcpy(&count, data, 4);
        std::size_t off = 4;
        s.cells.reserve(count);
        for (std::uint32_t i = 0; i < count && off + 16 <= n; ++i) {
            CellSnapshot c{};
            std::memcpy(&c.id, data + off, 4); off += 4;
            std::memcpy(&c.x, data + off, 4); off += 4;
            std::memcpy(&c.y, data + off, 4); off += 4;
            std::memcpy(&c.radius, data + off, 4); off += 4;
            s.cells.push_back(c);
        }
        return s;
    }

} // namespace protocol