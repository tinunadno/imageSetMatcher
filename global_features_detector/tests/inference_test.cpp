#include <gfd/detector.h>

#include <gtest/gtest.h>

#include <iostream>
#include <chrono>

TEST(main_test, test_inference_run) {
    const std::string imPath = std::string(TEST_DATA_DIR) + "/spb_tiles/spb_tile_0_0.tif";
    auto result = gfd::detectGlobalFeatures(imPath);
    ASSERT_FALSE(result.empty());
    std::cout << "result size: ";
    std::cout << result.size() << "\n";
    std::cout << "top 5 elements: ";
    for (std::size_t i = 0; i < 5; i++) std::cout << result[i] << " ";
    std::cout << std::endl;
}

TEST(main_test, time_inference_test) {
    const std::string imPath = std::string(TEST_DATA_DIR) + "/spb_tiles/spb_tile_0_0.tif";
    const std::size_t batchSize = 100;
    std::vector imgs(batchSize, imPath);
    auto start = std::chrono::high_resolution_clock::now();
    auto result = gfd::batchDetectGlobalFeatures(imgs);
    (void) result;
    auto end = std::chrono::high_resolution_clock::now();
    float totalTimeMS = static_cast<float>(std::chrono::duration_cast<std::chrono::microseconds>(end - start).count()) / 1000.f;
    std::cout << "FOR " << batchSize << " IMAGES\n"
    << "TOTAL_TIME [ms]: " << totalTimeMS
    << " AVG_TIME [ms]: " << totalTimeMS / static_cast<float>(batchSize) << std::endl;
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}