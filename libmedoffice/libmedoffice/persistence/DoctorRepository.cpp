#include <libmedoffice/details/SearchText.h>
#include <libmedoffice/details/Sql.h>
#include <libmedoffice/persistence/DoctorRepository.h>
namespace medoffice {
namespace {

const QString select_doctors = QStringLiteral(
    "SELECT id, first_name, middle_name, last_name, phone, address, uin, "
    "specialty_code, specialty_name, default_duration FROM doctors ");

constexpr int msecs_per_minute = 60 * 1000;

// stored as minutes since midnight
int minuteOfDay(const QTime &time) {
  return time.msecsSinceStartOfDay() / msecs_per_minute;
}

QTime timeFromMinute(int minute) {
  return QTime::fromMSecsSinceStartOfDay(minute * msecs_per_minute);
}

void bindDoctorFields(QSqlQuery &query, const Doctor &doctor) {
  query.addBindValue(textToSql(doctor.getFirstName()));
  query.addBindValue(textToSql(doctor.getMiddleName()));
  query.addBindValue(textToSql(doctor.getLastName()));
  query.addBindValue(textToSql(doctor.getPhone()));
  query.addBindValue(textToSql(doctor.getAddress()));
  query.addBindValue(doctor.getUin());
  query.addBindValue(textToSql(doctor.getSpecialty().getCode()));
  query.addBindValue(textToSql(doctor.getSpecialty().getName()));
  query.addBindValue(doctor.getDefaultAppointmentDuration());
  query.addBindValue(textToSql(searchNames(
      doctor.getFirstName(), doctor.getMiddleName(), doctor.getLastName())));
}

} // namespace

DoctorRepository::DoctorRepository(const QSqlDatabase &db_arg) : db(db_arg) {}

qint64 DoctorRepository::insert(const Doctor &doctor) {
  if (doctor.getId() != 0) {
    throw PersistenceException(QStringLiteral("Записът вече е запазен."),
                               QString::number(doctor.getId()));
  }
  SqlTransaction transaction(db);
  verifyUniqueUin(doctor);
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("INSERT INTO doctors (first_name, middle_name, "
                         "last_name, phone, address, uin, specialty_code, "
                         "specialty_name, default_duration, search_names) "
                         "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
  bindDoctorFields(query, doctor);
  execQuery(query);
  const qint64 id = query.lastInsertId().toLongLong();
  writeWorkingHours(id, doctor);
  transaction.commit();
  return id;
}

void DoctorRepository::update(const Doctor &doctor) {
  if (doctor.getId() == 0) {
    throw PersistenceException(QStringLiteral("Записът не е запазен."));
  }
  SqlTransaction transaction(db);
  verifyUniqueUin(doctor);
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("UPDATE doctors SET first_name = ?, "
                         "middle_name = ?, last_name = ?, phone = ?, "
                         "address = ?, uin = ?, specialty_code = ?, "
                         "specialty_name = ?, "
                         "default_duration = ?, search_names = ? "
                         "WHERE id = ?"));
  bindDoctorFields(query, doctor);
  query.addBindValue(doctor.getId());
  execQuery(query);
  if (query.numRowsAffected() == 0) {
    throw PersistenceException(QStringLiteral("Записът не съществува."),
                               QString::number(doctor.getId()));
  }
  QSqlQuery remove = prepareQuery(
      db, QStringLiteral(
              "DELETE FROM doctor_working_intervals WHERE doctor_id = ?"));
  remove.addBindValue(doctor.getId());
  execQuery(remove);
  writeWorkingHours(doctor.getId(), doctor);
  transaction.commit();
}

std::optional<Doctor> DoctorRepository::find(qint64 id) const {
  QSqlQuery query =
      prepareQuery(db, select_doctors + QStringLiteral("WHERE id = ?"));
  query.addBindValue(id);
  execQuery(query);
  const QList<Doctor> doctors = loadDoctors(query);
  return doctors.isEmpty() ? std::nullopt
                           : std::optional<Doctor>(doctors.first());
}

QList<Doctor> DoctorRepository::search(const QString &text) const {
  // same name rule as the patient search
  QStringList conditions;
  QVariantList values;
  for (const QString &word : searchWords(text)) {
    conditions.append(QStringLiteral("instr(search_names, ?) > 0"));
    values << QLatin1Char(' ') + word;
  }
  QString sql = select_doctors;
  if (!conditions.isEmpty()) {
    sql += QStringLiteral("WHERE ") + conditions.join(QStringLiteral(" AND "));
  }
  sql += QStringLiteral(" ORDER BY id");
  QSqlQuery query = prepareQuery(db, sql);
  for (const QVariant &value : values) {
    query.addBindValue(value);
  }
  execQuery(query);
  return loadDoctors(query);
}

void DoctorRepository::verifyUniqueUin(const Doctor &doctor) const {
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("SELECT 1 FROM doctors WHERE uin = ? AND id <> ?"));
  query.addBindValue(doctor.getUin());
  query.addBindValue(doctor.getId());
  execQuery(query);
  if (query.next()) {
    throw PersistenceException(
        QStringLiteral("Лекар с този УИН вече съществува."), doctor.getUin());
  }
}

void DoctorRepository::writeWorkingHours(qint64 id, const Doctor &doctor) {
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("INSERT INTO doctor_working_intervals (doctor_id, "
                         "day, start_minute, end_minute) "
                         "VALUES (?, ?, ?, ?)"));
  for (int day = Qt::Monday; day <= Qt::Sunday; day++) {
    for (const TimeInterval &interval :
         doctor.getWorkingHours().viewHoursOnDay(
             static_cast<Qt::DayOfWeek>(day))) {
      query.addBindValue(id);
      query.addBindValue(day);
      query.addBindValue(minuteOfDay(interval.getStart()));
      query.addBindValue(minuteOfDay(interval.getEnd()));
      execQuery(query);
    }
  }
}

QList<Doctor> DoctorRepository::loadDoctors(QSqlQuery &query) const {
  QList<Doctor> doctors;
  while (query.next()) {
    doctors.append(Doctor(query.value(0).toLongLong(),
                          query.value(1).toString(), query.value(2).toString(),
                          query.value(3).toString(), query.value(4).toString(),
                          query.value(5).toString(), query.value(6).toString(),
                          Specialty(query.value(7).toString(),
                                    query.value(8).toString()),
                          query.value(9).toInt()));
  }
  for (Doctor &doctor : doctors) {
    doctor.setWorkingHours(loadWorkingHours(doctor.getId()));
  }
  return doctors;
}

WorkingHours DoctorRepository::loadWorkingHours(qint64 id) const {
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("SELECT day, start_minute, end_minute "
                         "FROM doctor_working_intervals WHERE doctor_id = ? "
                         "ORDER BY day, start_minute"));
  query.addBindValue(id);
  execQuery(query);
  WorkingHours hours;
  while (query.next()) {
    hours.addInterval(static_cast<Qt::DayOfWeek>(query.value(0).toInt()),
                      TimeInterval(timeFromMinute(query.value(1).toInt()),
                                   timeFromMinute(query.value(2).toInt())));
  }
  return hours;
}

} // namespace medoffice
