#ifndef CHATTY_PIPELINE_STFT_HPP
#define CHATTY_PIPELINE_STFT_HPP

#include <array>
#include <span>

#include "pipeline/Spectrum.hpp"

namespace chatty::pipeline {

//! Streaming analysis of one channel: HOP new samples in, one spectrum out.
class Analyzer {
public:
    [[nodiscard]] Spectrum process(std::span<const float, HOP> samples);

private:
    std::array<float, WINDOW> history {};
};

//! Streaming overlap-add synthesis, the inverse of Analyzer with a delay of WINDOW - HOP samples.
class Synthesizer {
public:
    [[nodiscard]] std::array<float, HOP> process(const Spectrum &spectrum);

private:
    std::array<double, WINDOW> tail {};
};

}    // namespace chatty::pipeline

#endif    // CHATTY_PIPELINE_STFT_HPP
