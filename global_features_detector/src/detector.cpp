#include "gfd/detector.h"


#include <onnxruntime_cxx_api.h>
// for image io & preprocessing, it's pretty match heavy,
// but i already using it 4 sift, ransac, flann, homography build
#include <opencv2/opencv.hpp>

#include <array>


namespace {

// TODO
constexpr const char* resnetPath = "/Users/yura/stuff/pycharm/forTrash/resNetExport/resnet50_features.onnx";


struct ONNXRuntimeSession {
    Ort::Env env;
    Ort::SessionOptions session_options;
    Ort::Session session; // session does not own one of them so saving 'em
};

ONNXRuntimeSession loadSession() {
    Ort::Env env(ORT_LOGGING_LEVEL_WARNING, "test");
    Ort::SessionOptions session_options;
    session_options.SetIntraOpNumThreads(0);
    // session_options.AppendExecutionProvider_CPU(0);
    session_options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
    Ort::Session session(env, resnetPath, session_options);

    return ONNXRuntimeSession{
        std::move(env),
        std::move(session_options),
        std::move(session)
    };
}

cv::Mat imageToBlob(const std::string& path) {
    cv::Mat img = cv::imread(path, cv::IMREAD_LOAD_GDAL | cv::IMREAD_COLOR);
    if (img.empty()) { return { }; }

    // default preprocessing before resNet
    cv::resize(img, img, cv::Size(224, 224));
    img.convertTo(img, CV_32FC3, 1.0/255.0);  // [0..1]

    // Normalize ImageNet (BGR channel order: B=0.406, G=0.456, R=0.485)
    cv::subtract(img, cv::Scalar(0.406, 0.456, 0.485), img);
    cv::divide(img, cv::Scalar(0.225, 0.224, 0.229), img);

    // To NCHW tensor для ONNX Runtime
    cv::Mat blob = cv::dnn::blobFromImage(img, 1.0,
                        cv::Size(), cv::Scalar(), true, false);
    return blob;
}

cv::Mat imageToBlob(const cv::Mat& img_) {
    if (img_.empty()) { return { }; }

    // default preprocessing before resNet
    cv::Mat img;
    cv::resize(img_, img, cv::Size(224, 224));
    img.convertTo(img, CV_32FC3, 1.0/255.0);  // [0..1]

    // Normalize ImageNet (BGR channel order: B=0.406, G=0.456, R=0.485)
    cv::subtract(img, cv::Scalar(0.406, 0.456, 0.485), img);
    cv::divide(img, cv::Scalar(0.225, 0.224, 0.229), img);

    // To NCHW tensor для ONNX Runtime
    cv::Mat blob = cv::dnn::blobFromImage(img, 1.0,
                        cv::Size(), cv::Scalar(), true, false);
    return blob;
}

std::vector<float> runInferenceForBlob(ONNXRuntimeSession& ses, const cv::Mat& blob) {
    std::vector<float> input_tensor(1 * 3 * 224 * 224);
    std::memcpy(input_tensor.data(), blob.ptr<float>(), input_tensor.size() * sizeof(float));
    std::array<int64_t, 4> input_shape = {1, 3, 224, 224};
    size_t input_tensor_size = input_tensor.size();

    Ort::AllocatorWithDefaultOptions allocator;
    auto input_name = ses.session.GetInputNameAllocated(0, allocator);
    auto output_name = ses.session.GetOutputNameAllocated(0, allocator);

    Ort::MemoryInfo memory_info = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
    Ort::Value input_ort = Ort::Value::CreateTensor<float>(
        memory_info,
        input_tensor.data(),
        input_tensor_size,
        input_shape.data(),
        input_shape.size()
    );

    std::vector<Ort::Value> input_tensors;
    input_tensors.push_back(std::move(input_ort));

    std::vector<const char*> input_names = {input_name.get()};
    std::vector<const char*> output_names = {output_name.get()};

    auto output_tensors = ses.session.Run(
        Ort::RunOptions{nullptr},
        input_names.data(),
        input_tensors.data(),
        input_tensors.size(),
        output_names.data(),
        output_names.size()
    );

    if (output_tensors.empty()) {
        std::cerr << "No output" << std::endl;
        return {};
    }

    const float* output_data = output_tensors.front().GetTensorMutableData<float>();
    auto output_type_shape = output_tensors.front().GetTensorTypeAndShapeInfo();
    size_t output_size = output_type_shape.GetElementCount();

    return {output_data, output_data + output_size};
}

} // namespace

// TODO 4 images like 10k * 10k add sliding window

std::vector<float> gfd::detectGlobalFeatures(const std::string& imPath) {

    auto session = loadSession();

    auto blob = imageToBlob(imPath);

    if (blob.empty()) { return {}; }

    return runInferenceForBlob(session, blob);
}

std::vector<std::vector<float>> gfd::batchDetectGlobalFeatures(const std::vector<std::string>& fileNames) {
    auto session = loadSession();

    std::vector<std::vector<float>> ret;
    ret.reserve(fileNames.size());
    for (const auto& fileName : fileNames) {
        auto blob = imageToBlob(fileName);
        if (blob.empty()) {
            ret.emplace_back();
            continue;
        }
        ret.emplace_back(runInferenceForBlob(session, blob));
    }
    return ret;
}

std::vector<float> gfd::detectGlobalFeatures(const cv::Mat& image) {
    auto session = loadSession();
    auto blob = imageToBlob(image);
    if (blob.empty()) { return {}; }
    return runInferenceForBlob(session, blob);
}
std::vector<std::vector<float>> gfd::batchDetectGlobalFeatures(const std::vector<cv::Mat>& images) {
    auto session = loadSession();

    std::vector<std::vector<float>> ret;
    ret.reserve(images.size());
    for (const auto& img : images) {
        auto blob = imageToBlob(img);
        if (blob.empty()) {
            ret.emplace_back();
            continue;
        }
        ret.emplace_back(runInferenceForBlob(session, blob));
    }
    return ret;
}