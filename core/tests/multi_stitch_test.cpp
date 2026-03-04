#include <ittb/ittb.h>

#include <gtest/gtest.h>

#include <filesystem>
#include <opencv2/highgui.hpp>


TEST(main_test, multi_stitch_test) {
    std::string imDir = std::string(TEST_DATA_DIR) + "/drone_imitation";
    std::vector<std::string> images;
    for (const auto& entry : std::filesystem::directory_iterator(imDir))
        if (std::filesystem::is_regular_file(entry.status()))
            images.push_back(entry.path().string());
    auto panorama = ittb::createMultiStitch(images);
    cv::imshow("panorama", panorama);
    cv::waitKey();
}

TEST(main_test, tile_combine_test) {
    std::string imDir = std::string(TEST_DATA_DIR) + "/spb_tiles";
    std::vector<std::string> images;
    for (const auto& entry : std::filesystem::directory_iterator(imDir))
        if (std::filesystem::is_regular_file(entry.status()))
            images.push_back(entry.path().string());
    // kinda ugly, but it's a test hehe
    std::sort(images.begin(), images.end(),
        [] (const auto& a, const auto& b) {
        char aFstIdx = a[a.size() - 5];
        char bFstIdx = b[a.size() - 5];
        char aSndIdx = a[a.size() - 7];
        char bSndIdx = b[a.size() - 7];
        if (aFstIdx != bFstIdx) return aFstIdx > bFstIdx;
        return aSndIdx < bSndIdx;
    });
    auto panorama = ittb::combineTiles(images, 3);
    cv::imshow("panorama", panorama);
    cv::waitKey();
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}