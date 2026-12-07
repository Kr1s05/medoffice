#ifndef LIBMEDOFFICE_TIME_INTERVAL_H
#define LIBMEDOFFICE_TIME_INTERVAL_H
#include <QTime>
namespace medoffice {
// half-open [start, end), within one day
class TimeInterval {
public:
  TimeInterval(const QTime &start_time, const QTime &end_time);
  TimeInterval(const QTime &start_time, int hours, int minutes);

  bool contains(const QTime &time) const;
  bool contains(const TimeInterval &other) const;
  bool overlaps(const TimeInterval &interval) const;
  const QTime &getStart() const;
  const QTime &getEnd() const;

private:
  QTime start, end;
  static QTime validateTime(const QTime &time);
  static QTime validateTimeAddition(const QTime &start_time, int hours,
                                    int minutes);
  bool isValid() const;
};
} // namespace medoffice
#endif
