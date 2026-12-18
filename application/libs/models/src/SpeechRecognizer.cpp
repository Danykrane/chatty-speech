#include "SpeechRecognizer.hpp"

#include <sherpa-onnx/c-api/cxx-api.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <numeric>
#include <vector>

namespace chatty {

namespace {

constexpr auto MODEL = "sherpa-onnx-nemo-transducer-punct-giga-am-v4-ru-en-2026-11-28";
//! Short answers the model tends to miss and how much to favour each, tuned on data/dev: more means fewer missed
//! commands and more false ones.
constexpr auto COMMANDS = "стоп :2.5/Стоп :2.5/stop :3/Stop :3/стой :1/Стой :1/хватит :1/Хватит :1/Yes :1.5/No :1.5";
constexpr std::size_t MAX_COMMAND = 2 * SAMPLE_RATE;
constexpr int THREADS = 2;
constexpr double TARGET_RMS = 0.07;
constexpr std::size_t PADDING = SAMPLE_RATE / 5;

//! sherpa-onnx wants a vocabulary with scores to split hotwords into tokens; the model ships only a list of tokens.
std::expected<std::filesystem::path, std::string> writeVocabulary(const std::filesystem::path &tokens) {
    const auto path = std::filesystem::temp_directory_path() / "chatty_bpe.vocab";
    std::ifstream input(tokens);
    std::ofstream output(path);
    std::string token;
    int id = 0;
    while (input >> token >> id) {
        if (token != "<blk>") {
            output << token << '\t' << -id << '\n';
        }
    }
    if (id == 0 || !output.flush()) {
        return std::unexpected("[SpeechRecognizer]: cannot prepare the vocabulary from " + tokens.string());
    }
    return path;
}

}    // namespace

/*!
 * @details The beam search knows about commands but is five times slower than the greedy one. A command is short, so
 *          only short phrases get the beam search, and long ones do not make the person wait.
 */
class SpeechRecognizer::PrivateData {
public:
    sherpa_onnx::cxx::OfflineRecognizer commands;
    sherpa_onnx::cxx::OfflineRecognizer phrases;
};

std::expected<std::shared_ptr<SpeechRecognizer>, std::string> SpeechRecognizer::create(
        const std::filesystem::path &models) {
    const auto directory = models / MODEL;
    const auto vocabulary = writeVocabulary(directory / "tokens.txt");
    if (!vocabulary) {
        return std::unexpected(vocabulary.error());
    }

    sherpa_onnx::cxx::OfflineRecognizerConfig config;
    config.model_config.transducer.encoder = (directory / "encoder.int8.onnx").string();
    config.model_config.transducer.decoder = (directory / "decoder.onnx").string();
    config.model_config.transducer.joiner = (directory / "joiner.onnx").string();
    config.model_config.tokens = (directory / "tokens.txt").string();
    config.model_config.model_type = "nemo_transducer";
    config.model_config.modeling_unit = "bpe";
    config.model_config.bpe_vocab = vocabulary->string();
    config.model_config.num_threads = THREADS;
    config.decoding_method = "greedy_search";
    auto phrases = sherpa_onnx::cxx::OfflineRecognizer::Create(config);
    config.decoding_method = "modified_beam_search";
    auto commands = sherpa_onnx::cxx::OfflineRecognizer::Create(config);
    if (phrases.Get() == nullptr || commands.Get() == nullptr) {
        return std::unexpected("[SpeechRecognizer]: cannot load " + directory.string());
    }
    return std::shared_ptr<SpeechRecognizer>(
            new SpeechRecognizer(std::make_unique<PrivateData>(PrivateData {std::move(commands), std::move(phrases)})));
}

SpeechRecognizer::SpeechRecognizer(std::unique_ptr<PrivateData> new_private_data)
    : private_data(std::move(new_private_data)) {
}

SpeechRecognizer::~SpeechRecognizer() = default;

std::string SpeechRecognizer::recognize(const std::span<const float> samples) {
    const double energy = std::inner_product(samples.begin(), samples.end(), samples.begin(), 1e-9);
    const double gain = TARGET_RMS / std::sqrt(energy / static_cast<double>(samples.size()));
    std::vector<float> padded(samples.size() + 2 * PADDING);
    std::ranges::transform(samples, padded.begin() + PADDING, [gain](const float sample) {
        return static_cast<float>(std::clamp(sample * gain, -1.0, 1.0));
    });

    const bool is_command = samples.size() <= MAX_COMMAND;
    const auto &recognizer = is_command ? private_data->commands : private_data->phrases;
    const auto stream = is_command ? recognizer.CreateStream(COMMANDS) : recognizer.CreateStream();
    stream.AcceptWaveform(SAMPLE_RATE, padded.data(), static_cast<int32_t>(padded.size()));
    recognizer.Decode(&stream);
    return recognizer.GetResult(&stream).text;
}

}    // namespace chatty
