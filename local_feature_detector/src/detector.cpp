#include "lfd/detector.h"

#include <opencv2/core.hpp>
#include <opencv2/features2d.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <vector>

namespace {

cv::Mat toGray(const cv::Mat& image) {
    if (image.empty()) return {};
    if (image.channels() == 1) return image;
    cv::Mat gray;
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    return gray;
}

std::vector<cv::Point2f> keypointsToPoints(const std::vector<cv::KeyPoint>& kps) {
    std::vector<cv::Point2f> pts;
    pts.reserve(kps.size());
    for (const auto& kp : kps) pts.push_back(kp.pt);
    return pts;
}

} // namespace

lfd::LocalFeatures lfd::detectOrbFeatures(const cv::Mat& image, int maxFeatures) {
    cv::Mat gray = toGray(image);
    if (gray.empty()) return {};

    auto orb = cv::ORB::create(maxFeatures);
    std::vector<cv::KeyPoint> keypoints;
    cv::Mat descriptors;
    orb->detectAndCompute(gray, cv::noArray(), keypoints, descriptors);

    return { descriptors, keypointsToPoints(keypoints) };
}

lfd::LocalFeatures lfd::detectSiftFeatures(const cv::Mat& image, int maxFeatures) {
    cv::Mat gray = toGray(image);
    if (gray.empty()) return {};

    auto sift = cv::SIFT::create(maxFeatures);
    std::vector<cv::KeyPoint> keypoints;
    cv::Mat descriptors;
    sift->detectAndCompute(gray, cv::noArray(), keypoints, descriptors);

    return { descriptors, keypointsToPoints(keypoints) };
}

// Legacy API delegates to detectSiftFeatures
std::pair<std::vector<std::vector<float>>, std::vector<cv::Point2f>>
        lfd::detectLocalFeatures(const std::string& imagePath) {
    cv::Mat img = cv::imread(imagePath, cv::IMREAD_GRAYSCALE);
    auto feat = detectSiftFeatures(img);
    if (feat.descriptors.empty() || feat.descriptors.type() != CV_32F) return {};

    std::vector<std::vector<float>> descs;
    descs.reserve(feat.descriptors.rows);
    for (int i = 0; i < feat.descriptors.rows; ++i) {
        const float* ptr = feat.descriptors.ptr<float>(i);
        descs.emplace_back(ptr, ptr + feat.descriptors.cols);
    }
    return { std::move(descs), std::move(feat.keypoints) };
}

std::pair<std::vector<std::vector<float>>, std::vector<cv::Point2f>>
        lfd::detectLocalFeatures(const cv::Mat& image) {
    auto feat = detectSiftFeatures(image);
    if (feat.descriptors.empty() || feat.descriptors.type() != CV_32F) return {};

    std::vector<std::vector<float>> descs;
    descs.reserve(feat.descriptors.rows);
    for (int i = 0; i < feat.descriptors.rows; ++i) {
        const float* ptr = feat.descriptors.ptr<float>(i);
        descs.emplace_back(ptr, ptr + feat.descriptors.cols);
    }
    return { std::move(descs), std::move(feat.keypoints) };
}