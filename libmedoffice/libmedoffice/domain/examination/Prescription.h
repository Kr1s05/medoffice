#ifndef LIBMEDOFFICE_PRESCRIPTION_H
#define LIBMEDOFFICE_PRESCRIPTION_H
#include <libmedoffice/domain/examination/Medication.h>
#include <QDate>
#include <QList>
namespace medoffice {
class Prescription {
public:
  enum class DispensingMode { Single, Multiple };
  Prescription(DispensingMode mode_arg, int dispensings_arg,
               const QList<Medication> &medications_arg);
  explicit Prescription(const QList<Medication> &medications_arg);

  DispensingMode getMode() const;
  int getDispensings() const;
  const QList<Medication> &getMedications() const;

  // +30 days for single, +6 months for multiple
  QDate getValidUntil(const QDate &issue_date) const;

private:
  DispensingMode mode;
  int dispensings;
  QList<Medication> medications;
  static int validateDispensings(DispensingMode mode_arg, int dispensings_arg);
  static QList<Medication>
  validateMedications(const QList<Medication> &medications_arg);
};
} // namespace medoffice
#endif
