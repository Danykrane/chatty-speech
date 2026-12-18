#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <QCoreApplication>
#include <QTemporaryDir>

#include "RecordingsHandler.hpp"
#include "UtterancesHandler.hpp"

namespace chatty::data::test {

namespace {

class HandlersTest : public testing::Test {
protected:
    static void SetUpTestSuite() {    // Qt finds its SQLite driver through the application object.
        static int argc = 1;
        static char name[] = "handlers_test";
        static char *argv[] = {name, nullptr};
        static const QCoreApplication application(argc, argv);
    }

    static Utterance phrase(const double start_s, std::string text) {
        Utterance utterance;
        utterance.start_s = start_s;
        utterance.end_s = start_s + 1.0;
        utterance.text = std::move(text);
        return utterance;
    }

    QTemporaryDir directory;
    std::filesystem::path path = directory.filePath("test.sqlite").toStdString();
    Database database = Database::open(path).value();
    RecordingsHandler recordings {database};
    UtterancesHandler utterances {database};
};

}    // namespace

TEST_F(HandlersTest, SameRecordingIsAddedOnce) {
    const auto first = recordings.add("a.flac");
    const auto second = recordings.add("b.flac");
    const auto again = recordings.add("a.flac");

    ASSERT_TRUE(first && second && again);
    EXPECT_EQ(*first, *again);
    EXPECT_NE(*first, *second);
    EXPECT_EQ(recordings.list().value().size(), 2U);
}

TEST_F(HandlersTest, TranscriptComesBackInOrderWithMeaning) {
    const qint64 id = recordings.add("a.flac").value();
    ASSERT_TRUE(utterances.add(id, phrase(5.0, "Москва.")));
    ASSERT_TRUE(utterances.add(id, phrase(1.5, "Stop, Chatty!")));

    const auto list = utterances.list(id).value();

    ASSERT_EQ(list.size(), 2U);
    EXPECT_DOUBLE_EQ(list[0].start_s, 1.5);
    EXPECT_DOUBLE_EQ(list[0].end_s, 2.5);
    EXPECT_EQ(list[0].language, Language::English);
    EXPECT_THAT(list[0].keywords, testing::ElementsAre("stop", "chatty"));
    EXPECT_EQ(list[1].text, "Москва.");
}

TEST_F(HandlersTest, ClearTouchesOnlyItsRecording) {
    const qint64 a = recordings.add("a.flac").value();
    const qint64 b = recordings.add("b.flac").value();
    ASSERT_TRUE(utterances.add(a, phrase(0.0, "Омск.")));
    ASSERT_TRUE(utterances.add(b, phrase(0.0, "Уфа.")));

    ASSERT_TRUE(utterances.clear(a));

    EXPECT_TRUE(utterances.list(a).value().empty());
    EXPECT_EQ(utterances.list(b).value().size(), 1U);
}

TEST_F(HandlersTest, RemovedRecordingTakesTranscriptAway) {
    const qint64 id = recordings.add("a.flac").value();
    ASSERT_TRUE(utterances.add(id, phrase(0.0, "Омск.")));

    ASSERT_TRUE(recordings.remove(id));

    EXPECT_TRUE(recordings.list().value().empty());
    EXPECT_TRUE(utterances.list(id).value().empty());
}

TEST_F(HandlersTest, UtteranceNeedsRecording) {
    EXPECT_FALSE(utterances.add(42, phrase(0.0, "Омск.")).has_value());
}

TEST_F(HandlersTest, ReportsFileThatCannotBeOpened) {
    const auto opened = Database::open("/nonexistent/directory/test.sqlite");

    ASSERT_FALSE(opened.has_value());
    EXPECT_THAT(opened.error(), testing::HasSubstr("/nonexistent/directory/test.sqlite"));
}

}    // namespace chatty::data::test
