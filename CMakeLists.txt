cmake_minimum_required(VERSION 4.0)

project(barfish)

set(CMAKE_CXX_STANDARD 20)

add_compile_options("/utf-8" "/Od")

add_compile_definitions(UNICODE _UNICODE)

add_executable(barfish main.cpp
        include/barfish/Barfish.h)

target_include_directories(barfish PUBLIC include)

target_link_libraries(barfish PRIVATE dwmapi.lib d2d1.lib dwrite.lib)

