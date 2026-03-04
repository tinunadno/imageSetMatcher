cmake_minimum_required(VERSION 3.14)
project("${TARGET_NAME}_tests")

find_package(GTest REQUIRED)
find_package(OpenCV REQUIRED)

function(add_test test_name)

    message(STATUS "adding test with name: ${test_name}")

    set(TEST_TARGET_NAME "${test_name}_test")

    message(STATUS "adding test target: ${TEST_TARGET_NAME}")

    add_executable(${TEST_TARGET_NAME}
            ${test_name}_test.cpp
    )

    add_compile_definitions(
            TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/test_data"
    )

    set_target_properties(${TEST_TARGET_NAME}
            PROPERTIES
            CXX_STANDARD 17
            CXX_STANDARD_REQUIRED ON
    )

    target_link_libraries(${TEST_TARGET_NAME}
            PRIVATE
            image_to_tile_binder_core::image_to_tile_binder_core
            GTest::gtest_main
            ${OpenCV_LIBS}
    )

endfunction()

add_test(multi_stitch)
add_test(image_to_tile_bind)
enable_testing()