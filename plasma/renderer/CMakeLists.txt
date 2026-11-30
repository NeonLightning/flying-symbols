cmake_minimum_required(VERSION 3.21)
project(FlyingSymbolsRenderer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick Svg)

add_library(flyingsymbolsrenderer SHARED
    FlyingSymbolItem.cpp
    FlyingSymbolItem.h
    FlyingSymbolsRendererPlugin.cpp
)
target_link_libraries(flyingsymbolsrenderer PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Svg
)
set_target_properties(flyingsymbolsrenderer PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/org/neonlightning/flyingsymbols/renderer"
)
install(TARGETS flyingsymbolsrenderer LIBRARY DESTINATION org/neonlightning/flyingsymbols/renderer)
