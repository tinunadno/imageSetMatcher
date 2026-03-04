#pragma once
#include <vector>
#include <opencv2/core/mat.hpp>

namespace gfd { // eg global feature detector

std::vector<float> detectGlobalFeatures(const std::string& fileName);
std::vector<std::vector<float>> batchDetectGlobalFeatures(const std::vector<std::string>& fileNames);

std::vector<float> detectGlobalFeatures(const cv::Mat& image);
std::vector<std::vector<float>> batchDetectGlobalFeatures(const std::vector<cv::Mat>& images);

} // namespace gfd