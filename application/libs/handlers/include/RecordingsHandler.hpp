#ifndef CHATTY_RECORDINGS_HANDLER_HPP
#define CHATTY_RECORDINGS_HANDLER_HPP

#include <QString>
#include <QtTypes>
#include <expected>
#include <string>
#include <vector>

#include "Database.hpp"

namespace chatty::data {

struct Recording {
    qint64 id = 0;
    QString path;
};

//! Owns the `recordings` table.
class RecordingsHandler {
public:
    explicit RecordingsHandler(const Database &new_database);

    //! Registers a recording; a path that is already known keeps its id.
    [[nodiscard]] std::expected<qint64, std::string> add(const QString &path);

    //! Forgets a recording together with its utterances.
    [[nodiscard]] std::expected<void, std::string> remove(qint64 id);

    [[nodiscard]] std::expected<std::vector<Recording>, std::string> list() const;

private:
    const Database &database;
};

}    // namespace chatty::data

#endif    // CHATTY_RECORDINGS_HANDLER_HPP
