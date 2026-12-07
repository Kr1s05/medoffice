#include <libmedoffice/details/RecordId.h>
#include <libmedoffice/domain/examination/MedicalExamination.h>
#include <libmedoffice/exceptions/ReadOnlyRecordException.h>
#include <libmedoffice/exceptions/ValidationException.h>
namespace medoffice {

qint64 MedicalExamination::validateAppointmentId(qint64 appointment_id_arg) {
  // 0 means walk-in
  return appointment_id_arg == 0 ? 0 : validateRecordId(appointment_id_arg);
}

QDateTime
MedicalExamination::validateExaminedAt(const QDateTime &examined_at_arg) {
  if (!examined_at_arg.isValid()) {
    throw ValidationException(
        QStringLiteral("Невалидни дата и час на прегледа."));
  }
  return examined_at_arg;
}

QDateTime
MedicalExamination::validateNotFuture(const QDateTime &examined_at_arg) {
  if (examined_at_arg > QDateTime::currentDateTime()) {
    throw ValidationException(
        QStringLiteral("Прегледът не може да е с бъдеща дата и час."),
        examined_at_arg.toString(QStringLiteral("dd.MM.yyyy HH:mm")));
  }
  return examined_at_arg;
}

QString MedicalExamination::validateRequired(const QString &text,
                                             const QString &field) {
  const QString trimmed = text.trimmed();
  if (trimmed.isEmpty()) {
    throw ValidationException(
        QStringLiteral("Полето „%1“ е задължително.").arg(field));
  }
  return trimmed;
}

MedicalExamination::MedicalExamination(
    qint64 number_arg, qint64 patient_id_arg, qint64 doctor_id_arg,
    qint64 appointment_id_arg, const QDateTime &examined_at_arg,
    const QDateTime &entered_at_arg, const QString &symptoms_arg,
    const QString &anamnesis_arg, const QString &objective_status_arg,
    const Diagnosis &diagnosis_arg, const QString &treatment_arg,
    const std::optional<Prescription> &prescription_arg, Status status_arg,
    const QString &cancel_reason_arg, const QDateTime &cancelled_at_arg)
    : number(validateRecordId(number_arg)),
      patient_id(validateRecordId(patient_id_arg)),
      doctor_id(validateRecordId(doctor_id_arg)),
      appointment_id(validateAppointmentId(appointment_id_arg)),
      examined_at(validateExaminedAt(examined_at_arg)),
      entered_at(entered_at_arg),
      symptoms(validateRequired(symptoms_arg, QStringLiteral("Симптоми"))),
      anamnesis(validateRequired(anamnesis_arg, QStringLiteral("Анамнеза"))),
      objective_status(validateRequired(
          objective_status_arg, QStringLiteral("Обективно състояние"))),
      diagnosis(diagnosis_arg), treatment(treatment_arg.trimmed()),
      prescription(prescription_arg), status(status_arg),
      cancel_reason(cancel_reason_arg), cancelled_at(cancelled_at_arg) {}

MedicalExamination::MedicalExamination(
    qint64 patient_id_arg, qint64 doctor_id_arg, qint64 appointment_id_arg,
    const QDateTime &examined_at_arg, const QString &symptoms_arg,
    const QString &anamnesis_arg, const QString &objective_status_arg,
    const Diagnosis &diagnosis_arg, const QString &treatment_arg,
    const std::optional<Prescription> &prescription_arg)
    : number(0), patient_id(validateRecordId(patient_id_arg)),
      doctor_id(validateRecordId(doctor_id_arg)),
      appointment_id(validateAppointmentId(appointment_id_arg)),
      examined_at(validateNotFuture(validateExaminedAt(examined_at_arg))),
      entered_at(QDateTime::currentDateTime()),
      symptoms(validateRequired(symptoms_arg, QStringLiteral("Симптоми"))),
      anamnesis(validateRequired(anamnesis_arg, QStringLiteral("Анамнеза"))),
      objective_status(validateRequired(
          objective_status_arg, QStringLiteral("Обективно състояние"))),
      diagnosis(diagnosis_arg), treatment(treatment_arg.trimmed()),
      prescription(prescription_arg), status(Status::Issued), cancel_reason(),
      cancelled_at() {}

qint64 MedicalExamination::getNumber() const { return number; }
qint64 MedicalExamination::getPatientId() const { return patient_id; }
qint64 MedicalExamination::getDoctorId() const { return doctor_id; }
qint64 MedicalExamination::getAppointmentId() const { return appointment_id; }
const QDateTime &MedicalExamination::getExaminedAt() const {
  return examined_at;
}
const QDateTime &MedicalExamination::getEnteredAt() const { return entered_at; }
const QString &MedicalExamination::getSymptoms() const { return symptoms; }
const QString &MedicalExamination::getAnamnesis() const { return anamnesis; }
const QString &MedicalExamination::getObjectiveStatus() const {
  return objective_status;
}
const Diagnosis &MedicalExamination::getDiagnosis() const { return diagnosis; }
const QString &MedicalExamination::getTreatment() const { return treatment; }
const std::optional<Prescription> &MedicalExamination::getPrescription() const {
  return prescription;
}
MedicalExamination::Status MedicalExamination::getStatus() const {
  return status;
}
const QString &MedicalExamination::getCancelReason() const {
  return cancel_reason;
}
const QDateTime &MedicalExamination::getCancelledAt() const {
  return cancelled_at;
}

bool MedicalExamination::isWalkIn() const { return appointment_id == 0; }
bool MedicalExamination::isIssued() const { return status == Status::Issued; }

QDate MedicalExamination::getPrescriptionValidUntil() const {
  if (!prescription) {
    return QDate();
  }
  return prescription->getValidUntil(examined_at.date());
}

void MedicalExamination::verifyAppointment(
    const Appointment &appointment) const {
  if (appointment.getId() != appointment_id ||
      appointment.getPatientId() != patient_id ||
      appointment.getDoctorId() != doctor_id ||
      appointment.getStart().date() != examined_at.date()) {
    throw ValidationException(
        QStringLiteral("Часът не съответства на прегледа."),
        appointment.describe());
  }
  if (!appointment.isActive()) {
    throw ValidationException(QStringLiteral("Часът е отменен."),
                              appointment.describe());
  }
}

void MedicalExamination::cancel(const QString &reason_arg) {
  if (status == Status::Cancelled) {
    throw ReadOnlyRecordException(QStringLiteral("Прегледът вече е анулиран."),
                                  cancel_reason);
  }
  const QString reason = reason_arg.trimmed();
  if (reason.isEmpty()) {
    throw ValidationException(
        QStringLiteral("Причината за анулиране е задължителна."));
  }
  status = Status::Cancelled;
  cancel_reason = reason;
  cancelled_at = QDateTime::currentDateTime();
}

} // namespace medoffice
