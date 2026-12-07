#include <libmedoffice/exceptions/TaskException.h>
#include <libmedoffice/tasks/TaskManager.h>
#include <libmedoffice/tasks/TaskWorker.h>
namespace medoffice {

TaskManager::TaskManager(QObject *parent)
    : QObject(parent), worker(new TaskWorker) {
  worker->moveToThread(&thread);
  connect(this, &TaskManager::runRequested, worker, &TaskWorker::process);
  connect(worker, &TaskWorker::progress, this,
          [this](qint64 done, qint64 total, const QString &message) {
            emit taskProgress(current_id, done, total, message);
          });
  connect(worker, &TaskWorker::finished, this,
          [this](const QVariant &result) {
            const quint64 id = finish();
            emit taskFinished(id, result);
          });
  connect(worker, &TaskWorker::failed, this,
          [this](const QString &message, const QString &details) {
            const quint64 id = finish();
            emit taskFailed(id, message, details);
          });
  connect(&thread, &QThread::finished, worker, &QObject::deleteLater);
  thread.start();
}

TaskManager::~TaskManager() {
  thread.quit();
  thread.wait();
}

quint64 TaskManager::start(std::unique_ptr<BackgroundTask> task) {
  if (!task) {
    throw TaskException(QStringLiteral("Няма задача за изпълнение."));
  }
  if (current) {
    throw TaskException(
        QStringLiteral("Друга задача се изпълнява. Опитайте след малко."),
        current_name);
  }
  current = std::move(task);
  current_name = current->name();
  current_signature = current->signature();
  current_id = ++last_id;
  emit taskStarted(current_id, current_name);
  emit runRequested(current.get());
  return current_id;
}

bool TaskManager::isBusy() const { return current != nullptr; }

bool TaskManager::isRunning(const QString &signature) const {
  return current && current_signature == signature;
}

quint64 TaskManager::finish() {
  current.reset();
  current_name.clear();
  current_signature.clear();
  return current_id;
}

} // namespace medoffice
