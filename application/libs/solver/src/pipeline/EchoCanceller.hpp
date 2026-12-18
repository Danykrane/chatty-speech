#ifndef CHATTY_PIPELINE_ECHO_CANCELLER_HPP
#define CHATTY_PIPELINE_ECHO_CANCELLER_HPP

#include <array>
#include <vector>

#include "Calibration.hpp"
#include "pipeline/Spectrum.hpp"

namespace chatty::pipeline {

/*!
 * @brief Subtracts the robot's own voice from every microphone using the loudspeaker reference.
 * @details Independent RLS per frequency bin; the gain vector depends on the reference only, so four microphones
 *          cost barely more than one. The error power in the gain denominator slows adaptation down while a person
 *          talks over the robot, which makes a separate double-talk detector unnecessary.
 */
class EchoCanceller {
public:
    explicit EchoCanceller(std::vector<Calibration::Bin> &new_state);

    void process(Frame &frame);

private:
    std::vector<Calibration::Bin> &state;
    std::array<Calibration::TapVector, BINS> history {};
    std::array<double, BINS> error_power;
};

}    // namespace chatty::pipeline

#endif    // CHATTY_PIPELINE_ECHO_CANCELLER_HPP
