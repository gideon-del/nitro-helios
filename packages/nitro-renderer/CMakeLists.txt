cmake_minimum_required(VERSION 3.20)
project(nitro-renderer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE NITRO_RENDERER_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_library(nitro-renderer STATIC ${NITRO_RENDERER_SOURCES}
)

find_package(glm REQUIRED)

target_include_directories(nitro-renderer
PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
 PRIVATE 
 ${CMAKE_CURRENT_SOURCE_DIR}/tests
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)


target_link_libraries(nitro-renderer 
PUBLIC nitro-rhi
PUBLIC nitro-geometry
PUBLIC glm::glm
PUBLIC nitro-core
PUBLIC nitro-frame
PRIVATE meshoptimizer
PRIVATE stb_image
PRIVATE nfd
)

if(NITRO_BUILD_TESTS)

file(GLOB_RECURSE NITRO_RENDERER_TESTS CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.test.cpp)

  add_executable(nitro-renderer-tests ${NITRO_RENDERER_TESTS})
target_link_libraries(nitro-renderer-tests PRIVATE nitro-renderer Catch2::Catch2WithMain )
  target_include_directories(nitro-renderer-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests ${CMAKE_CURRENT_SOURCE_DIR}/src)
  include(Catch)
  catch_discover_tests(nitro-renderer-tests)


  add_library(nitro-design-check OBJECT design/headless-main.cpp)
  
target_include_directories(nitro-design-check PRIVATE
    design/include
    include)

target_link_libraries(nitro-design-check PRIVATE
    nitro-rhi
    nitro-rhi-backends
    nitro-frame
    nitro-geometry
    nitro-core)



  add_executable(nitro-renderer-headless-test ${CMAKE_CURRENT_SOURCE_DIR}/tests/headless-test.cpp) 
  add_dependencies(nitro-renderer-headless-test CompileShaders)
  target_compile_definitions(nitro-renderer-headless-test PRIVATE
    SHADER_DIR="${CMAKE_BINARY_DIR}/bin/shaders"
)
  target_include_directories(nitro-renderer-headless-test  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
  target_link_libraries(nitro-renderer-headless-test PRIVATE nitro-rhi nitro-rhi-backends nitro-renderer Catch2::Catch2WithMain stb_image) 
   catch_discover_tests(nitro-renderer-headless-test)
endif()

