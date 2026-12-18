#include "AudioFile.hpp"

#include <format>
#include <sndfile.hh>

namespace chatty {

std::expected<std::vector<float>, std::string> readAudio(const std::filesystem::path &path, const int channels,
                                                         const int sample_rate) {
    SndfileHandle file(path.string());
    if (file.error() != SF_ERR_NO_ERROR) {
        return std::unexpected(std::format("[AudioFile]: {}: {}", path.string(), file.strError()));
    }
    if (file.channels() != channels || file.samplerate() != sample_rate) {
        return std::unexpected(std::format("[AudioFile]: {}: expected {} channels at {} Hz, got {} at {}",
                                           path.string(),
                                           channels,
                                           sample_rate,
                                           file.channels(),
                                           file.samplerate()));
    }
    std::vector<float> samples(static_cast<std::size_t>(file.frames() * channels));
    samples.resize(static_cast<std::size_t>(file.readf(samples.data(), file.frames()) * channels));
    return samples;
}

std::expected<void, std::string> writeAudio(const std::filesystem::path &path, const std::span<const float> samples,
                                            const int sample_rate) {
    SndfileHandle file(path.string(), SFM_WRITE, SF_FORMAT_WAV | SF_FORMAT_PCM_16, 1, sample_rate);
    const auto count = static_cast<sf_count_t>(samples.size());
    if (file.error() != SF_ERR_NO_ERROR || file.write(samples.data(), count) != count) {
        return std::unexpected(std::format("[AudioFile]: cannot write {}: {}", path.string(), file.strError()));
    }
    return {};
}

}    // namespace chatty
