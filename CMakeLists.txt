cmake_minimum_required(VERSION 3.20)
project(SudokuSolver VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)               # -std=c++20, not gnu++20
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)       # for clangd / IDE tooling

include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

FetchContent_Declare(asio
    URL
    https://codeload.github.com/chriskohlhoff/asio/tar.gz/refs/tags/asio-1-36-0
    URL_HASH
        SHA256=0310a76b27e1854f09f696b30de57dc490b5e1b17faed1eb8c9a2891f956e52b
)
FetchContent_MakeAvailable(asio)
set(ASIO_INCLUDE_DIR "${asio_SOURCE_DIR}/asio/include")

FetchContent_Declare(crow
    URL
    https://codeload.github.com/CrowCpp/Crow/tar.gz/refs/tags/v1.3.4
    URL_HASH
        SHA256=6be759b3a648b41f0adc3a8408a53fd0243775217b4e32e8101d69e4aadf48cc
)
set(CROW_INSTALL OFF)
FetchContent_MakeAvailable(crow)

add_library(SudokuCore STATIC src/Engine.cpp src/Solver.cpp)
target_include_directories(SudokuCore PUBLIC include)

add_executable(SudokuSolver src/Controller.cpp)
target_link_libraries(SudokuSolver PRIVATE SudokuCore Crow::Crow)


foreach(target SudokuCore SudokuSolver)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endforeach()

# run command
# cmake -S . -B build
# cmake --build build
# ./build/SudokuSolver
