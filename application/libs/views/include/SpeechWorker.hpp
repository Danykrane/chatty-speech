#ifndef CHATTY_SPEECH_WORKER_HPP
#define CHATTY_SPEECH_WORKER_HPP

#include <QObject>
#include <atomic>
#include <filesystem>
#include <memory>

#include "SpeechRecognizer.hpp"
#include "SpeechSession.hpp"
#include "SpeechSynthesizer.hpp"

class QAudioSink;
class QBuffer;

namespace chatty::views {

//! Runs the models away from the interface: lives in its own thread, talks through signals.
class SpeechWorker : public QObject {
    Q_OBJECT

public:
    SpeechWorker(std::filesystem::path new_models, std::filesystem::path new_calibration);
    ~SpeechWorker() override;

    //! Interrupts listen(); may be called from any thread.
    void stop();

public slots:
    //! Loads the models; must come first.
    void load();
    void listen(const QString &path);
    void speak(const QString &text);

signals:
    void loaded();
    void heard(const chatty::Utterance &utterance);
    void progressChanged(double position_s, double duration_s);
    void listened();
    void failed(const QString &error);

private:
    void play(QByteArray samples, int sample_rate);

    std::filesystem::path models;
    std::filesystem::path calibration;
    std::shared_ptr<SpeechRecognizer> recognizer;
    std::unique_ptr<SpeechSynthesizer> synthesizer;
    std::unique_ptr<QBuffer> sound;
    std::unique_ptr<QAudioSink> speaker;
    std::atomic_bool is_stopped = false;
};

}    // namespace chatty::views

#endif    // CHATTY_SPEECH_WORKER_HPP
