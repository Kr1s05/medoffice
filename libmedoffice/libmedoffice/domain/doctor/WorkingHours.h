#ifndef LIBMEDOFFICE_WORKING_HOURS_H
#define LIBMEDOFFICE_WORKING_HOURS_H
#include <libmedoffice/domain/doctor/TimeInterval.h>
#include <QList>
#include <QTime>
#include <array>
namespace medoffice {
class WorkingHours {
public:
  WorkingHours() = default;
  // index 0 = Monday
  explicit WorkingHours(
      const std::array<QList<TimeInterval>, 7> &intervals_arg);

  void addInterval(Qt::DayOfWeek day, TimeInterval interval);
  void updateInterval(Qt::DayOfWeek day, qsizetype index,
                      TimeInterval interval);
  void removeInterval(Qt::DayOfWeek day, qsizetype index);

  bool isWorking(Qt::DayOfWeek day) const;
  bool isWorking(Qt::DayOfWeek day, const QTime &time) const;
  bool covers(Qt::DayOfWeek day, const TimeInterval &interval) const;

  const QList<TimeInterval> &viewHoursOnDay(Qt::DayOfWeek day) const;

private:
  std::array<QList<TimeInterval>, 7> intervals;
  QList<TimeInterval> &getHoursOnDay(Qt::DayOfWeek day);
  QList<TimeInterval> &getHoursOnDayForIndexing(Qt::DayOfWeek day,
                                                qsizetype index);
};
} // namespace medoffice
#endif
