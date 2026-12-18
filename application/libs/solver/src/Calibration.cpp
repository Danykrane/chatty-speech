#include "Calibration.hpp"

#include <array>
#include <fstream>
#include <type_traits>

#include "FrontEnd.hpp"
#include "pipeline/Beamformer.hpp"
#include "pipeline/BoardAnalyzer.hpp"
#include "pipeline/EchoCanceller.hpp"

namespace chatty {

namespace {

constexpr std::array<char, 8> FILE_SIGNATURE {'C', 'H', 'A', 'T', 'C', 'A', 'L', '2'};
constexpr double ACTIVE_REFERENCE = 1e-2;

static_assert(std::is_trivially_copyable_v<Calibration::Bin>, "bins are stored as raw memory");

template <typename Callback>
void forEachFrame(const std::span<const float> board, Callback &&callback) {
    constexpr std::size_t BLOCK = pipeline::HOP * BOARD_CHANNELS;
    pipeline::BoardAnalyzer analyzer;
    for (std::size_t offset = 0; offset + BLOCK <= board.size(); offset += BLOCK) {
        callback(analyzer.process(board.subspan(offset).first<BLOCK>()));
    }
}

void accumulate(pipeline::MicMatrix &matrix, const pipeline::MicVector &mics) {
    for (std::size_t row = 0; row < pipeline::MICS; ++row) {
        for (std::size_t column = 0; column < pipeline::MICS; ++column) {
            matrix[row][column] += mics[row] * std::conj(mics[column]);
        }
    }
}

void scale(pipeline::MicMatrix &matrix, const double factor) {
    for (auto &row : matrix) {
        for (pipeline::Complex &value : row) {
            value *= factor;
        }
    }
}

}    // namespace

std::expected<void, std::string> Calibration::save(const std::filesystem::path &path) const {
    std::ofstream file(path, std::ios::binary);
    file.write(FILE_SIGNATURE.data(), FILE_SIGNATURE.size());
    file.write(reinterpret_cast<const char *>(bins.data()), static_cast<std::streamsize>(bins.size() * sizeof(Bin)));
    if (!file.flush()) {
        return std::unexpected("[Calibration]: cannot write " + path.string());
    }
    return {};
}

std::expected<Calibration, std::string> Calibration::load(const std::filesystem::path &path) {
    std::ifstream file(path, std::ios::binary);
    std::array<char, FILE_SIGNATURE.size()> signature {};
    file.read(signature.data(), signature.size());
    Calibration calibration;
    file.read(reinterpret_cast<char *>(calibration.bins.data()),
              static_cast<std::streamsize>(calibration.bins.size() * sizeof(Bin)));
    if (!file || signature != FILE_SIGNATURE) {
        return std::unexpected("[Calibration]: not a calibration file: " + path.string());
    }
    return calibration;
}

Calibration calibrate(const std::span<const std::vector<float>> robot_phrases, const std::span<const float> silence) {
    Calibration calibration;
    for (auto &bin : calibration.bins) {
        for (std::size_t tap = 0; tap < Calibration::TAPS; ++tap) {
            bin.inverse_correlation[tap][tap] = Calibration::MAX_UNCERTAINTY;
        }
    }

    // First pass: let the echo path converge over every volume.
    for (const auto &phrases : robot_phrases) {
        pipeline::EchoCanceller canceller(calibration.bins);
        forEachFrame(phrases, [&](pipeline::Frame frame) { canceller.process(frame); });
    }

    // Second pass: what the converged canceller still leaves, relative to the loudspeaker power. Every volume weighs
    // the same, although loud recordings carry far more energy.
    for (const auto &phrases : robot_phrases) {
        auto path = calibration.bins;
        pipeline::EchoCanceller canceller(path);
        pipeline::ReferencePower reference_power;
        std::array<double, pipeline::BINS> total_power {};
        std::vector<pipeline::MicMatrix> residual(pipeline::BINS);

        forEachFrame(phrases, [&](pipeline::Frame frame) {
            canceller.process(frame);
            const auto &power = reference_power.process(frame.reference);
            double energy = 0.0;
            for (const double value : power) {
                energy += value;
            }
            if (energy < ACTIVE_REFERENCE) {
                return;
            }
            for (std::size_t bin = 0; bin < pipeline::BINS; ++bin) {
                accumulate(residual[bin], frame.mics[bin]);
                total_power[bin] += power[bin];
            }
        });

        for (std::size_t bin = 0; bin < pipeline::BINS; ++bin) {
            scale(residual[bin], 1.0 / (total_power[bin] * static_cast<double>(robot_phrases.size())));
            for (std::size_t row = 0; row < pipeline::MICS; ++row) {
                for (std::size_t column = 0; column < pipeline::MICS; ++column) {
                    calibration.bins[bin].residual[row][column] += residual[bin][row][column];
                }
            }
        }
    }

    std::size_t frames = 0;
    forEachFrame(silence, [&](const pipeline::Frame &frame) {
        ++frames;
        for (std::size_t bin = 0; bin < pipeline::BINS; ++bin) {
            for (const pipeline::Complex mic : frame.mics[bin]) {
                calibration.bins[bin].noise += std::norm(mic) / pipeline::MICS;
            }
        }
    });
    for (auto &bin : calibration.bins) {
        bin.noise /= static_cast<double>(frames);
    }
    return calibration;
}

}    // namespace chatty
