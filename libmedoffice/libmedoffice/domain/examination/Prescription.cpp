#include <libmedoffice/domain/examination/Prescription.h>
#include <libmedoffice/exceptions/ValidationException.h>
namespace medoffice {
namespace {

constexpr int single_validity_days = 30;
constexpr int multiple_validity_months = 6;
constexpr int min_dispensings = 2;
constexpr int max_dispensings = 9;

} // namespace

int Prescription::validateDispensings(DispensingMode mode_arg,
                                      int dispensings_arg) {
  if (mode_arg == DispensingMode::Single && dispensings_arg != 1) {
    throw ValidationException(
        QStringLiteral("Рецепта за еднократно отпускане се изпълнява веднъж."),
        QString::number(dispensings_arg));
  }
  if (mode_arg == DispensingMode::Multiple &&
      (dispensings_arg < min_dispensings || dispensings_arg > max_dispensings)) {
    throw ValidationException(
        QStringLiteral(
            "Броят отпускания при многократна рецепта трябва да е от %1 до %2.")
            .arg(min_dispensings)
            .arg(max_dispensings),
        QString::number(dispensings_arg));
  }
  return dispensings_arg;
}

QList<Medication>
Prescription::validateMedications(const QList<Medication> &medications_arg) {
  if (medications_arg.isEmpty()) {
    throw ValidationException(
        QStringLiteral("Рецептата трябва да съдържа поне едно лекарство."));
  }
  return medications_arg;
}

Prescription::Prescription(DispensingMode mode_arg, int dispensings_arg,
                           const QList<Medication> &medications_arg)
    : mode(mode_arg),
      dispensings(validateDispensings(mode_arg, dispensings_arg)),
      medications(validateMedications(medications_arg)) {}

Prescription::Prescription(const QList<Medication> &medications_arg)
    : Prescription(DispensingMode::Single, 1, medications_arg) {}

Prescription::DispensingMode Prescription::getMode() const { return mode; }
int Prescription::getDispensings() const { return dispensings; }
const QList<Medication> &Prescription::getMedications() const {
  return medications;
}

QDate Prescription::getValidUntil(const QDate &issue_date) const {
  if (!issue_date.isValid()) {
    throw ValidationException(QStringLiteral("Невалидна дата на издаване."));
  }
  return mode == DispensingMode::Single
             ? issue_date.addDays(single_validity_days)
             : issue_date.addMonths(multiple_validity_months);
}

} // namespace medoffice
