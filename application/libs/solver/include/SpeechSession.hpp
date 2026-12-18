#ifndef CHATTY_SPEECH_SESSION_HPP
#define CHATTY_SPEECH_SESSION_HPP

#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "FrontEnd.hpp"
#include "PersonDetector.hpp"
#include "Text.hpp"

namespace chatty {

//! Turns a piece of speech into text.
class IRecognizer {
public:
    virtual ~IRecognizer() = default;

    [[nodiscard]] virtual std::string recognize(std::span<const float> samples) = 0;
};

struct Utterance {
    double start_s = 0.0;    //!< Counted from the beginning of the board stream.
    double end_s = 0.0;
    std::string text;
    Language language = Language::None;
    std::vector<std::string> keywords;
    bool is_addressed = false;    //!< Said to the robot, not to somebody else.
    bool is_finished = false;     //!< false: the text so far, the person may go on.
};

/*!
 * @brief The whole listening chain: board audio in, phrases of people out.
 * @details Front-end -> "is it a person" -> text at the first short pause -> end of turn after a longer one. Hence a
 *          phrase is reported twice: as soon as there is something to react to, and when the person is done.
 */
class SpeechSession {
public:
    SpeechSession(std::unique_ptr<IFrontEnd> new_front_end, std::unique_ptr<IPersonDetector> new_detector,
                  std::shared_ptr<IRecognizer> new_recognizer);

    [[nodiscard]] std::optional<Utterance> process(std::span<const float, IFrontEnd::BLOCK * BOARD_CHANNELS> board);

private:
    struct Phrase {
        std::size_t first = 0;
        std::size_t last = 0;
        float person = 0.0F;                //!< The best moment.
        float addressed = 0.0F;             //!< Sum over windows.
        std::optional<std::string> text;    //!< Known while the person is silent.
    };

    std::optional<Utterance> processWindow();
    void extendPhrase(const Attention &attention);
    [[nodiscard]] std::optional<Utterance> describePhrase(bool is_finished) const;
    [[nodiscard]] double toSeconds(std::size_t sample) const;

    std::unique_ptr<IFrontEnd> front_end;
    std::unique_ptr<IPersonDetector> detector;
    std::shared_ptr<IRecognizer> recognizer;

    std::vector<float> audio;    //!< Clean sound: the current phrase with a pre-roll, or only the pre-roll.
    std::size_t position = 0;    //!< Samples received since the beginning.
    Scene scene;                 //!< Sum over the current window.
    std::optional<Phrase> phrase;
};

}    // namespace chatty

#endif    // CHATTY_SPEECH_SESSION_HPP
