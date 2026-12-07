#ifndef LIBMEDOFFICE_SPECIALTY_H
#define LIBMEDOFFICE_SPECIALTY_H
#include <libmedoffice/domain/doctor/SpecialtyCatalog.h>
#include <QString>
namespace medoffice {
class Specialty {
public:
  // checks the code against the catalog and takes the name from it
  Specialty(const QString &code_arg, const SpecialtyCatalog &catalog);
  // loaded from the db
  Specialty(const QString &code_arg, const QString &name_arg);

  const QString &getCode() const;
  const QString &getName() const;

private:
  QString code, name;
  static QString validateCode(const QString &code_arg,
                              const SpecialtyCatalog &catalog);
};
} // namespace medoffice
#endif
