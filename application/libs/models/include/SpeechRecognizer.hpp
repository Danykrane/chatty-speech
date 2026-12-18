#ifndef CHATTY_SPEECH_RECOGNIZER_HPP
#define CHATTY_SPEECH_RECOGNIZER_HPP

#include <expected>
#include <filesystem>
#include <memory>
#include <string>

#include "SpeechSession.hpp"

namespace chatty {

//! GigaAM v4 transducer: Russian and English in one model, with a preference for the robot's command words.
class SpeechRecognizer final : public IRecognizer {
public:
    [[nodiscard]] static std::expected<std::shared_ptr<SpeechRecognizer>, std::string> create(
            const std::filesystem::path &models);
    ~SpeechRecognizer() override;

    [[nodiscard]] std::string recognize(std::span<const float> samples) override;

private:
    class PrivateData;
    explicit SpeechRecognizer(std::unique_ptr<PrivateData> new_private_data);

    std::unique_ptr<PrivateData> private_data;
};

}    // namespace chatty

#endif    // CHATTY_SPEECH_RECOGNIZER_HPP
