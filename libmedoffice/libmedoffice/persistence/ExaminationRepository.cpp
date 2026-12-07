#include <libmedoffice/details/Sql.h>
#include <libmedoffice/exceptions/ReadOnlyRecordException.h>
#include <libmedoffice/persistence/ExaminationRepository.h>
namespace medoffice {
namespace {

const QString select_examinations = QStringLiteral(
    "SELECT id, patient_id, doctor_id, appointment_id, examined_at, "
    "entered_at, symptoms, anamnesis, objective_status, diagnosis_code, "
    "diagnosis_name, treatment, status, cancel_reason, cancelled_at "
    "FROM examinations ");
const QString newest_first =
    QStringLiteral(" ORDER BY examined_at DESC, id DESC");

} // namespace

ExaminationRepository::ExaminationRepository(const QSqlDatabase &db_arg)
    : db(db_arg) {}

qint64 ExaminationRepository::insert(const MedicalExamination &examination) {
  if (examination.getNumber() != 0) {
    throw PersistenceException(QStringLiteral("Записът вече е запазен."),
                               QString::number(examination.getNumber()));
  }
  SqlTransaction transaction(db);
  QSqlQuery query = prepareQuery(
      db, QStringLiteral(
              "INSERT INTO examinations (patient_id, doctor_id, "
              "appointment_id, examined_at, entered_at, symptoms, anamnesis, "
              "objective_status, diagnosis_code, diagnosis_name, treatment, "
              "status, cancel_reason, cancelled_at) "
              "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
  query.addBindValue(examination.getPatientId());
  query.addBindValue(examination.getDoctorId());
  query.addBindValue(idToSql(examination.getAppointmentId()));
  query.addBindValue(dateTimeToSql(examination.getExaminedAt()));
  query.addBindValue(dateTimeToSql(examination.getEnteredAt()));
  query.addBindValue(textToSql(examination.getSymptoms()));
  query.addBindValue(textToSql(examination.getAnamnesis()));
  query.addBindValue(textToSql(examination.getObjectiveStatus()));
  query.addBindValue(examination.getDiagnosis().getCode());
  query.addBindValue(textToSql(examination.getDiagnosis().getName()));
  query.addBindValue(textToSql(examination.getTreatment()));
  query.addBindValue(static_cast<int>(examination.getStatus()));
  query.addBindValue(textToSql(examination.getCancelReason()));
  query.addBindValue(dateTimeToSql(examination.getCancelledAt()));
  execQuery(query);
  const qint64 number = query.lastInsertId().toLongLong();
  if (examination.getPrescription().has_value()) {
    writePrescription(number, *examination.getPrescription());
  }
  transaction.commit();
  return number;
}

void ExaminationRepository::updateCancellation(
    const MedicalExamination &examination) {
  if (examination.getNumber() == 0) {
    throw PersistenceException(QStringLiteral("Записът не е запазен."));
  }
  if (examination.isIssued()) {
    throw PersistenceException(QStringLiteral("Прегледът не е анулиран."),
                               QString::number(examination.getNumber()));
  }
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("UPDATE examinations SET status = ?, "
                         "cancel_reason = ?, cancelled_at = ? "
                         "WHERE id = ? AND status = ?"));
  query.addBindValue(static_cast<int>(examination.getStatus()));
  query.addBindValue(textToSql(examination.getCancelReason()));
  query.addBindValue(dateTimeToSql(examination.getCancelledAt()));
  query.addBindValue(examination.getNumber());
  query.addBindValue(static_cast<int>(MedicalExamination::Status::Issued));
  execQuery(query);
  if (query.numRowsAffected() == 0) {
    if (find(examination.getNumber()).has_value()) {
      throw ReadOnlyRecordException(
          QStringLiteral("Прегледът вече е анулиран."),
          QString::number(examination.getNumber()));
    }
    throw PersistenceException(QStringLiteral("Записът не съществува."),
                               QString::number(examination.getNumber()));
  }
}

std::optional<MedicalExamination>
ExaminationRepository::find(qint64 number) const {
  QSqlQuery query =
      prepareQuery(db, select_examinations + QStringLiteral("WHERE id = ?"));
  query.addBindValue(number);
  execQuery(query);
  const QList<MedicalExamination> examinations = loadExaminations(query);
  return examinations.isEmpty()
             ? std::nullopt
             : std::optional<MedicalExamination>(examinations.first());
}

QList<MedicalExamination>
ExaminationRepository::filter(qint64 patient_id, qint64 doctor_id,
                              const QDate &from_date,
                              const QDate &to_date) const {
  QStringList conditions;
  QVariantList values;
  if (patient_id != 0) {
    conditions.append(QStringLiteral("patient_id = ?"));
    values << patient_id;
  }
  if (doctor_id != 0) {
    conditions.append(QStringLiteral("doctor_id = ?"));
    values << doctor_id;
  }
  if (from_date.isValid()) {
    conditions.append(QStringLiteral("examined_at >= ?"));
    values << dateToSql(from_date);
  }
  if (to_date.isValid()) {
    conditions.append(QStringLiteral("examined_at < ?"));
    values << dateToSql(to_date.addDays(1));
  }
  QString sql = select_examinations;
  if (!conditions.isEmpty()) {
    sql += QStringLiteral("WHERE ") + conditions.join(QStringLiteral(" AND "));
  }
  sql += newest_first;
  QSqlQuery query = prepareQuery(db, sql);
  for (const QVariant &value : values) {
    query.addBindValue(value);
  }
  execQuery(query);
  return loadExaminations(query);
}

QList<MedicalExamination>
ExaminationRepository::findIssuedForPatient(qint64 patient_id) const {
  QSqlQuery query = prepareQuery(
      db, select_examinations +
              QStringLiteral("WHERE patient_id = ? AND status = ?") +
              newest_first);
  query.addBindValue(patient_id);
  query.addBindValue(static_cast<int>(MedicalExamination::Status::Issued));
  execQuery(query);
  return loadExaminations(query);
}

void ExaminationRepository::writePrescription(
    qint64 number, const Prescription &prescription) {
  QSqlQuery header = prepareQuery(
      db, QStringLiteral("INSERT INTO prescriptions (examination_id, mode, "
                         "dispensings) VALUES (?, ?, ?)"));
  header.addBindValue(number);
  header.addBindValue(static_cast<int>(prescription.getMode()));
  header.addBindValue(prescription.getDispensings());
  execQuery(header);

  QSqlQuery medication = prepareQuery(
      db, QStringLiteral(
              "INSERT INTO medications (examination_id, position, name, "
              "quantity, dose, frequency, duration, note) "
              "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"));
  const QList<Medication> &medications = prescription.getMedications();
  for (qsizetype i = 0; i < medications.size(); i++) {
    const Medication &m = medications[i];
    medication.addBindValue(number);
    medication.addBindValue(i);
    medication.addBindValue(textToSql(m.getName()));
    medication.addBindValue(m.getQuantity());
    medication.addBindValue(textToSql(m.getDose()));
    medication.addBindValue(textToSql(m.getFrequency()));
    medication.addBindValue(textToSql(m.getDuration()));
    medication.addBindValue(textToSql(m.getNote()));
    execQuery(medication);
  }
}

QList<MedicalExamination>
ExaminationRepository::loadExaminations(QSqlQuery &query) const {
  QList<MedicalExamination> examinations;
  while (query.next()) {
    const qint64 number = query.value(0).toLongLong();
    examinations.append(MedicalExamination(
        number, query.value(1).toLongLong(), query.value(2).toLongLong(),
        idFromSql(query.value(3)), dateTimeFromSql(query.value(4)),
        dateTimeFromSql(query.value(5)), query.value(6).toString(),
        query.value(7).toString(), query.value(8).toString(),
        Diagnosis(query.value(9).toString(), query.value(10).toString()),
        query.value(11).toString(), loadPrescription(number),
        static_cast<MedicalExamination::Status>(query.value(12).toInt()),
        query.value(13).toString(), dateTimeFromSql(query.value(14))));
  }
  return examinations;
}

std::optional<Prescription>
ExaminationRepository::loadPrescription(qint64 number) const {
  QSqlQuery header = prepareQuery(
      db, QStringLiteral("SELECT mode, dispensings FROM prescriptions "
                         "WHERE examination_id = ?"));
  header.addBindValue(number);
  execQuery(header);
  if (!header.next()) {
    return std::nullopt;
  }
  const auto mode =
      static_cast<Prescription::DispensingMode>(header.value(0).toInt());
  const int dispensings = header.value(1).toInt();

  QSqlQuery query = prepareQuery(
      db, QStringLiteral("SELECT name, quantity, dose, frequency, duration, "
                         "note FROM medications "
                         "WHERE examination_id = ? ORDER BY position"));
  query.addBindValue(number);
  execQuery(query);
  QList<Medication> medications;
  while (query.next()) {
    medications.append(Medication(
        query.value(0).toString(), query.value(1).toInt(),
        query.value(2).toString(), query.value(3).toString(),
        query.value(4).toString(), query.value(5).toString()));
  }
  return Prescription(mode, dispensings, medications);
}

} // namespace medoffice
