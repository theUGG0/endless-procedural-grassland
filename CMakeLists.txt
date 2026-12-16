cmake_minimum_required(VERSION 3.27)
set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")

project(Endless_Grassland)

set(CMAKE_CXX_STANDARD 23)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

file(CREATE_LINK "${CMAKE_BINARY_DIR}/compile_commands.json" "${CMAKE_CURRENT_LIST_DIR}/compile_commands.json" SYMBOLIC)

find_package(glfw3 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_package(GLEW CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp REQUIRED)
find_package(tinyobjloader REQUIRED)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -D_CRT_SECURE_NO_WARNINGS -DGLM_ENABLE_EXPERIMENTAL")

add_executable(Endless_Grassland
    ${CMAKE_CURRENT_LIST_DIR}/src/main.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/shader_util.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/Camera.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/ObjLoader.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/noiselib.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/TerrainChunk.cpp
)

option(PORTABLE_PATHS "Resolve shaders/assets relative to the working directory" OFF)

if(PORTABLE_PATHS)
    target_compile_definitions(Endless_Grassland PRIVATE PROJ_ROOT_PATH=".")
else()
    target_compile_definitions(Endless_Grassland PRIVATE PROJ_ROOT_PATH="${CMAKE_SOURCE_DIR}")
endif()

target_include_directories(Endless_Grassland PRIVATE ${CMAKE_CURRENT_LIST_DIR}/include)
target_link_libraries(Endless_Grassland PRIVATE glfw OpenGL::GL GLEW::GLEW glm::glm-header-only tinyobjloader::tinyobjloader)
