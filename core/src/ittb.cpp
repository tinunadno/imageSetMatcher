#include "ittb/ittb.h"

#include <lfd/detector.h>
#include <gfd/detector.h>
#include <hc/hc.h>

#include <opencv2/imgcodecs.hpp>
#include <opencv2/stitching.hpp>
#include <opencv2/features2d.hpp>

#include <cmath>
#include <algorithm>
#include <numeric>
#include <optional>

namespace {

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

void l2Normalize(std::vector<float>& v) {
    float norm = 0.0f;
    for (const float x : v) norm += x * x;
    norm = std::sqrt(norm);
    if (norm > 1e-10f) {
        for (float& x : v) x /= norm;
    }
}

bool isHomographyValid(const cv::Mat& H, int imgWidth, int imgHeight) {
    if (H.empty() || H.rows != 3 || H.cols != 3) return false;

    double det = cv::determinant(H);
    if (std::abs(det) < 1e-6) return false;

    std::vector<cv::Point2f> corners = {
        {0.f, 0.f},
        {static_cast<float>(imgWidth), 0.f},
        {static_cast<float>(imgWidth), static_cast<float>(imgHeight)},
        {0.f, static_cast<float>(imgHeight)}
    };
    std::vector<cv::Point2f> transformed;
    cv::perspectiveTransform(corners, transformed, H);

    bool allPositive = true, allNegative = true;
    for (int i = 0; i < 4; ++i) {
        cv::Point2f v1 = transformed[(i + 1) % 4] - transformed[i];
        cv::Point2f v2 = transformed[(i + 2) % 4] - transformed[(i + 1) % 4];
        float cross = v1.x * v2.y - v1.y * v2.x;
        if (cross <= 0) allPositive = false;
        if (cross >= 0) allNegative = false;
    }
    if (!allPositive && !allNegative) return false;

    float transformedArea = 0.f;
    for (int i = 0; i < 4; ++i) {
        int j = (i + 1) % 4;
        transformedArea += transformed[i].x * transformed[j].y;
        transformedArea -= transformed[j].x * transformed[i].y;
    }
    transformedArea = std::abs(transformedArea) / 2.0f;

    float originalArea = static_cast<float>(imgWidth) * static_cast<float>(imgHeight);
    float areaRatio = transformedArea / originalArea;
    if (areaRatio < 0.01f || areaRatio > 100.0f) return false;

    return true;
}

} // namespace

cv::Mat ittb::createMultiStitch(const std::vector<cv::Mat>& images) {
    if (images.size() < 2) {
        return { };
    }
    cv::Stitcher::Mode mode = cv::Stitcher::PANORAMA;
    cv::Ptr<cv::Stitcher> stitcher = cv::Stitcher::create(mode);

    cv::Mat result;
    cv::Stitcher::Status status = stitcher->stitch(images, result);

    if (status != cv::Stitcher::OK) return { };
    return result;
}

cv::Mat ittb::createMultiStitch(const std::vector<std::string>& imageFiles) {
    return createMultiStitch(readImageVector(imageFiles));
}

cv::Mat ittb::combineTiles(const std::vector<cv::Mat>& images, int xGridSize) {
    const int yGridSize = static_cast<int>(images.size()) / xGridSize;
    int rows = std::numeric_limits<int>::min();
    int cols = std::numeric_limits<int>::min();

    for (const auto& image : images) {
        rows = std::max(rows, image.rows);
        cols = std::max(cols, image.cols);
    }

    cv::Mat result(rows * yGridSize, cols * xGridSize, images[0].type());

    std::size_t i = 0;
    int row = 0;

    for (int y = 0; y < yGridSize; ++y) {
        int col = 0;
        for (int x = 0; x < xGridSize; ++x) {
            auto& image = images[i++];
            cv::Rect roi(col, row, image.cols, image.rows);
            cv::Mat destinationRoi = result(roi);
            image.copyTo(destinationRoi);
            col += image.cols;
        }
        row += rows;
    }

    return result;
}


cv::Mat ittb::combineTiles(const std::vector<std::string>& imageFiles, int xGridSize) {
    return combineTiles(readImageVector(imageFiles), xGridSize);
}

