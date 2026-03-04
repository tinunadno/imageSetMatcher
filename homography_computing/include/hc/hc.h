#pragma once
#include <opencv2/core/types.hpp>
#include <opencv2/core/mat.hpp>

namespace hc { // eg homography computing

enum class DescriptorType { SIFT, ORB };

struct HomographyResult {
    cv::Mat homography;
    int inlierCount = 0;
    int goodMatchCount = 0;
};

HomographyResult computeHomographyDetailed(
    const cv::Mat& descriptors1, const std::vector<cv::Point2f>& keypoints1,
    const cv::Mat& descriptors2, const std::vector<cv::Point2f>& keypoints2,
    DescriptorType type = DescriptorType::ORB);

[[deprecated]] HomographyResult computeHomographyDetailed(
    const std::vector<std::vector<float>> &descriptors1,
    const std::vector<std::vector<float>> &descriptors2,
    const std::vector<cv::Point2f> &keypoints1,
    const std::vector<cv::Point2f> &keypoints2);

[[deprecated]] HomographyResult computeHomographyDetailed(
    const std::pair<std::vector<std::vector<float>>, std::vector<cv::Point2f>>& a,
    const std::pair<std::vector<std::vector<float>>, std::vector<cv::Point2f>>& b);

[[deprecated]] cv::Mat computeHomography(const std::vector<std::vector<float>> &descriptors1,
                          const std::vector<std::vector<float>> &descriptors2,
                          const std::vector<cv::Point2f> &keypoints1,
                          const std::vector<cv::Point2f> &keypoints2);

[[deprecated]] cv::Mat computeHomography(
    const std::pair<std::vector<std::vector<float>>, std::vector<cv::Point2f>>& a,
    const std::pair<std::vector<std::vector<float>>, std::vector<cv::Point2f>>& b);

[[deprecated]] cv::Mat computeHomography(const std::vector<cv::Point2f>& points1,
                          const std::vector<cv::Point2f>& points2);

} // namespace hc