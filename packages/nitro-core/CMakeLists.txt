cmake_minimum_required(VERSION 3.20)
project(nitro-core VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE NITRO_CORE_SOURCE CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

add_library(nitro-core STATIC ${NITRO_CORE_SOURCE})

target_compile_features(nitro-core PUBLIC cxx_std_23)
target_include_directories(
   nitro-core PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/includes
)


option(NITRO_ENABLE_TIMERS "Enable NITRO_SCOPED_TIMER output"  ON)

if(NITRO_ENABLE_TIMERS)
 target_compile_definitions(nitro-core PUBLIC 
  $<$<CONFIG:Debug,RelWithDebInfo>:NITRO_ENABLE_TIMERS>
 )
endif()

if(NITRO_BUILD_TESTS)
file(GLOB_RECURSE NITRO_CORE_TEST_SOURCE CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.test.cpp)
add_executable(nitro-core-tests ${NITRO_CORE_TEST_SOURCE})
target_link_libraries(nitro-core-tests PRIVATE nitro-core Catch2::Catch2WithMain)
target_include_directories(nitro-core-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
include(Catch)
catch_discover_tests(nitro-core-tests)

endif()