cmake_minimum_required(VERSION 3.20)
project(CHIP8Emulator CXX)
set(CMAKE_CXX_STANDARD 17)
list(APPEND CMAKE_PREFIX_PATH "C:/SDL2-devel-2.30.6-mingw/SDL2-2.30.6/x86_64-w64-mingw32")
find_package(SDL2 REQUIRED)
add_executable(chip8 main.cpp)
target_link_libraries(chip8 PRIVATE SDL2::SDL2main SDL2::SDL2)
target_include_directories(chip8 PRIVATE "C:/SDL2-devel-2.30.6-mingw/SDL2-2.30.6/x86_64-w64-mingw32/include")
add_custom_command(TARGET chip8 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:chip8>)