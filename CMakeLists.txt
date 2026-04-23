cmake_minimum_required(VERSION 3.16)
project(SolarSystem C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)
find_package(OpenGL REQUIRED)

add_executable(SolarSystem
    src/main.cpp
    src/glad.c
    src/stb_image.cpp
)

target_include_directories(SolarSystem PRIVATE include)

target_compile_definitions(SolarSystem PRIVATE
    TEXTURE_DIR="${CMAKE_SOURCE_DIR}/textures/"
)

target_link_libraries(SolarSystem PRIVATE
    glfw
    glm::glm
    OpenGL::GL
)

if(APPLE)
    target_link_libraries(SolarSystem PRIVATE
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(SolarSystem PRIVATE m)
endif()