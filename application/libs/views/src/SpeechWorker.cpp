#include "SpeechWorker.hpp"

#include <QAudioFormat>
#include <QAudioSink>
#include <QBuffer>
#include <utility>

#include "AudioFile.hpp"
#include "SessionFactory.hpp"

namespace chatty::views {

SpeechWorker::SpeechWorker(std::filesystem::path new_models, std::filesystem::path new_calibration)
    : models(std::move(new_models)), calibration(std::move(new_calibration)) {
}

SpeechWorker::~SpeechWorker() = default;

void SpeechWorker::stop() {
    is_stopped = true;
}

void SpeechWorker::load() {
    auto new_recognizer = SpeechRecognizer::create(models);
    if (!new_recognizer) {
        emit failed(QString::fromStdString(new_recognizer.error()));
        return;
    }
    auto new_synthesizer = SpeechSynthesizer::create(models);
    if (!new_synthesizer) {
        emit failed(QString::fromStdString(new_synthesizer.error()));
        return;
    }
    recognizer = std::move(*new_recognizer);
    synthesizer = std::move(*new_synthesizer);
    emit loaded();
}

void SpeechWorker::listen(const QString &path) {
    constexpr std::size_t BLOCK = IFrontEnd::BLOCK * BOARD_CHANNELS;
    constexpr std::size_t PROGRESS_STEP = BLOCK * 64;    // Half a second of sound.

    is_stopped = false;
    const auto board = readAudio(path.toStdString(), BOARD_CHANNELS, SAMPLE_RATE);
    if (!board) {
        emit failed(QString::fromStdString(board.error()));
        return;
    }
    const auto session = createSession(calibration, recognizer);
    if (!session) {
        emit failed(QString::fromStdString(session.error()));
        return;
    }

    constexpr double SAMPLES_PER_SECOND = static_cast<double>(BOARD_CHANNELS) * SAMPLE_RATE;
    const double duration_s = static_cast<double>(board->size()) / SAMPLES_PER_SECOND;
    for (std::size_t offset = 0; offset + BLOCK <= board->size() && !is_stopped; offset += BLOCK) {
        if (const auto utterance = (*session)->process(std::span(*board).subspan(offset).first<BLOCK>())) {
            emit heard(*utterance);
        }
        if (offset % PROGRESS_STEP == 0) {
            emit progressChanged(static_cast<double>(offset) / SAMPLES_PER_SECOND, duration_s);
        }
    }
    emit listened();
}

void SpeechWorker::speak(const QString &text) {
    QByteArray samples;
    synthesizer->speak(
            text.toStdString(), detectLanguage(text.toStdString()), [&samples](const std::span<const float> piece) {
                samples.append(reinterpret_cast<const char *>(piece.data()),
                               static_cast<qsizetype>(piece.size_bytes()));
            });
    play(std::move(samples), synthesizer->sampleRate());
}

void SpeechWorker::play(QByteArray samples, const int sample_rate) {
    QAudioFormat format;
    format.setSampleRate(sample_rate);
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Float);
    speaker = std::make_unique<QAudioSink>(format);    // Destroys the previous one before its buffer.
    sound = std::make_unique<QBuffer>();
    sound->setData(std::move(samples));
    sound->open(QIODevice::ReadOnly);
    speaker->start(sound.get());
}

}    // namespace chatty::views
