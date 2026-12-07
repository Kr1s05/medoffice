#ifndef LIBMEDOFFICE_DIAGNOSIS_H
#define LIBMEDOFFICE_DIAGNOSIS_H
#include <libmedoffice/domain/examination/IcdCatalog.h>
#include <QString>
namespace medoffice {
class Diagnosis {
public:
  // trims and uppercases the code, then checks it against the catalog
  Diagnosis(const QString &code_arg, const IcdCatalog &catalog);
  // loaded from the db, not checked again
  Diagnosis(const QString &code_arg, const QString &name_arg);

  const QString &getCode() const;
  const QString &getName() const;

private:
  QString code, name;
  static QString validateCode(const QString &code_arg,
                              const IcdCatalog &catalog);
};
} // namespace medoffice
#endif
