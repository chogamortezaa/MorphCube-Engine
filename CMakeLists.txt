cmake_minimum_required(VERSION 3.24)
project(MorphCube VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

if(NOT WIN32)
    message(FATAL_ERROR "MorphCube 0.1 currently targets Windows 10/11 with Direct3D 11.")
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)

add_executable(MorphCube WIN32
    src/main.cpp
    src/editor/MainWindow.cpp
    src/editor/MainWindow.h
    src/renderer/D3D11Viewport.cpp
    src/renderer/D3D11Viewport.h
)

target_include_directories(MorphCube PRIVATE src)
target_link_libraries(MorphCube PRIVATE
    Qt6::Widgets
    d3d11
    dxgi
    d3dcompiler
)

if(MSVC)
    target_compile_options(MorphCube PRIVATE /W4 /permissive-)
endif()
