#include "client.h"
#include <SFML/Graphics.hpp>
#include <cmath>
#include <iostream>
#include <optional>
#include <string>

static const std::string SERVER_HOST = "127.0.0.1";
static const std::uint16_t TCP_PORT = 9002;
static const std::uint16_t UDP_PORT = 9003;

// ================= ГРАНИЦЫ МИРА =================
static const float WORLD_MIN_X = -2000.f;
static const float WORLD_MAX_X = 2000.f;
static const float WORLD_MIN_Y = -2000.f;
static const float WORLD_MAX_Y = 2000.f;

enum class State { Menu, Play };

// ---- HSV -> RGB ----
static sf::Color hsv_to_rgb(float h, float s, float v)
{
    h = std::fmod(h, 360.f);
    if (h < 0.f) h += 360.f;

    const float hh = h / 60.f;
    const int i = static_cast<int>(hh);
    const float f = hh - static_cast<float>(i);
    const float p = v * (1.f - s);
    const float q = v * (1.f - s * f);
    const float t = v * (1.f - s * (1.f - f));

    float rf = 0.f, gf = 0.f, bf = 0.f;
    switch (i % 6) {
    case 0: rf = v; gf = t; bf = p; break;
    case 1: rf = q; gf = v; bf = p; break;
    case 2: rf = p; gf = v; bf = t; break;
    case 3: rf = p; gf = q; bf = v; break;
    case 4: rf = t; gf = p; bf = v; break;
    default: rf = v; gf = p; bf = q; break;
    }
    return sf::Color(
        static_cast<std::uint8_t>(rf * 255.f),
        static_cast<std::uint8_t>(gf * 255.f),
        static_cast<std::uint8_t>(bf * 255.f));
}

