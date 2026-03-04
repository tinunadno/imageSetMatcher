#include "feature_index/cpp_bfs_index.h"

namespace {

float eucDist(const std::vector<float>& a, const std::vector<float>& b) {
    float sum = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        const float d = a[i] - b[i];
        sum += d * d;
    }
    return std::sqrt(sum);
}

} // namespace

void fi::CPPBFSFeatureIndex::buildIndex(const std::vector<std::vector<float>>& index) {
    _index = index;
}
void fi::CPPBFSFeatureIndex::buildIndex(std::vector<std::vector<float>>&& index) {
    _index = std::move(index);
}
void fi::CPPBFSFeatureIndex::pushBack(const std::vector<float>& descriptor) {
    _index.push_back(descriptor);
}
void fi::CPPBFSFeatureIndex::pushBack(std::vector<float>&& descriptor) {
    _index.emplace_back(std::move(descriptor));
}

std::size_t fi::CPPBFSFeatureIndex::indexSize() const {
    return _index.size();
}

bool fi::CPPBFSFeatureIndex::isValidIdx(std::size_t i) const {
    return i < _index.size();
}

std::size_t fi::CPPBFSFeatureIndex::findClosest(const std::vector<float>& descriptor) const {
    float min = std::numeric_limits<float>::max();
    std::size_t minIdx = -1;
    for (std::size_t i = 0; i < _index.size(); ++i) {
        const float d = eucDist(_index[i], descriptor);
        if (d < min) {
            min = d;
            minIdx = i;
        }
    }
    return minIdx;
}

std::vector<std::size_t> fi::CPPBFSFeatureIndex::findClosest
        (const std::vector<float>& descriptor, std::size_t resSize) const {
    if (resSize == 0) return {};
    if (_index.empty()) return {};

    std::vector<std::pair<float, std::size_t>> candidates;
    candidates.reserve(resSize + 1);

    for (std::size_t i = 0; i < _index.size(); ++i) {
        const float d = eucDist(_index[i], descriptor);
        candidates.emplace_back(d, i);
        std::sort(candidates.begin(), candidates.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });

        if (candidates.size() > resSize) {
            candidates.pop_back();
        }
    }

    std::vector<std::size_t> result;
    result.reserve(resSize);
    for (const auto& candidate : candidates) {
        result.push_back(candidate.second);
    }

    return result;
}

const std::vector<float>& fi::CPPBFSFeatureIndex::getFeature(std::size_t i) const {
    return _index[i];
}
std::vector<float>& fi::CPPBFSFeatureIndex::getFeature(std::size_t i) {
    return _index[i];
}
