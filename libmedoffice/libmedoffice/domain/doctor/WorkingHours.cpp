#include <libmedoffice/domain/doctor/WorkingHours.h>
#include <libmedoffice/exceptions/ValidationException.h>
#include <utility>
namespace medoffice {
namespace {

qsizetype dayIndex(Qt::DayOfWeek day) {
  if (day < Qt::Monday || day > Qt::Sunday) {
    throw ValidationException(QStringLiteral("Невалиден ден от седмицата."));
  }
  return day - 1;
}

} // namespace

WorkingHours::WorkingHours(
    const std::array<QList<TimeInterval>, 7> &intervals_arg) {
  for (qsizetype d = 0; d < 7; d++) {
    const auto day = static_cast<Qt::DayOfWeek>(d + 1);
    for (const auto &interval : intervals_arg[d]) {
      addInterval(day, interval);
    }
  }
}

QList<TimeInterval> &WorkingHours::getHoursOnDay(Qt::DayOfWeek day) {
  return intervals[dayIndex(day)];
}
QList<TimeInterval> &
WorkingHours::getHoursOnDayForIndexing(Qt::DayOfWeek day, qsizetype index) {
  QList<TimeInterval> &day_intervals = getHoursOnDay(day);
  if (index >= day_intervals.size() || index < 0) {
    throw ValidationException(
        QStringLiteral("Няма интервал с такъв номер за този ден."));
  }
  return day_intervals;
}

const QList<TimeInterval> &
WorkingHours::viewHoursOnDay(Qt::DayOfWeek day) const {
  return intervals[dayIndex(day)];
}

void WorkingHours::addInterval(Qt::DayOfWeek day, TimeInterval interval) {
  QList<TimeInterval> &day_intervals = getHoursOnDay(day);
  qsizetype position = 0;
  for (const auto &i : std::as_const(day_intervals)) {
    if (i.overlaps(interval)) {
      throw ValidationException(
          QStringLiteral("Новият интервал се припокрива със съществуващ."));
    }
    if (i.getStart() < interval.getStart()) {
      position++;
    }
  }
  day_intervals.emplace(position, interval);
}

void WorkingHours::updateInterval(Qt::DayOfWeek day, qsizetype index,
                                  TimeInterval interval) {
  QList<TimeInterval> &day_intervals = getHoursOnDayForIndexing(day, index);
  qsizetype position = 0;
  for (qsizetype i = 0; i < day_intervals.size(); i++) {
    if (i == index) {
      continue;
    }
    if (day_intervals.at(i).overlaps(interval)) {
      throw ValidationException(
          QStringLiteral("Новият интервал се припокрива със съществуващ."));
    }
    if (day_intervals.at(i).getStart() < interval.getStart()) {
      position++;
    }
  }
  day_intervals.remove(index);
  day_intervals.emplace(position, interval);
}
void WorkingHours::removeInterval(Qt::DayOfWeek day, qsizetype index) {
  QList<TimeInterval> &day_intervals = getHoursOnDayForIndexing(day, index);
  day_intervals.remove(index);
}
bool WorkingHours::isWorking(Qt::DayOfWeek day) const {
  return !viewHoursOnDay(day).isEmpty();
}
bool WorkingHours::isWorking(Qt::DayOfWeek day, const QTime &time) const {
  for (const auto &i : viewHoursOnDay(day)) {
    if (i.contains(time)) {
      return true;
    }
  }
  return false;
}
bool WorkingHours::covers(Qt::DayOfWeek day,
                          const TimeInterval &interval) const {
  for (const auto &i : viewHoursOnDay(day)) {
    if (i.contains(interval)) {
      return true;
    }
  }
  return false;
}
} // namespace medoffice
