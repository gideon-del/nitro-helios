cmake_minimum_required(VERSION 3.21)
project(nitro-rhi-imgui VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE NITRO_RHI_IMGUI_SOURCE CONFIGURE_DEPENDS
        src/*.cpp)
 
add_library(nitro-rhi-imgui STATIC ${NITRO_RHI_IMGUI_SOURCE})
find_package(glm REQUIRED)        
target_include_directories(nitro-rhi-imgui PUBLIC include)
target_link_libraries(nitro-rhi-imgui PRIVATE nitro-rhi nitro-core imgui-core glm::glm)
