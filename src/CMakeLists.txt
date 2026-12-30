add_library(engine_core STATIC reference_book.cpp output_encoder.cpp)
add_library(engine_tools STATIC tools/scenario.cpp)

target_include_directories(engine_core PUBLIC ${PROJECT_SOURCE_DIR}/include)

target_link_libraries(engine_core PRIVATE engine_warnings)
target_link_libraries(engine_tools PUBLIC engine_core PRIVATE engine_warnings)