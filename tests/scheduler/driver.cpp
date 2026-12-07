#include <libmedoffice/domain/Appointment.h>
#include <libmedoffice/domain/doctor/Doctor.h>
#include <libmedoffice/domain/doctor/WorkingHours.h>
#include <libmedoffice/exceptions/DoctorDoubleBookingException.h>
#include <libmedoffice/exceptions/SchedulingException.h>
#include <libmedoffice/exceptions/ValidationException.h>
#include <libmedoffice/scheduling/AppointmentsScheduler.h>
#include <QStringList>
#include <QTest>

using namespace medoffice;

namespace {

constexpr qint64 test_doctor_id = 1;
constexpr qint64 other_doctor_id = 2;
constexpr qint64 test_patient_id = 10;
constexpr qint64 other_patient_id = 11;

// a Monday at least a week ahead
QDate monday() {
  QDate date = QDate::currentDate().addDays(7);
  while (date.dayOfWeek() != Qt::Monday) {
    date = date.addDays(1);
  }
  return date;
}

QDate tuesday() { return monday().addDays(1); }

QDateTime at(const QDate &date, int hour, int minute) {
  return QDateTime(date, QTime(hour, minute));
}

const QString overlap_message =
    QStringLiteral("Новият интервал се припокрива със съществуващ.");

// Monday 08:00-12:00 and 13:00-17:00, other days off.
WorkingHours mondayHours() {
  WorkingHours hours;
  hours.addInterval(Qt::Monday, TimeInterval(QTime(8, 0), QTime(12, 0)));
  hours.addInterval(Qt::Monday, TimeInterval(QTime(13, 0), QTime(17, 0)));
  return hours;
}

Doctor makeDoctor() {
  Doctor doctor(test_doctor_id, QStringLiteral("Елена"),
                QStringLiteral("Димитрова"), QStringLiteral("Маринова"),
                QString(), QString(), QStringLiteral("2300012345"),
                Specialty(QStringLiteral("1020"), QStringLiteral("Кардиология")),
                20);
  doctor.setWorkingHours(mondayHours());
  return doctor;
}

// new appointment on Monday
Appointment booking(int hour, int minute, int minutes) {
  return Appointment(test_patient_id, test_doctor_id,
                     at(monday(), hour, minute), minutes);
}

// already saved, also Monday
Appointment stored(qint64 id, qint64 patient_id, qint64 doctor_id, int hour,
                   int minute, int minutes) {
  return Appointment(id, patient_id, doctor_id, at(monday(), hour, minute),
                     minutes, Appointment::Status::Active, QDateTime());
}

// e.g. "08:00-12:00 13:00-17:00"
QString text(const QList<TimeInterval> &intervals) {
  QStringList parts;
  for (const TimeInterval &interval : intervals) {
    parts.append(interval.getStart().toString(QStringLiteral("HH:mm")) +
                 QStringLiteral("-") +
                 interval.getEnd().toString(QStringLiteral("HH:mm")));
  }
  return parts.join(QStringLiteral(" "));
}

void expectRejected(const AppointmentsScheduler &scheduler,
                    const Appointment &appointment, const QString &message) {
  try {
    scheduler.validateBooking(appointment);
    QFAIL("expected SchedulingException");
  } catch (const SchedulingException &e) {
    QCOMPARE(e.getMessage(), message);
  }
}

template <typename Action>
void expectInvalid(Action action, const QString &message) {
  try {
    action();
    QFAIL("expected ValidationException");
  } catch (const ValidationException &e) {
    QCOMPARE(e.getMessage(), message);
  }
}

} // namespace

class SchedulerTest : public QObject {
  Q_OBJECT

private slots:
  void addIntervalRejectsOverlap_data() {
    QTest::addColumn<QTime>("start");
    QTest::addColumn<QTime>("end");
    QTest::newRow("same") << QTime(8, 0) << QTime(12, 0);
    QTest::newRow("inside") << QTime(9, 0) << QTime(10, 0);
    QTest::newRow("around") << QTime(7, 0) << QTime(18, 0);
    QTest::newRow("over the start") << QTime(7, 0) << QTime(8, 30);
    QTest::newRow("over the end") << QTime(16, 30) << QTime(18, 0);
    QTest::newRow("across the break") << QTime(11, 0) << QTime(14, 0);
  }