std::vector<std::pair<std::size_t, std::pair<std::size_t, cv::Mat>>>
    ittb::runImageToTileMatching(const std::vector<cv::Mat>& tiles, const std::vector<cv::Mat>& images) {
    constexpr bool useOrb = true;
    constexpr int minInliers = 10;
    constexpr int earlyExitInliers = 50;
    constexpr std::size_t votingTopK = 3;

    const auto descType = useOrb ? hc::DescriptorType::ORB : hc::DescriptorType::SIFT;
    const int normType = useOrb ? cv::NORM_HAMMING : cv::NORM_L2;

    auto extractFeatures = [](const cv::Mat& img) -> lfd::LocalFeatures {
        return useOrb ? lfd::detectOrbFeatures(img) : lfd::detectSiftFeatures(img);
    };

    std::vector<lfd::LocalFeatures> allTileFeats;
    allTileFeats.reserve(tiles.size());
    for (const auto& tile : tiles) {
        allTileFeats.push_back(extractFeatures(tile));
    }

    cv::Mat allTileDescs;
    std::vector<std::size_t> descToTile;
    for (std::size_t t = 0; t < allTileFeats.size(); ++t) {
        if (allTileFeats[t].descriptors.empty()) continue;
        for (int r = 0; r < allTileFeats[t].descriptors.rows; ++r) {
            descToTile.push_back(t);
        }
        allTileDescs.push_back(allTileFeats[t].descriptors);
    }

    if (allTileDescs.empty()) return {};

    auto selectCandidatesByVoting = [&](
        const lfd::LocalFeatures& imageFeat
    ) -> std::vector<std::size_t> {
        std::vector<cv::DMatch> matches;
        cv::BFMatcher matcher(normType, false);
        matcher.match(imageFeat.descriptors, allTileDescs, matches);

        std::vector<int> votes(tiles.size(), 0);
        for (const auto& m : matches) {
            votes[descToTile[m.trainIdx]]++;
        }

        std::vector<std::size_t> order(tiles.size());
        std::iota(order.begin(), order.end(), 0);
        auto k = std::min(votingTopK, tiles.size());
        std::partial_sort(order.begin(), order.begin() + k, order.end(),
            [&](auto a, auto b) { return votes[a] > votes[b]; });

        std::vector<std::size_t> candidates;
        for (std::size_t i = 0; i < k; ++i) {
            if (votes[order[i]] > 0) candidates.push_back(order[i]);
        }
        return candidates;
    };

    auto tryMatchHomography = [&](
        std::size_t imageIdx,
        const lfd::LocalFeatures& imageFeat,
        const std::vector<std::size_t>& candidateTiles
    ) -> std::optional<std::pair<std::size_t, cv::Mat>> {
        cv::Mat bestH;
        std::size_t bestTile = 0;
        int bestInliers = 0;

        for (std::size_t ti : candidateTiles) {
            if (allTileFeats[ti].descriptors.empty()) continue;

            auto hr = hc::computeHomographyDetailed(
                allTileFeats[ti].descriptors, allTileFeats[ti].keypoints,
                imageFeat.descriptors, imageFeat.keypoints,
                descType);

            if (hr.homography.empty() || hr.inlierCount < minInliers) continue;
            if (!isHomographyValid(hr.homography,
                    images[imageIdx].cols, images[imageIdx].rows)) continue;

            if (hr.inlierCount > bestInliers) {
                bestInliers = hr.inlierCount;
                bestH = hr.homography;
                bestTile = ti;
                if (bestInliers >= earlyExitInliers) break;
            }
        }

        if (!bestH.empty()) return std::make_pair(bestTile, bestH);
        return std::nullopt;
    };

    std::vector<std::pair<std::size_t, std::pair<std::size_t, cv::Mat>>> result;

    for (std::size_t imageIdx = 0; imageIdx < images.size(); ++imageIdx) {
        auto imageFeat = extractFeatures(images[imageIdx]);
        if (imageFeat.descriptors.empty()) continue;

        auto candidates = selectCandidatesByVoting(imageFeat);

        if (auto m = tryMatchHomography(imageIdx, imageFeat, candidates)) {
            result.push_back({imageIdx, *m});
        }
    }

    return result;
}

std::vector<std::pair<std::size_t, std::pair<std::size_t, cv::Mat>>>
    ittb::runImageToTileMatching(const std::vector<std::string>& tiles
                               , const std::vector<std::string>& images) {
    return runImageToTileMatching(readImageVector(tiles), readImageVector(images));
}
