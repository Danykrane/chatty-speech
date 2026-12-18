#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>
#include <QThread>

#include "ConversationWidget.hpp"
#include "Database.hpp"
#include "SpeechWorker.hpp"
#include "ThemeLoader.hpp"

int main(int argc, char *argv[]) {
    using chatty::views::ConversationWidget;
    using chatty::views::SpeechWorker;

    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Chatty Speech"));
    (void)gui::toolkit::theme::ThemeLoader::apply(application);

    QCommandLineParser parser;
    const QString storage = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QCommandLineOption models(QStringLiteral("models"),
                                    QStringLiteral("Directory with the models."),
                                    QStringLiteral("directory"),
                                    QStringLiteral("models"));
    const QCommandLineOption calibration(QStringLiteral("calibration"),
                                         QStringLiteral("Calibration of the robot, see chatty_cli calibrate."),
                                         QStringLiteral("file"),
                                         QStringLiteral("samples/robot.calibration"));
    const QCommandLineOption database_path(QStringLiteral("database"),
                                           QStringLiteral("Where to keep transcripts."),
                                           QStringLiteral("file"),
                                           storage + QStringLiteral("/chatty.sqlite"));
    parser.addOptions({models, calibration, database_path});
    parser.addPositionalArgument(QStringLiteral("recordings"), QStringLiteral("Recordings to add."));
    parser.addHelpOption();
    parser.process(application);

    QDir().mkpath(storage);
    const auto database = chatty::data::Database::open(parser.value(database_path).toStdString());
    if (!database) {
        QMessageBox::critical(nullptr, QApplication::applicationName(), QString::fromStdString(database.error()));
        return EXIT_FAILURE;
    }

    ConversationWidget window(*database);
    window.resize(1100, 700);

    QThread thread;
    auto *const worker = new SpeechWorker(parser.value(models).toStdString(), parser.value(calibration).toStdString());
    worker->moveToThread(&thread);
    QObject::connect(&thread, &QThread::started, worker, &SpeechWorker::load);
    QObject::connect(&thread, &QThread::finished, worker, &QObject::deleteLater);
    QObject::connect(worker, &SpeechWorker::loaded, &window, &ConversationWidget::showReady);
    QObject::connect(worker, &SpeechWorker::heard, &window, &ConversationWidget::showUtterance);
    QObject::connect(worker, &SpeechWorker::progressChanged, &window, &ConversationWidget::showProgress);
    QObject::connect(worker, &SpeechWorker::listened, &window, &ConversationWidget::showListened);
    QObject::connect(worker, &SpeechWorker::failed, &window, &ConversationWidget::showError);
    QObject::connect(&window, &ConversationWidget::listenRequested, worker, &SpeechWorker::listen);
    QObject::connect(&window, &ConversationWidget::stopRequested, worker, &SpeechWorker::stop, Qt::DirectConnection);
    QObject::connect(&window, &ConversationWidget::speakRequested, worker, &SpeechWorker::speak);
    thread.start();

    for (const QString &recording : parser.positionalArguments()) {
        window.addRecording(recording);
    }
    window.show();
    const int status = QApplication::exec();

    worker->stop();
    thread.quit();
    thread.wait();
    return status;
}
