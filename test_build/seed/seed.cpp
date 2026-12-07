// fills a new database with sample data: seed <db> <CL011.tsv> <CL006.tsv>
#include <libmedoffice/domain/Appointment.h>
#include <libmedoffice/domain/doctor/Doctor.h>
#include <libmedoffice/domain/examination/Diagnosis.h>
#include <libmedoffice/domain/examination/MedicalExamination.h>
#include <libmedoffice/domain/patient/Patient.h>
#include <libmedoffice/exceptions/MedicalOfficeException.h>
#include <libmedoffice/persistence/AppointmentRepository.h>
#include <libmedoffice/persistence/DatabaseSchema.h>
#include <libmedoffice/persistence/DoctorRepository.h>
#include <libmedoffice/persistence/ExaminationRepository.h>
#include <libmedoffice/persistence/PatientRepository.h>
#include <libmedoffice/persistence/SqlIcdCatalog.h>
#include <libmedoffice/persistence/SqlSpecialtyCatalog.h>
#include <libmedoffice/persistence/ThreadDbConnection.h>
#include <libmedoffice/scheduling/AppointmentsScheduler.h>
#include <libmedoffice/tasks/IcdImportTask.h>
#include <libmedoffice/tasks/SpecialtyImportTask.h>
#include <libmedoffice/tasks/ProgressReporter.h>
#include <QCoreApplication>
#include <QFile>
#include <QTextStream>
#include <array>
#include <cstdio>
#include <optional>

using namespace medoffice;

namespace {

class SilentReporter : public ProgressReporter {
public:
  void report(qint64, qint64, const QString &) override {}
};

// Valid ЕГН for the birth date; odd serial = female.
QString makeEgn(const QDate &birth, int serial) {
  const int month =
      birth.year() >= 2000 ? birth.month() + 40 : birth.month();
  QString egn = QStringLiteral("%1%2%3%4")
                    .arg(birth.year() % 100, 2, 10, QLatin1Char('0'))
                    .arg(month, 2, 10, QLatin1Char('0'))
                    .arg(birth.day(), 2, 10, QLatin1Char('0'))
                    .arg(serial, 3, 10, QLatin1Char('0'));
  constexpr std::array<int, 9> weights = {2, 4, 8, 5, 10, 9, 7, 3, 6};
  int sum = 0;
  for (int i = 0; i < 9; ++i) {
    sum += (egn.at(i).unicode() - '0') * weights[i];
  }
  const int remainder = sum % 11;
  return egn + QString::number(remainder == 10 ? 0 : remainder);
}

// Weekday on or after the date.
QDate workday(QDate date) {
  while (date.dayOfWeek() > Qt::Friday) {
    date = date.addDays(1);
  }
  return date;
}

QDateTime at(const QDate &date, int hour, int minute) {
  return QDateTime(date, QTime(hour, minute));
}

void print(const QString &text) {
  QTextStream(stdout) << text << Qt::endl;
}

} // namespace

