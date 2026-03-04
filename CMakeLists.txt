cmake_minimum_required(VERSION 3.15)
set(TARGET_NAME image_to_tile_binder)
project(${TARGET_NAME} LANGUAGES CXX)

set(ENABLE_TEST ON)


if (ENABLE_TEST STREQUAL ON)
    add_compile_definitions(
            TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/test_data"
    )
endif ()

add_subdirectory(global_features_detector)
add_subdirectory(homography_computing)
add_subdirectory(local_feature_detector)
add_subdirectory(core)
