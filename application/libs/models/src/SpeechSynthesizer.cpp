#include "SpeechSynthesizer.hpp"

#include <sherpa-onnx/c-api/cxx-api.h>

#include "Pronunciation.hpp"

namespace chatty {

namespace {

constexpr auto MODEL = "sherpa-onnx-supertonic-3-tts-int8-2026-05-11";
constexpr int THREADS = 2;
constexpr int VOICE = 6;    //!< The most intelligible of ten for Whisper large-v3, spells letters right.

}    // namespace

class SpeechSynthesizer::PrivateData {
public:
    sherpa_onnx::cxx::OfflineTts tts;
};

std::expected<std::unique_ptr<SpeechSynthesizer>, std::string> SpeechSynthesizer::create(
        const std::filesystem::path &models) {
    const auto directory = models / MODEL;
    sherpa_onnx::cxx::OfflineTtsConfig config;
    auto &supertonic = config.model.supertonic;
    supertonic.duration_predictor = (directory / "duration_predictor.int8.onnx").string();
    supertonic.text_encoder = (directory / "text_encoder.int8.onnx").string();
    supertonic.vector_estimator = (directory / "vector_estimator.int8.onnx").string();
    supertonic.vocoder = (directory / "vocoder.int8.onnx").string();
    supertonic.tts_json = (directory / "tts.json").string();
    supertonic.unicode_indexer = (directory / "unicode_indexer.bin").string();
    supertonic.voice_style = (directory / "voice.bin").string();
    config.model.num_threads = THREADS;
    auto tts = sherpa_onnx::cxx::OfflineTts::Create(config);
    if (tts.Get() == nullptr) {
        return std::unexpected("[SpeechSynthesizer]: cannot load " + directory.string());
    }
    return std::unique_ptr<SpeechSynthesizer>(
            new SpeechSynthesizer(std::make_unique<PrivateData>(PrivateData {std::move(tts)})));
}

SpeechSynthesizer::SpeechSynthesizer(std::unique_ptr<PrivateData> new_private_data)
    : private_data(std::move(new_private_data)) {
}

SpeechSynthesizer::~SpeechSynthesizer() = default;

int SpeechSynthesizer::sampleRate() const {
    return private_data->tts.SampleRate();
}

void SpeechSynthesizer::speak(const std::string &text, const Language language, const Sink &sink) const {
    sherpa_onnx::cxx::GenerationConfig config;
    config.sid = VOICE;
    config.extra = {{"lang", std::string(languageCode(language))}};
    const auto callback = [](const float *samples, const int32_t count, float, void *context) -> int32_t {
        (*static_cast<const Sink *>(context))({samples, static_cast<std::size_t>(count)});
        return 1;
    };
    (void)private_data->tts.Generate(spellOut(text, language), config, callback, const_cast<Sink *>(&sink));
}

}    // namespace chatty
