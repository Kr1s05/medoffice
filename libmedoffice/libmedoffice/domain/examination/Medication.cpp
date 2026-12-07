#include <libmedoffice/domain/examination/Medication.h>
#include <libmedoffice/exceptions/ValidationException.h>
namespace medoffice {

QString Medication::validateRequired(const QString &text,
                                     const QString &field) {
  const QString trimmed = text.trimmed();
  if (trimmed.isEmpty()) {
    throw ValidationException(
        QStringLiteral("Полето „%1“ е задължително.").arg(field));
  }
  return trimmed;
}

int Medication::validateQuantity(int quantity_arg) {
  if (quantity_arg < 1) {
    throw ValidationException(QStringLiteral("Количеството трябва да е поне 1."),
                              QString::number(quantity_arg));
  }
  return quantity_arg;
}

Medication::Medication(const QString &name_arg, int quantity_arg,
                       const QString &dose_arg, const QString &frequency_arg,
                       const QString &duration_arg, const QString &note_arg)
    : name(validateRequired(name_arg, QStringLiteral("Лекарство"))),
      quantity(validateQuantity(quantity_arg)),
      dose(validateRequired(dose_arg, QStringLiteral("Доза"))),
      frequency(validateRequired(frequency_arg, QStringLiteral("Честота"))),
      duration(
          validateRequired(duration_arg, QStringLiteral("Продължителност"))),
      note(note_arg.trimmed()) {}

Medication::Medication(const QString &name_arg, int quantity_arg,
                       const QString &dose_arg, const QString &frequency_arg,
                       const QString &duration_arg)
    : Medication(name_arg, quantity_arg, dose_arg, frequency_arg,
                 duration_arg, QString()) {}

const QString &Medication::getName() const { return name; }
int Medication::getQuantity() const { return quantity; }
const QString &Medication::getDose() const { return dose; }
const QString &Medication::getFrequency() const { return frequency; }
const QString &Medication::getDuration() const { return duration; }
const QString &Medication::getNote() const { return note; }

QString Medication::quantityText() const {
  return QStringLiteral("%1 %2").arg(quantity).arg(
      quantity == 1 ? QStringLiteral("опаковка") : QStringLiteral("опаковки"));
}

QString Medication::dosageText() const {
  QString result = dose + QStringLiteral(", ") + frequency +
                   QStringLiteral(", ") + duration;
  if (!note.isEmpty()) {
    result += u'\n' + note;
  }
  return result;
}

} // namespace medoffice
