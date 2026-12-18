#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cmath>
#include <complex>
#include <filesystem>
#include <numbers>
#include <numeric>
#include <random>
#include <vector>

#include "Calibration.hpp"
#include "FrontEnd.hpp"
#include "pipeline/EchoCanceller.hpp"
#include "pipeline/Stft.hpp"

namespace chatty::test {

namespace {

constexpr std::size_t MICS = pipeline::MICS;
constexpr std::size_t REFERENCE = 5;

constexpr double FRONT = 0.0;
constexpr double SIDE = 120.0;

//! A synthetic room: the loudspeaker reaches every microphone with its own delay and gain, the person hums from a given
//! direction, everything sits on a weak noise floor.
class Room {
public:
    std::vector<float> record(const std::size_t samples, const bool robot_speaks, const float person_level,
                              const double azimuth_deg = FRONT) {
        std::vector<float> board(samples * BOARD_CHANNELS);
        person.resize(samples);
        for (std::size_t i = 0; i < samples; ++i) {
            person[i] = person_level * hum(static_cast<double>(i) / SAMPLE_RATE);
            const float reference = robot_speaks ? 0.1F * gauss(engine) : 0.0F;
            board[i * BOARD_CHANNELS + REFERENCE] = reference;
            for (std::size_t mic = 0; mic < MICS; ++mic) {
                const std::size_t delay = 50 + 3 * mic;
                const float echo = i >= delay ? board[(i - delay) * BOARD_CHANNELS + REFERENCE] : 0.0F;
                const double angle = (azimuth_deg - 45.0 - 90.0 * static_cast<double>(mic)) * std::numbers::pi / 180.0;
                const double lead_s = 0.032 * std::cos(angle) / 343.0;
                board[i * BOARD_CHANNELS + 1 + mic] =
                        (0.9F - 0.1F * static_cast<float>(mic)) * echo +
                        person_level * hum(static_cast<double>(i) / SAMPLE_RATE + lead_s) + 0.001F * gauss(engine);
            }
        }
        return board;
    }

    std::vector<float> person;

private:
    static float hum(const double time_s) {
        return static_cast<float>(std::sin(2.0 * std::numbers::pi * 1500.0 * time_s));
    }

