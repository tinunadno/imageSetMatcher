#include <lfd/detector.h>

#include <gtest/gtest.h>

#include <iostream>


TEST(main_test, test_sift_detect) {
    const std::string imPath = std::string(TEST_DATA_DIR) + "/drone_imitation/drone_1.tif";
    auto features = lfd::detectLocalFeatures(imPath);
    std::cout << features.first.size() << std::endl;
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}