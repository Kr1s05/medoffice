#include <libmedoffice/details/Sql.h>
#include <libmedoffice/exceptions/ValidationException.h>
#include <libmedoffice/persistence/SqlSpecialtyCatalog.h>
namespace medoffice {

SqlSpecialtyCatalog::SqlSpecialtyCatalog(const QSqlDatabase &db_arg)
    : db(db_arg) {}

bool SqlSpecialtyCatalog::contains(const QString &code) const {
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("SELECT 1 FROM specialties WHERE code = ?"));
  query.addBindValue(code);
  execQuery(query);
  return query.next();
}

QString SqlSpecialtyCatalog::getDescription(const QString &code) const {
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("SELECT name FROM specialties WHERE code = ?"));
  query.addBindValue(code);
  execQuery(query);
  return query.next() ? query.value(0).toString() : QString();
}

QList<Catalog::CodeEntry> SqlSpecialtyCatalog::search(const QString &text,
                                                      int limit) const {
  QList<CodeEntry> result;
  const QString needle = text.trimmed().toLower();
  if (needle.isEmpty() || limit <= 0) {
    return result;
  }
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("SELECT code, name FROM specialties "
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

QList<Catalog::CodeEntry> SqlSpecialtyCatalog::getEntries() const {
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("SELECT code, name FROM specialties ORDER BY code"));
  execQuery(query);
  QList<CodeEntry> result;
  while (query.next()) {
    result.append({query.value(0).toString(), query.value(1).toString()});
  }
  return result;
}

bool SqlSpecialtyCatalog::isEmpty() const {
  QSqlQuery query =
      prepareQuery(db, QStringLiteral("SELECT 1 FROM specialties LIMIT 1"));
  execQuery(query);
  return !query.next();
}

void SqlSpecialtyCatalog::replaceAll(const QList<CodeEntry> &entries) {
  SqlTransaction transaction(db);
  execStatement(db, QStringLiteral("DELETE FROM specialties"));
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("INSERT INTO specialties (code, name, search_text) "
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
