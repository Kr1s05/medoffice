#include <libmedoffice/domain/patient/Allergy.h>
#include <libmedoffice/exceptions/ValidationException.h>
namespace medoffice {

QString Allergy::validateAllergen(const QString &allergen_arg) {
  const QString text = allergen_arg.trimmed();
  if (text.isEmpty()) {
    throw ValidationException(QStringLiteral("Алергенът е задължителен."));
  }
  return text;
}

const QString &Allergy::getAllergen() const { return allergen; }
const QString &Allergy::getReaction() const { return reaction; }
Allergy::Severity Allergy::getSeverity() const { return severity; }

void Allergy::setAllergen(const QString &allergen_arg) {
  allergen = validateAllergen(allergen_arg);
}
void Allergy::setReaction(const QString &reaction_arg) {
  reaction = reaction_arg.trimmed();
}
void Allergy::setSeverity(Severity severity_arg) { severity = severity_arg; }

} // namespace medoffice
