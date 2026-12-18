#ifndef CHATTY_AUDIO_FILE_HPP
#define CHATTY_AUDIO_FILE_HPP

#include <expected>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace chatty {

//! Reads a whole WAV or FLAC file as interleaved samples; fails unless the format is exactly as requested.
[[nodiscard]] std::expected<std::vector<float>, std::string> readAudio(const std::filesystem::path &path, int channels,
                                                                       int sample_rate);

//! Writes a mono 16-bit WAV file.
[[nodiscard]] std::expected<void, std::string> writeAudio(const std::filesystem::path &path,
                                                          std::span<const float> samples, int sample_rate);

}    // namespace chatty

#endif    // CHATTY_AUDIO_FILE_HPP
