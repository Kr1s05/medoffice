#include <libmedoffice/details/Sql.h>
#include <libmedoffice/persistence/ThreadDbConnection.h>
#include <QSqlError>
#include <atomic>
namespace medoffice {
namespace {

constexpr int busy_timeout_ms = 5000;

} // namespace

ThreadDbConnection::ThreadDbConnection(const QString &path_arg)
    : connection_name(nextConnectionName()) {
  try {
    QSqlDatabase db =
        QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connection_name);
    db.setDatabaseName(path_arg);
    db.setConnectOptions(
        QStringLiteral("QSQLITE_BUSY_TIMEOUT=%1").arg(busy_timeout_ms));
    if (!db.open()) {
      throw PersistenceException(
          QStringLiteral("Базата данни не може да бъде отворена."),
          path_arg + QStringLiteral(": ") + db.lastError().text());
    }
    execStatement(db, QStringLiteral("PRAGMA foreign_keys = ON"));
    execStatement(db, QStringLiteral("PRAGMA journal_mode = WAL"));
  } catch (...) {
    close(connection_name);
    throw;
  }
}

ThreadDbConnection::~ThreadDbConnection() { close(connection_name); }

QSqlDatabase ThreadDbConnection::database() const {
  return QSqlDatabase::database(connection_name, false);
}

QString ThreadDbConnection::nextConnectionName() {
  static std::atomic<quint64> counter = 0;
  return QStringLiteral("medoffice-%1").arg(++counter);
}

void ThreadDbConnection::close(const QString &name) {
  {
    QSqlDatabase db = QSqlDatabase::database(name, false);
    db.close();
  }
  QSqlDatabase::removeDatabase(name);
}

} // namespace medoffice
