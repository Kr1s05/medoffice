#ifndef LIBMEDOFFICE_PROGRESS_REPORTER_H
#define LIBMEDOFFICE_PROGRESS_REPORTER_H
#include <QString>
#include <QtGlobal>
namespace medoffice {
class ProgressReporter {
public:
  virtual ~ProgressReporter() = default;
  // total 0 = unknown, shows a busy bar
  virtual void report(qint64 done, qint64 total, const QString &message) = 0;
};
} // namespace medoffice
#endif
