#ifndef LIBMEDOFFICE_DOCTOR_REPOSITORY_H
#define LIBMEDOFFICE_DOCTOR_REPOSITORY_H
#include <libmedoffice/domain/doctor/Doctor.h>
#include <QList>
#include <QSqlDatabase>
#include <QString>
#include <optional>
namespace medoffice {
// throws PersistenceException on db errors
class DoctorRepository {
public:
  explicit DoctorRepository(const QSqlDatabase &db_arg);

  // returns the new id; throws if the УИН is taken
  qint64 insert(const Doctor &doctor);
  // working hours get replaced
  void update(const Doctor &doctor);

  std::optional<Doctor> find(qint64 id) const;
  // each word has to match the start of a name; empty = everyone
  QList<Doctor> search(const QString &text) const;

private:
  QSqlDatabase db;
  void verifyUniqueUin(const Doctor &doctor) const;
  void writeWorkingHours(qint64 id, const Doctor &doctor);
  QList<Doctor> loadDoctors(QSqlQuery &query) const;
  WorkingHours loadWorkingHours(qint64 id) const;
};
} // namespace medoffice
#endif
