#ifndef LIBMEDOFFICE_SQL_ICD_CATALOG_H
#define LIBMEDOFFICE_SQL_ICD_CATALOG_H
#include <libmedoffice/domain/examination/IcdCatalog.h>
#include <QList>
#include <QSqlDatabase>
#include <QString>
namespace medoffice {
// МКБ-10 in the icd_codes table
class SqlIcdCatalog : public IcdCatalog {
public:
  explicit SqlIcdCatalog(const QSqlDatabase &db_arg);

  bool contains(const QString &code) const override;
  // empty if the code isn't there
  QString getDescription(const QString &code) const override;
  // code or name contains the text, sorted by code
  QList<CodeEntry> search(const QString &text, int limit) const override;

  // true before the first import
  bool isEmpty() const;
  // replaces all codes in one transaction
  void replaceAll(const QList<CodeEntry> &entries);

private:
  QSqlDatabase db;
};
} // namespace medoffice
#endif
