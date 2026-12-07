#include <libmedoffice/exceptions/DoctorDoubleBookingException.h>
#include <libmedoffice/exceptions/SchedulingException.h>
#include <libmedoffice/exceptions/ValidationException.h>
#include <libmedoffice/scheduling/AppointmentsScheduler.h>
#include <QStringList>
#include <algorithm>
namespace medoffice {
namespace {

Qt::DayOfWeek dayOf(const QDate &date) {
  return static_cast<Qt::DayOfWeek>(date.dayOfWeek());
}

int secondsOf(const QTime &time) { return time.msecsSinceStartOfDay() / 1000; }

// "Работно време: 08:00–12:00, 13:00–17:00" or "Почивен ден"
QString describeIntervals(const QList<TimeInterval> &intervals) {
  if (intervals.isEmpty()) {
    return QStringLiteral("Почивен ден");
  }
  QStringList parts;
  for (const auto &i : intervals) {
    parts.append(QStringLiteral("%1–%2").arg(
        i.getStart().toString(QStringLiteral("HH:mm")),
        i.getEnd().toString(QStringLiteral("HH:mm"))));
  }
  return QStringLiteral("Работно време: ") + parts.join(QStringLiteral(", "));
}

} // namespace

const Doctor &AppointmentsScheduler::getDoctor() const { return doctor; }
const QList<Appointment> &AppointmentsScheduler::getAppointments() const {
  return appointments;
}

QList<Appointment>
AppointmentsScheduler::doctorAppointmentsOn(const QDate &date) const {
  QList<Appointment> result;
  for (const auto &a : appointments) {
    if (a.isActive() && a.getDoctorId() == doctor.getId() &&
        a.getStart().date() == date) {
      result.append(a);
    }
  }
  std::sort(result.begin(), result.end(),
            [](const Appointment &x, const Appointment &y) {
              return x.getStart() < y.getStart();
            });
  return result;
}

QList<TimeInterval>
AppointmentsScheduler::getWorkingIntervals(const QDate &date) const {
  return doctor.getWorkingHours().viewHoursOnDay(dayOf(date));
}

bool AppointmentsScheduler::isFree(const QDate &date,
                                   const TimeInterval &interval) const {
  if (!doctor.getWorkingHours().covers(dayOf(date), interval)) {
    return false;
  }
  for (const auto &a : doctorAppointmentsOn(date)) {
    if (a.getInterval().overlaps(interval)) {
      return false;
    }
  }
  return true;
}

void AppointmentsScheduler::validateBooking(
    const Appointment &appointment) const {
  if (appointment.getDoctorId() != doctor.getId()) {
    throw ValidationException(QStringLiteral("Часът е за друг лекар."));
  }
  if (appointment.getStart() < QDateTime::currentDateTime()) {
    throw SchedulingException(
        QStringLiteral("Не може да се запази час в миналото."),
        appointment.describe());
  }
  const QDate date = appointment.getStart().date();
  if (!doctor.getWorkingHours().covers(dayOf(date),
                                       appointment.getInterval())) {
    throw SchedulingException(
        QStringLiteral("Часът е извън работното време на лекаря."),
        describeIntervals(getWorkingIntervals(date)));
  }
  for (const auto &a : doctorAppointmentsOn(date)) {
    // skip itself when moving
    if (appointment.getId() != 0 && a.getId() == appointment.getId()) {
      continue;
    }
    if (a.overlaps(appointment)) {
      throw DoctorDoubleBookingException(
          QStringLiteral("Лекарят вече има час по това време."), a.describe());
    }
  }
  for (const auto &a : appointments) {
    if (appointment.getId() != 0 && a.getId() == appointment.getId()) {
      continue;
    }
    if (a.isActive() && a.getPatientId() == appointment.getPatientId() &&
        a.overlaps(appointment)) {
      throw SchedulingException(
          QStringLiteral("Пациентът вече има час по това време."),
          a.describe());
    }
  }
}

QList<TimeInterval>
AppointmentsScheduler::getFreeIntervals(const QDate &date) const {
  const QDateTime now = QDateTime::currentDateTime();
  if (date < now.date()) {
    return {};
  }
  // today starts from now, rounded up to the next minute
  const int earliest =
      date == now.date()
          ? (now.time().msecsSinceStartOfDay() + 59999) / 60000 * 60
          : 0;

  const QList<Appointment> day_appointments = doctorAppointmentsOn(date);
  QList<TimeInterval> gaps;
  for (const auto &working : getWorkingIntervals(date)) {
    QTime cursor = working.getStart();
    for (const auto &a : day_appointments) {
      const TimeInterval busy = a.getInterval();
      if (!busy.overlaps(working)) {
        continue;
      }
      if (busy.getStart() > cursor) {
        gaps.append(TimeInterval(cursor, busy.getStart()));
      }
      cursor = std::max(cursor, busy.getEnd());
    }
    if (cursor < working.getEnd()) {
      gaps.append(TimeInterval(cursor, working.getEnd()));
    }
  }

  QList<TimeInterval> result;
  for (const auto &gap : gaps) {
    const int start = std::max(secondsOf(gap.getStart()), earliest);
    if (start < secondsOf(gap.getEnd())) {
      result.append(TimeInterval(QTime::fromMSecsSinceStartOfDay(start * 1000),
                                 gap.getEnd()));
    }
  }
  return result;
}

QList<Appointment> AppointmentsScheduler::findOutsideWorkingHours() const {
  const QDateTime now = QDateTime::currentDateTime();
  QList<Appointment> result;
  for (const auto &a : appointments) {
    if (a.isActive() && a.getDoctorId() == doctor.getId() &&
        a.getStart() > now &&
        !doctor.getWorkingHours().covers(dayOf(a.getStart().date()),
                                         a.getInterval())) {
      result.append(a);
    }
  }
  std::sort(result.begin(), result.end(),
            [](const Appointment &x, const Appointment &y) {
              return x.getStart() < y.getStart();
            });
  return result;
}

} // namespace medoffice
