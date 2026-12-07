#include <libmedoffice/details/Sql.h>
#include <libmedoffice/persistence/DatabaseSchema.h>
#include <QStringList>
namespace medoffice {
namespace {

const QStringList &schemaStatements() {
  static const QStringList statements = {
      QStringLiteral(R"(
CREATE TABLE IF NOT EXISTS patients (
  id INTEGER PRIMARY KEY,
  first_name TEXT NOT NULL CHECK (first_name <> ''),
  middle_name TEXT NOT NULL CHECK (middle_name <> ''),
  last_name TEXT NOT NULL CHECK (last_name <> ''),
  phone TEXT NOT NULL,
  address TEXT NOT NULL,
  egn TEXT NOT NULL UNIQUE CHECK (length(egn) = 10),
  search_names TEXT NOT NULL
) STRICT)"),
      QStringLiteral(R"(
CREATE TABLE IF NOT EXISTS patient_allergies (
  patient_id INTEGER NOT NULL REFERENCES patients(id) ON DELETE CASCADE,
  position INTEGER NOT NULL,
  allergen TEXT NOT NULL,
  reaction TEXT NOT NULL,
  severity INTEGER NOT NULL CHECK (severity BETWEEN 0 AND 2),
  PRIMARY KEY (patient_id, position)
) STRICT)"),
      QStringLiteral(R"(
CREATE TABLE IF NOT EXISTS patient_conditions (
  patient_id INTEGER NOT NULL REFERENCES patients(id) ON DELETE CASCADE,
  position INTEGER NOT NULL,
  description TEXT NOT NULL,
  start_date TEXT,
  PRIMARY KEY (patient_id, position)
) STRICT)"),
      QStringLiteral(R"(
CREATE TABLE IF NOT EXISTS doctors (
  id INTEGER PRIMARY KEY,
  first_name TEXT NOT NULL CHECK (first_name <> ''),
  middle_name TEXT NOT NULL CHECK (middle_name <> ''),
  last_name TEXT NOT NULL CHECK (last_name <> ''),
  phone TEXT NOT NULL,
  address TEXT NOT NULL,
  uin TEXT NOT NULL UNIQUE CHECK (length(uin) = 10),
  specialty_code TEXT NOT NULL,
  specialty_name TEXT NOT NULL,
  default_duration INTEGER NOT NULL CHECK (default_duration > 0),
  search_names TEXT NOT NULL
) STRICT)"),
      QStringLiteral(R"(
CREATE TABLE IF NOT EXISTS doctor_working_intervals (
  doctor_id INTEGER NOT NULL REFERENCES doctors(id) ON DELETE CASCADE,
  day INTEGER NOT NULL CHECK (day BETWEEN 1 AND 7),
  start_minute INTEGER NOT NULL,
  end_minute INTEGER NOT NULL,
  CHECK (0 <= start_minute AND start_minute < end_minute
         AND end_minute < 1440),
  PRIMARY KEY (doctor_id, day, start_minute)
) STRICT)"),
      QStringLiteral(R"(
CREATE TABLE IF NOT EXISTS appointments (
  id INTEGER PRIMARY KEY,
  patient_id INTEGER NOT NULL REFERENCES patients(id),
  doctor_id INTEGER NOT NULL REFERENCES doctors(id),
  start TEXT NOT NULL,
  duration INTEGER NOT NULL CHECK (duration > 0),
  status INTEGER NOT NULL CHECK (status IN (0, 1)),
  cancelled_at TEXT
) STRICT)"),
      QStringLiteral("CREATE INDEX IF NOT EXISTS appointments_doctor_start "
                     "ON appointments (doctor_id, start)"),
      QStringLiteral("CREATE INDEX IF NOT EXISTS appointments_patient_start "
                     "ON appointments (patient_id, start)"),
      QStringLiteral(R"(
CREATE TABLE IF NOT EXISTS examinations (
  id INTEGER PRIMARY KEY,
  patient_id INTEGER NOT NULL REFERENCES patients(id),
  doctor_id INTEGER NOT NULL REFERENCES doctors(id),
  appointment_id INTEGER REFERENCES appointments(id),
  examined_at TEXT NOT NULL,
  entered_at TEXT NOT NULL,
  symptoms TEXT NOT NULL,
  anamnesis TEXT NOT NULL,
  objective_status TEXT NOT NULL,
  diagnosis_code TEXT NOT NULL,
  diagnosis_name TEXT NOT NULL,
  treatment TEXT NOT NULL,
  status INTEGER NOT NULL CHECK (status IN (0, 1)),
  cancel_reason TEXT NOT NULL,
  cancelled_at TEXT
) STRICT)"),
      QStringLiteral("CREATE INDEX IF NOT EXISTS examinations_patient "
                     "ON examinations (patient_id, examined_at)"),
      QStringLiteral("CREATE INDEX IF NOT EXISTS examinations_doctor "
                     "ON examinations (doctor_id, examined_at)"),
      // at most one prescription per examination
      QStringLiteral(R"(
CREATE TABLE IF NOT EXISTS prescriptions (
  examination_id INTEGER PRIMARY KEY REFERENCES examinations(id),
  mode INTEGER NOT NULL CHECK (mode IN (0, 1)),
  dispensings INTEGER NOT NULL
) STRICT)"),
      QStringLiteral(R"(
CREATE TABLE IF NOT EXISTS medications (
  examination_id INTEGER NOT NULL
    REFERENCES prescriptions(examination_id) ON DELETE CASCADE,
  position INTEGER NOT NULL,
  name TEXT NOT NULL,
  quantity INTEGER NOT NULL CHECK (quantity >= 1),
  dose TEXT NOT NULL,
  frequency TEXT NOT NULL,
  duration TEXT NOT NULL,
  note TEXT NOT NULL,
  PRIMARY KEY (examination_id, position)
) STRICT)"),
      // search_text is lowercase "code name"
      QStringLiteral(R"(
CREATE TABLE IF NOT EXISTS icd_codes (
  code TEXT PRIMARY KEY,
  name TEXT NOT NULL,
  search_text TEXT NOT NULL
) STRICT)"),
      // same layout as icd_codes
      QStringLiteral(R"(
CREATE TABLE IF NOT EXISTS specialties (
  code TEXT PRIMARY KEY,
  name TEXT NOT NULL,
  search_text TEXT NOT NULL
) STRICT)"),
  };
  return statements;
}

} // namespace

void createSchema(const QSqlDatabase &db) {
  SqlTransaction transaction(db);
  for (const QString &statement : schemaStatements()) {
    execStatement(db, statement);
  }
  transaction.commit();
}

} // namespace medoffice
