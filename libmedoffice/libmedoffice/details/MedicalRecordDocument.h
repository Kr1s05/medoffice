#ifndef LIBMEDOFFICE_MEDICAL_RECORD_DOCUMENT_H
#define LIBMEDOFFICE_MEDICAL_RECORD_DOCUMENT_H
#include <QDateTime>
#include <QHash>
#include <QList>
#include <QString>
#include <libmedoffice/domain/doctor/Doctor.h>
#include <libmedoffice/domain/examination/MedicalExamination.h>
#include <libmedoffice/domain/patient/Patient.h>
namespace medoffice {
class MedicalRecordDocument {
  // builds the medical history as HTML
public:
  MedicalRecordDocument(const Patient &patient_arg,
                        const QList<MedicalExamination> &examinations_arg,
                        const QHash<qint64, Doctor> &doctors_arg,
                        const QDateTime &generated_at_arg);

  QString toHtml() const;

private:
  Patient patient;
  QList<MedicalExamination> examinations;
  QHash<qint64, Doctor> doctors;
  QDateTime generated_at;

  QString summaryHtml() const;
  QString examinationHtml(const MedicalExamination &examination) const;
  QString doctorText(qint64 doctor_id) const;
};
} // namespace medoffice
#endif
