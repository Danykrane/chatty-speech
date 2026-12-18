#include "SpeechSession.hpp"

#include <algorithm>
#include <utility>

namespace chatty {

namespace {

constexpr std::size_t milliseconds(const std::size_t value) {
    return value * SAMPLE_RATE / 1000;
}

// Tuned on data/dev.
constexpr float START = 1.0F;     //!< Evidence that somebody has started speaking...
constexpr float KEEP = 0.5F;      //!< ... and is still speaking.
constexpr float PERSON = 1.5F;    //!< The best moment of a phrase must be at least this convincing.
constexpr std::size_t PRE_ROLL = milliseconds(400);
constexpr std::size_t SHORT_PAUSE = milliseconds(32);
constexpr std::size_t LONG_PAUSE = milliseconds(384);
constexpr std::size_t MAX_PHRASE = milliseconds(20'000);

void add(Scene &sum, const Scene &scene, const float weight) {
    for (std::size_t band = 0; band < Scene::BANDS; ++band) {
        sum.signal[band] += weight * scene.signal[band];
        sum.noise[band] += weight * scene.noise[band];
        sum.total[band] += weight * scene.total[band];
    }
}

}    // namespace

SpeechSession::SpeechSession(std::unique_ptr<IFrontEnd> new_front_end, std::unique_ptr<IPersonDetector> new_detector,
                             std::shared_ptr<IRecognizer> new_recognizer)
    : front_end(std::move(new_front_end)), detector(std::move(new_detector)), recognizer(std::move(new_recognizer)) {
}

std::optional<Utterance> SpeechSession::process(const std::span<const float, IFrontEnd::BLOCK * BOARD_CHANNELS> board) {
    const IFrontEnd::Output output = front_end->process(board);
    audio.insert(audio.end(), output.samples.begin(), output.samples.end());
    position += output.samples.size();
    add(scene, output.scene, static_cast<float>(IFrontEnd::BLOCK) / IPersonDetector::WINDOW);
    return position % IPersonDetector::WINDOW == 0 ? processWindow() : std::nullopt;
}

std::optional<Utterance> SpeechSession::processWindow() {
    const Attention attention = detector->process(std::exchange(scene, {}));
    if (attention.person > (phrase ? KEEP : START)) {
        extendPhrase(attention);
    }
    if (!phrase) {
        if (audio.size() > PRE_ROLL) {
            audio.erase(audio.begin(), audio.end() - PRE_ROLL);
        }
        return std::nullopt;
    }

    const std::size_t pause = position - phrase->last;
    const bool is_finished = pause >= LONG_PAUSE || position - phrase->first >= MAX_PHRASE;
    const bool is_text_needed = !phrase->text && (pause >= SHORT_PAUSE || is_finished);
    if (is_text_needed) {
        phrase->text = phrase->person > PERSON ? recognizer->recognize(audio) : std::string();
    }
    if (!is_text_needed && !is_finished) {
        return std::nullopt;
    }
    auto utterance = describePhrase(is_finished);
    if (is_finished) {
        phrase.reset();
        audio.clear();
    }
    return utterance;
}

void SpeechSession::extendPhrase(const Attention &attention) {
    if (!phrase) {
        phrase = Phrase {.first = position - IPersonDetector::WINDOW};
    }
    phrase->last = position;
    phrase->person = std::max(phrase->person, attention.person);
    phrase->addressed += attention.addressed;
    phrase->text.reset();
}

std::optional<Utterance> SpeechSession::describePhrase(const bool is_finished) const {
    if (phrase->text->empty()) {
        return std::nullopt;
    }
    return Utterance {.start_s = toSeconds(phrase->first),
                      .end_s = toSeconds(phrase->last),
                      .text = *phrase->text,
                      .language = detectLanguage(*phrase->text),
                      .keywords = findKeywords(*phrase->text),
                      .is_addressed = phrase->addressed > 0.0F,
                      .is_finished = is_finished};
}

double SpeechSession::toSeconds(const std::size_t sample) const {
    return std::max(0.0, static_cast<double>(sample) / SAMPLE_RATE - front_end->delay());
}

}    // namespace chatty
