#include "pipeline/Beamformer.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <numeric>
#include <utility>

namespace chatty::pipeline {

namespace {

constexpr double SAMPLE_RATE = 16000.0;
constexpr double SPEED_OF_SOUND = 343.0;
constexpr double ARRAY_RADIUS = 0.032;
constexpr double DECAY = 0.75;
constexpr std::size_t SMOOTHING_HALF_WIDTH = 4;    //!< Distortion spreads the echo to neighbouring bins.
constexpr double SENSOR_NOISE = 0.1;    //!< Share of noise independent between microphones; keeps the beam robust.
constexpr double FRONT_SECTOR = 40.0 * std::numbers::pi / 180.0;    //!< People address the robot from the front.
constexpr int SECTOR_STEPS = 8;
constexpr int POWER_ITERATIONS = 4;
constexpr double ACTIVE_REFERENCE = 1e-2;
constexpr float EXCESS_STEP = 1.0007F;     //!< 0.4 dB per second of robot speech.
constexpr float MAX_EXCESS = 100.0F;
constexpr double FIRST_BAND_BIN = 3.0;     //!< 94 Hz.
constexpr double LAST_BAND_BIN = 230.0;    //!< 7.2 kHz.

//! Microphones stand on a circle at 45, 135, 225 and 315 degrees, zero is where the robot looks.
double microphoneAngle(const std::size_t mic) {
    return std::numbers::pi * (0.25 + 0.5 * static_cast<double>(mic));
}

double waveNumber(const std::size_t bin) {
    return 2.0 * std::numbers::pi * static_cast<double>(bin) * SAMPLE_RATE / WINDOW / SPEED_OF_SOUND;
}

//! Covariance of a talker somewhere in the front sector.
const std::array<MicMatrix, BINS> TALKER = [] {
    std::array<MicMatrix, BINS> talker {};
    for (std::size_t bin = 0; bin < BINS; ++bin) {
        for (int step = -SECTOR_STEPS; step <= SECTOR_STEPS; ++step) {
            const double azimuth = FRONT_SECTOR * step / SECTOR_STEPS;
            MicVector arrival;
            for (std::size_t mic = 0; mic < MICS; ++mic) {
                arrival[mic] =
                        std::polar(1.0, waveNumber(bin) * ARRAY_RADIUS * std::cos(azimuth - microphoneAngle(mic)));
            }
            for (std::size_t a = 0; a < MICS; ++a) {
                for (std::size_t b = 0; b < MICS; ++b) {
                    talker[bin][a][b] += arrival[a] * std::conj(arrival[b]) / (2.0 * SECTOR_STEPS + 1.0);
                }
            }
        }
    }
    return talker;
}();

//! Covariance of unit noise that comes from everywhere: the room, the crowd, the fans.
const std::array<MicMatrix, BINS> SURROUNDINGS = [] {
    std::array<MicMatrix, BINS> surroundings {};
    for (std::size_t bin = 0; bin < BINS; ++bin) {
        for (std::size_t a = 0; a < MICS; ++a) {
            for (std::size_t b = 0; b < MICS; ++b) {
                const double distance =
                        2.0 * ARRAY_RADIUS * std::abs(std::sin((microphoneAngle(a) - microphoneAngle(b)) / 2.0));
                const double phase = waveNumber(bin) * distance;
                surroundings[bin][a][b] = phase > 0.0 ? std::sin(phase) / phase : 1.0;
            }
            surroundings[bin][a][a] += SENSOR_NOISE;
        }
    }
    return surroundings;
}();

//! Logarithmic bands; Scene::BANDS marks bins outside of them.
const std::array<std::size_t, BINS> BAND_OF_BIN = [] {
    std::array<std::size_t, BINS> bands {};
    for (std::size_t bin = 0; bin < BINS; ++bin) {
        const double position = std::log(std::max(1.0, static_cast<double>(bin)) / FIRST_BAND_BIN) /
                                std::log(LAST_BAND_BIN / FIRST_BAND_BIN);
        bands[bin] =
                position < 0.0 || position >= 1.0 ? Scene::BANDS : static_cast<std::size_t>(position * Scene::BANDS);
    }
    return bands;
}();

MicVector multiply(const MicMatrix &matrix, const MicVector &vector) {
    MicVector result {};
    for (std::size_t row = 0; row < MICS; ++row) {
        for (std::size_t column = 0; column < MICS; ++column) {
            result[row] += matrix[row][column] * vector[column];
        }
    }
    return result;
}

//! In-place Cholesky factorisation of a Hermitian positive definite matrix (lower triangle).
void factorize(MicMatrix &matrix) {
    for (std::size_t column = 0; column < MICS; ++column) {
        for (std::size_t row = column; row < MICS; ++row) {
            Complex sum = matrix[row][column];
            for (std::size_t k = 0; k < column; ++k) {
                sum -= matrix[row][k] * std::conj(matrix[column][k]);
            }
            matrix[row][column] = row == column ? std::sqrt(sum.real()) : sum / matrix[column][column].real();
        }
    }
}

MicVector solve(const MicMatrix &factor, MicVector vector) {
    for (std::size_t row = 0; row < MICS; ++row) {
        for (std::size_t k = 0; k < row; ++k) {
            vector[row] -= factor[row][k] * vector[k];
        }
        vector[row] /= factor[row][row].real();
    }
    for (std::size_t row = MICS; row-- > 0;) {
        for (std::size_t k = row + 1; k < MICS; ++k) {
            vector[row] -= std::conj(factor[k][row]) * vector[k];
        }
        vector[row] /= factor[row][row].real();
    }
    return vector;
}

Complex dot(const MicVector &a, const MicVector &b) {
    Complex sum {};
    for (std::size_t mic = 0; mic < MICS; ++mic) {
        sum += std::conj(a[mic]) * b[mic];
    }
    return sum;
}

}    // namespace

const std::array<double, BINS> &ReferencePower::process(const Spectrum &reference) {
    for (std::size_t bin = 0; bin < BINS; ++bin) {
        const double power = std::norm(reference[bin]);
        envelope[bin] = std::max(power, DECAY * envelope[bin] + (1.0 - DECAY) * power);
    }
    for (std::size_t bin = 0; bin < BINS; ++bin) {
        const std::size_t first = bin > SMOOTHING_HALF_WIDTH ? bin - SMOOTHING_HALF_WIDTH : 0;
        const std::size_t last = std::min(bin + SMOOTHING_HALF_WIDTH, BINS - 1);
        double sum = 0.0;
        for (std::size_t i = first; i <= last; ++i) {
            sum += envelope[i];
        }
        smoothed[bin] = sum / (2 * SMOOTHING_HALF_WIDTH + 1);
    }
    return smoothed;
}

Beamformer::Beamformer(const std::vector<Calibration::Bin> &new_state) : state(new_state) {
    echo_excess.fill(1.0F);
}

/*!
 * The robot may be louder or stand in another place than during calibration, then more echo is left than expected.
 * While it speaks the beam mostly hears that echo, so the expectation slowly follows the median of what is heard; a
 * person talking over the robot for some seconds does not shift it.
 */
void Beamformer::adjustEcho(Scene &scene) {
    for (std::size_t band = 0; band < Scene::BANDS; ++band) {
        float &excess = echo_excess[band];
        const bool is_louder = scene.signal[band] > excess * scene.noise[band];
        excess = std::clamp(is_louder ? excess * EXCESS_STEP : excess / EXCESS_STEP, 1.0F, MAX_EXCESS);
        scene.noise[band] *= excess;
    }
}

Beam Beamformer::process(const Frame &frame) {
    const auto &power = reference_power.process(frame.reference);

    Beam beam;
    for (std::size_t bin = 0; bin < BINS; ++bin) {
        const auto &[path, inverse, residual, floor] = state[bin];

        MicMatrix noise;
        for (std::size_t row = 0; row < MICS; ++row) {
            for (std::size_t column = 0; column < MICS; ++column) {
                noise[row][column] = power[bin] * residual[row][column] + floor * SURROUNDINGS[bin][row][column];
            }
        }
        MicMatrix factor = noise;
        factorize(factor);

        // Principal generalized eigenvector of (talker, noise): the weights with the best signal-to-noise ratio.
        MicVector weights;
        weights.fill(1.0);
        for (int i = 0; i < POWER_ITERATIONS; ++i) {
            weights = solve(factor, multiply(TALKER[bin], weights));
            const double norm = std::sqrt(dot(weights, weights).real());
            for (Complex &weight : weights) {
                weight /= norm;
            }
        }

        // Unit gain for the talker and zero phase relative to the array centre.
        Complex centre {};
        for (const Complex weight : weights) {
            centre += weight;
        }
        const double gain = std::sqrt(dot(weights, multiply(TALKER[bin], weights)).real());
        const Complex scale = std::polar(1.0 / gain, std::arg(centre));
        beam.signal[bin] = dot(weights, frame.mics[bin]) * scale;

        if (const std::size_t band = BAND_OF_BIN[bin]; band < Scene::BANDS) {
            beam.scene.signal[band] += static_cast<float>(std::norm(beam.signal[bin]));
            beam.scene.noise[band] += static_cast<float>(dot(weights, multiply(noise, weights)).real() / (gain * gain));
            beam.scene.total[band] += static_cast<float>(dot(frame.mics[bin], frame.mics[bin]).real() / MICS);
        }
    }
    if (std::accumulate(power.begin(), power.end(), 0.0) > ACTIVE_REFERENCE) {
        adjustEcho(beam.scene);
    }
    return beam;
}

}    // namespace chatty::pipeline
