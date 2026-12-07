#ifndef LIBMEDOFFICE_SPECIALTY_IMPORT_TASK_H
#define LIBMEDOFFICE_SPECIALTY_IMPORT_TASK_H
#include <libmedoffice/tasks/BackgroundTask.h>
#include <QString>
namespace medoffice {
// imports specialties from data/CL006.tsv, only the "Лекари" rows
class SpecialtyImportTask : public BackgroundTask {
public:
  SpecialtyImportTask(const QString &db_path_arg, const QString &tsv_path_arg);

  QString name() const override;
  QString signature() const override;
  // static version for isRunning()
  static QString fixedSignature();
  QVariant run(ProgressReporter &reporter) override;

private:
  QString db_path, tsv_path;
};
} // namespace medoffice
#endif
