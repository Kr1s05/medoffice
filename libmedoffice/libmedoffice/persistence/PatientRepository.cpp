#include <libmedoffice/details/SearchText.h>
#include <libmedoffice/details/Sql.h>
#include <libmedoffice/persistence/PatientRepository.h>
#include <algorithm>
namespace medoffice {
namespace {

const QString select_patients = QStringLiteral(
    "SELECT id, first_name, middle_name, last_name, phone, address, egn "
    "FROM patients ");

} // namespace

PatientRepository::PatientRepository(const QSqlDatabase &db_arg)
    : db(db_arg) {}

qint64 PatientRepository::insert(const Patient &patient) {
  if (patient.getId() != 0) {
    throw PersistenceException(QStringLiteral("Записът вече е запазен."),
                               QString::number(patient.getId()));
  }
  SqlTransaction transaction(db);
  verifyUniqueEgn(patient);
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("INSERT INTO patients (first_name, middle_name, "
                         "last_name, phone, address, egn, search_names) "
                         "VALUES (?, ?, ?, ?, ?, ?, ?)"));
  query.addBindValue(textToSql(patient.getFirstName()));
  query.addBindValue(textToSql(patient.getMiddleName()));
  query.addBindValue(textToSql(patient.getLastName()));
  query.addBindValue(textToSql(patient.getPhone()));
  query.addBindValue(textToSql(patient.getAddress()));
  query.addBindValue(patient.identifier());
  query.addBindValue(textToSql(searchNames(patient.getFirstName(),
                                           patient.getMiddleName(),
                                           patient.getLastName())));
  execQuery(query);
  const qint64 id = query.lastInsertId().toLongLong();
  writeChildren(id, patient);
  transaction.commit();
  return id;
}

void PatientRepository::update(const Patient &patient) {
  if (patient.getId() == 0) {
    throw PersistenceException(QStringLiteral("Записът не е запазен."));
  }
  SqlTransaction transaction(db);
  verifyUniqueEgn(patient);
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("UPDATE patients SET first_name = ?, "
                         "middle_name = ?, last_name = ?, phone = ?, "
                         "address = ?, egn = ?, search_names = ? "
                         "WHERE id = ?"));
  query.addBindValue(textToSql(patient.getFirstName()));
  query.addBindValue(textToSql(patient.getMiddleName()));
  query.addBindValue(textToSql(patient.getLastName()));
  query.addBindValue(textToSql(patient.getPhone()));
  query.addBindValue(textToSql(patient.getAddress()));
  query.addBindValue(patient.identifier());
  query.addBindValue(textToSql(searchNames(patient.getFirstName(),
                                           patient.getMiddleName(),
                                           patient.getLastName())));
  query.addBindValue(patient.getId());
  execQuery(query);
  if (query.numRowsAffected() == 0) {
    throw PersistenceException(QStringLiteral("Записът не съществува."),
                               QString::number(patient.getId()));
  }
  for (const QString &table : {QStringLiteral("patient_allergies"),
                               QStringLiteral("patient_conditions")}) {
    QSqlQuery remove = prepareQuery(
        db, QStringLiteral("DELETE FROM %1 WHERE patient_id = ?").arg(table));
    remove.addBindValue(patient.getId());
    execQuery(remove);
  }
  writeChildren(patient.getId(), patient);
  transaction.commit();
}

std::optional<Patient> PatientRepository::find(qint64 id) const {
  QSqlQuery query = prepareQuery(db, select_patients + QStringLiteral("WHERE id = ?"));
  query.addBindValue(id);
  execQuery(query);
  const QList<Patient> patients = loadPatients(query);
  return patients.isEmpty() ? std::nullopt
                            : std::optional<Patient>(patients.first());
}

std::optional<Patient> PatientRepository::findByEgn(const QString &egn) const {
  QSqlQuery query = prepareQuery(db, select_patients + QStringLiteral("WHERE egn = ?"));
  query.addBindValue(egn);
  execQuery(query);
  const QList<Patient> patients = loadPatients(query);
  return patients.isEmpty() ? std::nullopt
                            : std::optional<Patient>(patients.first());
}

