cmake_minimum_required(VERSION 3.16)
project(AgarClone)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# На Linux
find_package(Boost REQUIRED COMPONENTS system)
find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

# Общая библиотека (мир, протокол)
add_library(agar_common
    common/world.cpp
)
target_include_directories(agar_common PUBLIC common)
target_link_libraries(agar_common PUBLIC Boost::system)

# Сервер (ТВОЙ)
add_executable(agar_server
    server/main.cpp
    server/tcp_session.cpp
    server/udp_server.cpp
)
target_link_libraries(agar_server PRIVATE agar_common)

# Клиент (НАПАРНИКА)
add_executable(agar_client
    client/main.cpp
    client/client.cpp
)
target_link_libraries(agar_client PRIVATE agar_common sfml-graphics sfml-window sfml-system)