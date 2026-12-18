#include "pipeline/Stft.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace chatty::pipeline {

namespace {

using Buffer = std::array<Complex, WINDOW>;

//! Square root of the periodic Hann window: applied twice (analysis and synthesis) it sums to 2 at 75 % overlap.
const std::array<double, WINDOW> SQRT_HANN = [] {
    std::array<double, WINDOW> window {};
    for (std::size_t i = 0; i < WINDOW; ++i) {
        window[i] = std::sin(std::numbers::pi * static_cast<double>(i) / WINDOW);
    }
    return window;
}();

const std::array<Complex, WINDOW / 2> TWIDDLES = [] {
    std::array<Complex, WINDOW / 2> twiddles {};
    for (std::size_t i = 0; i < twiddles.size(); ++i) {
        twiddles[i] = std::polar(1.0, -2.0 * std::numbers::pi * static_cast<double>(i) / WINDOW);
    }
    return twiddles;
}();

//! In-place iterative radix-2 FFT; WINDOW is a power of two.
void fft(Buffer &data) {
    for (std::size_t i = 1, j = 0; i < WINDOW; ++i) {
        std::size_t bit = WINDOW / 2;
        for (; (j & bit) != 0; bit /= 2) {
            j ^= bit;
        }
        j ^= bit;
        if (i < j) {
            std::swap(data[i], data[j]);
        }
    }
    for (std::size_t half = 1; half < WINDOW; half *= 2) {
        const std::size_t stride = WINDOW / (2 * half);
        for (std::size_t start = 0; start < WINDOW; start += 2 * half) {
            for (std::size_t k = 0; k < half; ++k) {
                const Complex odd = data[start + k + half] * TWIDDLES[k * stride];
                data[start + k + half] = data[start + k] - odd;
                data[start + k] += odd;
            }
        }
    }
}

}    // namespace

Spectrum Analyzer::process(const std::span<const float, HOP> samples) {
    std::ranges::copy(history.begin() + HOP, history.end(), history.begin());
    std::ranges::copy(samples, history.end() - HOP);

    Buffer buffer;
    for (std::size_t i = 0; i < WINDOW; ++i) {
        buffer[i] = history[i] * SQRT_HANN[i];
    }
    fft(buffer);

    Spectrum spectrum;
    std::copy_n(buffer.begin(), BINS, spectrum.begin());
    return spectrum;
}

std::array<float, HOP> Synthesizer::process(const Spectrum &spectrum) {
    // The inverse transform of a real signal is the forward transform of the conjugated spectrum.
    Buffer buffer;
    buffer[0] = spectrum[0].real();
    buffer[WINDOW / 2] = spectrum[WINDOW / 2].real();
    for (std::size_t i = 1; i < WINDOW / 2; ++i) {
        buffer[i] = std::conj(spectrum[i]);
        buffer[WINDOW - i] = spectrum[i];
    }
    fft(buffer);

    constexpr double SCALE = 1.0 / (2.0 * WINDOW);
    for (std::size_t i = 0; i < WINDOW; ++i) {
        tail[i] += buffer[i].real() * SQRT_HANN[i] * SCALE;
    }

    std::array<float, HOP> samples;
    std::ranges::transform(tail.begin(), tail.begin() + HOP, samples.begin(), [](const double value) {
        return static_cast<float>(value);
    });
    std::ranges::copy(tail.begin() + HOP, tail.end(), tail.begin());
    std::fill(tail.end() - HOP, tail.end(), 0.0);
    return samples;
}

}    // namespace chatty::pipeline
