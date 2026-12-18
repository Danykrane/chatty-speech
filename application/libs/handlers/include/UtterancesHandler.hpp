#ifndef CHATTY_UTTERANCES_HANDLER_HPP
#define CHATTY_UTTERANCES_HANDLER_HPP

#include <QtTypes>
#include <expected>
#include <string>
#include <vector>

#include "Database.hpp"
#include "SpeechSession.hpp"

namespace chatty::data {

//! Owns the `utterances` table: the transcript of every recording.
class UtterancesHandler {
public:
    explicit UtterancesHandler(const Database &new_database);

    [[nodiscard]] std::expected<void, std::string> add(qint64 recording_id, const Utterance &utterance);

    //! Drops the transcript before the recording is listened to again.
    [[nodiscard]] std::expected<void, std::string> clear(qint64 recording_id);

    //! Language and keywords follow from the text, the sound and its level are not stored.
    [[nodiscard]] std::expected<std::vector<Utterance>, std::string> list(qint64 recording_id) const;

private:
    const Database &database;
};

}    // namespace chatty::data

#endif    // CHATTY_UTTERANCES_HANDLER_HPP
