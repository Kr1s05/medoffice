#include <libmedoffice/exceptions/MedicalOfficeException.h>
#include <libmedoffice/tasks/TaskWorker.h>
#include <exception>
namespace medoffice {
namespace {

const QString unexpected_error = QStringLiteral("Неочаквана грешка.");

} // namespace

void TaskWorker::report(qint64 done, qint64 total, const QString &message) {
  emit progress(done, total, message);
}

void TaskWorker::process(BackgroundTask *task) {
  try {
    emit finished(task->run(*this));
  } catch (const MedicalOfficeException &e) {
    emit failed(e.getMessage(), e.getDetails());
  } catch (const std::exception &e) {
    emit failed(unexpected_error, QString::fromUtf8(e.what()));
  } catch (...) {
    emit failed(unexpected_error, QString());
  }
}

} // namespace medoffice
