#ifndef LIBMEDOFFICE_TASK_MANAGER_H
#define LIBMEDOFFICE_TASK_MANAGER_H
#include <libmedoffice/tasks/BackgroundTask.h>
#include <QObject>
#include <QString>
#include <QThread>
#include <QVariant>
#include <memory>
namespace medoffice {
class TaskWorker;

// runs background tasks in one worker thread, one at a time
class TaskManager : public QObject {
  Q_OBJECT

public:
  explicit TaskManager(QObject *parent = nullptr);
  // waits for the running task, there's no cancel
  ~TaskManager() override;

  // throws TaskException if something is already running
  quint64 start(std::unique_ptr<BackgroundTask> task);
  bool isBusy() const;
  bool isRunning(const QString &signature) const;

signals:
  void taskStarted(quint64 id, const QString &name);
  void taskProgress(quint64 id, qint64 done, qint64 total,
                    const QString &message);
  void taskFinished(quint64 id, const QVariant &result);
  void taskFailed(quint64 id, const QString &message, const QString &details);
  void runRequested(BackgroundTask *task);

private:
  QThread thread;
  TaskWorker *worker;
  // null when idle
  std::unique_ptr<BackgroundTask> current;
  QString current_name;
  QString current_signature;
  quint64 current_id = 0;
  quint64 last_id = 0;

  quint64 finish();
};
} // namespace medoffice
#endif
