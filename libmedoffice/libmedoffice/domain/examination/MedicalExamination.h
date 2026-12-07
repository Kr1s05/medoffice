#ifndef LIBMEDOFFICE_MEDICAL_EXAMINATION_H
#define LIBMEDOFFICE_MEDICAL_EXAMINATION_H
#include <libmedoffice/domain/Appointment.h>
#include <libmedoffice/domain/examination/Diagnosis.h>
#include <libmedoffice/domain/examination/Prescription.h>
#include <QDate>
#include <QDateTime>
#include <QString>
#include <optional>
namespace medoffice {
// outpatient sheet, can only be cancelled once saved
class MedicalExamination {
public:
  enum class Status { Issued, Cancelled };
  // loaded from the db, appointment 0 for a walk-in
  MedicalExamination(qint64 number_arg, qint64 patient_id_arg,
                     qint64 doctor_id_arg, qint64 appointment_id_arg,
                     const QDateTime &examined_at_arg,
                     const QDateTime &entered_at_arg,
                     const QString &symptoms_arg, const QString &anamnesis_arg,
                     const QString &objective_status_arg,
                     const Diagnosis &diagnosis_arg,
                     const QString &treatment_arg,
                     const std::optional<Prescription> &prescription_arg,
                     Status status_arg, const QString &cancel_reason_arg,
                     const QDateTime &cancelled_at_arg);
  // new sheet, examined_at can be in the past but not the future
  MedicalExamination(qint64 patient_id_arg, qint64 doctor_id_arg,
                     qint64 appointment_id_arg,
                     const QDateTime &examined_at_arg,
                     const QString &symptoms_arg, const QString &anamnesis_arg,
                     const QString &objective_status_arg,
                     const Diagnosis &diagnosis_arg,
                     const QString &treatment_arg,
                     const std::optional<Prescription> &prescription_arg);

  // running number = db id, 0 until saved
  qint64 getNumber() const;
  qint64 getPatientId() const;
  qint64 getDoctorId() const;
  qint64 getAppointmentId() const;
  const QDateTime &getExaminedAt() const;
  const QDateTime &getEnteredAt() const;
  const QString &getSymptoms() const;
  const QString &getAnamnesis() const;
  const QString &getObjectiveStatus() const;
  const Diagnosis &getDiagnosis() const;
  const QString &getTreatment() const;
  const std::optional<Prescription> &getPrescription() const;
  Status getStatus() const;
  // empty while the sheet is still issued
  const QString &getCancelReason() const;
  const QDateTime &getCancelledAt() const;

  bool isWalkIn() const;
  bool isIssued() const;
  // invalid QDate if there's no prescription
  QDate getPrescriptionValidUntil() const;

  // throws if the appointment doesn't match or is cancelled
  void verifyAppointment(const Appointment &appointment) const;
  // needs a reason; throws ReadOnlyRecordException if already cancelled
  void cancel(const QString &reason_arg);

private:
  qint64 number, patient_id, doctor_id, appointment_id;
  QDateTime examined_at, entered_at;
  QString symptoms, anamnesis, objective_status;
  Diagnosis diagnosis;
  QString treatment;
  std::optional<Prescription> prescription;
  Status status;
  QString cancel_reason;
  QDateTime cancelled_at;
  static qint64 validateAppointmentId(qint64 appointment_id_arg);
  static QDateTime validateExaminedAt(const QDateTime &examined_at_arg);
  static QDateTime validateNotFuture(const QDateTime &examined_at_arg);
  static QString validateRequired(const QString &text, const QString &field);
};
} // namespace medoffice
#endif
