#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

#include "AudioFile.hpp"
#include "SessionFactory.hpp"

namespace chatty::test {

namespace {

class NoRecognizer final : public IRecognizer {
public:
    std::string recognize(std::span<const float>) override { return "слова"; }
};

//! Finished phrases that the whole chain, except for the speech model, finds in a sample.
std::vector<Utterance> listen(const std::string &sample) {
    constexpr std::size_t BLOCK = IFrontEnd::BLOCK * BOARD_CHANNELS;
    const std::filesystem::path samples = SAMPLES_DIRECTORY;
    const auto board = readAudio(samples / sample, BOARD_CHANNELS, SAMPLE_RATE);
    const auto session = createSession(samples / "robot.calibration", std::make_shared<NoRecognizer>());
    EXPECT_TRUE(board.has_value() && session.has_value());

    std::vector<Utterance> utterances;
    for (std::size_t offset = 0; offset + BLOCK <= board->size(); offset += BLOCK) {
        auto utterance = (*session)->process(std::span(*board).subspan(offset).first<BLOCK>());
        if (utterance && utterance->is_finished) {
            utterances.push_back(std::move(*utterance));
        }
    }
    return utterances;
}

bool isHeard(const std::vector<Utterance> &utterances, const double start_s, const double end_s) {
    return std::ranges::any_of(utterances, [&](const Utterance &utterance) {
        return utterance.start_s < end_s && utterance.end_s > start_s && utterance.is_addressed;
    });
}

}    // namespace

TEST(ListeningTest, HearsQuestionInSilence) {
    EXPECT_TRUE(isHeard(listen("question.wav"), 1.0, 4.5));
}

TEST(ListeningTest, HearsPersonTalkingOverRobot) {
    const auto utterances = listen("interruption_ru.wav");

    EXPECT_TRUE(isHeard(utterances, 4.0, 5.2));      // "Стоп, хватит!"
    EXPECT_TRUE(isHeard(utterances, 10.0, 12.0));    // "Давай лучше поиграем в города."
}

}    // namespace chatty::test
