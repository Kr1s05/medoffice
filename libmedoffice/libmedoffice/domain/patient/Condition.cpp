#include <libmedoffice/domain/patient/Condition.h>
#include <libmedoffice/exceptions/ValidationException.h>
namespace medoffice {

QString Condition::validateDescription(const QString &description_arg) {
  const QString text = description_arg.trimmed();
  if (text.isEmpty()) {
    throw ValidationException(
        QStringLiteral("Описанието на заболяването е задължително."));
  }
  return text;
}

const QString &Condition::getDescription() const { return description; }
const QDate &Condition::getStartDate() const { return start_date; }
void Condition::setDescription(const QString &description_arg) {
  description = validateDescription(description_arg);
}
void Condition::setStartDate(const QDate &start_date_arg) {
  start_date = start_date_arg;
}
} // namespace medoffice
