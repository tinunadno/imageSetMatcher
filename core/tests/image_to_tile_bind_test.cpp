#include <ittb/ittb.h>

#include <gtest/gtest.h>

#include <filesystem>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

namespace {
std::vector<std::string> readFileNamesFromDir(const std::string& dir) {
    std::vector<std::string> files;
    for (const auto& entry : std::filesystem::directory_iterator(dir))
        if (std::filesystem::is_regular_file(entry.status()))
            files.push_back(entry.path().string());
    return files;
}

std::vector<cv::Mat> readImageVector(std::vector<std::string> imageFiles) {
    std::vector<cv::Mat> images;
    images.reserve(imageFiles.size());
    std::transform(imageFiles.begin(), imageFiles.end(),
        std::back_inserter(images),
        [](const auto& imagePath) {
            return cv::imread(imagePath);
        });
    return images;
}

cv::Mat stitchImages(const cv::Mat& im1, const cv::Mat& im2, const cv::Mat& homography) {
    std::vector<cv::Point2f> corners = {
        cv::Point2f(0, 0),
        cv::Point2f(im2.cols, 0),
        cv::Point2f(im2.cols, im2.rows),
        cv::Point2f(0, im2.rows)
    };
    std::vector<cv::Point2f> transformedCorners;
    cv::perspectiveTransform(corners, transformedCorners, homography);
    std::vector<cv::Point2f> allCorners = {
        cv::Point2f(0, 0),
        cv::Point2f(im1.cols, 0),
        cv::Point2f(im1.cols, im1.rows),
        cv::Point2f(0, im1.rows)
    };
    allCorners.insert(allCorners.end(), transformedCorners.begin(), transformedCorners.end());
    float minX = allCorners[0].x, minY = allCorners[0].y;
    float maxX = allCorners[0].x, maxY = allCorners[0].y;
    for (const auto& pt : allCorners) {
        minX = std::min(minX, pt.x);
        minY = std::min(minY, pt.y);
        maxX = std::max(maxX, pt.x);
        maxY = std::max(maxY, pt.y);
    }
    int offsetX = -static_cast<int>(std::floor(minX));
    int offsetY = -static_cast<int>(std::floor(minY));
    int resultWidth = static_cast<int>(std::ceil(maxX - minX));
    int resultHeight = static_cast<int>(std::ceil(maxY - minY));
    cv::Mat result = cv::Mat::zeros(resultHeight, resultWidth, CV_8UC3);
    cv::Mat adjustedHomography = homography.clone();
    adjustedHomography.at<double>(0, 2) += offsetX;
    adjustedHomography.at<double>(1, 2) += offsetY;
    cv::Mat warpedIm2;
    cv::warpPerspective(im2, warpedIm2, adjustedHomography,
                        cv::Size(resultWidth, resultHeight));
    if (offsetX >= 0 && offsetY >= 0 &&
        offsetX + im1.cols <= result.cols &&
        offsetY + im1.rows <= result.rows) {
        cv::Mat roi1 = result(cv::Rect(offsetX, offsetY, im1.cols, im1.rows));
        im1.copyTo(roi1);
    } else {
        std::cout << "Warning: First image placement might be incorrect!" << std::endl;
        cv::Mat translation = (cv::Mat_<double>(2,3) << 1, 0, offsetX, 0, 1, offsetY);
        cv::Mat warpedIm1;
        cv::warpAffine(im1, warpedIm1, translation, cv::Size(resultWidth, resultHeight));
        warpedIm1.copyTo(result);
    }
    cv::Mat mask = (warpedIm2 > 0);
    warpedIm2.copyTo(result, mask);
    return result;
}

std::vector<std::string> sortImages(const std::vector<std::string>& images) { // this is hardcoded thing 4 my test
    auto res = std::vector<std::string>(images);
    std::sort(res.begin(), res.end(),
        [] (const auto& a, const auto& b) {
        char aFstIdx = a[a.size() - 5];
        char bFstIdx = b[a.size() - 5];
        char aSndIdx = a[a.size() - 7];
        char bSndIdx = b[a.size() - 7];
        if (aFstIdx != bFstIdx) return aFstIdx > bFstIdx;
        return aSndIdx < bSndIdx;
    });
    return res;
}

} // namespace


TEST(main_test, ittb_test) {
    std::string tileDir = std::string(TEST_DATA_DIR) + "/spb_tiles";
    std::string imDir = std::string(TEST_DATA_DIR) + "/drone_imitation";
    auto tiles = readImageVector(sortImages(readFileNamesFromDir(tileDir)));
    auto images = readImageVector(readFileNamesFromDir(imDir));

    auto start = std::chrono::high_resolution_clock::now();
    auto combinedImages = ittb::runImageToTileMatching(tiles, images);
    auto end = std::chrono::high_resolution_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() / 1000.f;

    std::cout << "TOTAL TILES: " << tiles.size() << "\n";
    std::cout << "TOTAL IMAGES: " << images.size() << "\n";
    std::cout << "ELAPSED TIME[ms]: " << elapsed << std::endl;

    auto visResult = ittb::rv::drawMatchedImagesOnTiles(
        tiles, images, combinedImages, 3, true
    );

    cv::imshow("result", visResult);
    cv::waitKey();

    // for (const auto& res : combinedImages) {
    //     auto& tile = tiles[res.second.first];
    //     auto& image = images[res.first];
    //     auto& h = res.second.second;
    //     auto stitch = stitchImages(tile, image, h);
    //     cv::imshow("stitch", stitch);
    //     cv::waitKey(0);
    // }

}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}