#ifndef LIBMEDOFFICE_MEDICAL_RECORD_PDF_TASK_H
#define LIBMEDOFFICE_MEDICAL_RECORD_PDF_TASK_H
#include <libmedoffice/tasks/BackgroundTask.h>
#include <QString>
namespace medoffice {
class MedicalRecordDocument;

class MedicalRecordPdfTask : public BackgroundTask {
public:
  MedicalRecordPdfTask(const QString &db_path_arg, qint64 patient_id_arg,
                       const QString &pdf_path_arg);

  QString name() const override;
  QString signature() const override;
  QVariant run(ProgressReporter &reporter) override;

private:
  QString db_path;
  qint64 patient_id;
  QString pdf_path;

  MedicalRecordDocument loadRecord() const;
};
} // namespace medoffice
#endif
