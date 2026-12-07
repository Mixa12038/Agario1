cmake_minimum_required(VERSION 3.16)
project(AgarClone)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# путь к локальному Boost 
set(BOOST_ROOT "${CMAKE_SOURCE_DIR}/boost_1_92_0")

# поиск библиотек
find_package(Boost REQUIRED)
find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

# общая библиотека (мир, протокол)
add_library(agar_common
    common/world.cpp
)
# пути к заголовкам (common и boost)
target_include_directories(agar_common PUBLIC 
    common
    ${BOOST_ROOT}
)
target_link_libraries(agar_common PUBLIC "")

# сервер
add_executable(agar_server
    server/main.cpp
    server/tcp_session.cpp
    server/udp_server.cpp
)
# пути к заголовкам (server, common и boost)
target_include_directories(agar_server PRIVATE 
    server 
    common 
    ${BOOST_ROOT}
)

# клиент
add_executable(agar_client
    client/main.cpp
    client/client.cpp
)
# пути к заголовкам (client, common и boost)
target_include_directories(agar_client PRIVATE 
    client 
    common 
    ${BOOST_ROOT}
)

if(WIN32)
    target_link_libraries(agar_server PRIVATE agar_common ws2_32 mswsock)
    target_link_libraries(agar_client PRIVATE agar_common sfml-graphics sfml-window sfml-system ws2_32 mswsock)

    # автоматическое копирование dll файлов SFML
    add_custom_command(TARGET agar_client POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "D:/SFML-2.5.1/bin/sfml-graphics-2.dll"
        "D:/SFML-2.5.1/bin/sfml-window-2.dll"
        "D:/SFML-2.5.1/bin/sfml-system-2.dll"
        $<TARGET_FILE_DIR:agar_client>
    )
else()
    target_link_libraries(agar_server PRIVATE agar_common pthread)
    target_link_libraries(agar_client PRIVATE agar_common sfml-graphics sfml-window sfml-system pthread)
endif()