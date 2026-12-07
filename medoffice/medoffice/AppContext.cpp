#include <medoffice/AppContext.h>
namespace medoffice::gui {

AppContext::AppContext(const QString &db_path_arg, const QSqlDatabase &db_arg)
    : db_path(db_path_arg), patients(db_arg), doctors(db_arg),
      appointments(db_arg), examinations(db_arg), icd_catalog(db_arg),
      specialty_catalog(db_arg), tasks() {}

const QString &AppContext::getDbPath() const { return db_path; }

PatientRepository &AppContext::getPatientRepository() { return patients; }

DoctorRepository &AppContext::getDoctorRepository() { return doctors; }

AppointmentRepository &AppContext::getAppointmentRepository() {
  return appointments;
}

ExaminationRepository &AppContext::getExaminationRepository() {
  return examinations;
}

const SqlIcdCatalog &AppContext::getIcdCatalog() const { return icd_catalog; }

const SqlSpecialtyCatalog &AppContext::getSpecialtyCatalog() const {
  return specialty_catalog;
}

TaskManager &AppContext::getTaskManager() { return tasks; }

} // namespace medoffice::gui
