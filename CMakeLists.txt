cmake_minimum_required(VERSION 3.16)
project(Battleship CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# SFML 3.x — vcpkg manifest mode handles installing it for you.
find_package(SFML 3 COMPONENTS Graphics Window System CONFIG REQUIRED)

add_executable(Battleship
    src/main.cpp
    src/Ship.cpp
    src/Board.cpp
    src/Game.cpp
)

target_include_directories(Battleship PRIVATE include)
target_link_libraries(Battleship PRIVATE SFML::Graphics SFML::Window SFML::System)

# Copy assets (font) next to the built exe.
add_custom_command(TARGET Battleship POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:Battleship>/assets
)
