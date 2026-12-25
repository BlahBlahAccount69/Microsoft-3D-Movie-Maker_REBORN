cmake_minimum_required(VERSION 3.16)
project(RebornOpenGLRenderer LANGUAGES CXX)

option(REBORN_BUILD_OPENGL_BACKEND "Build the optional OpenGL 3.3 renderer" ON)
option(REBORN_BUILD_RENDERER_TESTS "Build renderer maths tests" ON)
option(REBORN_BUILD_BRENDER_ADAPTER "Build the adapter for the bundled BRender model format" OFF)

add_library(reborn_renderer_core src/RebornRenderer.cpp)
target_include_directories(reborn_renderer_core PUBLIC include)
target_compile_features(reborn_renderer_core PUBLIC cxx_std_17)

if(REBORN_BUILD_OPENGL_BACKEND)
    find_package(OpenGL REQUIRED)
    find_package(glad CONFIG REQUIRED)
    add_library(reborn_renderer_opengl src/OpenGLRenderer.cpp)
    target_include_directories(reborn_renderer_opengl PUBLIC include)
    target_compile_features(reborn_renderer_opengl PUBLIC cxx_std_17)
    target_link_libraries(reborn_renderer_opengl PUBLIC reborn_renderer_core OpenGL::GL glad::glad)
endif()

if(REBORN_BUILD_BRENDER_ADAPTER)
    add_library(reborn_brender_adapter src/BRenderMeshAdapter.cpp)
    target_include_directories(reborn_brender_adapter
        PUBLIC include
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../BREN/INC)
    target_compile_features(reborn_brender_adapter PUBLIC cxx_std_17)
    target_compile_definitions(reborn_brender_adapter PRIVATE BASED_FIXED=1)
    target_link_libraries(reborn_brender_adapter PUBLIC reborn_renderer_core)
endif()

if(REBORN_BUILD_RENDERER_TESTS)
    enable_testing()
    add_executable(reborn_renderer_tests tests/RendererTests.cpp)
    target_link_libraries(reborn_renderer_tests PRIVATE reborn_renderer_core)
    add_test(NAME reborn_renderer_tests COMMAND reborn_renderer_tests)
endif()
