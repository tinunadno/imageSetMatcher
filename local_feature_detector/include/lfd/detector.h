#pragma once
#include <vector>
#include <opencv2/core/mat.hpp>

namespace lfd {

struct LocalFeatures {
    cv::Mat descriptors;
    std::vector<cv::Point2f> keypoints;
};

LocalFeatures detectOrbFeatures(const cv::Mat& image, int maxFeatures = 3000);
LocalFeatures detectSiftFeatures(const cv::Mat& image, int maxFeatures = 0);

// Legacy API (SIFT, returns vector<vector<float>>)
[[deprecated]]std::pair<std::vector<std::vector<float>>, std::vector<cv::Point2f>>
    detectLocalFeatures(const std::string& imagePath);
[[deprecated]]std::pair<std::vector<std::vector<float>>, std::vector<cv::Point2f>>
    detectLocalFeatures(const cv::Mat& image);

} // namespace lfd