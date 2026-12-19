cmake_minimum_required(VERSION 3.24)
project(MorphCube VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

if(NOT WIN32)
    message(FATAL_ERROR "MorphCube currently targets Windows 10/11.")
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Test)

set(IRRLICHT_ROOT "${CMAKE_SOURCE_DIR}/third_party/irrlicht")
set(IRRLICHT_INCLUDE_DIR "${IRRLICHT_ROOT}/include")
set(IRRLICHT_LIBRARY "${IRRLICHT_ROOT}/lib/Win64-visualstudio/Irrlicht.lib")

if(NOT EXISTS "${IRRLICHT_INCLUDE_DIR}/irrlicht.h")
    message(FATAL_ERROR "Irrlicht headers were not checked out. See the Windows build workflow.")
endif()

if(NOT EXISTS "${IRRLICHT_LIBRARY}")
    message(FATAL_ERROR "Irrlicht.lib was not built. See the Windows build workflow.")
endif()

add_executable(MorphCube WIN32
    src/main.cpp
    src/scene/SceneDocument.cpp
    src/scene/SceneDocument.h
    src/assets/GltfImporter.cpp
    src/assets/GltfImporter.h
    src/editor/MainWindow.cpp
    src/editor/MainWindow.h
    src/renderer/IrrlichtViewport.cpp
    src/renderer/IrrlichtViewport.h
)

target_include_directories(MorphCube PRIVATE
    src
    "${IRRLICHT_INCLUDE_DIR}"
    "${CMAKE_SOURCE_DIR}/third_party/cgltf"
)

target_link_libraries(MorphCube PRIVATE
    Qt6::Widgets
    "${IRRLICHT_LIBRARY}"
)

if(MSVC)
    target_compile_options(MorphCube PRIVATE /W4 /permissive-)
endif()

enable_testing()

add_executable(MorphCubeSceneTests
    tests/SceneDocumentTests.cpp
    src/scene/SceneDocument.cpp
    src/scene/SceneDocument.h
)

target_include_directories(MorphCubeSceneTests PRIVATE src)

target_link_libraries(MorphCubeSceneTests PRIVATE
    Qt6::Test
    Qt6::Gui
)

if(MSVC)
    target_compile_options(MorphCubeSceneTests PRIVATE /W4 /permissive-)
endif()

add_test(NAME MorphCubeSceneTests COMMAND MorphCubeSceneTests)

add_executable(MorphCubeGltfTests
    tests/GltfImporterTests.cpp
    src/assets/GltfImporter.cpp
    src/assets/GltfImporter.h
)

target_include_directories(MorphCubeGltfTests PRIVATE
    src
    "${CMAKE_SOURCE_DIR}/third_party/cgltf"
)

target_link_libraries(MorphCubeGltfTests PRIVATE
    Qt6::Test
    Qt6::Gui
)

if(MSVC)
    target_compile_options(MorphCubeGltfTests PRIVATE /W4 /permissive-)
endif()

add_test(NAME MorphCubeGltfTests COMMAND MorphCubeGltfTests)
