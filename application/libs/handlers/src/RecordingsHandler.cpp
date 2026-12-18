#include "RecordingsHandler.hpp"

namespace chatty::data {

RecordingsHandler::RecordingsHandler(const Database &new_database) : database(new_database) {
}

std::expected<qint64, std::string> RecordingsHandler::add(const QString &path) {
    return database
            .execute(QStringLiteral("INSERT INTO recordings (path) VALUES (?) "
                                    "ON CONFLICT (path) DO UPDATE SET path = excluded.path RETURNING row_id;"),
                     {path})
            .transform([](QSqlQuery query) {
                query.next();
                return query.value(0).toLongLong();
            });
}

std::expected<void, std::string> RecordingsHandler::remove(const qint64 id) {
    return database.execute(QStringLiteral("DELETE FROM recordings WHERE row_id = ?;"), {id})
            .transform([](const QSqlQuery &) {});
}

std::expected<std::vector<Recording>, std::string> RecordingsHandler::list() const {
    return database.execute(QStringLiteral("SELECT row_id, path FROM recordings ORDER BY row_id;"))
            .transform([](QSqlQuery query) {
                std::vector<Recording> recordings;
                while (query.next()) {
                    recordings.push_back({.id = query.value(0).toLongLong(), .path = query.value(1).toString()});
                }
                return recordings;
            });
}

}    // namespace chatty::data
