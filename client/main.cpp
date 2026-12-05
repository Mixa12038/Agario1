#include <SFML/Graphics.hpp>
#include <vector>
#include <random>
#include <cmath>
#include <string>

// --- Константы игры ---
const float WORLD_WIDTH = 3000.f;       // Ширина игрового мира
const float WORLD_HEIGHT = 3000.f;      // Высота игрового мира
const int FOOD_COUNT = 500;             // Сколько еды на карте
const float PLAYER_START_RADIUS = 20.f; // Начальный радиус игрока
const float PLAYER_SPEED = 300.f;       // Скорость игрока (пикселей в секунду)
const float FOOD_RADIUS_MIN = 5.f;      // Мин. радиус еды
const float FOOD_RADIUS_MAX = 10.f;     // Макс. радиус еды

// Структура для еды
struct Food {
    sf::CircleShape shape;
    bool isEaten = false; // Флаг, чтобы не удалять из вектора сразу (упрощение)
};

// Вспомогательная функция для генерации случайного числа в диапазоне
float getRandomFloat(float min, float max) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dist(min, max);
    return dist(gen);
}

int main() {
    // 1. Создание окна
    sf::RenderWindow window(sf::VideoMode(1280, 720), "Agar.io Clone (SFML 2.5.1)");
    window.setFramerateLimit(60); // Ограничиваем FPS

    // 2. Создание игрока (круга)
    sf::CircleShape player(PLAYER_START_RADIUS);
    player.setFillColor(sf::Color::Green);
    player.setOrigin(PLAYER_START_RADIUS, PLAYER_START_RADIUS); // Центр круга в его позиции
    player.setPosition(WORLD_WIDTH / 2, WORLD_HEIGHT / 2);

    // 3. Создание камеры (View)
    // Камера имеет тот же размер, что и окно, но мы можем двигать её по миру.
    sf::View camera(sf::FloatRect(0, 0, 1280, 720));
    // Изначально центрируем камеру на игроке
    camera.setCenter(player.getPosition());

    // 4. Создание еды
    std::vector<Food> foods;
    foods.reserve(FOOD_COUNT);
    for (int i = 0; i < FOOD_COUNT; ++i) {
        Food f;
        float radius = getRandomFloat(FOOD_RADIUS_MIN, FOOD_RADIUS_MAX);
        f.shape.setRadius(radius);
        f.shape.setFillColor(sf::Color(
            static_cast<sf::Uint8>(getRandomFloat(100, 255)),
            static_cast<sf::Uint8>(getRandomFloat(100, 255)),
            static_cast<sf::Uint8>(getRandomFloat(100, 255))
        ));
        f.shape.setOrigin(radius, radius); // Центр для удобства коллизий
        f.shape.setPosition(
            getRandomFloat(0, WORLD_WIDTH),
            getRandomFloat(0, WORLD_HEIGHT)
        );
        foods.push_back(f);
    }

    // 5. Игровой цикл
    sf::Clock clock; // Для вычисления Delta Time

    while (window.isOpen()) {
        // Получаем время, прошедшее с прошлого кадра (в секундах)
        float dt = clock.restart().asSeconds();

        // --- Обработка событий ---
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }
        }

        // --- Обновление логики ---

        // Получаем позицию мыши в мировых координатах (относительно камеры)
        sf::Vector2i mousePixelPos = sf::Mouse::getPosition(window);
        sf::Vector2f mouseWorldPos = window.mapPixelToCoords(mousePixelPos, camera);

        // Вычисляем направление от игрока к мыши
        sf::Vector2f direction = mouseWorldPos - player.getPosition();
        float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);

        // Движение, если курсор не прямо на игроке
        if (length > 1.f) {
            // Нормализуем вектор направления
            direction /= length;

            // Скорость зависит от радиуса (чем больше, тем медленнее)
            // Формула: базовая скорость * (начальный_радиус / текущий_радиус)^0.5
            float speedFactor = std::sqrt(PLAYER_START_RADIUS / player.getRadius());
            // Ограничиваем фактор, чтобы игрок не остановился полностью
            if (speedFactor < 0.3f) speedFactor = 0.3f;

            float currentSpeed = PLAYER_SPEED * speedFactor;

            // Перемещаем игрока
            player.move(direction * currentSpeed * dt);

            // Ограничиваем игрока стенами мира
            sf::Vector2f pos = player.getPosition();
            float r = player.getRadius();
            if (pos.x - r < 0) player.setPosition(r, pos.y);
            if (pos.x + r > WORLD_WIDTH) player.setPosition(WORLD_WIDTH - r, pos.y);
            if (pos.y - r < 0) player.setPosition(pos.x, r);
            if (pos.y + r > WORLD_HEIGHT) player.setPosition(pos.x, WORLD_HEIGHT - r);
        }

        // Проверка поедания еды
        for (auto& food : foods) {
            if (food.isEaten) continue;

            // Вычисляем расстояние между центрами
            sf::Vector2f diff = player.getPosition() - food.shape.getPosition();
            float distance = std::sqrt(diff.x * diff.x + diff.y * diff.y);

            // Если игрок больше еды и расстояние меньше радиуса игрока (касание)
            if (player.getRadius() > food.shape.getRadius() && distance < player.getRadius()) {
                // "Съедаем": увеличиваем радиус игрока (площадь сохраняется приблизительно)
                // Площадь круга = pi * r^2. Мы добавляем площадь еды к площади игрока.
                float playerArea = player.getRadius() * player.getRadius();
                float foodArea = food.shape.getRadius() * food.shape.getRadius();
                // Новая площадь с небольшим коэффициентом эффективности (например, 0.5)
                float newArea = playerArea + foodArea * 0.5f;
                float newRadius = std::sqrt(newArea);

                // Обновляем радиус и origin (чтобы центр оставался на месте)
                player.setRadius(newRadius);
                player.setOrigin(newRadius, newRadius);

                food.isEaten = true;
            }
        }

        // Периодически "возрождаем" съеденную еду в случайном месте (упрощение)
        for (auto& food : foods) {
            if (food.isEaten) {
                // Сбрасываем флаг и перемещаем в новое место
                food.isEaten = false;
                float radius = getRandomFloat(FOOD_RADIUS_MIN, FOOD_RADIUS_MAX);
                food.shape.setRadius(radius);
                food.shape.setOrigin(radius, radius);
                food.shape.setPosition(
                    getRandomFloat(0, WORLD_WIDTH),
                    getRandomFloat(0, WORLD_HEIGHT)
                );
            }
        }

        // Камера следует за игроком
        camera.setCenter(player.getPosition());

        // --- Отрисовка ---
        window.clear(sf::Color(30, 30, 40)); // Темно-серый фон

        // Устанавливаем камеру для рисования мира
        window.setView(camera);

        // Рисуем еду
        for (const auto& food : foods) {
            if (!food.isEaten) {
                window.draw(food.shape);
            }
        }

        // Рисуем игрока
        window.draw(player);

        // (Опционально) Рисуем границы мира для наглядности
        sf::RectangleShape border(sf::Vector2f(WORLD_WIDTH, WORLD_HEIGHT));
        border.setFillColor(sf::Color::Transparent);
        border.setOutlineColor(sf::Color::Red);
        border.setOutlineThickness(5.f);
        border.setPosition(0, 0);
        window.draw(border);

        // Показываем кадр
        window.display();
    }

    return 0;
}