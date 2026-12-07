#include <libmedoffice/details/Sql.h>
#include <libmedoffice/persistence/AppointmentRepository.h>
namespace medoffice {
namespace {

const QString select_appointments =
    QStringLiteral("SELECT id, patient_id, doctor_id, start, duration, "
                   "status, cancelled_at FROM appointments ");
const QString order_by_start = QStringLiteral(" ORDER BY start, id");

} // namespace

AppointmentRepository::AppointmentRepository(const QSqlDatabase &db_arg)
    : db(db_arg) {}

qint64 AppointmentRepository::insert(const Appointment &appointment) {
  if (appointment.getId() != 0) {
    throw PersistenceException(QStringLiteral("Записът вече е запазен."),
                               QString::number(appointment.getId()));
  }
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("INSERT INTO appointments (patient_id, doctor_id, "
                         "start, duration, status, cancelled_at) "
                         "VALUES (?, ?, ?, ?, ?, ?)"));
  query.addBindValue(appointment.getPatientId());
  query.addBindValue(appointment.getDoctorId());
  query.addBindValue(dateTimeToSql(appointment.getStart()));
  query.addBindValue(appointment.getDuration());
  query.addBindValue(static_cast<int>(appointment.getStatus()));
  query.addBindValue(dateTimeToSql(appointment.getCancelledAt()));
  execQuery(query);
  return query.lastInsertId().toLongLong();
}

void AppointmentRepository::updateStatus(const Appointment &appointment) {
  if (appointment.getId() == 0) {
    throw PersistenceException(QStringLiteral("Записът не е запазен."));
  }
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("UPDATE appointments SET status = ?, "
                         "cancelled_at = ? WHERE id = ?"));
  query.addBindValue(static_cast<int>(appointment.getStatus()));
  query.addBindValue(dateTimeToSql(appointment.getCancelledAt()));
  query.addBindValue(appointment.getId());
  execQuery(query);
  if (query.numRowsAffected() == 0) {
    throw PersistenceException(QStringLiteral("Записът не съществува."),
                               QString::number(appointment.getId()));
  }
}

void AppointmentRepository::updateTime(const Appointment &appointment) {
  if (appointment.getId() == 0) {
    throw PersistenceException(QStringLiteral("Записът не е запазен."));
  }
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("UPDATE appointments SET start = ?, duration = ? "
                         "WHERE id = ?"));
  query.addBindValue(dateTimeToSql(appointment.getStart()));
  query.addBindValue(appointment.getDuration());
  query.addBindValue(appointment.getId());
  execQuery(query);
  if (query.numRowsAffected() == 0) {
    throw PersistenceException(QStringLiteral("Записът не съществува."),
                               QString::number(appointment.getId()));
  }
}

std::optional<Appointment> AppointmentRepository::find(qint64 id) const {
  QSqlQuery query =
      prepareQuery(db, select_appointments + QStringLiteral("WHERE id = ?"));
  query.addBindValue(id);
  execQuery(query);
  const QList<Appointment> appointments = loadAppointments(query);
  return appointments.isEmpty()
             ? std::nullopt
             : std::optional<Appointment>(appointments.first());
}

QList<Appointment>
AppointmentRepository::findForScheduling(qint64 doctor_id, qint64 patient_id,
                                         const QDate &from_date) const {
  QSqlQuery query = prepareQuery(
      db, select_appointments +
              QStringLiteral("WHERE status = ? AND start >= ? "
                             "AND (doctor_id = ? OR patient_id = ?)") +
              order_by_start);
  query.addBindValue(static_cast<int>(Appointment::Status::Active));
  query.addBindValue(dateToSql(from_date));
  query.addBindValue(doctor_id);
  query.addBindValue(patient_id);
  execQuery(query);
  return loadAppointments(query);
}

QList<Appointment>
AppointmentRepository::findActiveForPatient(qint64 patient_id,
                                            const QDate &from_date) const {
  QSqlQuery query = prepareQuery(
      db, select_appointments +
              QStringLiteral("WHERE status = ? AND start >= ? "
                             "AND patient_id = ?") +
              order_by_start);
  query.addBindValue(static_cast<int>(Appointment::Status::Active));
  query.addBindValue(dateToSql(from_date));
  query.addBindValue(patient_id);
  execQuery(query);
  return loadAppointments(query);
}

QList<Appointment>
AppointmentRepository::findForDoctorOn(qint64 doctor_id,
                                       const QDate &date) const {
  QSqlQuery query = prepareQuery(
      db, select_appointments +
              QStringLiteral("WHERE doctor_id = ? AND start >= ? "
                             "AND start < ?") +
              order_by_start);
  query.addBindValue(doctor_id);
  query.addBindValue(dateToSql(date));
  query.addBindValue(dateToSql(date.addDays(1)));
  execQuery(query);
  return loadAppointments(query);
}

QList<Appointment>
AppointmentRepository::loadAppointments(QSqlQuery &query) const {
  QList<Appointment> appointments;
  while (query.next()) {
    appointments.append(Appointment(
        query.value(0).toLongLong(), query.value(1).toLongLong(),
        query.value(2).toLongLong(), dateTimeFromSql(query.value(3)),
        query.value(4).toInt(),
        static_cast<Appointment::Status>(query.value(5).toInt()),
        dateTimeFromSql(query.value(6))));
  }
  return appointments;
}

} // namespace medoffice
