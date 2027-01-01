cmake_minimum_required(VERSION 3.21)
project(NitroHelios VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_compile_options(-Werror=return-type)
if(APPLE)
    enable_language(OBJCXX)
    set(CMAKE_OBJCXX_STANDARD 23)
    set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
endif()

find_package(Vulkan REQUIRED)
find_package(glfw3 REQUIRED) 
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/bin/shaders")

set(SHADER_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/shaders/common")
file(GLOB_RECURSE SHADER_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.vert"
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.frag"
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.comp"
)

foreach(SOURCE ${SHADER_SOURCES})
file(RELATIVE_PATH REL_PATH
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "${SOURCE}"
    )
   
    set(OUT_FILE "${CMAKE_BINARY_DIR}/bin/shaders/${REL_PATH}.spv")
     set(DEP_FILE "${OUT_FILE}.d")
     get_filename_component(OUT_DIR ${OUT_FILE} DIRECTORY)
    file(MAKE_DIRECTORY ${OUT_DIR})
    add_custom_command(OUTPUT ${OUT_FILE} COMMAND 
    ${Vulkan_GLSLC_EXECUTABLE} ${SOURCE} 
    -o ${OUT_FILE} 
    -I ${SHADER_INCLUDE_DIR}
    -MD -MF ${DEP_FILE}

    DEPFILE ${DEP_FILE}
    DEPENDS ${SOURCE}
     COMMENT "glslc ${REL_PATH}"
    )
    list(APPEND SPIRV_BINARIES ${OUT_FILE})
endforeach()

add_custom_target(CompileShaders ALL DEPENDS ${SPIRV_BINARIES})

if(APPLE)

    find_program(XCRUN xcrun)

    file(GLOB_RECURSE METAL_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.metal"
    )

    foreach(SOURCE ${METAL_SOURCES})

        # Relative path from shaders folder
        file(RELATIVE_PATH REL_PATH
            "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
            "${SOURCE}"
        )

        # Remove extension
        get_filename_component(REL_PATH_NO_EXT ${REL_PATH} NAME_WE)
        get_filename_component(REL_DIR ${REL_PATH} DIRECTORY)

        # Output paths
        set(AIR_FILE
            "${CMAKE_BINARY_DIR}/bin/shaders/${REL_DIR}/${REL_PATH_NO_EXT}.air"
        )

        set(LIB_FILE
            "${CMAKE_BINARY_DIR}/bin/shaders/${REL_DIR}/${REL_PATH_NO_EXT}.metallib"
        )

        # Create output directory
        get_filename_component(OUT_DIR ${LIB_FILE} DIRECTORY)
        file(MAKE_DIRECTORY ${OUT_DIR})

        add_custom_command(
            OUTPUT ${LIB_FILE}

            COMMAND ${XCRUN}
                -sdk macosx metal
                -frecord-sources
                -gline-tables-only
                -c ${SOURCE}
                -o ${AIR_FILE}

            COMMAND ${XCRUN}
                -sdk macosx metallib
                ${AIR_FILE}
                -o ${LIB_FILE}

            DEPENDS ${SOURCE}
        )

        list(APPEND METALLIB_BINARIES ${LIB_FILE})

    endforeach()

    add_custom_target(
        CompileMetalShaders ALL
        DEPENDS ${METALLIB_BINARIES}
    )

endif()


option(NITRO_BUILD_STUDIO "Build Nitro Studio" ${PROJECT_IS_TOP_LEVEL})
option(NITRO_BUILD_TESTS  "Build tests"        ${PROJECT_IS_TOP_LEVEL})
if(NITRO_BUILD_TESTS)

enable_testing()
include(FetchContent)
FetchContent_Declare(Catch2 
GIT_REPOSITORY https://github.com/catchorg/Catch2.git
 GIT_TAG v3.5.4
)

 FetchContent_MakeAvailable(Catch2)
 list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
endif()
if(APPLE)
    add_library(metal-cpp INTERFACE)
    target_include_directories(metal-cpp INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/packages/nitro-rhi-backends/vendor/metal-cpp)
endif()

set(CMAKE_CATCH_DISCOVER_TESTS_DISCOVERY_MODE PRE_TEST)
add_subdirectory(vendor) 
add_subdirectory(packages/nitro-core) 
add_subdirectory(packages/nitro-assets)
add_subdirectory(packages/nitro-math)
add_subdirectory(packages/nitro-rhi)
add_subdirectory(packages/nitro-rhi-imgui)
add_subdirectory(packages/nitro-frame)
add_subdirectory(packages/nitro-rhi-backends)
add_subdirectory(packages/nitro-geometry)
add_subdirectory(packages/nitro-renderer)


if(NITRO_BUILD_STUDIO)
add_subdirectory(packages/nitro-rasterizer)
add_subdirectory(packages/nitro-studio)
# add_subdirectory(packages/nitro-rhi-test)
endif()