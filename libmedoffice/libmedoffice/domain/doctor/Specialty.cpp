#include <libmedoffice/domain/doctor/Specialty.h>
namespace medoffice {

QString Specialty::validateCode(const QString &code_arg,
                                const SpecialtyCatalog &catalog) {
  const QString trimmed = code_arg.trimmed();
  catalog.verify(trimmed);
  return trimmed;
}

Specialty::Specialty(const QString &code_arg, const SpecialtyCatalog &catalog)
    : code(validateCode(code_arg, catalog)),
      name(catalog.getDescription(code)) {}

Specialty::Specialty(const QString &code_arg, const QString &name_arg)
    : code(code_arg), name(name_arg) {}

const QString &Specialty::getCode() const { return code; }
const QString &Specialty::getName() const { return name; }

} // namespace medoffice
