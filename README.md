# Agar.io Clone

Многопользовательская игра в стиле Agar.io: сервер на Boost.Asio (TCP + UDP) и клиент на SFML.

## Требования

1. **CMake** версии **3.28** и выше (обязательно для SFML 3)
2. **Компилятор C++17**:
   - Linux: `gcc`/`g++` (GCC 9+)
   - Windows: MinGW-w64 (GCC 9+) или MSVC 2019+
3. **Boost 1.70+** (компонент `system`)
4. **SFML 3.0.0** (компоненты Graphics, Window, System)

> ⚠️ Проект использует **API SFML 3**. SFML 2.x **не подойдёт** — код не скомпилируется
> (`sf::Font::openFromFile`, `sf::RenderWindow::pollEvent()` без аргументов,
> `sf::Event::is<>()`, `sf::FloatRect::position/size`, `std::uint8_t` вместо `sf::Uint8` и т.д.).

## Установка зависимостей

### Linux (Ubuntu/Debian)

**1. Boost:**
```bash
sudo apt update
sudo apt install libboost-all-dev 



SFML 3 — сборка из исходников:
udo apt install build-essential cmake git \
    libxrandr-dev libxcursor-dev libxi-dev libudev-dev \
    libfreetype-dev libflac-dev libvorbis-dev \
    libgl1-mesa-dev libegl1-mesa-dev

git clone --branch 3.0.0 --depth 1 https://github.com/SFML/SFML.git ~/sfml3
cd ~/sfml3
cmake -S . -B build \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=/usr/local \
      -DBUILD_SHARED_LIBS=ON
cmake --build build --parallel
sudo cmake --install build
sudo ldconfig


Проверка:
grep "SFML_VERSION" /usr/local/include/SFML/Config.hpp
# должно быть 3.0.0
ls /usr/local/lib/libsfml-*.so*

Windows (MinGW-w64)

    Скачайте Boost 1.92.0 (boost_1_92_0.tar.gz) и распакуйте в корень проекта — папка должна называться boost_1_92_0.

    Соберите или скачайте SFML 3.0.0 для MinGW и запомните путь к папке (например, C:/SFML-3.0.0).


    Сборка
Linux
bash

cd ~/Agario1
rm -rf build
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH=/usr/local
cmake --build . --parallel

Готовые бинарники появятся в build/:

    build/agar_server — сервер

    build/agar_client — клиент

Windows (MinGW Makefiles)
bash

cmake -B build -S . -G "MinGW Makefiles" -DSFML_DIR="C:/SFML-3.0.0/lib/cmake/SFML"
cmake --build build --parallel

Запуск

1. Сервер (в отдельном терминале):
bash

cd build
./agar_server

2. Клиент:
bash

cd build
./agar_client

По умолчанию подключается к 127.0.0.1. Другой хост можно передать аргументом:
bash

./agar_client 192.168.1.10

Шрифт

Клиент ищет assets/arial.ttf относительно текущей рабочей папки. Если запускаете из build/, положите шрифт туда:
bash

mkdir -p build/assets
cp assets/arial.ttf build/assets/ 2>/dev/null || \
cp /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf build/assets/arial.ttf

Без шрифта клиент работает, но текст в меню и имена игроков не отображаются.
Управление

    Меню: введите имя, нажмите Enter для подключения.

    Игра: курсор мыши задаёт направление движения.

    Смерть: нажмите любую клавишу, чтобы вернуться в меню.

    Выход: закройте окно.