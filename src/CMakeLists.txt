add_library(engine_core STATIC reference_book.cpp output_encoder.cpp)

target_include_directories(engine_core PUBLIC ${PROJECT_SOURCE_DIR}/include)

target_link_libraries(engine_core PRIVATE engine_warnings)