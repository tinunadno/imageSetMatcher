#pragma once

#include <opencv2/core/mat.hpp>

#include <string>
#include <vector>

namespace ittb { // eg image to tile binder

cv::Mat createMultiStitch(const std::vector<std::string>& images);
cv::Mat createMultiStitch(const std::vector<cv::Mat>& images);

cv::Mat combineTiles(const std::vector<cv::Mat>& images, int xGridSize);
cv::Mat combineTiles(const std::vector<std::string>& images, int xGridSize);

std::vector<std::pair<std::size_t, std::pair<std::size_t, cv::Mat>>>
    runImageToTileMatching(const std::vector<cv::Mat>& tiles, const std::vector<cv::Mat>& images);
std::vector<std::pair<std::size_t, std::pair<std::size_t, cv::Mat>>>
    runImageToTileMatching(const std::vector<std::string>& tiles, const std::vector<std::string>& images);

} // namespace ittb

// TODO made it optional on build

namespace ittb::rv { // eg result visualization

cv::Mat drawMatchedImagesOnTiles(const std::vector<cv::Mat>& tiles, const std::vector<cv::Mat>& images,
    std::vector<std::pair<std::size_t, std::pair<std::size_t, cv::Mat>>>& matchingResult,
    int xGridSize, bool drawRoi = true);

}
