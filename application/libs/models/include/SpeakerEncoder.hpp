#ifndef CHATTY_SPEAKER_ENCODER_HPP
#define CHATTY_SPEAKER_ENCODER_HPP

#include <expected>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace chatty {

//! CAM++: a voice as a vector; vectors of the same person point in the same direction.
class SpeakerEncoder {
public:
    [[nodiscard]] static std::expected<std::unique_ptr<SpeakerEncoder>, std::string> create(
            const std::filesystem::path &models);
    ~SpeakerEncoder();

    //! @return A vector of unit length; empty if there is too little sound.
    [[nodiscard]] std::vector<float> encode(std::span<const float> samples) const;

private:
    class PrivateData;
    explicit SpeakerEncoder(std::unique_ptr<PrivateData> new_private_data);

    std::unique_ptr<PrivateData> private_data;
};

}    // namespace chatty

#endif    // CHATTY_SPEAKER_ENCODER_HPP
