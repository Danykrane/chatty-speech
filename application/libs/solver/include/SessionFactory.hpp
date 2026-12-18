#ifndef CHATTY_SESSION_FACTORY_HPP
#define CHATTY_SESSION_FACTORY_HPP

#include <expected>
#include <filesystem>
#include <memory>
#include <string>

#include "SpeechSession.hpp"

namespace chatty {

enum class Source {
    Processed,    //!< Microphones cleaned by the front-end.
    Board,        //!< Channel 0, for comparison.
};

[[nodiscard]] std::expected<std::unique_ptr<IFrontEnd>, std::string> createFrontEnd(
        const std::filesystem::path &calibration, Source source = Source::Processed);

//! Assembles the listening chain. The recognizer is heavy, so sessions share it.
[[nodiscard]] std::expected<std::unique_ptr<SpeechSession>, std::string> createSession(
        const std::filesystem::path &calibration, std::shared_ptr<IRecognizer> recognizer,
        Source source = Source::Processed);

}    // namespace chatty

#endif    // CHATTY_SESSION_FACTORY_HPP
