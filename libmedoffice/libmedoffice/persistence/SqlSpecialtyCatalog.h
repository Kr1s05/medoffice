#ifndef LIBMEDOFFICE_SQL_SPECIALTY_CATALOG_H
#define LIBMEDOFFICE_SQL_SPECIALTY_CATALOG_H
#include <libmedoffice/domain/doctor/SpecialtyCatalog.h>
#include <QList>
#include <QSqlDatabase>
#include <QString>
namespace medoffice {
// same as SqlIcdCatalog but for the specialties table
class SqlSpecialtyCatalog : public SpecialtyCatalog {
public:
  explicit SqlSpecialtyCatalog(const QSqlDatabase &db_arg);

  bool contains(const QString &code) const override;
  QString getDescription(const QString &code) const override;
  QList<CodeEntry> search(const QString &text, int limit) const override;
  // for the doctor form combo
  QList<CodeEntry> getEntries() const;

  bool isEmpty() const;
  // replaces all specialties in one transaction
  void replaceAll(const QList<CodeEntry> &entries);

private:
  QSqlDatabase db;
};
} // namespace medoffice
#endif
