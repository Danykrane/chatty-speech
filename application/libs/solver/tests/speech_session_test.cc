#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <vector>

#include "SpeechSession.hpp"

namespace chatty::test {

namespace {

using testing::_;
using testing::Return;

// What the fake detector thinks of the sound on channel 1.
constexpr float SILENCE = -5.0F;
constexpr float DOUBT = 1.2F;    //!< Enough to prick up one's ears, not enough to believe it is a person.
constexpr float SPEECH = 5.0F;

class FakeFrontEnd final : public IFrontEnd {
public:
    Output process(const std::span<const float, BLOCK * BOARD_CHANNELS> board) override {
        Output output;
        output.scene.signal[0] = board[1];
        output.scene.total[0] = board[2];
        return output;
    }
    double delay() const override { return 0.0; }
};

class FakePersonDetector final : public IPersonDetector {
public:
    Attention process(const Scene &scene) override { return {.person = scene.signal[0], .addressed = scene.total[0]}; }
};

class MockRecognizer final : public IRecognizer {
public:
    MOCK_METHOD(std::string, recognize, (std::span<const float> samples), (override));
};

class SpeechSessionTest : public testing::Test {
protected:
    std::vector<Utterance> hear(const float person, const double seconds, const float addressed = 1.0F) {
        constexpr std::size_t BLOCK = IFrontEnd::BLOCK * BOARD_CHANNELS;
        std::vector<float> board(BLOCK);
        board[1] = person;
        board[2] = addressed;
        std::vector<Utterance> utterances;
        const auto blocks = static_cast<int>(seconds * SAMPLE_RATE / IFrontEnd::BLOCK);
        for (int i = 0; i < blocks; ++i) {
            if (auto utterance = session.process(std::span(board).first<BLOCK>())) {
                utterances.push_back(std::move(*utterance));
            }
        }
        return utterances;
    }

    std::shared_ptr<MockRecognizer> recognizer = std::make_shared<MockRecognizer>();
    SpeechSession session {std::make_unique<FakeFrontEnd>(), std::make_unique<FakePersonDetector>(), recognizer};
};

}    // namespace

TEST_F(SpeechSessionTest, ReportsTextAtOnceAndEndOfTurnLater) {
    EXPECT_CALL(*recognizer, recognize(_)).WillOnce(Return("Стоп, Чатти."));

    EXPECT_THAT(hear(SILENCE, 2.048), testing::IsEmpty());
    EXPECT_THAT(hear(SPEECH, 1.024), testing::IsEmpty());
    const auto draft = hear(SILENCE, 0.16);
    const auto final = hear(SILENCE, 1.0);

    ASSERT_EQ(draft.size(), 1U);
    EXPECT_FALSE(draft[0].is_finished);
    EXPECT_EQ(draft[0].text, "Стоп, Чатти.");
    EXPECT_THAT(draft[0].keywords, testing::ElementsAre("стоп", "chatty"));
    ASSERT_EQ(final.size(), 1U);
    EXPECT_TRUE(final[0].is_finished);
    EXPECT_EQ(final[0].text, "Стоп, Чатти.");
    EXPECT_EQ(final[0].language, Language::Russian);
    EXPECT_NEAR(final[0].start_s, 2.048, 0.001);
    EXPECT_NEAR(final[0].end_s, 3.072, 0.001);
}

TEST_F(SpeechSessionTest, StaysQuietInSilence) {
    EXPECT_CALL(*recognizer, recognize(_)).Times(0);

    EXPECT_THAT(hear(SILENCE, 5.0), testing::IsEmpty());
}

TEST_F(SpeechSessionTest, DoubtfulSoundIsNotWorthRecognizing) {
    EXPECT_CALL(*recognizer, recognize(_)).Times(0);

    (void)hear(DOUBT, 1.0);

    EXPECT_THAT(hear(SILENCE, 1.0), testing::IsEmpty());
}

TEST_F(SpeechSessionTest, ShortPauseDoesNotBreakPhrase) {
    EXPECT_CALL(*recognizer, recognize(_)).WillOnce(Return("Я думаю")).WillOnce(Return("Я думаю, Омск."));

    (void)hear(SPEECH, 1.024);
    EXPECT_EQ(hear(SILENCE, 0.192).size(), 1U);
    (void)hear(SPEECH, 0.512);
    const auto utterances = hear(SILENCE, 1.0);

    ASSERT_EQ(utterances.size(), 2U);
    EXPECT_TRUE(utterances[1].is_finished);
    EXPECT_EQ(utterances[1].text, "Я думаю, Омск.");
    EXPECT_NEAR(utterances[1].start_s, 0.0, 0.001);
}

TEST_F(SpeechSessionTest, SoundWithoutWordsIsIgnored) {
    EXPECT_CALL(*recognizer, recognize(_)).WillOnce(Return(""));

    (void)hear(SPEECH, 1.0);

    EXPECT_THAT(hear(SILENCE, 1.0), testing::IsEmpty());
}

TEST_F(SpeechSessionTest, TellsWhoIsAddressed) {
    EXPECT_CALL(*recognizer, recognize(_)).WillRepeatedly(Return("Омск."));

    (void)hear(SPEECH, 1.0, 2.0F);
    EXPECT_TRUE(hear(SILENCE, 1.0).back().is_addressed);
    (void)hear(SPEECH, 1.0, -2.0F);
    EXPECT_FALSE(hear(SILENCE, 1.0).back().is_addressed);
}

TEST_F(SpeechSessionTest, EndlessSpeechIsCutIntoPieces) {
    EXPECT_CALL(*recognizer, recognize(_)).WillRepeatedly(Return("и еще"));

    EXPECT_EQ(hear(SPEECH, 45.0).size(), 2U);
}

}    // namespace chatty::test
