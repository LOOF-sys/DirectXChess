cmake_minimum_required(VERSION 3.20)
project(DirectXChess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(DirectXChess WIN32
    src/main.cpp
)

target_compile_definitions(DirectXChess PRIVATE
    UNICODE
    _UNICODE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

target_link_libraries(DirectXChess PRIVATE
    d2d1
    dwrite
    Comdlg32
)
