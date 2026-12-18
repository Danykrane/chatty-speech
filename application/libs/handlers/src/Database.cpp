#include "Database.hpp"

#include <QFile>
#include <QSqlError>
#include <utility>

// Q_INIT_RESOURCE must live at global scope; it keeps the bundled SQL of a static library from being stripped.
static void initHandlersSqlResource() {
    Q_INIT_RESOURCE(handlers_sql);
}

namespace chatty::data {

std::expected<Database, std::string> Database::open(const std::filesystem::path &path) {
    const QString name = QString::fromStdString(path.string());
    QSqlDatabase connection = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
    connection.setDatabaseName(name);
    if (!connection.open()) {
        return std::unexpected("[Database]: " + path.string() + ": " + connection.lastError().text().toStdString());
    }
    Database database(std::move(connection));

    initHandlersSqlResource();
    QStringList statements {QStringLiteral("PRAGMA foreign_keys = ON;")};
    for (const auto *const resource : {":/sql/recordings.sql", ":/sql/utterances.sql"}) {
        QFile file(QString::fromLatin1(resource));
        if (!file.open(QIODevice::ReadOnly)) {
            return std::unexpected(std::string("[Database]: missing resource ") + resource);
        }
        statements.append(QString::fromUtf8(file.readAll()));
    }
    for (const QString &statement : std::as_const(statements)) {
        if (const auto executed = database.execute(statement); !executed) {
            return std::unexpected(executed.error());
        }
    }
    return database;
}

Database::Database(QSqlDatabase new_connection) : connection(std::move(new_connection)) {
}

std::expected<QSqlQuery, std::string> Database::execute(const QString &statement, const QVariantList &values) const {
    QSqlQuery query(connection);
    bool is_ok = query.prepare(statement);
    for (const QVariant &value : values) {
        query.addBindValue(value);
    }
    is_ok = is_ok && query.exec();
    if (!is_ok) {
        return std::unexpected("[Database]: " + query.lastError().text().toStdString());
    }
    return query;
}

}    // namespace chatty::data
