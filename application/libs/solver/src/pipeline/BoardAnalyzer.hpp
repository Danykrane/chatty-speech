#ifndef CHATTY_PIPELINE_BOARD_ANALYZER_HPP
#define CHATTY_PIPELINE_BOARD_ANALYZER_HPP

#include <array>
#include <span>

#include "FrontEnd.hpp"
#include "pipeline/Spectrum.hpp"
#include "pipeline/Stft.hpp"

namespace chatty::pipeline {

//! Splits interleaved board audio into channels and moves them to the frequency domain.
class BoardAnalyzer {
public:
    [[nodiscard]] Frame process(const std::span<const float, HOP * BOARD_CHANNELS> board) {
        Frame frame;
        for (std::size_t mic = 0; mic < MICS; ++mic) {
            const Spectrum spectrum = analyze(board, FIRST_MIC + mic);
            for (std::size_t bin = 0; bin < BINS; ++bin) {
                frame.mics[bin][mic] = spectrum[bin];
            }
        }
        frame.reference = analyze(board, REFERENCE);
        return frame;
    }

private:
    static constexpr std::size_t FIRST_MIC = 1;
    static constexpr std::size_t REFERENCE = 5;

    Spectrum analyze(const std::span<const float, HOP * BOARD_CHANNELS> board, const std::size_t channel) {
        std::array<float, HOP> samples;
        for (std::size_t i = 0; i < HOP; ++i) {
            samples[i] = board[i * BOARD_CHANNELS + channel];
        }
        return analyzers[channel].process(samples);
    }

    std::array<Analyzer, BOARD_CHANNELS> analyzers;
};

}    // namespace chatty::pipeline

#endif    // CHATTY_PIPELINE_BOARD_ANALYZER_HPP
