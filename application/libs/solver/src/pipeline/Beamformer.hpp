#ifndef CHATTY_PIPELINE_BEAMFORMER_HPP
#define CHATTY_PIPELINE_BEAMFORMER_HPP

#include <array>
#include <vector>

#include "Calibration.hpp"
#include "Scene.hpp"
#include "pipeline/Spectrum.hpp"

namespace chatty::pipeline {

//! Follows the reference power with the decay of the room, i.e. how much uncancelled echo to expect right now.
class ReferencePower {
public:
    [[nodiscard]] const std::array<double, BINS> &process(const Spectrum &reference);

private:
    std::array<double, BINS> envelope {};
    std::array<double, BINS> smoothed {};
};

struct Beam {
    Spectrum signal {};
    Scene scene;
};

/*!
 * @brief Maximum-SNR beamformer: mixes four microphones so that the echo left after cancellation drops out.
 * @details The residual comes from one place (the loudspeaker in the robot's body), people who address the robot stand
 *          in front of it, the crowd is everywhere. The noise model is the calibration scaled by the reference; nothing
 *          is estimated from the live signal, hence the person can never be mistaken for noise and suppressed.
 */
class Beamformer {
public:
    explicit Beamformer(const std::vector<Calibration::Bin> &new_state);

    [[nodiscard]] Beam process(const Frame &frame);

private:
    void adjustEcho(Scene &scene);

    const std::vector<Calibration::Bin> &state;
    ReferencePower reference_power;
    Scene::Bands echo_excess;    //!< How many times the echo is stronger than calibrated.
};

}    // namespace chatty::pipeline

#endif    // CHATTY_PIPELINE_BEAMFORMER_HPP
