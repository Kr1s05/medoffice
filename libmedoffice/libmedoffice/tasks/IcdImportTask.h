#ifndef LIBMEDOFFICE_ICD_IMPORT_TASK_H
#define LIBMEDOFFICE_ICD_IMPORT_TASK_H
#include <libmedoffice/tasks/BackgroundTask.h>
#include <QString>
namespace medoffice {
// imports МКБ-10 from data/CL011.tsv, replacing the old list in one go
class IcdImportTask : public BackgroundTask {
public:
  IcdImportTask(const QString &db_path_arg, const QString &tsv_path_arg);

  QString name() const override;
  QString signature() const override;
  // same as signature(), but static
  static QString fixedSignature();
  QVariant run(ProgressReporter &reporter) override;

private:
  QString db_path, tsv_path;
};
} // namespace medoffice
#endif
