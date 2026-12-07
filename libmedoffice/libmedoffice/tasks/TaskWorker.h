#ifndef LIBMEDOFFICE_TASK_WORKER_H
#define LIBMEDOFFICE_TASK_WORKER_H
#include <libmedoffice/tasks/BackgroundTask.h>
#include <QObject>
namespace medoffice {
class TaskWorker : public QObject, public ProgressReporter {
  Q_OBJECT

public:
  void report(qint64 done, qint64 total, const QString &message) override;

public slots:
  void process(BackgroundTask *task);

signals:
  void progress(qint64 done, qint64 total, const QString &message);
  void finished(const QVariant &result);
  void failed(const QString &message, const QString &details);
};
} // namespace medoffice
#endif
