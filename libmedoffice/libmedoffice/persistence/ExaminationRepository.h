#ifndef LIBMEDOFFICE_EXAMINATION_REPOSITORY_H
#define LIBMEDOFFICE_EXAMINATION_REPOSITORY_H
#include <libmedoffice/domain/examination/MedicalExamination.h>
#include <QDate>
#include <QList>
#include <QSqlDatabase>
#include <optional>
namespace medoffice {
class ExaminationRepository {
public:
  explicit ExaminationRepository(const QSqlDatabase &db_arg);

  // one transaction with the prescription, returns the new number
  qint64 insert(const MedicalExamination &examination);
  // throws ReadOnlyRecordException if it's already cancelled
  void updateCancellation(const MedicalExamination &examination);

  std::optional<MedicalExamination> find(qint64 number) const;
  // 0 or invalid date = no filter, both dates inclusive
  QList<MedicalExamination> filter(qint64 patient_id, qint64 doctor_id,
                                   const QDate &from_date,
                                   const QDate &to_date) const;
  // issued sheets only
  QList<MedicalExamination> findIssuedForPatient(qint64 patient_id) const;

private:
  QSqlDatabase db;
  void writePrescription(qint64 number, const Prescription &prescription);
  QList<MedicalExamination> loadExaminations(QSqlQuery &query) const;
  std::optional<Prescription> loadPrescription(qint64 number) const;
};
} // namespace medoffice
#endif
