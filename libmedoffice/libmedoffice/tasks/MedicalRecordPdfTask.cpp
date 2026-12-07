#include <libmedoffice/details/MedicalRecordDocument.h>
#include <libmedoffice/exceptions/PersistenceException.h>
#include <libmedoffice/exceptions/TaskException.h>
#include <libmedoffice/persistence/DoctorRepository.h>
#include <libmedoffice/persistence/ExaminationRepository.h>
#include <libmedoffice/persistence/PatientRepository.h>
#include <libmedoffice/persistence/ThreadDbConnection.h>
#include <libmedoffice/tasks/MedicalRecordPdfTask.h>
#include <QPrinter>
#include <QTextDocument>
namespace medoffice {
namespace {

constexpr int body_point_size = 10;

void writePdf(const QString &html, const QString &path) {
  QPrinter printer(QPrinter::HighResolution);
  printer.setOutputFormat(QPrinter::PdfFormat);
  printer.setOutputFileName(path);
  printer.setPageSize(QPageSize(QPageSize::A4));
  printer.setDocName(QStringLiteral("Медицинско досие"));

  QTextDocument document;
  QFont font = document.defaultFont();
  font.setPointSize(body_point_size);
  document.setDefaultFont(font);
  document.setHtml(html);
  document.print(&printer);
  if (printer.printerState() == QPrinter::Error) {
    throw TaskException(QStringLiteral("PDF файлът не може да бъде записан."),
                        path);
  }
}

} // namespace

MedicalRecordPdfTask::MedicalRecordPdfTask(const QString &db_path_arg,
                                           qint64 patient_id_arg,
                                           const QString &pdf_path_arg)
    : db_path(db_path_arg), patient_id(patient_id_arg),
      pdf_path(pdf_path_arg) {}

QString MedicalRecordPdfTask::name() const {
  return QStringLiteral("Медицинско досие");
}

QString MedicalRecordPdfTask::signature() const {
  return QStringLiteral("medical-record-pdf");
}

QVariant MedicalRecordPdfTask::run(ProgressReporter &reporter) {
  reporter.report(0, 0, QStringLiteral("Зареждане на данните."));
  const MedicalRecordDocument record = loadRecord();
  reporter.report(0, 0, QStringLiteral("Създаване на PDF файла."));
  writePdf(record.toHtml(), pdf_path);
  return pdf_path;
}

MedicalRecordDocument MedicalRecordPdfTask::loadRecord() const {
  const ThreadDbConnection connection(db_path);
  const std::optional<Patient> patient =
      PatientRepository(connection.database()).find(patient_id);
  if (!patient) {
    throw TaskException(QStringLiteral("Пациентът не съществува."),
                        QString::number(patient_id));
  }
  const QList<MedicalExamination> examinations =
      ExaminationRepository(connection.database())
          .findIssuedForPatient(patient_id);
  const DoctorRepository doctor_repository(connection.database());
  QHash<qint64, Doctor> doctors;
  for (const MedicalExamination &examination : examinations) {
    const qint64 doctor_id = examination.getDoctorId();
    if (doctors.contains(doctor_id)) {
      continue;
    }
    const std::optional<Doctor> doctor = doctor_repository.find(doctor_id);
    if (!doctor) {
      throw PersistenceException(QStringLiteral("Записът не съществува."),
                                 QStringLiteral("лекар %1").arg(doctor_id));
    }
    doctors.insert(doctor_id, *doctor);
  }
  return MedicalRecordDocument(*patient, examinations, doctors,
                               QDateTime::currentDateTime());
}

} // namespace medoffice
