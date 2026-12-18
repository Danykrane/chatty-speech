#ifndef CHATTY_FRONT_END_HPP
#define CHATTY_FRONT_END_HPP

#include <array>
#include <memory>
#include <span>

#include "Calibration.hpp"
#include "Scene.hpp"
#include "pipeline/Spectrum.hpp"

namespace chatty {

inline constexpr int SAMPLE_RATE = 16000;
inline constexpr std::size_t BOARD_CHANNELS = 6;    //!< 0 - board output, 1-4 - raw microphones, 5 - loudspeaker.

/*!
 * @brief Turns the six channels of the board into one channel with the person's voice.
 */
class IFrontEnd {
public:
    static constexpr std::size_t BLOCK = pipeline::HOP;

    struct Output {
        std::array<float, BLOCK> samples {};
        Scene scene;
    };

    virtual ~IFrontEnd() = default;

    //! @param board BLOCK interleaved frames of BOARD_CHANNELS samples.
    [[nodiscard]] virtual Output process(std::span<const float, BLOCK * BOARD_CHANNELS> board) = 0;

    //! How far the output lags behind the microphones, seconds.
    [[nodiscard]] virtual double delay() const = 0;
};

//! Microphones and reference -> STFT -> EchoCanceller -> Beamformer -> inverse STFT.
class FrontEnd final : public IFrontEnd {
public:
    explicit FrontEnd(Calibration new_calibration);
    ~FrontEnd() override;

    [[nodiscard]] Output process(std::span<const float, BLOCK * BOARD_CHANNELS> board) override;
    [[nodiscard]] double delay() const override;

private:
    class PrivateData;
    std::unique_ptr<PrivateData> private_data;
};

//! What the robot recognizes today: channel 0, processed by the board itself. The same scene, only the sound differs.
class BoardFrontEnd final : public IFrontEnd {
public:
    explicit BoardFrontEnd(Calibration calibration);

    [[nodiscard]] Output process(std::span<const float, BLOCK * BOARD_CHANNELS> board) override;
    [[nodiscard]] double delay() const override;

private:
    FrontEnd front_end;
};

}    // namespace chatty

#endif    // CHATTY_FRONT_END_HPP