  void addIntervalRejectsOverlap() {
    QFETCH(QTime, start);
    QFETCH(QTime, end);
    WorkingHours hours = mondayHours();
    expectInvalid(
        [&] { hours.addInterval(Qt::Monday, TimeInterval(start, end)); },
        overlap_message);
    QCOMPARE(text(hours.viewHoursOnDay(Qt::Monday)),
             QStringLiteral("08:00-12:00 13:00-17:00"));
  }

  void addIntervalKeepsOrder() {
    WorkingHours hours = mondayHours();
    // Touches both neighbours, so it does not overlap them.
    hours.addInterval(Qt::Monday, TimeInterval(QTime(12, 0), QTime(13, 0)));
    hours.addInterval(Qt::Monday, TimeInterval(QTime(6, 0), QTime(7, 0)));
    QCOMPARE(text(hours.viewHoursOnDay(Qt::Monday)),
             QStringLiteral("06:00-07:00 08:00-12:00 12:00-13:00 13:00-17:00"));
    // Same time on another day is no overlap.
    hours.addInterval(Qt::Tuesday, TimeInterval(QTime(8, 0), QTime(12, 0)));
    QVERIFY(hours.isWorking(Qt::Tuesday));
  }

  void constructorRejectsOverlap() {
    std::array<QList<TimeInterval>, 7> days;
    days[0] = {TimeInterval(QTime(13, 0), QTime(17, 0)),
               TimeInterval(QTime(8, 0), QTime(12, 0))};
    const WorkingHours sorted(days);
    QCOMPARE(text(sorted.viewHoursOnDay(Qt::Monday)),
             QStringLiteral("08:00-12:00 13:00-17:00"));
    days[0].append(TimeInterval(QTime(11, 0), QTime(14, 0)));
    expectInvalid([&] { const WorkingHours overlapping(days); },
                  overlap_message);
  }

  void updateInterval() {
    WorkingHours hours = mondayHours();
    // May overlap its own old value.
    hours.updateInterval(Qt::Monday, 0, TimeInterval(QTime(8, 0), QTime(11, 0)));
    QCOMPARE(text(hours.viewHoursOnDay(Qt::Monday)),
             QStringLiteral("08:00-11:00 13:00-17:00"));
    expectInvalid(
        [&] {
          hours.updateInterval(Qt::Monday, 0,
                               TimeInterval(QTime(12, 30), QTime(14, 0)));
        },
        overlap_message);
    QCOMPARE(text(hours.viewHoursOnDay(Qt::Monday)),
             QStringLiteral("08:00-11:00 13:00-17:00"));
    // Moved after the other interval, so the order changes.
    hours.updateInterval(Qt::Monday, 0, TimeInterval(QTime(18, 0), QTime(19, 0)));
    QCOMPARE(text(hours.viewHoursOnDay(Qt::Monday)),
             QStringLiteral("13:00-17:00 18:00-19:00"));
  }

  void removeInterval() {
    WorkingHours hours = mondayHours();
    const QString no_interval =
        QStringLiteral("Няма интервал с такъв номер за този ден.");
    expectInvalid([&] { hours.removeInterval(Qt::Monday, 2); }, no_interval);
    expectInvalid([&] { hours.removeInterval(Qt::Tuesday, 0); }, no_interval);
    hours.removeInterval(Qt::Monday, 0);
    QCOMPARE(text(hours.viewHoursOnDay(Qt::Monday)),
             QStringLiteral("13:00-17:00"));
    hours.removeInterval(Qt::Monday, 0);
    QVERIFY(!hours.isWorking(Qt::Monday));
  }

  void workingIntervals() {
    const AppointmentsScheduler scheduler(makeDoctor());
    QCOMPARE(text(scheduler.getWorkingIntervals(monday())),
             QStringLiteral("08:00-12:00 13:00-17:00"));
    QCOMPARE(text(scheduler.getWorkingIntervals(tuesday())), QString());
  }

