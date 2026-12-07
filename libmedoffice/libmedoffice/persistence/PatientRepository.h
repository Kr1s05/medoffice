#ifndef LIBMEDOFFICE_PATIENT_REPOSITORY_H
#define LIBMEDOFFICE_PATIENT_REPOSITORY_H
#include <libmedoffice/domain/patient/Patient.h>
#include <QList>
#include <QSqlDatabase>
#include <QString>
#include <optional>
namespace medoffice {
class PatientRepository {
public:
  explicit PatientRepository(const QSqlDatabase &db_arg);

  // returns the new id; throws if the ЕГН is already used
  qint64 insert(const Patient &patient);
  // allergy and condition lists are replaced
  void update(const Patient &patient);

  std::optional<Patient> find(qint64 id) const;
  std::optional<Patient> findByEgn(const QString &egn) const;
  // digits = ЕГН prefix, otherwise match the start of the names
  QList<Patient> search(const QString &text) const;

private:
  QSqlDatabase db;
  void verifyUniqueEgn(const Patient &patient) const;
  void writeChildren(qint64 id, const Patient &patient);
  QList<Patient> loadPatients(QSqlQuery &query) const;
  void loadChildren(Patient &patient) const;
};
} // namespace medoffice
#endif
