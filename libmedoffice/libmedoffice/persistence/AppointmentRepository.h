#ifndef LIBMEDOFFICE_APPOINTMENT_REPOSITORY_H
#define LIBMEDOFFICE_APPOINTMENT_REPOSITORY_H
#include <libmedoffice/domain/Appointment.h>
#include <QDate>
#include <QList>
#include <QSqlDatabase>
#include <optional>
namespace medoffice {
class AppointmentRepository {
public:
  explicit AppointmentRepository(const QSqlDatabase &db_arg);

  // returns the new id
  qint64 insert(const Appointment &appointment);
  void updateStatus(const Appointment &appointment);
  // start and duration, after reschedule()
  void updateTime(const Appointment &appointment);

  std::optional<Appointment> find(qint64 id) const;
  // active ones of the doctor or the patient; patient_id 0 = doctor only
  QList<Appointment> findForScheduling(qint64 doctor_id, qint64 patient_id,
                                       const QDate &from_date) const;
  // from the start of from_date on
  QList<Appointment> findActiveForPatient(qint64 patient_id,
                                          const QDate &from_date) const;
  // includes cancelled ones
  QList<Appointment> findForDoctorOn(qint64 doctor_id,
                                     const QDate &date) const;

private:
  QSqlDatabase db;
  QList<Appointment> loadAppointments(QSqlQuery &query) const;
};
} // namespace medoffice
#endif