int main(int argc, char** argv) {
    std::string host = SERVER_HOST;
    if (argc > 1) host = argv[1];

    sf::RenderWindow window(sf::VideoMode({ 1280, 720 }), "Agar.io Client");
    window.setFramerateLimit(60);

    sf::Font font;
    bool fontLoaded = font.openFromFile("assets/arial.ttf");
    if (!fontLoaded)
        std::cerr << "[client] Предупреждение: assets/arial.ttf не найден, текст не будет отображаться\n";

    GameClient client;
    State state = State::Menu;
    std::string playerName;
    bool dead = false;

    sf::View camera(sf::FloatRect({ 0.f, 0.f }, { 1280.f, 720.f }));
    camera.setCenter({ 0.f, 0.f });

    sf::RectangleShape worldBorder;
    worldBorder.setPosition({ WORLD_MIN_X, WORLD_MIN_Y });
    worldBorder.setSize({ WORLD_MAX_X - WORLD_MIN_X, WORLD_MAX_Y - WORLD_MIN_Y });
    worldBorder.setFillColor(sf::Color::Transparent);
    worldBorder.setOutlineColor(sf::Color(200, 50, 50, 180));
    worldBorder.setOutlineThickness(8.f);

    while (window.isOpen()) {
        // ================= СОБЫТИЯ =================
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                continue;
            }

            if (state == State::Menu) {
                if (event->is<sf::Event::TextEntered>()) {
                    auto ch = event->getIf<sf::Event::TextEntered>()->unicode;
                    if (ch == 8) {
                        if (!playerName.empty()) playerName.pop_back();
                    }
                    else if (ch == 13 || ch == 10) {
                        if (playerName.empty()) playerName = "Player";
                        if (client.connect(host, TCP_PORT, UDP_PORT, playerName)) {
                            std::cout << "Подключён как '" << playerName
                                << "', id=" << client.my_id() << "\n";
                            state = State::Play;
                            dead = false;
                        }
                        else {
                            std::cerr << "Не удалось подключиться\n";
                        }
                    }
                    else if (ch >= 32 && ch < 127 && playerName.size() < 32) {
                        playerName.push_back(static_cast<char>(ch));
                    }
                }
                continue;
            }

            if (dead) {
                if (event->is<sf::Event::KeyPressed>()) {
                    client.disconnect();
                    dead = false;
                    state = State::Menu;
                }
                continue;
            }
        }

        // ================= МЕНЮ =================
        if (state == State::Menu) {
            window.clear(sf::Color::White);

            if (fontLoaded) {
                sf::Text title(font);
                title.setString("Agar.io Clone");
                title.setCharacterSize(56);
                title.setFillColor(sf::Color(30, 30, 50));
                sf::FloatRect b = title.getLocalBounds();
                title.setOrigin({ b.position.x + b.size.x / 2.f,
                                 b.position.y + b.size.y / 2.f });
                title.setPosition({ 640.f, 180.f });
                window.draw(title);

                sf::Text label(font);
                label.setString("Введите имя игрока:");
                label.setCharacterSize(28);
                label.setFillColor(sf::Color(80, 80, 100));
                sf::FloatRect lb = label.getLocalBounds();
                label.setOrigin({ lb.position.x + lb.size.x / 2.f,
                                 lb.position.y + lb.size.y / 2.f });
                label.setPosition({ 640.f, 300.f });
                window.draw(label);

                sf::RectangleShape box({ 520.f, 56.f });
                box.setFillColor(sf::Color(240, 240, 245));
                box.setOutlineColor(sf::Color(100, 100, 160));
                box.setOutlineThickness(2.f);
                box.setOrigin({ 260.f, 28.f });
                box.setPosition({ 640.f, 370.f });
                window.draw(box);

                std::string shown = playerName;
                if (shown.empty()) shown = "_";
                sf::Text input(font);
                input.setString(shown);
                input.setCharacterSize(32);
                input.setFillColor(sf::Color::Black);
                sf::FloatRect ib = input.getLocalBounds();
                input.setOrigin({ ib.position.x, ib.position.y + ib.size.y / 2.f });
                input.setPosition({ 400.f, 370.f });
                window.draw(input);

                sf::Text hint(font);
                hint.setString("Нажмите Enter для входа");
                hint.setCharacterSize(22);
                hint.setFillColor(sf::Color(120, 120, 140));
                sf::FloatRect hb = hint.getLocalBounds();
                hint.setOrigin({ hb.position.x + hb.size.x / 2.f,
                                hb.position.y + hb.size.y / 2.f });
                hint.setPosition({ 640.f, 450.f });
                window.draw(hint);
            }

            window.display();
            continue;
        }

        // ================= ЭКРАН СМЕРТИ =================
        if (dead) {
            window.clear(sf::Color(180, 20, 20));   // красный фон

            // Чёрная рамка по краю окна (сдвинута внутрь на половину толщины,
            // чтобы не обрезалась за пределами окна)
            const float borderThickness = 12.f;
            sf::RectangleShape border({
                1280.f - borderThickness,
                720.f - borderThickness
                });
            border.setPosition({ borderThickness / 2.f, borderThickness / 2.f });
            border.setFillColor(sf::Color::Transparent);
            border.setOutlineColor(sf::Color::Black);
            border.setOutlineThickness(borderThickness);
            window.draw(border);

            if (fontLoaded) {
                sf::Text text(font);
                text.setString("Вы мертвы!\nНажмите любую клавишу, чтобы вернуться в меню");
                text.setCharacterSize(36);
                text.setFillColor(sf::Color::Black);   // чёрный текст на красном
                sf::FloatRect b = text.getLocalBounds();
                text.setOrigin({ b.position.x + b.size.x / 2.f,
                                b.position.y + b.size.y / 2.f });
                text.setPosition({ 640.f, 360.f });
                window.draw(text);
            }
            window.display();
            continue;
        }

        // ================= ИГРА =================
        sf::Vector2i mousePixel = sf::Mouse::getPosition(window);
        sf::Vector2f mouseWorld = window.mapPixelToCoords(mousePixel, camera);
        sf::Vector2f centerWorld = camera.getCenter();

        sf::Vector2f dir = mouseWorld - centerWorld;
        float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        if (len > 1.f) dir /= len;
        else dir = { 0.f, 0.f };

        const float edgeEps = 1.f;
        if (centerWorld.x <= WORLD_MIN_X + edgeEps && dir.x < 0.f) dir.x = 0.f;
        if (centerWorld.x >= WORLD_MAX_X - edgeEps && dir.x > 0.f) dir.x = 0.f;
        if (centerWorld.y <= WORLD_MIN_Y + edgeEps && dir.y < 0.f) dir.y = 0.f;
        if (centerWorld.y >= WORLD_MAX_Y - edgeEps && dir.y > 0.f) dir.y = 0.f;

        client.set_direction(dir.x, dir.y);

        std::vector<CellView> snap = client.cells();

        const CellView* myCell = nullptr;
        for (const auto& c : snap)
            if (c.id == client.my_id()) { myCell = &c; break; }

        if (myCell == nullptr && !snap.empty()) {
            dead = true;
            continue;
        }
        if (myCell == nullptr) {
            window.clear(sf::Color::White);
            window.display();
            continue;
        }

        camera.setCenter({ myCell->x, myCell->y });
        window.clear(sf::Color::White);
        window.setView(camera);

        window.draw(worldBorder);

        const sf::Color outsideColor(235, 235, 240);

        sf::RectangleShape outsideTop;
        outsideTop.setPosition({ WORLD_MIN_X - 4000.f, WORLD_MIN_Y - 4000.f });
        outsideTop.setSize({ (WORLD_MAX_X - WORLD_MIN_X) + 8000.f, 4000.f });
        outsideTop.setFillColor(outsideColor);
        window.draw(outsideTop);

        sf::RectangleShape outsideBottom;
        outsideBottom.setPosition({ WORLD_MIN_X - 4000.f, WORLD_MAX_Y });
        outsideBottom.setSize({ (WORLD_MAX_X - WORLD_MIN_X) + 8000.f, 4000.f });
        outsideBottom.setFillColor(outsideColor);
        window.draw(outsideBottom);

        sf::RectangleShape outsideLeft;
        outsideLeft.setPosition({ WORLD_MIN_X - 4000.f, WORLD_MIN_Y });
        outsideLeft.setSize({ 4000.f, WORLD_MAX_Y - WORLD_MIN_Y });
        outsideLeft.setFillColor(outsideColor);
        window.draw(outsideLeft);

        sf::RectangleShape outsideRight;
        outsideRight.setPosition({ WORLD_MAX_X, WORLD_MIN_Y });
        outsideRight.setSize({ 4000.f, WORLD_MAX_Y - WORLD_MIN_Y });
        outsideRight.setFillColor(outsideColor);
        window.draw(outsideRight);

        for (const auto& c : snap) {
            sf::CircleShape shape(c.radius);
            shape.setOrigin({ c.radius, c.radius });
            shape.setPosition({ c.x, c.y });

            if (c.id == client.my_id()) {
                shape.setFillColor(sf::Color::Green);
                shape.setOutlineColor(sf::Color::Black);   // ← чёрная обводка
                shape.setOutlineThickness(3.f);
            }
            else if (c.kind == 1) {
                std::uint8_t r = static_cast<std::uint8_t>(100 + (c.id * 53) % 155);
                std::uint8_t g = static_cast<std::uint8_t>(100 + (c.id * 97) % 155);
                std::uint8_t b = static_cast<std::uint8_t>(100 + (c.id * 31) % 155);
                shape.setFillColor(sf::Color(r, g, b));

                if (myCell->radius > c.radius * 1.15f) {
                    shape.setOutlineColor(sf::Color(0, 200, 0, 220));
                    shape.setOutlineThickness(3.f);
                }
                else if (c.radius >= myCell->radius * 1.15f) {
                    shape.setOutlineColor(sf::Color(220, 0, 0, 220));
                    shape.setOutlineThickness(3.f);
                }
                else {
                    shape.setOutlineThickness(0.f);
                }
            }
            else { // еда — цвет из позиции
                const float px = c.x + 1000.f;
                const float py = c.y + 1000.f;
                const float hue = std::fmod(px * 37.f + py * 91.f, 360.f);
                shape.setFillColor(hsv_to_rgb(hue, 0.75f, 0.95f));
                shape.setOutlineThickness(0.f);
            }
            window.draw(shape);

            // ====== ИМЯ ИГРОКА — ВНУТРИ КРУГА ======
            if (fontLoaded && c.kind == 1 && !c.name.empty()) {
                sf::Text name(font);
                name.setString(c.name);

                unsigned int fontSize = static_cast<unsigned>(c.radius * 0.8f + 4.f);
                if (fontSize < 10) fontSize = 10;
                name.setCharacterSize(fontSize);
                name.setFillColor(sf::Color::Black);

                sf::FloatRect nb = name.getLocalBounds();

                // Если имя шире круга — уменьшаем шрифт
                while (nb.size.x > c.radius * 1.7f && fontSize > 8) {
                    --fontSize;
                    name.setCharacterSize(fontSize);
                    nb = name.getLocalBounds();
                }

                // Центрируем по кругу
                name.setOrigin({
                    nb.position.x + nb.size.x / 2.f,
                    nb.position.y + nb.size.y / 2.f
                    });
                name.setPosition({ c.x, c.y });
                window.draw(name);
            }
        }

        window.display();
    }

    client.disconnect();
    return 0;
}