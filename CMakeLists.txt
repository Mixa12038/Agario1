cmake_minimum_required(VERSION 3.28)
project(AgarClone LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(SFML_STATIC_LIBRARIES ON)
# ---- Boost ----
set(BOOST_ROOT "${CMAKE_SOURCE_DIR}/boost_1_92_0")
find_package(Boost 1.70 REQUIRED COMPONENTS system)

# ---- SFML 3 ----
# Ищем в /usr/local, чтобы не подхватить системную SFML 2 из /usr/lib.
# Если SFML 3 установлена в другое место — поменяйте путь или уберите NO_DEFAULT_PATH.
find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System
             PATHS /usr/local NO_DEFAULT_PATH)

# ---- Потоки ----
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

# ---- Общая библиотека (мир, протокол) ----
add_library(agar_common
    common/world.cpp
)
target_include_directories(agar_common PUBLIC
    common
    ${BOOST_ROOT}
)
target_link_libraries(agar_common PUBLIC
    Boost::system
    Threads::Threads
)

# ---- Сервер ----
add_executable(agar_server
    server/main.cpp
    server/tcp_session.cpp
    server/udp_server.cpp
)
target_include_directories(agar_server PRIVATE
    server
    common
    ${BOOST_ROOT}
)
target_link_libraries(agar_server PRIVATE
    agar_common
    Threads::Threads
)

# ---- Клиент ----
add_executable(agar_client
    client/main.cpp
    client/client.cpp
)
target_include_directories(agar_client PRIVATE
    client
    common
    ${BOOST_ROOT}
)
target_link_libraries(agar_client PRIVATE
    agar_common
    SFML::Graphics
    SFML::Window
    SFML::System
)

# ---- Платформенные зависимости ----
if(WIN32)
    target_link_libraries(agar_server PRIVATE ws2_32 mswsock)
    target_link_libraries(agar_client PRIVATE ws2_32)
endif()