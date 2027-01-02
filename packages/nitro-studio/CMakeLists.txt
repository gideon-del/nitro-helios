cmake_minimum_required(VERSION 3.20)
project(nitro-studio VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


file(GLOB_RECURSE NITRO_STUDIO_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)


add_library(nitro-studio-lib STATIC ${NITRO_STUDIO_SOURCES})
add_dependencies(nitro-studio-lib CompileShaders)
find_package(glfw3 REQUIRED)
target_link_libraries(nitro-studio-lib PUBLIC
    nitro-rhi
    nitro-rhi-backends
    nitro-geometry
    nitro-renderer
    nitro-assets
    glfw
    imgui-core
    imguizmo
    tiny_gltf
    nlohmann_json
     stb_image
     nitro-rhi-imgui
     imnodes
     imgui-backend-glfw
)

target_include_directories(nitro-studio-lib
PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_definitions(nitro-studio-lib  PRIVATE
    SHADER_DIR="${CMAKE_BINARY_DIR}/bin/shaders"
)


if(APPLE)
    target_link_libraries(nitro-studio-lib PRIVATE nitro-rhi-metal)
    target_sources(nitro-studio-lib PRIVATE src/native-surface-mac.mm)
    target_link_libraries(nitro-studio-lib PRIVATE "-framework Cocoa" "-framework QuartzCore")

endif()
add_executable(nitro-studio main.cpp)
target_link_libraries(nitro-studio PRIVATE nitro-studio-lib)

if(NITRO_BUILD_TESTS)
file(GLOB_RECURSE NITRO_STUDIO_TEST_SOURCES CONFIGURE_DEPENDS tests/*.test.cpp)

    add_executable(nitro-studio-tests ${NITRO_STUDIO_TEST_SOURCES})
    target_link_libraries(nitro-studio-tests PRIVATE nitro-studio-lib Catch2::Catch2WithMain)
      target_compile_definitions(nitro-studio-tests PRIVATE
    SHADER_DIR="${CMAKE_BINARY_DIR}/bin/shaders"
)
target_include_directories(nitro-studio-tests PRIVATE tests)
    catch_discover_tests(nitro-studio-tests)
endif()







