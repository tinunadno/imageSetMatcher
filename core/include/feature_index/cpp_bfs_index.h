#pragma once
#include <vector>

namespace fi {

class CPPBFSFeatureIndex {
public:
    CPPBFSFeatureIndex(): _index() {}
    CPPBFSFeatureIndex(const std::vector<std::vector<float>>& index): _index(index) { }
    CPPBFSFeatureIndex(std::vector<std::vector<float>>&& index): _index(std::move(index)) {}
    CPPBFSFeatureIndex(const CPPBFSFeatureIndex&) = delete;
    CPPBFSFeatureIndex& operator=(const CPPBFSFeatureIndex&) = delete;
    CPPBFSFeatureIndex(CPPBFSFeatureIndex&&) = default;
    CPPBFSFeatureIndex& operator=(CPPBFSFeatureIndex&&) = default;
    
    void buildIndex(const std::vector<std::vector<float>>&);
    void buildIndex(std::vector<std::vector<float>>&&);
    void pushBack(const std::vector<float>&);
    void pushBack(std::vector<float>&&);

    [[nodiscard]] std::size_t indexSize() const;
    [[nodiscard]] bool isValidIdx(std::size_t) const;

    [[nodiscard]] std::vector<std::size_t> findClosest(const std::vector<float>&, std::size_t) const;
    [[nodiscard]] std::size_t findClosest(const std::vector<float>&) const;

    [[nodiscard]] const std::vector<float>& getFeature(std::size_t) const;
    std::vector<float>& getFeature(std::size_t);
    
private:
    std::vector<std::vector<float>> _index;
};

} // namespace fi::internal