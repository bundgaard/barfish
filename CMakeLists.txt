cmake_minimum_required(VERSION 3.20)

project(barfish)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_compile_options("/utf-8")

add_compile_definitions(UNICODE _UNICODE)

add_executable(barfish main.cpp
        include/barfish/Barfish.h)

target_include_directories(barfish PUBLIC include)

target_link_libraries(barfish PRIVATE dwmapi.lib d2d1.lib dwrite.lib)


set(CPACK_GENERATOR "ZIP")
set(CPACK_PACKAGE_NAME "AnalogClock")
set(CPACK_PACKAGE_VERSION "1.0.0")
include(CPACK)

install(TARGETS barfish RUNTIME DESTINATION .)