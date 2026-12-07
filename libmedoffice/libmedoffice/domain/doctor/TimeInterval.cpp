#include <libmedoffice/domain/doctor/TimeInterval.h>
#include <libmedoffice/exceptions/ValidationException.h>
namespace medoffice {

QTime TimeInterval::validateTime(const QTime &time) {
  if (!time.isValid()) {
    throw ValidationException(QStringLiteral("Невалиден час."));
  }
  return time;
}

QTime TimeInterval::validateTimeAddition(const QTime &start_time, int hours,
                                         int minutes) {
  if (hours < 0 || minutes < 0) {
    throw ValidationException(
        QStringLiteral("Часовете и минутите не може да са отрицателни."));
  }
  const int remaining = 24 * 3600 - start_time.msecsSinceStartOfDay() / 1000;
  int addition = hours * 3600 + minutes * 60;
  if (addition >= remaining) {
    throw ValidationException(QStringLiteral(
        "Интервалът трябва да завършва преди края на деня."));
  }
  if (addition <= 0) {
    throw ValidationException(
        QStringLiteral("Продължителността трябва да е по-голяма от 0."));
  }
  return start_time.addSecs(addition);
}

bool TimeInterval::isValid() const { return start < end; }

TimeInterval::TimeInterval(const QTime &start_time, const QTime &end_time)
    : start(validateTime(start_time)), end(validateTime(end_time)) {
  if (!this->isValid()) {
    throw ValidationException(
        QStringLiteral("Краят на интервала трябва да е след началото."));
  }
}

TimeInterval::TimeInterval(const QTime &start_time, int hours, int minutes)
    : start(validateTime(start_time)),
      end(validateTimeAddition(start_time, hours, minutes)) {
  if (!this->isValid()) {
    throw ValidationException(
        QStringLiteral("Краят на интервала трябва да е след началото."));
  }
}

const QTime &TimeInterval::getStart() const { return start; }
const QTime &TimeInterval::getEnd() const { return end; }

bool TimeInterval::contains(const QTime &time) const {
  return start <= time && end > time;
}
bool TimeInterval::contains(const TimeInterval &other) const {
  return start <= other.start && other.end <= end;
}
bool TimeInterval::overlaps(const TimeInterval &interval) const {
  return start < interval.end && interval.start < end;
}

} // namespace medoffice
