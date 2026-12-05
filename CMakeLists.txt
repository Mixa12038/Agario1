cmake_minimum_required(VERSION 3.16)
project(AgarClone)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# настройки для виндус
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 9.0)
    add_compile_definitions(CMAKE_CXX_FLAGS="-lstdc++fs")
    link_libraries(stdc++fs)
endif()

# поиск библиотек
find_package(Boost REQUIRED COMPONENTS system)
find_package(SFML COMPONENTS graphics window system REQUIRED)

# общая библиотека (мир, протокол)
add_library(agar_common
    common/world.cpp
)
target_include_directories(agar_common PUBLIC common)
target_link_libraries(agar_common PUBLIC Boost::system)

# сервер
add_executable(agar_server
    server/main.cpp
    server/tcp_session.cpp
    server/udp_server.cpp
)
target_include_directories(agar_server PRIVATE server common)

# клиент
add_executable(agar_client
    client/main.cpp
    client/client.cpp  # Напарник добавил этот файл
)
target_include_directories(agar_client PRIVATE client common)

# системные библиотеки
if(WIN32)
    # виндус
    target_link_libraries(agar_server PRIVATE agar_common ws2_32 mswsock)
    target_link_libraries(agar_client PRIVATE agar_common sfml-graphics sfml-window sfml-system stdc++fs)
else()
    # линукс
    target_link_libraries(agar_server PRIVATE agar_common pthread)
    target_link_libraries(agar_client PRIVATE agar_common sfml-graphics sfml-window sfml-system pthread)
endif()