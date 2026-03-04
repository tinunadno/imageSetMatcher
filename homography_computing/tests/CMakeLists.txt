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

    set_target_properties(${TEST_TARGET_NAME}
            PROPERTIES
            CXX_STANDARD 17
            CXX_STANDARD_REQUIRED ON
    )

    target_link_libraries(${TEST_TARGET_NAME}
            PRIVATE
            local_feature_detector::local_feature_detector
            homography_computing::homography_computing
            GTest::gtest_main
            ${OpenCV_LIBS}
    )

endfunction()

add_test(homography)
enable_testing()