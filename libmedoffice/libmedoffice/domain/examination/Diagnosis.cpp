#include <libmedoffice/domain/examination/Diagnosis.h>
namespace medoffice {

QString Diagnosis::validateCode(const QString &code_arg,
                                const IcdCatalog &catalog) {
  const QString normalized = code_arg.trimmed().toUpper();
  catalog.verify(normalized);
  return normalized;
}

Diagnosis::Diagnosis(const QString &code_arg, const IcdCatalog &catalog)
    : code(validateCode(code_arg, catalog)),
      name(catalog.getDescription(code)) {}

Diagnosis::Diagnosis(const QString &code_arg, const QString &name_arg)
    : code(code_arg), name(name_arg) {}

const QString &Diagnosis::getCode() const { return code; }
const QString &Diagnosis::getName() const { return name; }

} // namespace medoffice
