#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSignalSpy>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>

#include "ConversationWidget.hpp"

namespace chatty::views::test {

namespace {

class ConversationWidgetTest : public testing::Test {
protected:
    template <typename Widget>
    Widget *child(const char *name) {
        return widget.findChild<Widget *>(QString::fromLatin1(name));
    }

    static Utterance phrase(std::string text) {
        Utterance utterance;
        utterance.start_s = 61.5;
        utterance.end_s = 62.0;
        utterance.text = std::move(text);
        utterance.language = detectLanguage(utterance.text);
        utterance.keywords = findKeywords(utterance.text);
        utterance.is_finished = true;
        return utterance;
    }

    QTemporaryDir directory;
    data::Database database = data::Database::open(directory.filePath("test.sqlite").toStdString()).value();
    ConversationWidget widget {database};
    QPushButton *listen = child<QPushButton>("listen_button");
    QTableWidget *table = child<QTableWidget>("utterances_table");
};

}    // namespace

TEST_F(ConversationWidgetTest, ListensOnlyWhenModelsAndRecordingAreReady) {
    EXPECT_FALSE(listen->isEnabled());
    widget.showReady();
    EXPECT_FALSE(listen->isEnabled());
    widget.addRecording("/tmp/a.flac");
    EXPECT_TRUE(listen->isEnabled());
}

TEST_F(ConversationWidgetTest, ShowsAndRemembersWhatWasHeard) {
    QSignalSpy requested(&widget, &ConversationWidget::listenRequested);
    widget.showReady();
    widget.addRecording("/tmp/a.flac");

    QTest::mouseClick(listen, Qt::LeftButton);
    ASSERT_EQ(requested.size(), 1);
    EXPECT_EQ(requested[0][0].toString(), "/tmp/a.flac");
    widget.showUtterance(phrase("Стоп, Чатти!"));
    widget.showListened();

    ASSERT_EQ(table->rowCount(), 1);
    EXPECT_EQ(table->item(0, 0)->text(), "1:01.5");
    EXPECT_EQ(table->item(0, 1)->text(), "ru");
    EXPECT_EQ(table->item(0, 2)->text(), "Стоп, Чатти!");
    EXPECT_EQ(table->item(0, 3)->text(), "стоп, chatty");

    const ConversationWidget reopened(database);
    EXPECT_EQ(reopened.findChild<QTableWidget *>("utterances_table")->rowCount(), 1);
}

TEST_F(ConversationWidgetTest, ListeningAgainReplacesTranscript) {
    widget.showReady();
    widget.addRecording("/tmp/a.flac");
    for (int i = 0; i < 2; ++i) {
        QTest::mouseClick(listen, Qt::LeftButton);
        widget.showUtterance(phrase("Омск."));
        widget.showListened();
    }

    EXPECT_EQ(table->rowCount(), 1);
}

TEST_F(ConversationWidgetTest, SwitchingRecordingKeepsTranscriptsApart) {
    widget.showReady();
    widget.addRecording("/tmp/a.flac");
    widget.addRecording("/tmp/b.flac");
    QTest::mouseClick(listen, Qt::LeftButton);
    child<QListWidget>("recordings_list")->setCurrentRow(0);
    widget.showUtterance(phrase("Омск."));

    EXPECT_EQ(table->rowCount(), 0);
    child<QListWidget>("recordings_list")->setCurrentRow(1);
    EXPECT_EQ(table->rowCount(), 1);
}

TEST_F(ConversationWidgetTest, SecondClickStops) {
    QSignalSpy stopped(&widget, &ConversationWidget::stopRequested);
    widget.showReady();
    widget.addRecording("/tmp/a.flac");

    QTest::mouseClick(listen, Qt::LeftButton);
    EXPECT_EQ(listen->text(), "Остановить");
    QTest::mouseClick(listen, Qt::LeftButton);

    EXPECT_EQ(stopped.size(), 1);
}

TEST_F(ConversationWidgetTest, SpeaksTypedPhrase) {
    QSignalSpy spoken(&widget, &ConversationWidget::speakRequested);
    widget.showReady();
    EXPECT_FALSE(child<QPushButton>("speak_button")->isEnabled());

    QTest::keyClicks(child<QLineEdit>("speak_edit"), " Hello! ");
    QTest::keyClick(child<QLineEdit>("speak_edit"), Qt::Key_Return);

    ASSERT_EQ(spoken.size(), 1);
    EXPECT_EQ(spoken[0][0].toString(), "Hello!");
}

TEST_F(ConversationWidgetTest, RecoversAfterError) {
    widget.showReady();
    widget.addRecording("/tmp/missing.flac");
    QTest::mouseClick(listen, Qt::LeftButton);

    widget.showError("нет файла");

    EXPECT_EQ(child<QLabel>("status_label")->text(), "нет файла");
    EXPECT_EQ(listen->text(), "Слушать");
    EXPECT_TRUE(listen->isEnabled());
}

}    // namespace chatty::views::test

int main(int argc, char **argv) {
    const QApplication application(argc, argv);
    testing::InitGoogleMock(&argc, argv);
    return RUN_ALL_TESTS();
}
