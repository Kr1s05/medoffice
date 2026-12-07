#ifndef MEDOFFICE_APP_CONTEXT_H
#define MEDOFFICE_APP_CONTEXT_H
#include <libmedoffice/persistence/AppointmentRepository.h>
#include <libmedoffice/persistence/DoctorRepository.h>
#include <libmedoffice/persistence/ExaminationRepository.h>
#include <libmedoffice/persistence/PatientRepository.h>
#include <libmedoffice/persistence/SqlIcdCatalog.h>
#include <libmedoffice/persistence/SqlSpecialtyCatalog.h>
#include <libmedoffice/tasks/TaskManager.h>
#include <QSqlDatabase>
#include <QString>
namespace medoffice::gui {
// holds the repositories and the task manager
class AppContext {
public:
  AppContext(const QString &db_path_arg, const QSqlDatabase &db_arg);
  AppContext(const AppContext &) = delete;
  AppContext &operator=(const AppContext &) = delete;

  // background tasks open their own connection with this
  const QString &getDbPath() const;
  PatientRepository &getPatientRepository();
  DoctorRepository &getDoctorRepository();
  AppointmentRepository &getAppointmentRepository();
  ExaminationRepository &getExaminationRepository();
  const SqlIcdCatalog &getIcdCatalog() const;
  const SqlSpecialtyCatalog &getSpecialtyCatalog() const;
  TaskManager &getTaskManager();

private:
  QString db_path;
  PatientRepository patients;
  DoctorRepository doctors;
  AppointmentRepository appointments;
  ExaminationRepository examinations;
  SqlIcdCatalog icd_catalog;
  SqlSpecialtyCatalog specialty_catalog;
  TaskManager tasks;
};
} // namespace medoffice::gui
#endif
