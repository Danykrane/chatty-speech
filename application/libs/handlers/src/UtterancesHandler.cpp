#include "UtterancesHandler.hpp"

namespace chatty::data {

UtterancesHandler::UtterancesHandler(const Database &new_database) : database(new_database) {
}

std::expected<void, std::string> UtterancesHandler::add(const qint64 recording_id, const Utterance &utterance) {
    return database
            .execute(QStringLiteral("INSERT INTO utterances (recording_id, start_s, end_s, text) VALUES (?, ?, ?, ?);"),
                     {recording_id, utterance.start_s, utterance.end_s, QString::fromStdString(utterance.text)})
            .transform([](const QSqlQuery &) {});
}

std::expected<void, std::string> UtterancesHandler::clear(const qint64 recording_id) {
    return database.execute(QStringLiteral("DELETE FROM utterances WHERE recording_id = ?;"), {recording_id})
            .transform([](const QSqlQuery &) {});
}

std::expected<std::vector<Utterance>, std::string> UtterancesHandler::list(const qint64 recording_id) const {
    return database
            .execute(QStringLiteral("SELECT start_s, end_s, text FROM utterances WHERE recording_id = ? "
                                    "ORDER BY start_s;"),
                     {recording_id})
            .transform([](QSqlQuery query) {
                std::vector<Utterance> utterances;
                while (query.next()) {
                    Utterance &utterance = utterances.emplace_back();
                    utterance.start_s = query.value(0).toDouble();
                    utterance.end_s = query.value(1).toDouble();
                    utterance.text = query.value(2).toString().toStdString();
                    utterance.language = detectLanguage(utterance.text);
                    utterance.keywords = findKeywords(utterance.text);
                }
                return utterances;
            });
}

}    // namespace chatty::data
