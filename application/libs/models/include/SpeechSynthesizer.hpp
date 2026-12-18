#ifndef CHATTY_SPEECH_SYNTHESIZER_HPP
#define CHATTY_SPEECH_SYNTHESIZER_HPP

#include <expected>
#include <filesystem>
#include <functional>
#include <memory>
#include <span>
#include <string>

#include "Text.hpp"

namespace chatty {

//! Supertonic 3: the voice of the robot in Russian and English.
class SpeechSynthesizer {
public:
    //! Receives sound as soon as it is ready, piece by piece.
    using Sink = std::function<void(std::span<const float> samples)>;

    [[nodiscard]] static std::expected<std::unique_ptr<SpeechSynthesizer>, std::string> create(
            const std::filesystem::path &models);
    ~SpeechSynthesizer();

    [[nodiscard]] int sampleRate() const;
    void speak(const std::string &text, Language language, const Sink &sink) const;

private:
    class PrivateData;
    explicit SpeechSynthesizer(std::unique_ptr<PrivateData> new_private_data);

    std::unique_ptr<PrivateData> private_data;
};

}    // namespace chatty

#endif    // CHATTY_SPEECH_SYNTHESIZER_HPP
