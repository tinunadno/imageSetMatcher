cmake_minimum_required(VERSION 3.15)
set(TARGET_NAME image_to_tile_binder_core)
project(${TARGET_NAME} LANGUAGES CXX)

find_package(OpenCV REQUIRED)  # TODO add only necessary components

file(GLOB_RECURSE PUBLIC_HEADERS "include/*.h")
file(GLOB_RECURSE SOURCES "src/*.cpp")

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${SOURCES})

add_library(${TARGET_NAME} SHARED ${SOURCES}
        src/result_visualization.cpp)
add_library(${TARGET_NAME}::${TARGET_NAME} ALIAS ${TARGET_NAME})

set_target_properties(${TARGET_NAME} PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        PUBLIC_HEADERS "${PUBLIC_HEADERS}"
)

target_include_directories( ${TARGET_NAME}
        PUBLIC
        $<INSTALL_INTERFACE:include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)


target_link_libraries(${TARGET_NAME}
        PRIVATE
        global_feature_detector::global_feature_detector
        homography_computing::homography_computing
        local_feature_detector::local_feature_detector
        ${OpenCV_LIBS}
)

if (ENABLE_TEST STREQUAL ON)
    add_subdirectory(tests)
endif()

