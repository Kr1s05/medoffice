#ifndef LIBMEDOFFICE_SQL_H
#define LIBMEDOFFICE_SQL_H
#include <QDate>
#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>
#include <QVariant>
#include <libmedoffice/exceptions/PersistenceException.h>
namespace medoffice {

// PersistenceException makes every error a catchable exception

inline PersistenceException sqlError(const QSqlError &error) {
  return PersistenceException(
      QStringLiteral("Грешка при работа с базата данни."), error.text());
}

inline QSqlQuery prepareQuery(const QSqlDatabase &db, const QString &sql) {
  QSqlQuery query(db);
  if (!query.prepare(sql)) {
    throw sqlError(query.lastError());
  }
  return query;
}

inline void execQuery(QSqlQuery &query) {
  if (!query.exec()) {
    throw sqlError(query.lastError());
  }
}

inline void execStatement(const QSqlDatabase &db, const QString &sql) {
  QSqlQuery query(db);
  if (!query.exec(sql)) {
    throw sqlError(query.lastError());
  }
}

// text columns are NOT NULL
inline QVariant textToSql(const QString &text) {
  return text.isNull() ? QVariant(QStringLiteral("")) : QVariant(text);
}

// date/time stored as text for direct comparison
inline QVariant dateToSql(const QDate &date) {
  return date.isValid() ? QVariant(date.toString(Qt::ISODate)) : QVariant();
}

inline QDate dateFromSql(const QVariant &value) {
  return value.isNull() ? QDate()
                        : QDate::fromString(value.toString(), Qt::ISODate);
}

inline QVariant dateTimeToSql(const QDateTime &date_time) {
  return date_time.isValid() ? QVariant(date_time.toString(
                                   QStringLiteral("yyyy-MM-ddTHH:mm:ss")))
                             : QVariant();
}

inline QDateTime dateTimeFromSql(const QVariant &value) {
  return value.isNull()
             ? QDateTime()
             : QDateTime::fromString(value.toString(),
                                     QStringLiteral("yyyy-MM-ddTHH:mm:ss"));
}

inline QVariant idToSql(qint64 id) {
  return id == 0 ? QVariant() : QVariant(id);
}

inline qint64 idFromSql(const QVariant &value) {
  return value.isNull() ? 0 : value.toLongLong();
}

class SqlTransaction {
public:
  explicit SqlTransaction(const QSqlDatabase &db_arg) : db(db_arg) {
    execStatement(db, QStringLiteral("BEGIN IMMEDIATE"));
  }
  SqlTransaction(const SqlTransaction &) = delete;
  SqlTransaction &operator=(const SqlTransaction &) = delete;
  ~SqlTransaction() {
    if (!committed) {
      QSqlQuery query(db);
      query.exec(QStringLiteral("ROLLBACK"));
    }
  }
  void commit() {
    execStatement(db, QStringLiteral("COMMIT"));
    committed = true;
  }

private:
  QSqlDatabase db;
  bool committed = false;
};

} // namespace medoffice
#endif
