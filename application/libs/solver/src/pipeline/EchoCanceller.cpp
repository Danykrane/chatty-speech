#include "pipeline/EchoCanceller.hpp"

#include <algorithm>

namespace chatty::pipeline {

namespace {

constexpr double FORGETTING = 0.9995;
constexpr double POWER_SMOOTHING = 0.6;
constexpr double POWER_FLOOR = 1e-6;
constexpr double SILENT_REFERENCE = 1e-6;

}    // namespace

EchoCanceller::EchoCanceller(std::vector<Calibration::Bin> &new_state) : state(new_state) {
    error_power.fill(POWER_FLOOR);
}

void EchoCanceller::process(Frame &frame) {
    constexpr std::size_t TAPS = Calibration::TAPS;

    double reference_energy = 0.0;
    for (std::size_t bin = 0; bin < BINS; ++bin) {
        auto &taps = history[bin];
        std::shift_right(taps.begin(), taps.end(), 1);
        taps[0] = std::conj(frame.reference[bin]);
        for (const Complex tap : taps) {
            reference_energy += std::norm(tap);
        }
    }
    if (reference_energy < SILENT_REFERENCE) {
        return;
    }

    for (std::size_t bin = 0; bin < BINS; ++bin) {
        auto &[path, inverse, residual, noise] = state[bin];
        const auto &taps = history[bin];
        auto &mics = frame.mics[bin];

        double power = 0.0;
        for (std::size_t mic = 0; mic < MICS; ++mic) {
            for (std::size_t tap = 0; tap < TAPS; ++tap) {
                mics[mic] -= std::conj(taps[tap]) * path[tap][mic];
            }
            power += std::norm(mics[mic]) / MICS;
        }
        error_power[bin] = POWER_SMOOTHING * error_power[bin] + (1.0 - POWER_SMOOTHING) * power;

        // Forgetting without new knowledge, at frequencies where the robot is silent, inflates the matrix until the
        // filter diverges. So nothing is forgotten once the filter knows as little as at the very beginning.
        double uncertainty = 0.0;
        for (std::size_t tap = 0; tap < TAPS; ++tap) {
            uncertainty = std::max(uncertainty, inverse[tap][tap].real());
        }
        const double forgetting = uncertainty < Calibration::MAX_UNCERTAINTY ? FORGETTING : 1.0;

        Calibration::TapVector projected {};
        double denominator = forgetting * std::max(error_power[bin], POWER_FLOOR);
        for (std::size_t row = 0; row < TAPS; ++row) {
            for (std::size_t column = 0; column < TAPS; ++column) {
                projected[row] += inverse[row][column] * taps[column];
            }
            denominator += (std::conj(taps[row]) * projected[row]).real();
        }

        for (std::size_t row = 0; row < TAPS; ++row) {
            const Complex gain = projected[row] / denominator;
            for (std::size_t mic = 0; mic < MICS; ++mic) {
                path[row][mic] += gain * mics[mic];
            }
            // Only the upper triangle is computed: mirroring keeps the matrix Hermitian despite rounding.
            for (std::size_t column = row; column < TAPS; ++column) {
                inverse[row][column] = (inverse[row][column] - gain * std::conj(projected[column])) / forgetting;
                inverse[column][row] = std::conj(inverse[row][column]);
            }
            // The diagonal is real. Left alone, its rounding error grows exponentially because of forgetting, and the
            // filter diverges in several minutes.
            inverse[row][row] = inverse[row][row].real();
        }
    }
}

}    // namespace chatty::pipeline
