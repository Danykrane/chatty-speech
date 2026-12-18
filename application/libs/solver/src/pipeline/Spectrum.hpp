#ifndef CHATTY_PIPELINE_SPECTRUM_HPP
#define CHATTY_PIPELINE_SPECTRUM_HPP

#include <array>
#include <complex>
#include <cstddef>

namespace chatty::pipeline {

inline constexpr std::size_t MICS = 4;        //!< Raw microphones, board channels 1-4.
inline constexpr std::size_t WINDOW = 512;    //!< 32 ms at 16 kHz: the algorithmic delay of the front-end.
inline constexpr std::size_t HOP = 128;       //!< 8 ms.
inline constexpr std::size_t BINS = WINDOW / 2 + 1;

using Complex = std::complex<double>;
using Spectrum = std::array<Complex, BINS>;
using MicVector = std::array<Complex, MICS>;
using MicMatrix = std::array<MicVector, MICS>;

//! One STFT frame of everything the board records.
struct Frame {
    std::array<MicVector, BINS> mics {};
    Spectrum reference {};
};

}    // namespace chatty::pipeline

#endif    // CHATTY_PIPELINE_SPECTRUM_HPP