  void isFree() {
    const AppointmentsScheduler scheduler(
        makeDoctor(), {stored(1, other_patient_id, test_doctor_id, 9, 0, 20)});
    QVERIFY(scheduler.isFree(monday(), TimeInterval(QTime(8, 0), 0, 20)));
    QVERIFY(!scheduler.isFree(monday(), TimeInterval(QTime(9, 10), 0, 20)));
    // Ends when the other appointment starts.
    QVERIFY(scheduler.isFree(monday(), TimeInterval(QTime(8, 40), 0, 20)));
    // Runs into the lunch break.
    QVERIFY(!scheduler.isFree(monday(), TimeInterval(QTime(11, 50), 0, 20)));
    QVERIFY(!scheduler.isFree(tuesday(), TimeInterval(QTime(9, 0), 0, 20)));
  }

  void freeIntervalsWithoutAppointments() {
    const AppointmentsScheduler scheduler(makeDoctor());
    QCOMPARE(text(scheduler.getFreeIntervals(monday())),
             QStringLiteral("08:00-12:00 13:00-17:00"));
    QVERIFY(scheduler.getFreeIntervals(tuesday()).isEmpty());
  }

  void freeIntervalsWithAppointments() {
    const AppointmentsScheduler scheduler(
        makeDoctor(),
        {stored(1, other_patient_id, test_doctor_id, 10, 0, 30),
         stored(2, other_patient_id, test_doctor_id, 8, 0, 20),
         stored(3, other_patient_id, test_doctor_id, 13, 0, 240)});
    QCOMPARE(text(scheduler.getFreeIntervals(monday())),
             QStringLiteral("08:20-10:00 10:30-12:00"));
  }

  void validBookingPasses() {
    const AppointmentsScheduler scheduler(
        makeDoctor(), {stored(1, other_patient_id, test_doctor_id, 9, 0, 20)});
    scheduler.validateBooking(booking(8, 0, 20));
    scheduler.validateBooking(booking(9, 20, 20));
    scheduler.validateBooking(booking(13, 0, 240));
  }

  void bookingInThePastThrows() {
    const AppointmentsScheduler scheduler(makeDoctor());
    expectRejected(scheduler,
                   Appointment(test_patient_id, test_doctor_id,
                               at(monday().addDays(-14), 9, 0), 20),
                   QStringLiteral("Не може да се запази час в миналото."));
  }

  void bookingOutsideWorkingHoursThrows() {
    const AppointmentsScheduler scheduler(makeDoctor());
    const QString message =
        QStringLiteral("Часът е извън работното време на лекаря.");
    expectRejected(scheduler, booking(7, 50, 20), message);
    expectRejected(scheduler, booking(11, 50, 20), message);
    expectRejected(scheduler,
                   Appointment(test_patient_id, test_doctor_id,
                               at(tuesday(), 9, 0), 20),
                   message);
  }

  void doctorDoubleBookingThrows() {
    const AppointmentsScheduler scheduler(
        makeDoctor(), {stored(1, other_patient_id, test_doctor_id, 9, 0, 20)});
    QVERIFY_THROWS_EXCEPTION(DoctorDoubleBookingException,
                             scheduler.validateBooking(booking(9, 0, 20)));
    QVERIFY_THROWS_EXCEPTION(DoctorDoubleBookingException,
                             scheduler.validateBooking(booking(8, 50, 20)));
  }

  void patientDoubleBookingThrows() {
    // The patient already has an appointment with another doctor.
    const AppointmentsScheduler scheduler(
        makeDoctor(), {stored(1, test_patient_id, other_doctor_id, 9, 0, 30)});
    expectRejected(scheduler, booking(9, 15, 20),
                   QStringLiteral("Пациентът вече има час по това време."));
  }

  void cancelledAppointmentDoesNotBlock() {
    const Appointment cancelled(1, other_patient_id, test_doctor_id,
                                at(monday(), 9, 0), 20,
                                Appointment::Status::Cancelled,
                                QDateTime::currentDateTime());
    const AppointmentsScheduler scheduler(makeDoctor(), {cancelled});
    scheduler.validateBooking(booking(9, 0, 20));
  }

  void rescheduleIgnoresOldTime() {
    Appointment moved = stored(1, test_patient_id, test_doctor_id, 9, 0, 20);
    const AppointmentsScheduler scheduler(makeDoctor(), {moved});
    moved.reschedule(at(monday(), 9, 10), 20);
    scheduler.validateBooking(moved);
  }
};

QTEST_APPLESS_MAIN(SchedulerTest)
#include <driver.moc>