int main(int argc, char *argv[]) {
  QCoreApplication app(argc, argv);
  if (argc != 4) {
    std::fprintf(stderr,
                 "Usage: seed <database file> <CL011.tsv> <CL006.tsv>\n");
    return 2;
  }
  const QString db_path = QString::fromLocal8Bit(argv[1]);
  const QString tsv_path = QString::fromLocal8Bit(argv[2]);
  const QString specialty_path = QString::fromLocal8Bit(argv[3]);
  if (QFile::exists(db_path)) {
    std::fprintf(stderr, "The database file already exists.\n");
    return 2;
  }
  try {
    ThreadDbConnection connection(db_path);
    createSchema(connection.database());
    SilentReporter reporter;
    const int codes = IcdImportTask(db_path, tsv_path).run(reporter).toInt();
    print(QStringLiteral("МКБ-10 codes: %1").arg(codes));
    const int specialties =
        SpecialtyImportTask(db_path, specialty_path).run(reporter).toInt();
    print(QStringLiteral("Specialties: %1").arg(specialties));

    PatientRepository patients(connection.database());
    DoctorRepository doctors(connection.database());
    AppointmentRepository appointments(connection.database());
    ExaminationRepository examinations(connection.database());
    const SqlIcdCatalog icd(connection.database());
    const SqlSpecialtyCatalog specialty_catalog(connection.database());
    const auto specialty = [&specialty_catalog](const char *code) {
      return Specialty(QString::fromLatin1(code), specialty_catalog);
    };

    // doctors
    Doctor gp(QStringLiteral("Елена"), QStringLiteral("Николова"),
              QStringLiteral("Петрова"), QStringLiteral("0888 101 202"),
              QStringLiteral("Пловдив, ул. Капитан Райчо 12"),
              QStringLiteral("2300012345"), specialty("1043"), 20);
    WorkingHours gp_hours;
    for (Qt::DayOfWeek day : {Qt::Monday, Qt::Tuesday, Qt::Wednesday,
                              Qt::Thursday, Qt::Friday}) {
      gp_hours.addInterval(day, TimeInterval(QTime(8, 0), QTime(12, 0)));
      gp_hours.addInterval(day, TimeInterval(QTime(13, 0), QTime(17, 0)));
    }
    gp.setWorkingHours(gp_hours);
    const qint64 gp_id = doctors.insert(gp);

    Doctor pediatrician(QStringLiteral("Георги"), QStringLiteral("Иванов"),
                        QStringLiteral("Димитров"),
                        QStringLiteral("0877 303 404"), QString(),
                        QStringLiteral("2300023456"), specialty("1046"),
                        30);
    WorkingHours pediatrician_hours;
    for (Qt::DayOfWeek day : {Qt::Monday, Qt::Wednesday, Qt::Friday}) {
      pediatrician_hours.addInterval(day,
                                     TimeInterval(QTime(9, 0), QTime(13, 0)));
    }
    pediatrician_hours.addInterval(Qt::Tuesday,
                                   TimeInterval(QTime(14, 0), QTime(18, 0)));
    pediatrician.setWorkingHours(pediatrician_hours);
    const qint64 pediatrician_id = doctors.insert(pediatrician);

    Doctor cardiologist(QStringLiteral("Мария"), QStringLiteral("Василева"),
                        QStringLiteral("Стоянова"),
                        QStringLiteral("0899 505 606"),
                        QStringLiteral("Пловдив, бул. Руски 45"),
                        QStringLiteral("2300034567"), specialty("1020"),
                        30);
    WorkingHours cardiologist_hours;
    for (Qt::DayOfWeek day : {Qt::Tuesday, Qt::Thursday}) {
      cardiologist_hours.addInterval(day,
                                     TimeInterval(QTime(8, 30), QTime(12, 30)));
      cardiologist_hours.addInterval(day,
                                     TimeInterval(QTime(13, 30), QTime(16, 0)));
    }
    cardiologist.setWorkingHours(cardiologist_hours);
    const qint64 cardiologist_id = doctors.insert(cardiologist);
    // Doctor without working hours: cannot be booked.
    doctors.insert(Doctor(QStringLiteral("Петър"), QStringLiteral("Христов"),
                          QStringLiteral("Ангелов"),
                          QStringLiteral("2300045678"),
                          specialty("1033"), 20));

    // patients
    struct PatientData {
      QString first, middle, last, phone, address;
      QDate birth;
      int serial;
    };
    const QList<PatientData> patient_data = {
        {QStringLiteral("Иван"), QStringLiteral("Петров"),
         QStringLiteral("Георгиев"), QStringLiteral("0888 123 456"),
         QStringLiteral("Пловдив, ул. Гладстон 3"), QDate(1958, 3, 14), 482},
        {QStringLiteral("Мария"), QStringLiteral("Иванова"),
         QStringLiteral("Колева"), QStringLiteral("0887 222 333"),
         QStringLiteral("Пловдив, ул. Опълченска 18"), QDate(1975, 7, 2), 135},
        {QStringLiteral("Стефан"), QStringLiteral("Димов"),
         QStringLiteral("Христов"), QStringLiteral("0896 111 000"),
         QStringLiteral("Асеновград, ул. Цар Иван Асен 7"), QDate(1990, 11, 23),
         246},
        {QStringLiteral("Анна"), QStringLiteral("Стефанова"),
         QStringLiteral("Маринова"), QStringLiteral("0878 456 789"), QString(),
         QDate(2015, 5, 9), 671},
        {QStringLiteral("Николай"), QStringLiteral("Стоянов"),
         QStringLiteral("Тодоров"), QStringLiteral("0884 987 654"),
         QStringLiteral("Пловдив, бул. Марица 102"), QDate(1949, 1, 30), 302},
        {QStringLiteral("Елица"), QStringLiteral("Георгиева"),
         QStringLiteral("Петкова"), QStringLiteral("0893 321 123"),
         QStringLiteral("Пловдив, ул. Райко Даскалов 40"), QDate(1983, 9, 17),
         419},
        {QStringLiteral("Борис"), QStringLiteral("Атанасов"),
         QStringLiteral("Илиев"), QString(), QString(), QDate(2019, 2, 28),
         558},
        {QStringLiteral("Виктория"), QStringLiteral("Петрова"),
         QStringLiteral("Георгиева"), QStringLiteral("0886 555 444"),
         QStringLiteral("Куклен, ул. Възраждане 2"), QDate(1967, 12, 5), 783},
        {QStringLiteral("Димитър"), QStringLiteral("Колев"),
         QStringLiteral("Петров"), QStringLiteral("0879 010 203"),
         QStringLiteral("Пловдив, ул. Победа 21"), QDate(2001, 6, 11), 64},
        {QStringLiteral("Радка"), QStringLiteral("Иванова"),
         QStringLiteral("Стоева"), QStringLiteral("0882 777 888"),
         QStringLiteral("Пловдив, ул. Хаджи Димитър 9"), QDate(1938, 4, 21),
         927},
        {QStringLiteral("Калин"), QStringLiteral("Борисов"),
         QStringLiteral("Вълчев"), QStringLiteral("0897 246 810"), QString(),
         QDate(2012, 10, 3), 390},
        {QStringLiteral("Теодора"), QStringLiteral("Ангелова"),
         QStringLiteral("Иванова"), QStringLiteral("0885 135 791"),
         QStringLiteral("Пловдив, ул. Македония 66"), QDate(1995, 8, 29), 513},
    };
    QList<qint64> ids;
    for (const PatientData &data : patient_data) {
      Patient patient(data.first, data.middle, data.last, data.phone,
                      data.address, Egn(makeEgn(data.birth, data.serial)));
      ids.append(patients.insert(patient));
    }

    auto addHistory = [&](qint64 id, const QList<Allergy> &allergies,
                          const QList<Condition> &conditions) {
      Patient patient = *patients.find(id);
      for (const Allergy &allergy : allergies) {
        patient.addAllergy(allergy);
      }
      for (const Condition &condition : conditions) {
        patient.addCondition(condition);
      }
      patients.update(patient);
    };
    addHistory(ids[0],
               {Allergy(QStringLiteral("Пеницилин"), QStringLiteral("обрив"),
                        Allergy::Severity::Severe)},
               {Condition(QStringLiteral("Артериална хипертония"),
                          QDate(2012, 5, 1)),
                Condition(QStringLiteral("Захарен диабет тип 2"),
                          QDate(2018, 9, 15))});
    addHistory(ids[1],
               {Allergy(QStringLiteral("Полени"), QStringLiteral("хрема"),
                        Allergy::Severity::Mild)},
               {});
    addHistory(ids[3],
               {Allergy(QStringLiteral("Ядки"), QStringLiteral("оток"),
                        Allergy::Severity::Severe),
                Allergy(QStringLiteral("Ибупрофен"),
                        QStringLiteral("уртикария"))},
               {Condition(QStringLiteral("Бронхиална астма"),
                          QDate(2019, 3, 10))});
    addHistory(ids[4], {},
               {Condition(QStringLiteral("Исхемична болест на сърцето"),
                          QDate(2015, 1, 20)),
                Condition(QStringLiteral("Предсърдно мъждене"),
                          QDate(2021, 6, 8))});
    addHistory(ids[7],
               {Allergy(QStringLiteral("Метамизол"), QStringLiteral("задух"),
                        Allergy::Severity::Severe)},
               {Condition(QStringLiteral("Хипотиреоидизъм"),
                          QDate(2010, 2, 1))});
    addHistory(ids[9], {},
               {Condition(QStringLiteral("Артериална хипертония"),
                          QDate(1999, 1, 1)),
                Condition(QStringLiteral("Остеоартроза"),
                          QDate(2008, 4, 12))});

    // past examinations
    const QDate today = QDate::currentDate();
    int sheets = 0;
    QList<qint64> numbers;
    // A past appointment and its examination. appointment = false: walk-in.
    auto examine = [&](qint64 patient_id, qint64 doctor_id,
                       const QDateTime &start, int duration, bool appointment,
                       const QString &symptoms, const QString &anamnesis,
                       const QString &objective, const QString &icd_code,
                       const QString &treatment,
                       const std::optional<Prescription> &prescription) {
      qint64 appointment_id = 0;
      if (appointment) {
        // stored directly, the scheduler only books from now on
        appointment_id = appointments.insert(
            Appointment(patient_id, doctor_id, start, duration));
      }
      const MedicalExamination examination(
          patient_id, doctor_id, appointment_id, start.addSecs(5 * 60),
          symptoms, anamnesis, objective, Diagnosis(icd_code, icd), treatment,
          prescription);
      numbers.append(examinations.insert(examination));
      ++sheets;
    };

    const QDate d1 = workday(today.addDays(-45));
    const QDate d2 = workday(today.addDays(-30));
    const QDate d3 = workday(today.addDays(-20));
    const QDate d4 = workday(today.addDays(-10));
    const QDate d5 = workday(today.addDays(-6));
    const QDate d6 = workday(today.addDays(-3));
    // Tuesday or Thursday for the cardiologist.
    QDate cardio_day = today.addDays(-14);
    while (cardio_day.dayOfWeek() != Qt::Tuesday &&
           cardio_day.dayOfWeek() != Qt::Thursday) {
      cardio_day = cardio_day.addDays(1);
    }
    QDate pediatric_day = today.addDays(-12);
    while (pediatric_day.dayOfWeek() != Qt::Monday &&
           pediatric_day.dayOfWeek() != Qt::Wednesday &&
           pediatric_day.dayOfWeek() != Qt::Friday) {
      pediatric_day = pediatric_day.addDays(1);
    }

    examine(ids[0], gp_id, at(d1, 8, 0), 20, true,
            QStringLiteral("Главоболие, световъртеж сутрин."),
            QStringLiteral("Хипертония от 2012 г., приема лекарства "
                           "нередовно."),
            QStringLiteral("АН 165/100 mmHg, пулс 82/мин, ритмичен."),
            QStringLiteral("I10"),
            QStringLiteral("Редовен прием на лекарствата, ограничаване на "
                           "солта. Контрол след 1 месец."),
            Prescription(Prescription::DispensingMode::Multiple, 3,
                         {Medication(QStringLiteral("Amlodipine 5 mg"), 1,
                                     QStringLiteral("1 таблетка"),
                                     QStringLiteral("веднъж дневно"),
                                     QStringLiteral("1 месец"),
                                     QStringLiteral("сутрин")),
                          Medication(QStringLiteral("Metformin 850 mg"), 2,
                                     QStringLiteral("1 таблетка"),
                                     QStringLiteral("2 пъти дневно"),
                                     QStringLiteral("1 месец"),
                                     QStringLiteral("след закуска и след вечеря"))}));
    examine(ids[1], gp_id, at(d2, 9, 20), 20, true,
            QStringLiteral("Хрема, болки в гърлото, температура 37,8°C от 2 "
                           "дни."),
            QStringLiteral("Без хронични заболявания."),
            QStringLiteral("Зачервено гърло, без налепи. Бял дроб - "
                           "везикуларно дишане."),
            QStringLiteral("J06.9"),
            QStringLiteral("Покой, много течности. При температура над "
                           "38,5°C - парацетамол."),
            Prescription({Medication(QStringLiteral("Paracetamol 500 mg"), 1,
                                     QStringLiteral("1 таблетка"),
                                     QStringLiteral("3 пъти дневно"),
                                     QStringLiteral("5 дни"),
                                     QStringLiteral("след храна, при температура"))}));
    examine(ids[2], gp_id, at(d2, 14, 0), 20, false,
            QStringLiteral("Болка в кръста след вдигане на тежест."),
            QStringLiteral("Подобни болки преди 2 години."),
            QStringLiteral("Болезненост паравертебрално L4-L5, Ласег "
                           "отрицателен."),
            QStringLiteral("M54.5"),
            QStringLiteral("Щадящ режим 5 дни, после упражнения."),
            Prescription({Medication(QStringLiteral("Ibuprofen 400 mg"), 1,
                                     QStringLiteral("1 таблетка"),
                                     QStringLiteral("2 пъти дневно"),
                                     QStringLiteral("5 дни"),
                                     QStringLiteral("след храна"))}));
    examine(ids[4], cardiologist_id, at(cardio_day, 9, 0), 30, true,
            QStringLiteral("Сърцебиене и задух при усилие."),
            QStringLiteral("ИБС от 2015 г., предсърдно мъждене от 2021 г."),
            QStringLiteral("Аритмична сърдечна дейност, 96/мин. АН 140/85 "
                           "mmHg. Без отоци."),
            QStringLiteral("I48"),
            QStringLiteral("Продължава антикоагулантната терапия. ЕКГ и "
                           "ехокардиография след 3 месеца."),
            Prescription(Prescription::DispensingMode::Multiple, 6,
                         {Medication(QStringLiteral("Bisoprolol 5 mg"), 1,
                                     QStringLiteral("1 таблетка"),
                                     QStringLiteral("веднъж дневно"),
                                     QStringLiteral("1 месец"),
                                     QStringLiteral("сутрин")),
                          Medication(QStringLiteral("Apixaban 5 mg"), 1,
                                     QStringLiteral("1 таблетка"),
                                     QStringLiteral("2 пъти дневно"),
                                     QStringLiteral("1 месец"))}));
    examine(ids[3], pediatrician_id, at(pediatric_day, 10, 0), 30, true,
            QStringLiteral("Кашлица и хриптене нощем."),
            QStringLiteral("Бронхиална астма от 2019 г. Алергия към ядки и "
                           "ибупрофен."),
            QStringLiteral("Удължен издишък, сухи хрипове двустранно."),
            QStringLiteral("J45.9"),
            QStringLiteral("Инхалации, избягване на алергени. Контрол след "
                           "7 дни."),
            Prescription({Medication(QStringLiteral("Salbutamol 100 mcg/доза"), 1,
                                     QStringLiteral("2 впръсквания"),
                                     QStringLiteral("3 пъти дневно"),
                                     QStringLiteral("7 дни"))}));
    examine(ids[6], pediatrician_id, at(pediatric_day, 11, 0), 30, false,
            QStringLiteral("Температура 38,2°C, болка в ухото."),
            QStringLiteral("Без хронични заболявания."),
            QStringLiteral("Зачервена тъпанчева мембрана вдясно."),
            QStringLiteral("H66.9"),
            QStringLiteral("Антибиотик 7 дни, контрол след края."),
            Prescription({Medication(QStringLiteral("Amoxicillin 250 mg/5 ml суспензия"), 1,
                                     QStringLiteral("5 ml"),
                                     QStringLiteral("3 пъти дневно"),
                                     QStringLiteral("7 дни"),
                                     QStringLiteral("с мерителната лъжичка"))}));
    examine(ids[5], gp_id, at(d3, 10, 40), 20, true,
            QStringLiteral("Парене в стомаха след хранене."),
            QStringLiteral("Нередовно хранене, много кафе."),
            QStringLiteral("Корем мек, болезнен в епигастриума."),
            QStringLiteral("K29.7"),
            QStringLiteral("Диета, без кафе и алкохол. Контрол след 1 "
                           "месец."),
            Prescription({Medication(QStringLiteral("Omeprazole 20 mg"), 1,
                                     QStringLiteral("1 капсула"),
                                     QStringLiteral("веднъж дневно"),
                                     QStringLiteral("4 седмици"),
                                     QStringLiteral("30 минути преди закуска"))}));
    examine(ids[7], gp_id, at(d3, 15, 0), 20, true,
            QStringLiteral("Умора, сънливост, напълняване."),
            QStringLiteral("Хипотиреоидизъм от 2010 г. Алергия към "
                           "метамизол."),
            QStringLiteral("Суха кожа, пулс 60/мин."),
            QStringLiteral("E03.9"),
            QStringLiteral("Изследване на TSH. Дозата остава до резултата."),
            std::nullopt);
    examine(ids[9], gp_id, at(d4, 8, 20), 20, true,
            QStringLiteral("Болки в коленете при ходене."),
            QStringLiteral("Остеоартроза от 2008 г., хипертония."),
            QStringLiteral("Крепитации в двете колена, без оток."),
            QStringLiteral("M17.0"),
            QStringLiteral("Двигателен режим, физиотерапия."),
            std::nullopt);
    examine(ids[0], gp_id, at(d4, 9, 0), 20, true,
            QStringLiteral("Контролен преглед за хипертонията."),
            QStringLiteral("Приема лекарствата редовно от последния "
                           "преглед."),
            QStringLiteral("АН 135/85 mmHg, пулс 74/мин."),
            QStringLiteral("I10"),
            QStringLiteral("Продължава същото лечение."),
            std::nullopt);
    examine(ids[8], gp_id, at(d5, 13, 20), 20, false,
            QStringLiteral("Кашлица с храчки от 5 дни."),
            QStringLiteral("Пушач, 10 цигари дневно."),
            QStringLiteral("Единични сухи хрипове, температура 37,2°C."),
            QStringLiteral("J20.9"),
            QStringLiteral("Много течности, отказ от тютюнопушене."),
            Prescription({Medication(QStringLiteral("Ambroxol 30 mg"), 1,
                                     QStringLiteral("1 таблетка"),
                                     QStringLiteral("3 пъти дневно"),
                                     QStringLiteral("7 дни"),
                                     QStringLiteral("след храна"))}));
    examine(ids[11], gp_id, at(d6, 11, 0), 20, true,
            QStringLiteral("Парене при уриниране."),
            QStringLiteral("Подобно оплакване преди година."),
            QStringLiteral("Болезненост над симфизата, Пастернацки "
                           "отрицателен."),
            QStringLiteral("N30.0"),
            QStringLiteral("Много течности, урина за посявка."),
            Prescription({Medication(QStringLiteral("Fosfomycin 3 g"), 1,
                                     QStringLiteral("1 саше"),
                                     QStringLiteral("веднъж"),
                                     QStringLiteral("1 ден"),
                                     QStringLiteral("вечер преди сън, разтворено във вода"))}));
    // A sheet entered by mistake, then cancelled.
    examine(ids[2], gp_id, at(d6, 11, 20), 20, false,
            QStringLiteral("Болка в кръста."), QStringLiteral("-"),
            QStringLiteral("-"), QStringLiteral("M54.5"),
            QStringLiteral("-"), std::nullopt);
    MedicalExamination wrong = *examinations.find(numbers.last());
    wrong.cancel(QStringLiteral("Въведен по грешка за друг пациент."));
    examinations.updateCancellation(wrong);

    // patient didn't show up
    appointments.insert(Appointment(ids[5], gp_id, at(d5, 8, 40), 20));

    // future ones go through the scheduler, broken bookings get skipped
    int booked = 0;
    auto book = [&](qint64 patient_id, qint64 doctor_id,
                    const QDateTime &start, int duration) {
      const Doctor doctor = *doctors.find(doctor_id);
      const Appointment appointment(patient_id, doctor_id, start, duration);
      try {
        AppointmentsScheduler(doctor, appointments.findForScheduling(
                                          doctor_id, patient_id, today))
            .validateBooking(appointment);
      } catch (const MedicalOfficeException &e) {
        print(QStringLiteral("skipped %1: %2")
                  .arg(start.toString(QStringLiteral("dd.MM HH:mm")),
                       e.getMessage()));
        return qint64(0);
      }
      ++booked;
      return appointments.insert(appointment);
    };

    // Today, if it is a working day: whatever has not started yet.
    if (today.dayOfWeek() <= Qt::Friday) {
      for (int slot = 0; slot < 12; ++slot) {
        const QDateTime start =
            at(today, 8, 0).addSecs(slot * 40 * 60);
        book(ids[slot % ids.size()], gp_id, start, 20);
      }
    }
    // Next two weeks.
    for (int day = 1; day <= 14; ++day) {
      const QDate date = today.addDays(day);
      const int week_day = date.dayOfWeek();
      if (week_day > Qt::Friday) {
        continue;
      }
      book(ids[(day * 3) % ids.size()], gp_id, at(date, 8, 0), 20);
      book(ids[(day * 5 + 1) % ids.size()], gp_id, at(date, 9, 40), 20);
      book(ids[(day * 7 + 2) % ids.size()], gp_id, at(date, 14, 0), 40);
      if (week_day == Qt::Monday || week_day == Qt::Wednesday ||
          week_day == Qt::Friday) {
        book(ids[3], pediatrician_id, at(date, 9, 0), 30);
        book(ids[10], pediatrician_id, at(date, 10, 30), 30);
      }
      if (week_day == Qt::Tuesday || week_day == Qt::Thursday) {
        book(ids[4], cardiologist_id, at(date, 8, 30), 30);
        book(ids[9], cardiologist_id, at(date, 13, 30), 30);
      }
    }
    // One future appointment cancelled.
    const qint64 to_cancel =
        book(ids[11], gp_id, at(workday(today.addDays(3)), 16, 0), 20);
    if (to_cancel != 0) {
      Appointment appointment = *appointments.find(to_cancel);
      appointment.cancel();
      appointments.updateStatus(appointment);
    }

    print(QStringLiteral("doctors: 4, patients: %1, sheets: %2, "
                         "future appointments: %3")
              .arg(ids.size())
              .arg(sheets)
              .arg(booked));
  } catch (const MedicalOfficeException &e) {
    QTextStream(stderr) << e.getMessage() << " " << e.getDetails() << Qt::endl;
    return 1;
  }
  return 0;
}
