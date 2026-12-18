#ifndef CHATTY_DATABASE_HPP
#define CHATTY_DATABASE_HPP

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariantList>
#include <expected>
#include <filesystem>
#include <string>

namespace chatty::data {

//! Connection to the SQLite file with everything the application remembers.
class Database {
public:
    //! Opens the file and creates missing tables.
    [[nodiscard]] static std::expected<Database, std::string> open(const std::filesystem::path &path);

    //! Runs one statement; values replace the question marks.
    [[nodiscard]] std::expected<QSqlQuery, std::string> execute(const QString &statement,
                                                                const QVariantList &values = {}) const;

private:
    explicit Database(QSqlDatabase new_connection);

    QSqlDatabase connection;
};

}    // namespace chatty::data

#endif    // CHATTY_DATABASE_HPP
