#include "SessionFactory.hpp"

#include <utility>

namespace chatty {

std::expected<std::unique_ptr<IFrontEnd>, std::string> createFrontEnd(const std::filesystem::path &calibration,
                                                                      const Source source) {
    return Calibration::load(calibration).transform([source](Calibration loaded) -> std::unique_ptr<IFrontEnd> {
        if (source == Source::Board) {
            return std::make_unique<BoardFrontEnd>(std::move(loaded));
        }
        return std::make_unique<FrontEnd>(std::move(loaded));
    });
}

std::expected<std::unique_ptr<SpeechSession>, std::string> createSession(const std::filesystem::path &calibration,
                                                                         std::shared_ptr<IRecognizer> recognizer,
                                                                         const Source source) {
    return createFrontEnd(calibration, source).transform([&](std::unique_ptr<IFrontEnd> front_end) {
        return std::make_unique<SpeechSession>(
                std::move(front_end), std::make_unique<PersonDetector>(), std::move(recognizer));
    });
}

}    // namespace chatty
