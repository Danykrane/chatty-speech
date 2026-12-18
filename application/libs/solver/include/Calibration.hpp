#ifndef CHATTY_CALIBRATION_HPP
#define CHATTY_CALIBRATION_HPP

#include <array>
#include <expected>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

#include "pipeline/Spectrum.hpp"

namespace chatty {

/*!
 * @brief What the front-end knows about one particular robot before it hears the first sound.
 * @details Measured once per device from recordings without people. Robot phrases are short, so a canceller that
 *          starts from zero would let the beginning of every phrase through; here it starts already converged.
 */
struct Calibration {
    static constexpr std::size_t TAPS = 8;              //!< Echo path length in hops: 64 ms.
    static constexpr double MAX_UNCERTAINTY = 100.0;    //!< Diagonal of inverse_correlation when nothing is known.

    using TapVector = std::array<pipeline::Complex, TAPS>;

    struct Bin {
        std::array<pipeline::MicVector, TAPS> echo_path {};    //!< Loudspeaker -> microphones.
        std::array<TapVector, TAPS> inverse_correlation {};    //!< RLS state matching echo_path.
        pipeline::MicMatrix residual {};    //!< Covariance of uncancelled echo per unit of reference power.
        double noise = 0.0;                 //!< Power of the silent room in one microphone.
    };

    std::vector<Bin> bins = std::vector<Bin>(pipeline::BINS);

    [[nodiscard]] std::expected<void, std::string> save(const std::filesystem::path &path) const;
    [[nodiscard]] static std::expected<Calibration, std::string> load(const std::filesystem::path &path);
};

//! Learns a calibration from 6-channel interleaved recordings: the robot speaking, and the silent room.
[[nodiscard]] Calibration calibrate(std::span<const std::vector<float>> robot_phrases, std::span<const float> silence);

}    // namespace chatty

#endif    // CHATTY_CALIBRATION_HPP
