#ifndef MEDOFFICE_PRESCRIPTION_DIALOG_H
#define MEDOFFICE_PRESCRIPTION_DIALOG_H
#include <libmedoffice/domain/examination/Medication.h>
#include <libmedoffice/domain/examination/Prescription.h>
#include <libmedoffice/domain/patient/Patient.h>
#include <QDialog>
#include <QList>
#include <QListWidget>
#include <QRadioButton>
#include <QSpinBox>
#include <optional>
namespace medoffice::gui {
// dispensing mode and drug list of a prescription
class PrescriptionDialog : public QDialog {
  Q_OBJECT

public:
  PrescriptionDialog(const std::optional<Prescription> &prescription_arg,
                     const Patient &patient_arg, QWidget *parent);

  const Prescription &getPrescription() const;

public slots:
  void accept() override;

private:
  std::optional<Prescription> prescription;
  QList<Medication> medications;
  QRadioButton *single_radio;
  QRadioButton *multiple_radio;
  QSpinBox *dispensings_spin;
  QListWidget *medication_list;

  void showMedications();
  void addMedication();
  void editMedication();
  void removeMedication();
};
} // namespace medoffice::gui
#endif
