#include "SpeakerEncoder.hpp"

#include <sherpa-onnx/c-api/cxx-api.h>

#include <cmath>
#include <numeric>

#include "FrontEnd.hpp"

namespace chatty {

class SpeakerEncoder::PrivateData {
public:
    sherpa_onnx::cxx::SpeakerEmbeddingExtractor extractor;
};

std::expected<std::unique_ptr<SpeakerEncoder>, std::string> SpeakerEncoder::create(
        const std::filesystem::path &models) {
    sherpa_onnx::cxx::SpeakerEmbeddingExtractorConfig config;
    config.model = (models / "3dspeaker_speech_campplus_sv_zh_en_16k-common_advanced.onnx").string();
    auto extractor = sherpa_onnx::cxx::SpeakerEmbeddingExtractor::Create(config);
    if (extractor.Get() == nullptr) {
        return std::unexpected("[SpeakerEncoder]: cannot load " + config.model);
    }
    return std::unique_ptr<SpeakerEncoder>(
            new SpeakerEncoder(std::make_unique<PrivateData>(PrivateData {std::move(extractor)})));
}

SpeakerEncoder::SpeakerEncoder(std::unique_ptr<PrivateData> new_private_data)
    : private_data(std::move(new_private_data)) {
}

SpeakerEncoder::~SpeakerEncoder() = default;

std::vector<float> SpeakerEncoder::encode(const std::span<const float> samples) const {
    const auto &extractor = private_data->extractor;
    const auto stream = extractor.CreateStream();
    stream.AcceptWaveform(SAMPLE_RATE, samples.data(), static_cast<int32_t>(samples.size()));
    stream.InputFinished();
    if (!extractor.IsReady(&stream)) {
        return {};
    }
    std::vector<float> voice = extractor.ComputeEmbedding(&stream);
    const float norm = std::sqrt(std::inner_product(voice.begin(), voice.end(), voice.begin(), 0.0F));
    for (float &value : voice) {
        value /= norm;
    }
    return voice;
}

}    // namespace chatty
