#include "hc/hc.h"

#include <vector>
#include <opencv2/calib3d.hpp>
#include <opencv2/features2d.hpp>
#include <opencv2/core/mat.hpp>


namespace {

cv::Mat buildDescriptorMat(const std::vector<std::vector<float>>& descriptors) {
    cv::Mat desc(descriptors.size(), descriptors[0].size(), CV_32F);
    for (size_t i = 0; i < descriptors.size(); ++i) {
        for (size_t j = 0; j < descriptors[i].size(); ++j) {
            desc.at<float>(i, j) = descriptors[i][j];
        }
    }
    return desc;
}

} // namespace


hc::HomographyResult hc::computeHomographyDetailed(
    const cv::Mat& descriptors1, const std::vector<cv::Point2f>& keypoints1,
    const cv::Mat& descriptors2, const std::vector<cv::Point2f>& keypoints2,
    DescriptorType type) {

    HomographyResult result;

    if (descriptors1.empty() || descriptors2.empty() ||
        keypoints1.size() != static_cast<size_t>(descriptors1.rows) ||
        keypoints2.size() != static_cast<size_t>(descriptors2.rows)) {
        return result;
    }

    std::vector<std::vector<cv::DMatch>> knnMatches;

    if (type == DescriptorType::ORB) {
        cv::BFMatcher matcher(cv::NORM_HAMMING, false);
        matcher.knnMatch(descriptors1, descriptors2, knnMatches, 2);
    } else {
        cv::Mat d1 = descriptors1, d2 = descriptors2;
        if (d1.type() != CV_32F) d1.convertTo(d1, CV_32F);
        if (d2.type() != CV_32F) d2.convertTo(d2, CV_32F);

        auto indexParams = cv::makePtr<cv::flann::KDTreeIndexParams>(5);
        auto searchParams = cv::makePtr<cv::flann::SearchParams>(64);
        cv::FlannBasedMatcher matcher(indexParams, searchParams);
        matcher.knnMatch(d1, d2, knnMatches, 2);
    }

    std::vector<cv::DMatch> goodMatches;
    constexpr float ratioThresh = 0.80f;
    for (const auto& m : knnMatches) {
        if (m.size() >= 2 && m[0].distance < ratioThresh * m[1].distance) {
            goodMatches.push_back(m[0]);
        }
    }

    result.goodMatchCount = static_cast<int>(goodMatches.size());

    if (goodMatches.size() < 4) {
        return result;
    }

    std::vector<cv::Point2f> pts1, pts2;
    for (const auto& match : goodMatches) {
        pts1.push_back(keypoints1[match.queryIdx]);
        pts2.push_back(keypoints2[match.trainIdx]);
    }

    cv::Mat mask;
    result.homography = cv::findHomography(pts2, pts1, cv::RANSAC, 5.0, mask);
    result.inlierCount = mask.empty() ? 0 : cv::countNonZero(mask);

    return result;
}


hc::HomographyResult hc::computeHomographyDetailed(
    const std::vector<std::vector<float>>& descriptors1,
    const std::vector<std::vector<float>>& descriptors2,
    const std::vector<cv::Point2f>& keypoints1,
    const std::vector<cv::Point2f>& keypoints2) {

    HomographyResult result;

    if (descriptors1.empty() || descriptors2.empty() ||
        keypoints1.size() != descriptors1.size() ||
        keypoints2.size() != descriptors2.size()) {
        return result;
    }

    cv::Mat desc1 = buildDescriptorMat(descriptors1);
    cv::Mat desc2 = buildDescriptorMat(descriptors2);

    cv::Ptr<cv::flann::IndexParams> indexParams = cv::makePtr<cv::flann::KDTreeIndexParams>(5);
    cv::Ptr<cv::flann::SearchParams> searchParams = cv::makePtr<cv::flann::SearchParams>(64);
    cv::FlannBasedMatcher matcher(indexParams, searchParams);
    std::vector<std::vector<cv::DMatch>> knnMatches;
    matcher.knnMatch(desc1, desc2, knnMatches, 2);

    std::vector<cv::DMatch> goodMatches;
    constexpr float ratioThresh = 0.80f;
    for (const auto& m : knnMatches) {
        if (m.size() >= 2 && m[0].distance < ratioThresh * m[1].distance) {
            goodMatches.push_back(m[0]);
        }
    }

    result.goodMatchCount = static_cast<int>(goodMatches.size());

    if (goodMatches.size() < 4) {
        return result;
    }

    std::vector<cv::Point2f> points1, points2;
    for (const auto& match : goodMatches) {
        points1.push_back(keypoints1[match.queryIdx]);
        points2.push_back(keypoints2[match.trainIdx]);
    }

    cv::Mat mask;
    result.homography = cv::findHomography(points2, points1, cv::RANSAC, 5.0, mask);
    result.inlierCount = mask.empty() ? 0 : cv::countNonZero(mask);

    return result;
}

hc::HomographyResult hc::computeHomographyDetailed(
    const std::pair<std::vector<std::vector<float>>, std::vector<cv::Point2f>>& a,
    const std::pair<std::vector<std::vector<float>>, std::vector<cv::Point2f>>& b) {
    return computeHomographyDetailed(a.first, b.first, a.second, b.second);
}

cv::Mat hc::computeHomography(const std::vector<std::vector<float>>& descriptors1,
                          const std::vector<std::vector<float>>& descriptors2,
                          const std::vector<cv::Point2f>& keypoints1,
                          const std::vector<cv::Point2f>& keypoints2) {
    return computeHomographyDetailed(descriptors1, descriptors2, keypoints1, keypoints2).homography;
}

cv::Mat hc::computeHomography(const std::vector<cv::Point2f>& points1,
                          const std::vector<cv::Point2f>& points2) {
    return cv::findHomography(points2, points1, cv::RANSAC, 5.0);
}

cv::Mat hc::computeHomography(
    const std::pair<std::vector<std::vector<float>>, std::vector<cv::Point2f>>& a,
    const std::pair<std::vector<std::vector<float>>, std::vector<cv::Point2f>>& b) {
    return computeHomographyDetailed(a, b).homography;
}
