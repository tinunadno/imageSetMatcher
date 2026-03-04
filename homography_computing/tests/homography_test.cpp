#include <lfd/detector.h>
#include <hc/hc.h>

#include <gtest/gtest.h>
#include <opencv2/imgcodecs.hpp>

#include <iostream>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

namespace {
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
} // namespace

TEST(main_test, test_sift_stitch) {
    const std::string imPath1 = std::string(TEST_DATA_DIR) + "/drone_imitation/drone_0.tif";
    const std::string imPath2 = std::string(TEST_DATA_DIR) + "/drone_imitation/drone_1.tif";

    const auto im1 = cv::imread(imPath1);
    const auto im2 = cv::imread(imPath2);

    auto features1 = lfd::detectLocalFeatures(im1);
    auto features2 = lfd::detectLocalFeatures(im2);

    auto homography = hc::computeHomography(features1, features2);

    cv::imshow("result", stitchImages(im1, im2, homography));
    cv::waitKey(0);
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}