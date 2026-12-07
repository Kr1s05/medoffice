#include <libmedoffice/details/Sql.h>
#include <libmedoffice/exceptions/ValidationException.h>
#include <libmedoffice/persistence/SqlIcdCatalog.h>
namespace medoffice {

SqlIcdCatalog::SqlIcdCatalog(const QSqlDatabase &db_arg) : db(db_arg) {}

bool SqlIcdCatalog::contains(const QString &code) const {
  QSqlQuery query =
      prepareQuery(db, QStringLiteral("SELECT 1 FROM icd_codes WHERE code = ?"));
  query.addBindValue(code);
  execQuery(query);
  return query.next();
}

QString SqlIcdCatalog::getDescription(const QString &code) const {
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("SELECT name FROM icd_codes WHERE code = ?"));
  query.addBindValue(code);
  execQuery(query);
  return query.next() ? query.value(0).toString() : QString();
}

QList<Catalog::CodeEntry> SqlIcdCatalog::search(const QString &text,
                                                int limit) const {
  QList<CodeEntry> result;
  const QString needle = text.trimmed().toLower();
  if (needle.isEmpty() || limit <= 0) {
    return result;
  }
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("SELECT code, name FROM icd_codes "
                         "WHERE instr(search_text, ?) > 0 "
                         "ORDER BY code LIMIT ?"));
  query.addBindValue(needle);
  query.addBindValue(limit);
  execQuery(query);
  while (query.next()) {
    result.append({query.value(0).toString(), query.value(1).toString()});
  }
  return result;
}

bool SqlIcdCatalog::isEmpty() const {
  QSqlQuery query =
      prepareQuery(db, QStringLiteral("SELECT 1 FROM icd_codes LIMIT 1"));
  execQuery(query);
  return !query.next();
}

void SqlIcdCatalog::replaceAll(const QList<CodeEntry> &entries) {
  SqlTransaction transaction(db);
  execStatement(db, QStringLiteral("DELETE FROM icd_codes"));
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("INSERT INTO icd_codes (code, name, search_text) "
                         "VALUES (?, ?, ?)"));
  for (const CodeEntry &entry : entries) {
    if (!isWellFormed(entry.code)) {
      throw ValidationException(
          QStringLiteral("Кодът е в невалиден формат."), entry.code);
    }
    query.addBindValue(entry.code);
    query.addBindValue(textToSql(entry.description));
    query.addBindValue(
        (entry.code + QLatin1Char(' ') + entry.description).toLower());
    execQuery(query);
  }
  transaction.commit();
}

} // namespace medoffice
