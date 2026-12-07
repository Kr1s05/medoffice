#ifndef MEDOFFICE_PATIENT_PICKER_H
#define MEDOFFICE_PATIENT_PICKER_H
#include <libmedoffice/persistence/PatientRepository.h>
#include <QLineEdit>
#include <QListWidget>
#include <QTimer>
#include <QWidget>
namespace medoffice::gui {
// small search + result list for picking one patient
class PatientPicker : public QWidget {
  Q_OBJECT

public:
  PatientPicker(const PatientRepository &patients_arg, QWidget *parent);

  // 0 if none
  qint64 getPatientId() const;

signals:
  void patientChanged();

private:
  const PatientRepository &patients;
  QLineEdit *search_edit;
  QTimer *search_timer;
  QListWidget *result_list;

  void search();
};
} // namespace medoffice::gui
#endif
