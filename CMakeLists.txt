cmake_minimum_required(VERSION 3.16)
project(HondaJazzDiag VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)
include(FetchContent)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.90.4
)
FetchContent_MakeAvailable(imgui)

add_library(imgui_lib STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl2.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer2.cpp
)

target_include_directories(imgui_lib PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    ${SDL2_INCLUDE_DIRS}
)

add_executable(honda_jazz_diag
    src/main.cpp
    src/obd_protocol.cpp
    src/serial_port_linux.cpp
)

target_link_libraries(honda_jazz_diag PRIVATE imgui_lib ${SDL2_LIBRARIES})
target_include_directories(honda_jazz_diag PRIVATE src ${SDL2_INCLUDE_DIRS})

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    target_compile_options(honda_jazz_diag PRIVATE -O2)
endif()