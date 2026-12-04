cmake_minimum_required(VERSION 3.16)
project(AgarClone)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
<<<<<<< HEAD
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 9.0)
    add_compile_definitions(CMAKE_CXX_FLAGS="-lstdc++fs")
    link_libraries(stdc++fs)
endif()

# --- Поиск библиотек ---
find_package(Boost REQUIRED COMPONENTS system)
find_package(SFML COMPONENTS graphics window system REQUIRED)

#общая библиотека мир, протокол
=======

# На Linux
find_package(Boost REQUIRED COMPONENTS system)
find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

# Общая библиотека (мир, протокол)
>>>>>>> 9bd05865f682bf0511a767e3278b978089426b99
add_library(agar_common
    common/world.cpp
)
target_include_directories(agar_common PUBLIC common)
target_link_libraries(agar_common PUBLIC Boost::system)

<<<<<<< HEAD
#сервер
=======
# Сервер (ТВОЙ)
>>>>>>> 9bd05865f682bf0511a767e3278b978089426b99
add_executable(agar_server
    server/main.cpp
    server/tcp_session.cpp
    server/udp_server.cpp
)
<<<<<<< HEAD
target_include_directories(agar_server PRIVATE server common)

#клиент
add_executable(agar_client
    client/main.cpp
)
target_include_directories(agar_client PRIVATE client common)

#системные библиотеки для каждой ОС
if(WIN32)
    #виндус
    target_link_libraries(agar_server PRIVATE agar_common ws2_32 mswsock)
    target_link_libraries(agar_client PRIVATE agar_common sfml-graphics sfml-window sfml-system stdc++fs)
else()
    #линкус
    target_link_libraries(agar_server PRIVATE agar_common pthread)
    target_link_libraries(agar_client PRIVATE agar_common sfml-graphics sfml-window sfml-system pthread)
endif()
=======
target_link_libraries(agar_server PRIVATE agar_common)

# Клиент (НАПАРНИКА)
add_executable(agar_client
    client/main.cpp
    client/client.cpp
)
target_link_libraries(agar_client PRIVATE agar_common sfml-graphics sfml-window sfml-system)
>>>>>>> 9bd05865f682bf0511a767e3278b978089426b99