    std::mt19937 engine {7};
    std::normal_distribution<float> gauss;
};

struct Processed {
    std::vector<float> samples;
    double snr_db = 0.0;            //!< The person against the robot.
    double front_share_db = 0.0;    //!< Sound from the front against sound from everywhere.
};

Processed run(FrontEnd &front_end, const std::vector<float> &board) {
    constexpr std::size_t BLOCK = FrontEnd::BLOCK * BOARD_CHANNELS;
    Processed result;
    double signal = 0.0;
    double noise = 0.0;
    double total = 0.0;
    for (std::size_t offset = 0; offset + BLOCK <= board.size(); offset += BLOCK) {
        const auto output = front_end.process(std::span(board).subspan(offset).first<BLOCK>());
        result.samples.insert(result.samples.end(), output.samples.begin(), output.samples.end());
        signal += std::accumulate(output.scene.signal.begin(), output.scene.signal.end(), 0.0);
        noise += std::accumulate(output.scene.noise.begin(), output.scene.noise.end(), 0.0);
        total += std::accumulate(output.scene.total.begin(), output.scene.total.end(), 0.0);
    }
    result.snr_db = 10.0 * std::log10(signal / noise);
    result.front_share_db = 10.0 * std::log10(signal / total);
    return result;
}

double powerDb(const std::span<const float> samples) {
    double sum = 1e-12;
    for (const float sample : samples) {
        sum += static_cast<double>(sample) * sample;
    }
    return 10.0 * std::log10(sum / static_cast<double>(samples.size()));
}

std::vector<float> channel(const std::vector<float> &board, const std::size_t index) {
    std::vector<float> samples;
    for (std::size_t i = index; i < board.size(); i += BOARD_CHANNELS) {
        samples.push_back(board[i]);
    }
    return samples;
}

Calibration calibrated(Room &room) {
    const std::vector<std::vector<float>> phrases {room.record(3 * SAMPLE_RATE, true, 0.0F)};
    return calibrate(phrases, room.record(SAMPLE_RATE, false, 0.0F));
}

}    // namespace

TEST(StftTest, RestoresSignalWithDeclaredDelay) {
    std::mt19937 engine {1};
    std::normal_distribution<float> gauss;
    std::vector<float> input(pipeline::HOP * 40);
    std::ranges::generate(input, [&] { return gauss(engine); });

    pipeline::Analyzer analyzer;
    pipeline::Synthesizer synthesizer;
    std::vector<float> output;
    for (std::size_t i = 0; i < input.size(); i += pipeline::HOP) {
        const auto block = synthesizer.process(analyzer.process(std::span(input).subspan(i).first<pipeline::HOP>()));
        output.insert(output.end(), block.begin(), block.end());
    }

    constexpr std::size_t DELAY = pipeline::WINDOW - pipeline::HOP;
    for (std::size_t i = DELAY; i < output.size(); ++i) {
        ASSERT_NEAR(output[i], input[i - DELAY], 1e-5) << "sample " << i;
    }
}

TEST(EchoCancellerTest, StaysStableWhenRobotHumsOneNoteForMinutes) {
    std::vector<Calibration::Bin> state(pipeline::BINS);
    for (auto &bin : state) {
        for (std::size_t tap = 0; tap < Calibration::TAPS; ++tap) {
            bin.inverse_correlation[tap][tap] = Calibration::MAX_UNCERTAINTY;
        }
    }
    pipeline::EchoCanceller canceller(state);

    for (int i = 0; i < 10'000; ++i) {
        pipeline::Frame frame;
        frame.reference[32] = std::polar(1.0, 0.1 * i);
        canceller.process(frame);
    }

    for (const auto &bin : state) {
        for (std::size_t tap = 0; tap < Calibration::TAPS; ++tap) {
            ASSERT_LT(bin.inverse_correlation[tap][tap].real(), 1.1 * Calibration::MAX_UNCERTAINTY);
            ASSERT_EQ(bin.inverse_correlation[tap][tap].imag(), 0.0);
        }
    }
}

TEST(FrontEndTest, RemovesRobotVoiceFromTheFirstPhrase) {
    Room room;
    FrontEnd front_end(calibrated(room));
    const auto board = room.record(2 * SAMPLE_RATE, true, 0.0F);

    const auto output = run(front_end, board);

    EXPECT_GT(powerDb(channel(board, 1)) - powerDb(output.samples), 25.0);
    EXPECT_NEAR(output.snr_db, 0.0, 3.0);
}

TEST(FrontEndTest, KeepsPersonTalkingOverRobot) {
    Room room;
    FrontEnd front_end(calibrated(room));
    const auto board = room.record(3 * SAMPLE_RATE, true, 0.05F);

    const auto output = run(front_end, board);

    const auto last_second = std::span(output.samples).last(SAMPLE_RATE);
    EXPECT_NEAR(powerDb(last_second), powerDb(std::span(room.person).last(SAMPLE_RATE)), 1.5);
    EXPECT_GT(output.snr_db, 10.0);
}

TEST(FrontEndTest, GetsUsedToLouderEchoThanCalibrated) {
    Room room;
    FrontEnd front_end(calibrated(room));
    const auto hearRattle = [&](const std::size_t seconds) {
        std::mt19937 engine {3};
        std::normal_distribution<float> rattle(0.0F, 0.01F);
        auto board = room.record(seconds * SAMPLE_RATE, true, 0.0F);
        for (std::size_t i = 0; i < board.size(); i += BOARD_CHANNELS) {
            const float sound = rattle(engine);
            for (std::size_t mic = 1; mic <= MICS; ++mic) {
                board[i + mic] += sound;
            }
        }
        return run(front_end, board).snr_db;
    };

    EXPECT_GT(hearRattle(2), 6.0);
    (void)hearRattle(60);
    EXPECT_LT(hearRattle(2), 3.0);
}

TEST(FrontEndTest, PassesPersonThroughWhenRobotIsSilent) {
    Room room;
    FrontEnd front_end(calibrated(room));
    const auto board = room.record(SAMPLE_RATE, false, 0.05F);

    const auto output = run(front_end, board);

    const auto settled = std::span(output.samples).last(SAMPLE_RATE / 2);
    EXPECT_NEAR(powerDb(settled), powerDb(std::span(room.person).last(SAMPLE_RATE / 2)), 1.0);
}

TEST(FrontEndTest, PrefersPersonInFront) {
    Room room;
    const Calibration calibration = calibrated(room);
    FrontEnd front(calibration);
    FrontEnd side(calibration);

    const auto from_front = run(front, room.record(SAMPLE_RATE, false, 0.05F, FRONT));
    const auto from_side = run(side, room.record(SAMPLE_RATE, false, 0.05F, SIDE));

    EXPECT_GT(powerDb(from_front.samples) - powerDb(from_side.samples), 6.0);
    EXPECT_GT(from_front.front_share_db - from_side.front_share_db, 6.0);
}

TEST(CalibrationTest, SurvivesSaveAndLoad) {
    Room room;
    const Calibration original = calibrated(room);
    const auto path = std::filesystem::temp_directory_path() / "chatty_calibration_test.bin";

    ASSERT_TRUE(original.save(path).has_value());
    const auto loaded = Calibration::load(path);
    std::filesystem::remove(path);

    ASSERT_TRUE(loaded.has_value()) << loaded.error();
    EXPECT_EQ(loaded->bins[100].echo_path, original.bins[100].echo_path);
    EXPECT_EQ(loaded->bins[100].residual, original.bins[100].residual);
}

TEST(CalibrationTest, ReportsMissingFile) {
    const auto loaded = Calibration::load("/nonexistent/calibration.bin");

    ASSERT_FALSE(loaded.has_value());
    EXPECT_THAT(loaded.error(), testing::HasSubstr("/nonexistent/calibration.bin"));
}

}    // namespace chatty::test
