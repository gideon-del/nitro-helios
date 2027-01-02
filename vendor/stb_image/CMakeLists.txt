
add_library(
    stb_image STATIC
     stb_impl.cpp
)
set_source_files_properties(stb_impl.cpp PROPERTIES COMPILE_OPTIONS "-O2")
target_link_libraries(
    stb_image
    PUBLIC nlohmann_json
)

target_include_directories(
  stb_image 
  INTERFACE   ${CMAKE_CURRENT_SOURCE_DIR} 
)