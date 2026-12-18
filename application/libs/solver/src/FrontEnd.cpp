#include "FrontEnd.hpp"

#include <utility>

#include "pipeline/Beamformer.hpp"
#include "pipeline/BoardAnalyzer.hpp"
#include "pipeline/EchoCanceller.hpp"
#include "pipeline/Stft.hpp"

namespace chatty {

class FrontEnd::PrivateData {
public:
    explicit PrivateData(Calibration new_calibration) : calibration(std::move(new_calibration)) {}

    Calibration calibration;
    pipeline::BoardAnalyzer analyzer;
    pipeline::EchoCanceller echo_canceller {calibration.bins};
    pipeline::Beamformer beamformer {calibration.bins};
    pipeline::Synthesizer synthesizer;
};

FrontEnd::FrontEnd(Calibration new_calibration)
    : private_data(std::make_unique<PrivateData>(std::move(new_calibration))) {
}

FrontEnd::~FrontEnd() = default;

IFrontEnd::Output FrontEnd::process(const std::span<const float, BLOCK * BOARD_CHANNELS> board) {
    pipeline::Frame frame = private_data->analyzer.process(board);
    private_data->echo_canceller.process(frame);
    const pipeline::Beam beam = private_data->beamformer.process(frame);
    return {.samples = private_data->synthesizer.process(beam.signal), .scene = beam.scene};
}

double FrontEnd::delay() const {
    return static_cast<double>(pipeline::WINDOW - pipeline::HOP) / SAMPLE_RATE;
}

BoardFrontEnd::BoardFrontEnd(Calibration calibration) : front_end(std::move(calibration)) {
}

IFrontEnd::Output BoardFrontEnd::process(const std::span<const float, BLOCK * BOARD_CHANNELS> board) {
    Output output = front_end.process(board);
    for (std::size_t i = 0; i < BLOCK; ++i) {
        output.samples[i] = board[i * BOARD_CHANNELS];
    }
    return output;
}

double BoardFrontEnd::delay() const {
    return front_end.delay();
}

}    // namespace chatty