QList<Patient> PatientRepository::search(const QString &text) const {
  const QString trimmed = text.trimmed();
  QStringList conditions;
  QVariantList values;
  if (!trimmed.isEmpty() &&
      std::all_of(trimmed.cbegin(), trimmed.cend(),
                  [](QChar c) { return c.isDigit(); })) {
    conditions.append(QStringLiteral("substr(egn, 1, length(?)) = ?"));
    values << trimmed << trimmed;
  } else {
    for (const QString &word : searchWords(trimmed)) {
      conditions.append(QStringLiteral("instr(search_names, ?) > 0"));
      values << QLatin1Char(' ') + word;
    }
  }
  QString sql = select_patients;
  if (!conditions.isEmpty()) {
    sql += QStringLiteral("WHERE ") + conditions.join(QStringLiteral(" AND "));
  }
  sql += QStringLiteral(" ORDER BY id");
  QSqlQuery query = prepareQuery(db, sql);
  for (const QVariant &value : values) {
    query.addBindValue(value);
  }
  execQuery(query);
  return loadPatients(query);
}

void PatientRepository::verifyUniqueEgn(const Patient &patient) const {
  QSqlQuery query = prepareQuery(
      db, QStringLiteral("SELECT 1 FROM patients WHERE egn = ? AND id <> ?"));
  query.addBindValue(patient.identifier());
  query.addBindValue(patient.getId());
  execQuery(query);
  if (query.next()) {
    throw PersistenceException(
        QStringLiteral("Пациент с това ЕГН вече съществува."),
        patient.identifier());
  }
}

void PatientRepository::writeChildren(qint64 id, const Patient &patient) {
  QSqlQuery allergy = prepareQuery(
      db, QStringLiteral("INSERT INTO patient_allergies (patient_id, "
                         "position, allergen, reaction, severity) "
                         "VALUES (?, ?, ?, ?, ?)"));
  const QList<Allergy> &allergies = patient.getAllergies();
  for (qsizetype i = 0; i < allergies.size(); i++) {
    allergy.addBindValue(id);
    allergy.addBindValue(i);
    allergy.addBindValue(textToSql(allergies[i].getAllergen()));
    allergy.addBindValue(textToSql(allergies[i].getReaction()));
    allergy.addBindValue(static_cast<int>(allergies[i].getSeverity()));
    execQuery(allergy);
  }
  QSqlQuery condition = prepareQuery(
      db, QStringLiteral("INSERT INTO patient_conditions (patient_id, "
                         "position, description, start_date) "
                         "VALUES (?, ?, ?, ?)"));
  const QList<Condition> &conditions = patient.getConditions();
  for (qsizetype i = 0; i < conditions.size(); i++) {
    condition.addBindValue(id);
    condition.addBindValue(i);
    condition.addBindValue(textToSql(conditions[i].getDescription()));
    condition.addBindValue(dateToSql(conditions[i].getStartDate()));
    execQuery(condition);
  }
}

QList<Patient> PatientRepository::loadPatients(QSqlQuery &query) const {
  QList<Patient> patients;
  while (query.next()) {
    patients.append(Patient(query.value(0).toLongLong(),
                            query.value(1).toString(),
                            query.value(2).toString(),
                            query.value(3).toString(),
                            query.value(4).toString(),
                            query.value(5).toString(),
                            Egn(query.value(6).toString())));
  }
  for (Patient &patient : patients) {
    loadChildren(patient);
  }
  return patients;
}

void PatientRepository::loadChildren(Patient &patient) const {
  QSqlQuery allergy = prepareQuery(
      db, QStringLiteral("SELECT allergen, reaction, severity "
                         "FROM patient_allergies WHERE patient_id = ? "
                         "ORDER BY position"));
  allergy.addBindValue(patient.getId());
  execQuery(allergy);
  while (allergy.next()) {
    patient.addAllergy(Allergy(
        allergy.value(0).toString(), allergy.value(1).toString(),
        static_cast<Allergy::Severity>(allergy.value(2).toInt())));
  }
  QSqlQuery condition = prepareQuery(
      db, QStringLiteral("SELECT description, start_date "
                         "FROM patient_conditions WHERE patient_id = ? "
                         "ORDER BY position"));
  condition.addBindValue(patient.getId());
  execQuery(condition);
  while (condition.next()) {
    patient.addCondition(Condition(condition.value(0).toString(),
                                   dateFromSql(condition.value(1))));
  }
}

} // namespace medoffice
