#ifndef LIBMEDOFFICE_BACKGROUND_TASK_H
#define LIBMEDOFFICE_BACKGROUND_TASK_H
#include <libmedoffice/tasks/ProgressReporter.h>
#include <QString>
#include <QVariant>
namespace medoffice {
// one heavy job run by TaskManager
class BackgroundTask {
public:
  virtual ~BackgroundTask() = default;
  // shown to the user
  virtual QString name() const = 0;
  // used by isRunning() to tell tasks apart
  virtual QString signature() const = 0;
  // runs in the worker thread
  virtual QVariant run(ProgressReporter &reporter) = 0;
};
} // namespace medoffice
#endif
